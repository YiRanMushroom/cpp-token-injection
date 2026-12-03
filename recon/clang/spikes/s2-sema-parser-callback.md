# Spike S2: the Sema→Parser callback (parsing saved tokens at template instantiation)

Phase 0, plan items H7, §5.6 and P3. This is a throwaway experiment, but it was built and run.

- Tree: worktree `/opt/clang-ti/wt-s2/llvm-project`, branch `spike/s2`, base trunk `300a2bcecfda`.
- Build: `/opt/clang-ti/wt-s2/build`, RelWithDebInfo with assertions.
- Line numbers are at `300a2bcecfda` unless they name a spike file.
- **[V]** marks facts checked in source or by a run; **[U]** marks estimates.

Commits on `spike/s2`:

| Commit | Content |
|---|---|
| `9c8251e9235a` | the spike: interface, parser side, both binding designs, first tests |
| `eaf7d2893345` | "in instantiation of" notes after parser errors in injected tokens |
| `9c8fb3476094` | `TI_SPIKE_TRACE=1` prints the outer parser state at each instantiation-time parse |
| `9acb9d153f03` | bound non-type parameters become prvalues (fixes a wrong-code bug in design A); re-entry, codegen and A-vs-B tests |
| `016e78256a84` | test notes |

Total: 19 files, +1032 lines, of which 338 are tests.

## 0. Summary

- **The callback works, including re-entrantly.** In both designs, saved tokens are parsed at instantiation and the
  statements are spliced into the instantiated block. This holds for all twelve cases (a)–(l) and in every outer state
  tried. **[V]**
  - At the end of the translation unit.
  - Mid-function, mid-class and inside a bare template argument list (`GreaterThanIsOperator == false`).
  - While the preprocessor is backtracking during a tentative parse.
  - From inside the constant evaluator. The new lazy instantiation of trunk #205557 gives the chain Parser → Sema
    (`static_assert` in a class body) → evaluator → `InstantiateFunctionDefinition` → our hook → Parser.
  - lit: 7 files, all passing; 6 of them run in both modes.
- **Recommendation: design A.** Bind template parameter names to their arguments in a rebuilt Scope chain and parse
  as non-dependent code in the instantiation's own Sema state. This is GCC's "bind" scheme.
  - A needs **no Sema state switching**: `InstantiateFunctionDefinition` has already set up `CurContext`,
    `FunctionScopes`, the evaluation context, `this`, `LocalInstantiationScope`, delayed diagnostics and FP state.
  - It handles lambdas whose injected code captures, and needs no `typename` or `template` in the tokens.
- **Design B** parses in the pattern context and then calls `TransformStmt`.
  - Its advantage: packs and template template parameters work by name.
  - It **crashes on any lambda in a template whose injected code names an enclosing local**. The assertion is in
    `Sema::tryCaptureVariable`, `cast<CapturingScopeInfo>` of a plain `FunctionScopeInfo`, because the pattern parse
    has no `LambdaScopeInfo`. Fixing that means rebuilding the pattern's lambda scope stack.
  - It requires `typename`/`template` disambiguators in the tokens.
  - It is up to 1.8x slower on large injected bodies.
- **Interface:** an abstract class in Sema, implemented in Parse. It takes the exact shape of upstream PR
  llvm/llvm-project#208877: `sema::TokenInjectionHandler`, owned by Sema through a `unique_ptr`, implemented by
  `Parser::TokenInjectionHandlerImpl`, installed by `Parser::Parser` and reset by `~Parser`. Our methods are extra
  virtuals next to its `ParseAsExpression` (§4).
- **A new Stmt kind is needed** for the placeholder (§4.3). The spike's side table keyed by a `NullStmt` would not
  survive PCH, AST dumps or other tree transforms.
- **Main risk: re-entry while the preprocessor is backtracking** (§5.1).
  - The tokens we enter go into the token cache. They are not replayed today only because every observed case was
    inside a template-id annotation, and `AnnotatePreviousCachedTokens` erases the inserted range
    (`PPCaching.cpp:154-163`).
  - Real design: stash the caching state around the nested parse.
  - PR #208877 calls `EnterTokenStream(..., IsReinject=false)`, which asserts in exactly this situation
    (`PPLexerChange.cpp:176-179`).
- **Cost** ([U]: load average 50–70 on 30 CPUs, best of 3), for 10^4 instantiations with `-fsyntax-only`:
  - a 9-token injection: +0.7–1.4 s over the same statement written directly (≈70–140 µs per injection);
  - a 156-token injection: A +36% front-end time, B +82%;
  - with `-emit-llvm`: A +16% / +35% (small / large).
  - An empty injection costs ≈0–30 µs.

## 1. What was built

- **Test vehicle.** `__ti_inject_stmts { balanced tokens }` at the start of a statement, under `-mllvm -ti-spike`
  (a `cl::opt` in `SemaTISpike.cpp`, so `LangOptions.def` is not touched). It is recognized at the top of
  `Parser::ParseStatementOrDeclaration` (`ParseStmt.cpp:61`, +6 lines).
  - **Not dependent** (`!Actions.CurContext->isDependentContext()`): the tokens are re-entered right after the
    statement and the enclosing compound loop parses them (`ParseTISpike.cpp:58-69`). This is the plan's "drain".
  - **Dependent**: the tokens and a **scope recipe** are stored, and a `NullStmt` is returned. The recipe is one frame
    per Scope from the current one up to the TU (`ParseTISpike.cpp:71-101`):
    - template-parameter scopes, with their parameter decls;
    - function and block scopes, with their decls, plus `BreakScope|ContinueScope|SwitchScope` for scopes inside the
      innermost function;
    - scopes whose entity is a class or namespace are left out, because they are rebuilt from the DeclContext chain.
- **At instantiation.** A hook at the top of the loop in `TreeTransform::TransformCompoundStmt` (+14 lines in
  `TreeTransform.h`) calls `getDerived().TransformInjectedStmts(B, Statements, InjectedDecls)`. The base version
  returns false.
  - `TemplateInstantiator::TransformInjectedStmts` (`SemaTemplateInstantiate.cpp:2184`) appends the parsed statements
    in place of the placeholder.
  - **Still dependent** (`SemaRef.CurContext->isDependentContext()`, e.g. the body of a generic lambda while the
    enclosing function template is instantiated): it emits a new placeholder whose recipe is transformed
    (`tiTransformRecipe`, `:2129`). Parameters of the substituted levels become bindings; locals map through
    `LocalInstantiationScope`; everything else goes through `TransformDecl`.
  - The decls of an injection are carried to later injections of the same block (`InjectedDecls`).
- **Parser side.** `Parser::TISpikeParseAsStatements` (`ParseTISpike.cpp:108`):
  1. detaches from the current scope chain;
  2. saves the parser state (§3);
  3. rebuilds a Scope chain: TU scope → one `DeclScope` with entity per lexical parent of the function, with the
     template-parameter frames after the namespaces → `FnScope` with entity = the function → the local frames → a
     block for the injected statements;
  4. enters `tokens + eof sentinel (unique EofData) + the current Tok` with
     `EnterTokenStream(unique_ptr<Token[]>, N, DisableMacroExpansion=true, IsReinject=true)`;
  5. loops `ParseStatementOrDeclaration(…, ParsedStmtContext::Compound)` until the sentinel and consumes it, which
     brings back the saved `Tok`;
  6. removes the bound decls from the scopes and from `IdResolver` (so `ActOnPopScope` does not diagnose them), pops
     the scopes, and restores the state.
- **Binding (design A, `tiMakeAlias`, `:2049`).**
  - Type parameter: an implicit `TypedefDecl` with the argument type.
  - Non-type parameter: a name-only `VarDecl`. A reference to it is replaced in `Sema::BuildDeclarationNameExpr`
    (`SemaExpr.cpp`, +14 lines) by `BuildExpressionFromNonTypeTemplateArgument(arg)`. `N` is then a prvalue, exactly
    like a template parameter, and a class-type `N` is the template parameter object.
  - Packs and template template parameters: not bound (gap in the spike).

## 2. Results [V]

| Case | A | B | Test |
|---|---|---|---|
| (a) type parameter; (b) non-type parameter; (c) function parameter; (d) earlier local; shadowing between nested blocks | pass | pass | `basic.cpp` |
| (e) dependent member call `t.foo()` | pass | pass | `basic.cpp` |
| (f) names declared after the template and before the instantiation, in a dependent and in a non-dependent call (no two-phase lookup, as GCC KNOWN_ISSUES 71/116) | pass | pass | `basic.cpp` |
| (g) member of a class template (in-class, out-of-line, member template), local class of a function template, member template of a nested class | pass | pass | `basic.cpp`, `nested.cpp` |
| (h) generic lambda in a function template (the placeholder survives the outer instantiation); generic lambda in a non-template function, instantiated while the parser is still in that function | pass | pass | `nested.cpp` |
| (i) `return`; `auto` return deduced from an injected `return`; `break`/`continue` from the recorded loop | pass | pass | `basic.cpp` |
| (j) semantic error: at the token, with "in instantiation of" | pass | pass | `errors.cpp` |
| (j) syntax error: not at the definition; once per instantiation; with the note | pass after the fix (below) | same | `errors.cpp` |
| (k) injection inside injected code: directly, and in a generic lambda inside injected code | pass | pass | `nested.cpp` |
| (l) see §2.1 | pass | pass | `reentry.cpp` |
| a later injection in the same block sees the decls of an earlier one | pass | pass | `basic.cpp` |
| code generation, including `const int &r = N; *&r`, a generic lambda and `continue` in injected code | pass after the fix | pass | `codegen.cpp`, scratch `run.cpp` |
| non-generic lambda in a template, injected code names an enclosing local (`[&]`, `[=]`) | pass | **assertion** (above) | `lambda-capture.cpp` (A only) |
| generic lambda, injected code names an enclosing local | **error**: "reference to local variable 'base' declared in enclosing function" | **assertion** | scratch `explore-glam-capture.cpp` |
| `T::get<3>()`, `T::type v` without `template`/`typename` | pass | error ("missing 'template'/'typename'") | `modes-differ.cpp` |
| `sizeof...(Ts)`, function parameter pack `ts`, template template parameter `TT` | error (not bound) | pass | `modes-differ.cpp` |
| `&N` | error (prvalue) | error | `modes-differ.cpp` |
| class-type non-type parameter `p.v` | pass | pass | `modes-differ.cpp` |
| non-dependent `return 1;` in an `auto` function template under B: does the pattern get deduced? | n/a | no, the pattern stays `auto ()` (`-ast-dump`) | scratch `explore-b2.cpp` |

Bugs found and fixed during the spike:

1. **Parser errors had no instantiation notes.**
   - Cause: `Parser::Diag` reports straight to `DiagnosticsEngine`; the "in instantiation of" chain is printed by
     Sema's `EmitDiagnostic` → `PrintContextStack`.
   - Fix: call `Actions.PrintContextStack()` after each injected statement that raised the error count
     (`eaf7d2893345`).
   - The real design needs this at every instantiation-time parse entry point.
2. **Wrong code in design A.** The first binding of a non-type parameter was a `static constexpr` local `VarDecl`
   with an initializer.
   - It made `N` an lvalue (`&N` compiled).
   - CodeGen emitted it on demand with a **null initializer**, since no `DeclStmt` exists: `const int &r = N; *&r`
     read 0, and `run.cpp` printed `9 9 42` instead of `33 29 42`.
   - Fixed by the name-only VarDecl plus the `BuildDeclarationNameExpr` hook (`9acb9d153f03`).
   - Lesson: **a binding must not introduce an object.** A type binding can be a typedef; a value binding must expand
     to the argument expression. GCC's `CONST_DECL` has no Clang counterpart.

### 2.1 Re-entry (case l) and the outer state actually seen

`TI_SPIKE_TRACE=1` prints the outer state at each instantiation-time parse.
- The first version of `reentry.cpp` never exercised the hard states: `>`-is-operator was always 1 (the call
  parentheses reset it) and backtracking was always 0.
- The final tests reach all of these: **[V]**

| Outer situation | Traced state |
|---|---|
| `static_assert(ce<int>() == 22)` at namespace scope | depth 1, Tok `)` |
| `struct InClass { static_assert(...); int m[ce<unsigned>()]; }` | class-stack 1, brace 1 |
| `Arr<ce_v<int>> a1;`, `Arr<Holder<short>::value>` (variable template / static member instantiated inside a template argument list) | **`>`-is-operator 0**, Tok `>` |
| `int t9(Arr<ce_v<char32_t>>::type(1));`, `Arr<0>::type(t7)(Arr<ce_v<char8_t>>::type);`, lambda parameter `Arr<ce_v<char16_t>>::type` | **backtracking 1** (tentative declarator parse) |
| function body with a local `qglob`; the injected `return qglob;` must find the global | outer scope depth 2; the global is found |
| `template<class T> constexpr int late(); constexpr int use_late(){return late<int>();}` defined later, used in `struct K { static_assert(use_late() == 8); }` | instantiated by `TryInstantiateFunctionBeforeCall` (#205557); 39-frame stack Parser → Sema → evaluator → Sema → Parser (gdb) |

## 3. Exact save/restore list

### 3.1 Parser (done by `TISpikeParseAsStatements`; all were needed or are cheap insurance)

| State | Action | Why |
|---|---|---|
| `Actions.CurScope` | set to the TU root scope, restored after | the outer chain belongs to whatever is being parsed; lookup must not see its locals (tested: `qglob`) |
| `Tok` | pushed after the sentinel, comes back on consuming the sentinel | as `ParseLexedMethodDef` (`ParseCXXInlineMethods.cpp:574-580`) |
| `ParenCount`, `BracketCount`, `BraceCount` | saved, zeroed, restored | `SkipUntil` and `Consume*` heuristics; **not** via `ParenBraceBracketBalancer`, whose destructor calls `AngleBrackets.clear()` (`RAIIObjectsForParser.h:406-411`) and would clear the *outer* tracker |
| `AngleBrackets` | swapped with an empty tracker | outer `<` candidates must not see our `>` |
| `TemplateIds` | swapped; ours destroyed afterwards | `MaybeDestroyTemplateIds` at our sentinel (`Tok.is(eof)`) would otherwise destroy the outer parser's live annotations |
| `DelayTemplateIdDestruction` | false | same |
| `ClassStack` (`ParsingClassStack`) | swapped with an empty stack | a local class in injected code would otherwise be taken as nested in the class being parsed outside (instantiation from a class body is tested) |
| `TentativelyDeclaredIdentifiers` | swapped | instantiation can happen during a tentative parse (tested) |
| `TemplateParameterDepth` | set: 0 for A, the pattern depth for B | depth of templates (generic lambdas) declared by injected code |
| `GreaterThanIsOperator` | true | outer may be in a template argument list (tested: it was false) |
| `ColonIsSacred`, `InMessageExpression`, `ParsingGenericAssociationType`, `OffsetOfState` | defaults | outer may be in a `case` / bit-field, ObjC message, `_Generic`, `__builtin_offsetof` |
| `PrevTokLocation`, `ExprStatementTokLoc`, `CalledSignatureHelp`, `PreferredType` | saved/restored | locations of outer diagnostics; code completion |
| not saved, would be needed for completeness | `ParsingOpenMPDirective`/`OpenACC` flags, `CurParsedObjCImpl`, `MisplacedModuleBeginCount`, FP pragma stacks (Sema) | instantiation inside an OpenMP/OpenACC pragma or an ObjC implementation |
| `ScopeCache` | nothing | it is only a free list |

### 3.2 Sema

- **Design A: nothing beyond `CurScope`.**
  - `InstantiateFunctionDefinition` already does `ActOnStartOfFunctionDef(nullptr, Function)` (a FunctionScopeInfo),
    `ContextRAII savedContext(*this, Function)` (CurContext, undelayed diagnostics), the PotentiallyEvaluated context,
    `CXXThisScopeRAII` and `LocalInstantiationScope` (`SemaTemplateInstantiateDecl.cpp:6205-6365`).
  - `TransformCompoundStmt` adds `CompoundScopeRAII` and FP state.
  - For a lambda body, `TransformLambdaExpr` has a `LambdaScopeInfo` open, so captures discovered in injected code
    just work.
  - `CodeSynthesisContexts` stay, which is what gives the notes.
- **Design B** needs `ContextRAII(pattern fn)` (CurContext, `DelayedDiagnostics`, `CXXThisTypeOverride`,
  `FunctionScopesStart`, `InventedParameterInfosStart`), plus `PushFunctionScope` + `FunctionScopeRAII` +
  `CompoundScopeRAII`, a PotentiallyEvaluated context, `CurrentInstantiationScope = nullptr` and
  `ArgPackSubstIndex = nullopt`.
  - **And it would need** `LambdaScopeInfo`s for every pattern lambda between the injection and the function. They
    are missing, hence the crash.

## 4. Recommended interface for T0

### 4.1 The class (clangSema header, clangParse implementation)

```cpp
// clang/include/clang/Sema/Sema.h (PR #208877 puts the class there; or its own header in clang/Sema)
namespace clang::sema {
class TokenInjectionHandler {               // upstream name and ownership; our methods are extra virtuals
protected: TokenInjectionHandler() = default;
public:
  virtual ~TokenInjectionHandler();
  // upstream (#208877):
  virtual ExprResult ParseAsExpression(StringRef Code, const llvm::StringMap<Token> &Replacements,
                                       SourceLocation InjectionLoc) = 0;
  // token injection (T3/T4); Site = what the placeholder recorded, already transformed (§4.3)
  virtual bool ParseInjectedStatements(const InjectionSite &Site, ArrayRef<Token> Toks,
                                       SmallVectorImpl<Stmt *> &Out) = 0;          // M6 in function bodies, deferral
  virtual bool ParseInjectedMemberDeclarations(CXXRecordDecl *Class, AccessSpecifier AS,
                                               const InjectionSite &Site, ArrayRef<Token> Toks) = 0;
                                       // class templates (InstantiateClass), deferred completion, add_members;
                                       // must also run the late passes (bodies, NSDMIs, default args)
  virtual bool ParseInjectedNamespaceDeclarations(DeclContext *NS, const InjectionSite &Site,
                                                  ArrayRef<Token> Toks) = 0;     // queue_injection(ns, ...)
  virtual ExprResult ParseInjectedExpression(const InjectionSite &Site, ArrayRef<Token> Toks) = 0;
                                       // dependent macro calls (expression form), dependent receivers
};
}
// Sema: std::unique_ptr<sema::TokenInjectionHandler> TokenInjectionHandler;  setTokenInjectionHandler(...)
// Parse: class Parser::TokenInjectionHandlerImpl final : public sema::TokenInjectionHandler { Parser &P; ... };
//        installed in Parser::Parser, reset in Parser::~Parser (as #208877 does).
```

- All parse entry points share one RAII in the Parser (`InjectedParseScope`) that does all of §3.1, builds the Scope
  chain from the `InjectionSite`, enters the tokens with the sentinel, and handles the caching state (§5.1).
- Unlike `Sema::LateTemplateParser` (`Sema.h:1384`), which is installed only at the end of the TU
  (`Parser.cpp:703`), the handler must exist from `Parser::Parser` on: instantiation can happen at any point (§2.1).
- Without a parser (`-x ast` input, a consumer after `~Parser`), Sema diagnoses "cannot inject: no parser" (the
  spike does this).
- Upstream fit: #208877's handler parses at the current Scope and saves only `Tok`. Its uses bind names by
  replacing identifier tokens with annotation tokens (`annot_value_decl`, `annot_expr`). That is fine for internally
  generated code, but not scope-aware (`x.N` would be replaced too). Ours needs the Scope chain and the state list.
  Proposing the RAII as the common core of both would also fix its caching-mode assertion.

### 4.2 Binding of template parameters (A)

- Type parameter: implicit `TypedefDecl` (typedef sugar in the AST, serializable as an ordinary decl).
- Non-type parameter: a name-only binding whose use expands to `BuildExpressionFromNonTypeTemplateArgument`. In the
  real design this is a lookup result kind or a small transient map in `SemaTokenInjection`, consulted in
  `BuildDeclarationNameExpr`. It is never an object.
- Template template parameter: an implicit alias that lookup resolves to the argument template (not done in the
  spike).
- Packs: not bindable by name in A (same as GCC KNOWN_ISSUES 111). Possible: expand `Ts` to a stored pack of
  `TemplateArgument`s for `sizeof...` and pack expansions in the binding hook. **Open.**

### 4.3 The placeholder: a new Stmt kind `InjectedTokensStmt` (T0, one early commit)

- **What it stores** (trailing objects, ASTContext-allocated, never freed, owned by the node):
  - **the saved tokens**. In the spike they are fixed raw tokens. In real M6 they come from evaluating the
    consteval block at instantiation, so the node instead holds the block's expression (ordinary AST, transformed
    as usual) and receives the tokens from the evaluation queue (H4); those tokens are transient and are parsed at
    once;
  - the **binding list**: `NamedDecl*` plus a kind (template parameter / local / binding);
  - **frame boundaries**, each with `IsTemplateParams` and Break/Continue/Switch flags;
  - the context `DeclContext*` and the location;
  - the form (statements; members and namespace forms get the same node or a Decl twin).
- **Edits:**
  - `StmtNodes.td`, `RecursiveASTVisitor`, `StmtPrinter`/`TextNodeDumper` (show the tokens in `-ast-dump`), `StmtProfile`.
  - `ASTReader`/`ASTWriter`: tokens via `AddToken`, which already serializes `LateParsedTemplate` bodies
    (`ASTWriter.cpp:5257`); bindings as DeclIDs; annotation tokens need our extension (H10).
  - `TreeTransform`: the splicing hook in `TransformCompoundStmt` as in the spike, plus `TransformInjectedTokensStmt`
    for still-dependent results.
  - JumpDiagnostics/CFG: the node only occurs in dependent code.
- A side table keyed by `NullStmt` (the spike) does not survive: PCH/modules, `-ast-dump`, other TreeTransforms
  that rebuild `NullStmt`s, or `ASTImporter`.

### 4.4 PCH and modules (reasoned, not run)

- A template with a placeholder in a PCH: the consuming TU deserializes the node (tokens + DeclIDs of bindings). It
  instantiates with its own Parser, which exists (instantiations at end of TU happen inside
  `Parser::ParseTopLevelDecl` → `ActOnEndOfTranslationUnit`, `Parser.cpp:703-706`), and with its own Preprocessor.
- Token locations point into the PCH's loaded SLocEntries (diagnostics fine); identifiers are re-resolved by the
  reader.
- Lookup in the injected code sees what is visible at the point of instantiation in the consumer. That is the same
  rule as in one TU (no two-phase lookup).
- Bound pattern locals are deserialized with the function body.
- Nothing here differs from how `LateParsedTemplate` already works with PCH.

## 5. Risks

### 5.1 Re-entry while the preprocessor is caching or backtracking (H)

- `EnterTokenStream` in caching mode with tokens ahead **inserts** our tokens into `CachedTokens`
  (`PPLexerChange.cpp:176-186`). With a backtrack position active, a later `Backtrack()` would replay the outer
  token, our tokens, the sentinel and the duplicate of the outer `Tok`.
- Today this does not happen in any case found (§2.1, three traced cases with backtracking=1): Sema only runs during
  tentative parsing to form annotation tokens, and `AnnotatePreviousCachedTokens` erases everything between the
  annotation start and `CachedLexPos`, our tokens included (`PPCaching.cpp:154-163`).
- That is an accident, not a guarantee. If the annotation started at the outer `Tok` itself, the backward search
  would stop at our duplicate first and leave the injected tokens in the cache.
- **Handling: not by queueing.** The instantiation cannot wait until backtracking ends, because its result (a
  constant in a template argument being annotated) is needed now, and the parse is part of the instantiation.
- Instead, add `Preprocessor::SuspendCachingRAII`. It moves `CachedTokens`, `CachedLexPos`, `BacktrackPositions` and
  the caching callback aside, so the nested parse runs on a clean lexer state (it can backtrack itself), then
  restores them. That is about 40 lines in `PPCaching.cpp`. A smaller alternative: record the cache position and
  erase the inserted range after the nested parse.
- PR #208877's `IsReinject=false` hits `assert(IsReinject && "new tokens in the middle of cached stream")` in the same
  situation. Worth raising upstream together with the RAII.

### 5.2 Captures of generic lambdas (M)

- The closure type of a generic lambda is complete when its call operator is instantiated, so injected code there
  cannot add captures: "reference to local variable … declared in enclosing function" (A).
- Options:
  - at the outer instantiation, capture every enclosing local whose name appears as an identifier in the saved
    tokens (with a capture-default);
  - or document the restriction.
- This applies only when the tokens are known before the call operator is instantiated, and in real M6 they are not
  (they come from evaluation). **Open; decide with the owner.**

### 5.3 Other risks

- **Parser diagnostics and Sema notes** (fixed in the spike, needed at every entry point; §2).
- **No two-phase lookup for injected code**: a property of the design, as in GCC (KNOWN_ISSUES 71, 116).
- **Parameter names are not hygienic** (GCC KNOWN_ISSUES 117). With scope binding, member access `x.T` is unaffected.
- **Re-entrancy depth**: the evaluator path adds about 40 frames per level. Recursive injections inside constexpr
  evaluation stack up. Clang's `StackHandler`/`runWithSufficientStackSpace` should wrap the handler.
- **State not saved** (OpenMP/OpenACC directive flags, ObjC implementation state): instantiation from inside those
  constructs is untested.
- **Memory**: the spike copies the tokens and leaks a recipe per instantiation (+6.8 KB per instantiation for the
  large body). The real node shares the tokens and keeps no per-instantiation copy.

## 6. Cost [U]

`gen.py`: `template <int N> int f(int x) { int y = x + N; <body>; return y; }` plus 10^4 explicit instantiations.
"plain" writes the body directly; "inject" wraps it in `__ti_inject_stmts`.
- Small body: `y = y * 2 + N;` (9 tokens). Big body: 12 statements (156 tokens).
- Measured with user+sys, best of 3, at load average 50–70 on 30 CPUs (other builds running), so differences under
  ~20% are noise.

| | plain | inject A | inject B |
|---|---|---|---|
| small, `-fsyntax-only` | 1.90 s, 97 MB | 3.31 s, 108 MB | 3.01 s, 100 MB |
| small, `-emit-llvm` | 7.36 s, 140 MB | 8.52 s, 150 MB | 8.43 s, 143 MB |
| big, `-fsyntax-only` | 8.15 s, 152 MB | 11.08 s (+36%), 219 MB | 14.82 s (+82%), 214 MB |
| big, `-emit-llvm` | 16.42 s, 353 MB | 22.16 s, 422 MB | 22.25 s, 415 MB |

A second series (also noisy):
- `{ ; }` injection vs none: ≈ +0–0.3 s per 10^4.
- `y = y*2+N` written vs injected: 2.32–2.43 s vs 3.14 s (A) / 3.96 s (B).

Reading:
- The fixed cost per injection (scope rebuild, state save, token entry) is small: tens of µs.
- The cost grows with the injected code. Parsing tokens costs more than transforming the same statement, and B pays
  for parsing *and* transforming.
- At these sizes the injection costs about what a template body of the same size costs at parse time, once per
  instantiation. That is the expected price of per-instantiation parsing (GCC pays the same).
- No profiler is installed in WSL (`perf` missing). A profile is for phase 1.

## 7. Files

- Write-up: `E:\code\C++\P3294\recon\clang\spikes\s2-sema-parser-callback.md`.
- Patch: `spike/s2` in `/opt/clang-ti/wt-s2/llvm-project`, commits `9c8251e9235a` … `016e78256a84`.
- Tests: `clang/test/TokenInjection/spike-s2/`:
  - `basic.cpp`, `nested.cpp`, `reentry.cpp`, `errors.cpp`, `codegen.cpp`: both modes;
  - `lambda-capture.cpp`: A only;
  - `modes-differ.cpp`: separate expectations for A and B.
  - Run with `/opt/clang-ti/wt-s2/build/bin/llvm-lit -sv …`.
- Scratch (benchmarks, explorations, traces): `/opt/clang-ti/scratch/s2/`:
  - benchmarks: `gen.py`, `bench.sh`, `bench.txt`;
  - explorations: `explore-*.cpp`, `run.cpp`, `reentry2.cpp`, `reentry3.cpp`, `evalinst.cpp`, `bisect.py`.
