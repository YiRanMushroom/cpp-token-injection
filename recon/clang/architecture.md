# Clang port: architecture of the infrastructure

Status: design for phase 1, written at the end of phase 0 (2026-12-02); updated with all phase-0 spikes and the owner's decisions 续十二–续二十. It refines `recon/clang-port-plan.md` §4–§5
with the results of the phase-0 spikes (`recon/clang/spikes/`). Where the spikes contradict the plan, this document
wins; §11 lists those changes. Names in `code` are the names to implement; "library" means the Clang library the
code lives in (Basic, Lex, Parse, Sema, AST, Serialization, Frontend, Driver).

Base: upstream llvm-project `300a2bcecfda` (2026-12-02). Our branch: see §9.

---

## 1. Principles

1. **Three layers, narrow interfaces.** R (C++26 reflection) knows nothing about T (token injection). T reaches R
   and Clang only through the T0 hook layer: a fixed set of named entry points (§3), each a short guarded call in a
   core file into code in T's own files. Nothing else in a core file mentions token injection.
2. **Follow upstream's shapes.** Where upstream already has a mechanism, extend it instead of adding a parallel one:
   `SemaProxy` for evaluator→Sema calls, `SemaBase` parts for Sema state, `CachedTokens` + `EnterTokenStream` for
   replaying tokens, expansion `SLocEntry`s for locations, diagnostic components for diagnostics, `RecursiveASTVisitor`
   / `TreeTransform` / serialization boilerplate for nodes. The shapes are chosen so that an upstream reviewer would
   recognise them.
3. **Effects are requested by the evaluator and executed by Sema.** The constant evaluator (AST library) never
   mutates declarations itself. It asks Sema through the evaluation's `SemaProxy`; Sema applies the effect at once
   (the owner's rule "changes are visible immediately") and journals it, so that a failed or abandoned evaluation
   can be undone (§4).
4. **The parser is reached from Sema only through one interface,** `sema::TokenInjectionHandler` (§5): Sema asks for saved
   tokens to be parsed in a given context; the parser saves and restores its own state.
5. **Each T feature is separable**: its own source files, its own builtin `.td` section, its own lit directory, its
   own commit series, rebasable onto `t0/hooks` (plus the T features it is drawn above in §2).
6. **No Objective-C.** Decorators are rejected in ObjC/ObjC++ modes (done: `-fdecorators` + ObjC is an error).
7. **Bytecode interpreter only** (owner, 2026-12-02): the fork's default constant evaluator is the bytecode
   interpreter (`CLANG_USE_EXPERIMENTAL_CONST_INTERP=ON`), for all constant evaluation. New work is implemented and
   tested on it only; classic-evaluator code already merged stays but gets no new adapters; constexpr exceptions exist
   only there (R10A adopts upstream #189410). The upstream clang tests that fail with the interpreter as default
   (~35 reported upstream) are recorded once as a baseline at the next milestone; only those our code or `<meta>`
   hits get fixed. Basis: `bytecode-maturity.md` (parity on every feature our code uses) and S4 (2.5x cheaper).
8. **P4101 from the start** for consteval-only values (R11); T's APIs are all `consteval`, so T needs no special
   rule.

---

## 2. Layers and libraries

```
 T5 native      T6 modules/PCH      T7 token reflections, X5, M10
 T4 decorators + entity edits (class level, additive: add_members, add_base, annotate; an entity's own
    decorators on itself: remove, replace, set_body, set_initializer)
 T3 injection at instantiation (M6), dependent macro calls
 T2 raw-token macros (M4, M5, M7, M8)
 T1 token sequences, literals, interpolation, queue_injection, immediate_injection
 -------------------------------------------------------------- T0: hook layer (§3)
 R  C++26 reflection (P2996, P3394, P3289, P3491, P3096, P1306 iterating, P3068/P3378/P3560, P4101)
    -- structured as in recon/clang/c++26-milestone.md (R0 builtin infrastructure, R1 representation, ...)
 -------------------------------------------------------------- upstream trunk
```

| Layer | Lex | Parse | Sema | AST | Serialization | Frontend/Driver |
|---|---|---|---|---|---|---|
| R | `[:` `:]` tokens | `ParseReflect.cpp`, `ParseSplice.cpp` | `SemaReflection` (a `SemaBase` part), `SemaMeta<Group>.cpp` | `Reflection.h/.cpp` (`ReflectionValue`), `Meta/` evaluator-independent metafunction core, `ByteCode/InterpBuiltinMeta.cpp` | records for new nodes | `-freflection` (trunk) |
| T0 | `@` as `tok::at` under `-fdecorators` (not ObjC); injection expansion registry (§7) | `TokenInjectionParser` (hook entry points, friend of `Parser`), the `TokenInjectionHandler` implementation | `SemaTokenInjection` (a `SemaBase` part), `TokenInjectionSema` (the evaluator-facing service on `SemaProxy`), effect journal, class lifecycle hooks | `ReflectionKind::TokenSequence`, `TokenSequence` value, builtin group `TokenInjection` in R0's dispatch | one extension record kind for token sequences, token serialization of annotation tokens | options and macros (done), diagnostic component (done) |
| T1–T7 | — | `ParseTokenSequence.cpp`, `ParseInjection.cpp`, `ParseMacroCall.cpp`, `ParseDecorator.cpp` | `SemaInjection.cpp`, `SemaMacro.cpp`, `SemaInjectTemplate.cpp`, `SemaDecorator.cpp`, `SemaOpenEntity.cpp`, `SemaTokenReflection.cpp`, `SemaNativeMacro.cpp` | `Meta/MetaTokens*.cpp` (builtins, both evaluators via the R0 adapters) | `ASTTokenInjection.cpp` | — |

Dependencies between T features (unchanged from the plan): T1 on T0; T2 on T1; T3 on T1 (T2 for dependent macro
calls); T4 on T1, T3 and C26-c; T5 on T1 only; T6 on T4; T7 on T0 and R only.

---

## 3. The T0 interface

T0 is the only place where T touches files it does not own. Every entry point below is a named function or class
in a T0 header; the core-file side is a one-line guarded call (`if (getLangOpts().TokenInjection) ...`) or a `case`.

| # | Entry point | Library: declared in | Called from (core files) | Implemented by |
|---|---|---|---|---|
| H1 | `ReflectionKind::TokenSequence`: an extension kind in R1's `ReflectionValue` whose operand is a `const TokenSequence *` (§6). R1 reserves the kind; `profile`, `equals`, `print` dispatch to `TokenSequence::Profile/isIdentical/print` | AST: `Reflection.h` (R1), `TokenSequence.h` (T0) | `APValue.cpp`, `ByteCode/Reflect.h`, `ItaniumMangle.cpp` (error: a token sequence cannot be a template argument of a mangled entity) | T1 |
| H2 | **Builtins** (R0-CORE as merged: groups are listed in `clang/AST/MetaGroups.def`; T0 adds `META_GROUP(TokenInjection)`; entries `evaluateMeta<Group>(ID, MetaContext &, ArrayRef<MetaArg>, APValue &, bool &Handled)` and `checkMeta<Group>Call(Sema &, ID, CallExpr *, bool &Handled)`; both hooks test `meta::isMetaBuiltin`, which T0 extends to the token-injection language bit): `BuiltinsTokenInjection.td` (language `TOKEN_INJECTION_LANG`), registered as one more *group* in R0's evaluator-independent metafunction dispatch (`meta::evaluate`), with entry `meta::evaluateTokenInjection(ID, MetaContext&, ArrayRef<MetaArg>, APValue&)`. One implementation for both evaluators | Basic, AST: `Meta/MetaTokens.cpp` | R0's two adapters (no T edit of `ExprConstant.cpp` / `InterpBuiltin.cpp`) | T1–T5, T7 |
| H3 | Reflection ↔ entity helpers (`ReflectionValue::getDecl()`, `makeDeclReflection`, …) | AST: `Reflection.h` (R1) | — | R1 |
| H4 | **Evaluator→Sema services and effects**: `TokenInjectionSema`, an abstract class reached from the evaluation's `SemaProxy` (`SemaProxy::getTokenInjectionSema()`, returning null when there is no Sema or token injection is off). Effects go through it and are journalled per outermost evaluation (§4) | AST: `TokenInjectionSema.h`; Sema: `SemaTokenInjection.cpp` | `SemaProxy.h` (+1 virtual), `sema::EvalProxy` | T1, T4, T5, T7 |
| H5 | Sema services for metafunctions in general (lookup, substitute, access, `RequireCompleteType`, diagnostics at a location): R0's `MetaSema` on `SemaProxy`. T uses it as R does | AST: `MetaSema.h` (R0) | — | R0 |
| H6 | **Parser hooks**: statement start, declaration start, member-declaration start, primary expression (identifier followed by `!`), postfix suffix (`.`/`->` followed by name `!`), after a consteval block, class member-specification end (before `ActOnFinishCXXMemberSpecification`), function definition before the body, init-declarator before the initializer, decorator `@` before a declaration, `}` of a deferrable class (§8.3). Each calls `TokenInjectionParser::onX(...)` | Parse: `clang/Parse/TokenInjectionParser.h` (friend class of `Parser`) | `ParseStmt.cpp`, `ParseDecl.cpp`, `ParseDeclCXX.cpp`, `ParseExpr.cpp`, `Parser.cpp`, `ParseTentative.cpp` (rule for `name !`) | T1, T2, T4 |
| H7 | **Sema→Parser**: `sema::TokenInjectionHandler` (the class of upstream PR #208877 plus our virtuals, §5) | Sema: declared in `Sema.h` (or `clang/Sema/TokenInjectionHandler.h`); Parse: implemented by a nested class of `Parser` | `Parser::Parser` installs it, `~Parser` resets it | T1, T3, T4 |
| H8 | **Class lifecycle**: at `}` before completion (class decorators' effects, work queue `on_class_completing`/`on_derived`, self-removal/replacement), after completion (`on_finalize`, non-layout additions), class template instantiation before `ActOnFinishCXXNonNestedClass` | Sema: `SemaOpenEntity.h` | `ParseDeclCXX.cpp` (via H6), `SemaTemplateInstantiate.cpp`, `SemaDeclCXX.cpp` | T4 |
| H9 | **Use hooks**: `Sema::MarkFunctionReferenced`, `MarkVariableReferenced` (per-specialization decorators), `DiagnoseUseOfDecl` (removed declarations) | Sema | `SemaExpr.cpp` | T4 |
| H10 | **Serialization**: an extension record for `ReflectionKind::TokenSequence` values in `ASTRecordWriter::AddAPValue` / reader; `AddToken`/`ReadToken` cases for the annotation tokens injected tokens carry; one per-decl extension state record (decorator bookkeeping) | Serialization: `ASTTokenInjection.cpp` | `ASTWriter.cpp`, `ASTReader.cpp` | T6 |
| H11 | **Options, macros, diagnostics** | Basic, Frontend, Driver | done (§10) | — |

The plan's estimate for the core-file footprint of T0 (300–600 lines) stands; H2 shrinks (R0 provides the dispatch),
H8 stays small now that classes complete at `}` (decision 续十三).

---

## 4. Evaluator-requested effects

### 4.1 Channel

Trunk already has the channel the plan wanted to invent: **`SemaProxy`** (`clang/AST/SemaProxy.h`, #205557,
2026-10-22), an abstract class passed **per evaluation** into `Expr::EvaluateAsConstantExpr`,
`EvaluateAsInitializer`, … by Sema at the manifestly-constant-evaluated call sites, and available in both
evaluators (`EvalInfo::getSemaProxy()`, `interp::State::getSemaProxy()`). Evaluations without a proxy are those
Sema did not request as language-mandated: speculative evaluations for warnings, folding, tooling, LLDB.

Decision: **H4 and H5 hang off `SemaProxy`**, not off `ASTContext` (plan H4/H5 said `ASTContext`). The proxy
being null is exactly the "effects refused" mode.

Spike result (`spikes/effects-and-reevaluation.md`): every speculative evaluation observed (warnings, the
re-run of a failed `static_assert` for its notes, potential-constant-expression checks) has no proxy; the 14
Sema call sites that pass one are exactly the language-mandated evaluations (immediate invocations, integral and
converted constant expressions incl. template arguments and `if constexpr`, constant initialization and
destruction, constraints, `static_assert` messages).

### 4.2 Effects and the journal (spike verdict: journal, not sink)

The plan's `EvalEffects` sink (apply on success, answer queries from "applied + pending") does not fit "changes are
visible immediately": a member added by parsing tokens only exists once the parse has created its `Decl`, and later
queries, lookups and layout need that real object. So:

- **Effects are applied at once**, by Sema (and through §5 the Parser), when the builtin asks.
- **Each is recorded in an undo log owned by the outermost language-mandated evaluation** (`EffectJournal`, Sema).
  On success the frame commits; on failure it is undone in reverse order. A nested mandated evaluation (a re-entrant
  parse that itself needs constant evaluation) gets a nested frame, merged into the parent on success, undone with
  it otherwise.
- **Effects are refused** (the builtin fails without a note, so a consteval function containing an effect is not
  "never a constant expression") when: there is no `SemaProxy`; `checkingPotentialConstantExpression()`;
  `checkingForUndefinedBehavior()`; inside a speculative sub-evaluation (`SpeculativeEvaluationDepth` classic,
  `SpeculationDepth` ByteCode). `EM_IgnoreSideEffects` must **not** be used as the signal (the mandated
  `static_assert` path runs in that mode).
- **Re-evaluations with a proxy** (S8, identical in both evaluators): a failing constant initializer is evaluated
  twice (both runs undone); non-dependent calls in templates run at the definition and again per instantiation;
  default arguments run per call site; failed SFINAE substitutions are not cached and re-run per call. All are
  harmless under the journal; a successful mandated evaluation is never repeated for the same occurrence.
- **Commit decision at the Sema call sites**, not guessed in the AST entry points: Sema knows whether the
  evaluation counts as a success (e.g. a constant initializer that is not a constant expression).
- With today's "who, when" rule (§8.1) every undo is the reverse of an append to an entity that is still open
  (member, base, annotation) or of an entity's removal of itself; no cache of a complete class is ever involved. What
  stays delicate are the open class's side lists (`FieldCollector`, late-parse lists, the class `Scope`); the spike
  found and fixed a `FieldCollector` leak that invalidated the class at `}`.

Interface (names fixed here; the spike called the class `TokenInjectionActions`):
- AST: `clang/AST/TokenInjectionSema.h`, abstract `class TokenInjectionSema` (effects, token creation and lexing
  services for builtins), reached by **one new virtual** `SemaProxy::getTokenInjectionSema()` (non-pure, returning null by default, like R0's `SemaProxy::getMetaSema()`) (null when token
  injection is off or there is no Sema). R0's `MetaSema` sits next to it on the same proxy.
- Sema: `sema::TokenInjectionEffects` implements it and owns the `EffectJournal`; frames are opened by the mandated
  entry points.

Risks: diagnostics emitted by an undone parse cannot be withdrawn (and are printed again when a failing evaluation is
re-run); errors inside injected code are suppressed in SFINAE contexts like any other substitution failure; the
"expression evaluates to" note of a failed `static_assert` is lost when the condition has an effect (its re-run has
no proxy). The preprocessor must own a copy of tokens it is still lexing after the evaluation returned (relevant
for §6.3: tokens entered for a nested parse come from the persistent `TokenSequence`, which outlives the parse).

**Order of effects inside one expression (owner decision 2026-12-02, NARROW-EFFECTS):** the order in which the
effects of several consteval calls inside one full expression are applied is **not guaranteed**. In particular the
narrowing check of a list-initialization evaluates a pending immediate invocation in its operand early (once, effects
committed, value kept), so in `f(a(), schar{ g() })` the effects of `g()` can come before those of `a()`. In a
`static_assert`, a consteval body or block, or a `constexpr` variable initializer, the operand is only evaluated for
the check (effects undone, diagnostics withdrawn) and the enclosing evaluation applies the effects once. Code that
needs an order uses a consteval block (one statement per effect). By design; no redesign.

---

**Consteval-only constituents (R11, P4101; the hook the token-injection layer reuses):**
`clang::visitConstevalOnlyConstituents(Ctx, Value, Type, Visitor)` (`clang/AST/ConstevalOnly.h`) visits every
consteval-only constituent of an APValue with its kind and subobject path; `isImmediateVariable` /
`isImmediateObject` answer from the same walk (cached in EvaluatedStmt). CodeGen and debug info ask only these
(immediate variables are never emitted; consteval-only template-argument values are dropped from debug info).
Token sequences escaping an evaluation: a token sequence is a non-null reflection of kind TokenSequence, so the T
layer filters the same walk on `getReflection().getKind() == ReflectionKind::TokenSequence`; no separate hook.

### 4.3 Nested evaluations (G6-NESTED, design by w4)

A metafunction or native callback that needs the value of another expression (expression template arguments kept as
written, `invoke`/`invoke_info` from native code, `reflect_invoke`-like builtins) evaluates it as a **separate
constant evaluation nested in the running one**: `interp::evaluateNested(InterpState &Parent, const Expr *E,
ConstantExprKind, APValue &)` (`ByteCode/InterpBuiltinMeta.h`), reached from the meta core as
`MetaContext::evaluateNested`. It is a new `InterpState` on the same `interp::Context` (shared stack, frame allocator
and program; upstream's `Context::evaluate` supports recursion), not a call inside the parent's state.
- **Boundary:** only constant-expression results (`APValue`s) cross; a pointer or reference to an object of the parent
  (local, temporary, heap) is rejected, so the nested evaluation needs nothing from the parent's frames.
- **State:** constant-expression mode, in a constant context; it gets the parent's `SemaProxy` only if the parent may
  have effects (not speculating, not checking UB); refused while checking a potential constant expression; runs inside
  an `EvalIDScope` (upstream's `Context::evaluate` bumps the evaluation ID without restoring it, which breaks the
  parent's later allocations — possibly an upstream bug, also at `VD->evaluateValue()` inside the Compiler).
- **Diagnostics:** the nested notes, with their own call stack, go to the parent's note list; first failure wins; UB
  propagates. **Limits:** nesting depth 32; later counted against the parent's call depth and step budget.
- **Effects:** a nested `EffectJournal` frame (G6-NESTED-FRAME), committed into the parent's frame on success, undone on
  failure. **Exceptions:** an escaping exception makes the nested evaluation fail; for native `invoke` it becomes
  `tin_result{ok=false, message}` (a `std::meta::exception`'s `what()`); rethrowing into the parent is R10's later.
- **invoke:** the native session holds the `InterpState` of the calling builtin; the call is built by
  `MetaSema::buildInvocation` (callee reflection, arguments as `ConstantExpr(OpaqueValueExpr, value)`, overload
  resolution under a SFINAE trap). The classic evaluator keeps its merged template-argument path and gets no new users.

---

## 5. Sema→Parser: `TokenInjectionHandler`

From spike S2 (`spikes/s2-sema-parser-callback.md`): parsing saved tokens from Sema works at every point tried —
end of TU, inside a function or class body, inside a template argument list, during a tentative parse, and from
inside the constant evaluator through trunk's lazy instantiation (Parser → Sema → evaluator → instantiation →
Parser).

### 5.1 Interface (this replaces the plan's `ExternalTokenParser` name)

Upstream PR #208877 (iterating expansion statements) introduces the same mechanism for its own use:
`sema::TokenInjectionHandler`, an abstract class owned by Sema through a `unique_ptr`, implemented by a nested class
of `Parser`, installed in `Parser::Parser` and reset in `~Parser`, with `ParseAsExpression(StringRef, replacements,
loc)`. **We take that class and ownership and add our virtuals**, so that both users share one mechanism:

| Method | Used by |
|---|---|
| `bool ParseInjectedStatements(const InjectionSite &, ArrayRef<Token>, SmallVectorImpl<Stmt *> &)` | injection at instantiation in function bodies (T3), rest-of-block deferral |
| `bool ParseInjectedMemberDeclarations(CXXRecordDecl *, AccessSpecifier, const InjectionSite &, ArrayRef<Token>)` | `add_members`, class template instantiation, `replace` of a member (T1, T3, T4); also runs the late passes (bodies, NSDMIs, default arguments) |
| `bool ParseInjectedNamespaceDeclarations(DeclContext *, const InjectionSite &, ArrayRef<Token>)` | `queue_injection(ns, …)`, `define_outside`, `replace` of a namespace-scope entity |
| `ExprResult ParseInjectedExpression(const InjectionSite &, ArrayRef<Token>)` | dependent macro calls and receivers (T3) |

- Library: the class in Sema (`clang/Sema/Sema.h` as in #208877, or `clang/Sema/TokenInjectionHandler.h` if the
  PR has not landed when INF-PARSER is done); the implementation in Parse (`ParseTokenInjection.cpp`).
- Without a parser (AST input, after `~Parser`), Sema diagnoses "cannot inject: no parser".
- All methods share one parser RAII, `InjectedParseScope`, which saves and restores exactly the state listed in S2
  §3.1 (`CurScope` set to the TU scope, `Tok` pushed behind an `eof` sentinel, paren/bracket/brace counts,
  `AngleBrackets`, `TemplateIds`, the `ParsingClass` stack, tentatively declared identifiers, template parameter
  depth, `GreaterThanIsOperator`, colon/message/offsetof flags, previous-token locations), rebuilds the Scope chain
  from the `InjectionSite`, and enters the tokens with `EnterTokenStream(..., IsReinject=true)`.
- **Preprocessor caching** (the main risk): when the nested parse starts while the preprocessor is caching or
  backtracking (tentative parsing, template-id annotation), the entered tokens go into the token cache. A small
  Preprocessor RAII (Lex) sets the caching state aside for the duration of the nested parse and restores it after.
  This also fixes #208877's assertion with `IsReinject=false` in the same situation; propose it upstream as part of
  the shared core.
- **As landed (R9, ti-t007):** the PR's own handler class is not added to `Sema.h`; its
  `ParseAsExpression(StringRef, const StringMap<Token> &, SourceLocation)` is one more virtual of our
  `sema::TokenInjectionHandler` (`TokenInjectionHandler.h`), implemented by `TokenInjectionParser` and run inside
  `InjectedParseScope` with Sema's current context as the site. `Parser` installs the handler in **every language
  mode**, because iterating `template for` is standard C++26; every token-injection hook call site therefore stays
  gated by `getLangOpts().TokenInjection`. SemaExpand reaches it through `requireTokenInjectionHandler` (diagnoses a
  missing parser).
- Parser diagnostics inside injected tokens get the instantiation notes: after a nested parse that produced errors,
  the handler asks Sema to print its context stack (the Parser reports to the diagnostics engine directly, bypassing
  Sema's notes).

### 5.1a Toward one general mechanism (design for the stop-and-discuss point; full note: `injection-mechanism.md`)

User direction (2026-12-02): parse injected tokens through one general mechanism instead of one hand-written case per
parser site as in the GCC fork. Findings: the GCC fork mixes **two mechanisms**: (i) a nested parse of a complete
unit in a given context, and (ii) splicing a macro expansion into the token stream. Counts (±2): 16 nested-parse
runners, 9 macro-call recognition positions + 2 tentative-parse workarounds, operator macros in 5 grammar functions
(+8 instantiation sites), 1 rest-of-block deferral site with 4 helper hooks, ~10 decorator hooks in the parser (+7
elsewhere): 24 core grammar functions of `parser.cc` plus ~12 functions in 6 other files. Proposal: **one entry
point `ParseInjected(Position, Tokens, InjectionContext)`** on top of `InjectedParseScope` for (i) — all 16 GCC
runners map onto it — and **one splice helper** called from ~7 Clang positions for (ii), with Clang's preprocessor
token stack replacing GCC's splice-jump tables; about 17 hook points in total. **Irreducible** (parsing is context
dependent): receiver macros (need the receiver's type), operator macros (rejoin the precedence loop; 3 sites),
deferred-region capture (block-loop hook, undo of a half-parsed statement, definition-point lookup R2 — the largest
open cost), tentative-parse scans, decorators (events in a declaration's life, not grammar positions), `replace`
(re-links redeclaration chains), and the timing of member-body parsing at class instantiation. The four existing
`TokenInjectionHandler` methods become wrappers of `ParseInjected` only after the discussion and four short spikes;
no landed code is rewritten now.

### 5.1c The split as built (INJ-PARSE, w3, 2026-12-03)

The two mechanisms of 5.1a are adopted (roadmap step 0.1). Where they live:
- **Nested parse = `ParseInjected`.** `sema::TokenInjectionHandler` (`clang/Sema/TokenInjectionHandler.h`) has one
  pure virtual for it, `bool ParseInjected(InjectedPosition, ArrayRef<Token>, const InjectionContext &,
  InjectedResult &)`, plus `ParseAsExpression` (#208877 signature, unchanged). `InjectionContext` derives from
  `InjectionSite` (context, frames, template depth, location) and adds `Owner` (the class / namespace / later the
  function, variable or constructor the tokens belong to) and `Access`; the other fields of 5.1a (`LateParts`,
  `SemaState`, `Replaces`, `Notes`) are added by the features that need them, `Point` not before T3.
  `InjectedResult` carries the per-position output (statements, expression, expression list). Of the four
  `ParseInjected*` methods of 5.1 only `ParseInjectedMemberDeclarations` remains, a non-virtual wrapper for its one
  caller (the `add_member` test effect, `SemaTokenInjectionEffects.cpp`); everything else calls `ParseInjected`.
- `TokenInjectionParser::ParseInjected` (`ParseTokenInjection.cpp`) opens the one `InjectedParseScope` and
  switches on the position to a per-position function (prologue: evaluation context, `ContextRAII`, parsing-class
  state, site scopes; epilogue: late passes, consumer). The item loop with the stray-`}` and stuck-item rules is
  shared (`InjectedParseScope::parseItems`), and so is the end of a one-unit position (`finishUnit`: tokens
  after the unit are an error, Sema's notes after errors). Whether what a position adds to its owner reaches the
  ASTConsumer with the top-level declaration being parsed or is handed over at once is one function,
  `reachesConsumerWithEnclosing(Pos, Owner)` (the consumer walks a namespace's declarations, not a class's member
  functions). Positions (step 2, w3):

  | Position | Tokens | Owner | Sema state | Result |
  |---|---|---|---|---|
  | `StatementSeq` | statement-seq | – | caller's (a function) | `Stmts` |
  | `MemberSpecification` | member-specification | class | `ContextRAII` class; late parts join the class being parsed or are parsed at once | added members |
  | `DeclarationSeq` | declaration-seq | namespace / TU | `ContextRAII` namespace | added declarations, to the consumer |
  | `Expression` | expression | – | caller's | `Expr` |
  | `FunctionBody` | ctor-initializer_opt compound-statement, or function-try-block (GCC's `set_body` grammar) | a declared, undefined function (not a template pattern yet) | its own: `ContextRAII` lexical parent, `ActOnStartOfFunctionDef` … `ActOnFinishFunctionBody` (as `ParseLexedMethodDef` / `ParseLateTemplatedFuncDef`) | the function is defined, to the consumer |
  | `Initializer` | `= initializer-clause`, `( expression-list )`, braced-init-list; none = default-init (GCC's `cp_parser_initializer`) | a non-local variable without initializer (fields/NSDMI: when `set_initializer` asks) | `ContextRAII` the variable's context, `ActOnCXXEnterDeclInitializer`; `AddInitializerToDecl` (as `InstantiateVariableInitializer`) | the variable is initialized, to the consumer |
  | `MemInitializer` | `( expression-list_opt )` or braced-init-list (GCC's `cp_parse_base_initializer`) | – (site: a constructor) | caller's | `Expr` = ParenListExpr / InitListExpr; the caller builds the mem-initializer (`BuildBaseInitializer` / `BuildMemberInitializer`) |
  | `ExpressionList` | initializer-clauses, possibly none | – | caller's | `Exprs` |

  All positions are driven by one test builtin, `__builtin_ti_test_generic4(position, target, "tokens")` (one
  switch over `InjectedPosition` in `SemaTokenInjectionTest.cpp`; the older `parse_*` builtins map onto it), tests
  `clang/test/TokenInjection/infra/parser-positions*.cpp` (incl. CodeGen of the definitions). `TypeId`,
  `TemplateArgumentList` only when a feature asks. A new position is one enum value, one case in `ParseInjected`,
  one per-position function, one case in `reachesConsumerWithEnclosing` and one in the test builtin, each switch
  `-Wswitch`-checked.
- **Macro call = splice into the token stream**: one helper on the preprocessor lexer stack, ticket INJ-SPLICE (w5),
  not part of `ParseInjected`.
- **queue_injection and the drain (T1-INJECT, w3).** `<meta>` (`cxx/__meta/inject.h`) calls the op-coded builtin
  `__builtin_ti_inject` (0 queue, 1 queue into a namespace or class, 2 `immediate_injection`). The effect is
  journaled: `TokenInjectionSema::queueInjection` makes `EffectJournal` keep a `PendingInjection` (consteval block,
  target or null, sequence, site = the call of the `<meta>` function), undone with the evaluation that queued it.
  Only the evaluation of a consteval block may queue (note `'queue_injection' not evaluated from 'consteval'
  block`). `ParseConstevalBlockDeclaration`, the one function every consteval-block site calls, ends with
  `onAfterConstevalBlock`, which takes the block's queue (`takePendingInjections`) and parses each sequence
  through `ParseInjected`:
  - a namespace target: `DeclarationSeq` at that namespace; a class target: error until decorators (T4);
  - no target: `InjectionContext::InPlace`, i.e. parsed where the parser is, in its live scope, `ClassStack` and
    template depth, as if the tokens followed the block: `DeclarationSeq` at namespace scope (also in a linkage
    specification), `MemberSpecification` (the `OpenClass` of the class being parsed; the access in effect at
    the block, registered per member-declaration by `TokenInjectionParser::MemberAccessScope`, and an
    access-specifier among the injected members stays in effect after them, as in GCC), `StatementSeq` at block
    scope. Names declared by injected statements are visible after the block (GCC `inject-contexts.C`). The
    statements are placed by `onStatementEnd` (called after `ParseStatementOrDeclarationAfterAttributes`): flat
    after the block's `DeclStmt` in a compound statement (a block of their own would end their variables'
    lifetimes), as one `CompoundStmt` when the block is a substatement.
  - `immediate_injection` parses the same way during the evaluation (`TokenInjectionHandler::InjectAtConstevalBlock`),
    not undone, a "sorry" during template instantiation (T3).
- **Injection notes (T1-INJECT).** After every diagnostic whose location lies in injected tokens,
  `DiagnosticsEngine::ProcessDiag` reports one `note_ti_expansion` per expansion level an injection made ("in token
  sequence injected here", "in expansion of macro 'name'", ...), at the site of that level, innermost first. They
  are diagnostics, so `-verify` sees them, and they follow the parser's diagnostics as well as Sema's (which is why
  this replaces the `CodeSynthesisContext` plan of §7: parser diagnostics never pass `Sema::EmitDiagnostic`).
  `DiagnosticRenderer` prints those levels with Clang's own "expanded from here" at the spelling, so the text output
  still shows where in the token sequence the error is.

### 5.1b Splice representation (decision note for the user; full note: `splice-node-decision.md`)

R2A replaces a non-dependent `[: r :]` at parse time by the expression it designates (DeclRefExpr, ULE without ADL,
MemberExpr, ConstantExpr); only dependent splices have nodes (CXXSpliceExpr, CXXDependentMemberSpliceExpr). The
user questioned this ("I do not think we can avoid these later … for the constant evaluator it may be worth
investing in infrastructure"). Findings (w2): the evaluators and CodeGen never need to know "this was a splice";
two semantic gaps do: decltype of an object splice (T& instead of T) and mangling of a spliced callee in a dependent
signature (ours `clL_Z1giEfp_E`, GCC `cl1gfp_E`); fidelity gaps: source ranges, `-ast-print`. A wrapper for every
non-dependent splice (clang-p2996 style) costs ~25–30 look-through sites in ~15 files, plus a long tail of ~420
Sema / ~284 CodeGen DeclRefExpr/MemberExpr pattern matches that would silently change (clang-p2996 patched ~25).
Recommendation: keep replacement, add a "written as a splice" bit on DeclRefExpr/ULE/ConstantExpr (one Stmt.h header
batch + ~5 sites) for decltype and mangling; a sugar-only wrapper later if faithful printing/tooling is needed.
Evaluator investment worth making now: one mandated-evaluation helper (8 ad-hoc sites today) and reflection-valued
ConstantExpr as the uniform result form. Switching costs the same now or after R2B (R2B adds no new non-dependent
expression-splice forms), so R2B continues. **Decided (user, 2026-12-03, revised): keep a transparent wrapper node for non-dependent splices, with central look-through and a stress option that finds missed sites mechanically; plus both evaluator helpers** (tickets SPLICE-WRAP-1..3, EVAL-HELPER).

### 5.2 Names in tokens parsed at instantiation: design A

The tokens are parsed as **non-dependent code in the instantiation's own Sema state** (GCC's "bind" scheme): the
instantiation has already set `CurContext`, function scope, `this`, the `LocalInstantiationScope` and the lambda
scopes, so nothing in Sema is switched, captures from injected code inside lambdas work, and the tokens need no
`typename`/`template`. Template parameter names are bound in the rebuilt Scope chain:
- a type parameter: an implicit `TypedefDecl` to the argument;
- a non-type parameter: a name-only binding whose use expands to `BuildExpressionFromNonTypeTemplateArgument`
  (**never an object**: S2 found that a `constexpr` local makes `N` an lvalue and generated wrong code);
- a template template parameter: an implicit alias resolving to the argument template;
- packs: not bindable by name (as in GCC, KNOWN_ISSUES 111); open.

Design B (parse in the pattern context, then substitute) crashed on lambdas (no `LambdaScopeInfo` for the pattern
parse) and needs disambiguators; rejected.

### 5.3 The placeholder node

A new Stmt kind, **`InjectedTokensStmt`** (T0, in the one commit that adds T0's node kinds): it holds the consteval
block (or macro call) whose evaluation at instantiation produces the tokens, the binding list (`NamedDecl *` + kind),
the scope frames (template-parameter frames, break/continue/switch flags), the context and the location. Serialized
with `AddToken` (as late-parsed templates are) and DeclIDs; dumped with its tokens; transformed by a hook in
`TreeTransform::TransformCompoundStmt` that splices the parsed statements into the instantiated block. A member and
a namespace form use the same node or a Decl twin. A PCH consumer instantiates with its own Parser and Preprocessor.

Known limitation (S2): code injected into the body of a *generic lambda* at instantiation cannot add captures,
because the closure type is complete before its call operator is instantiated. Proposed rule: diagnose it (question
for the owner, §13).

Cost (S2, noisy): about 70–140 µs per small injection at instantiation; +36% front-end time for a 156-token body.

---

## 6. Token sequences: representation, ownership, lifetime

### 6.1 The value

`std::meta::token_sequence` is a library class holding one `std::meta::info` whose reflection kind is
`ReflectionKind::TokenSequence` (H1). The operand is a `const TokenSequence *`.

`TokenSequence` (AST: `clang/AST/TokenSequence.h`, merged as INF-SEQ) is **immutable** and uses an
**append-in-place buffer with prefix views** (design adapted from Barry Revzin's implementation, `prior-art.md` §6):
each sequence is one node viewing a prefix of a shared token buffer; `concat` appends in place when the left operand
is the buffer's current end (amortized linear for `ts += x` loops) and copies otherwise; earlier sequences never
change; `tokens()` is a contiguous `ArrayRef<Token>` in O(1). Prepending in a loop is quadratic (accepted). Identity:
token-by-token equality (kind, spelling, annotation value, flags); `Profile` hashes the same. (The rope first planned
here was replaced by this design before merging.)

**Ownership.** Nodes are allocated in a `TokenSequenceContext` owned by the `ASTContext` (a bump allocator) and live
until the end of the translation unit, like everything else in the AST. No reference counting, no copy into
`APValue`: `APValue::ReflectionData` stays a plain `{kind, pointer}` pair (R1's contract) and the bytecode
`interp::Reflect` likewise. Decision reasons: the append-in-place representation removes the quadratic growth that made
the plan propose an evaluation arena with promotion (P8), and it needs no hook in the evaluators' copy paths. If T1's
memory measurement (the plan's S7, which needs T1) shows a problem, the fallback is an evaluation-local arena whose
surviving sequences are promoted at the P4101 result walk (R11), which already visits every reflection in an escaping
value.

### 6.2 What a token is

| Token in a sequence | Representation |
|---|---|
| ordinary token from a `^^{ ... }` literal | the `Token` as lexed (kind, flags `StartOfLine`/`LeadingSpace`, literal data pointer, location in the source) |
| interpolated value `\(e)` | `tok::annot_primary_expr` with a `ConstantExpr` holding the value (plan §5.1: replaces GCC's `CPP_PREPARSED_EXPR`) |
| interpolated entity (type, declaration, namespace, template) | R2's splice annotation token holding the reflection; types may use `tok::annot_typename` |
| synthesized identifier or literal (`id`, `tokenize`, string conversions) | spelled into the preprocessor's scratch buffer (`Preprocessor::CreateString`), then given an injection expansion location (§7) |

The evaluator (AST) cannot reach the preprocessor, so token creation (`tokenize`, identifiers from strings) is a
service of `TokenInjectionSema` (H4): `createIdentifierToken`, `createLiteralToken`, `lexString`.

### 6.3 Literals and injection

- `^^{ ... }` is parsed with `ConsumeAndStoreUntil(tok::r_brace, ...)` into a `CXXTokenSequenceExpr` (AST node, T0)
  that owns a `TokenSequence` of the literal's tokens plus the interpolation sub-expressions; evaluating it
  builds a new sequence with the interpolated pieces substituted. Inside the literal an interpolation is a *slot
  token* (`annot_primary_expr` with a null annotation value); the I-th slot is the I-th child expression (T0-NODES,
  merged).
- Queued injections hold `const TokenSequence *`. At the drain point the parser flattens the sequence and enters it
  with `Preprocessor::EnterTokenStream(Toks, /*DisableMacroExpansion=*/true, /*IsReinject=*/true)` followed by an
  `eof` token whose data pointer identifies the injection (the `ParseLexedMethodDef` pattern); the tokens are owned by
  the sequence, so the stream does not own them.
- Token sequences referring to declarations by pointer are serialized by `DeclID` (H10, T6).

---

## 7. Source locations of injected tokens

From spike S6 (`spikes/s6-source-locations.md`; harness linked against trunk's `libclangBasic`):

- **Offset space is consumed per spelled character, not per entry**: an expansion entry costs its length + 1, so a
  100-token literal spanning 356 characters costs 357 B per injection whether it gets 1, 5 or 20 entries (measured).
  Budget: about 2^31 B per TU, so **~6 × 10^6 injections of a 100-token sequence**; our benchmarks use 10^3–10^4
  macro calls per TU. Real macros behave the same (10^5 expansions of a 97-token macro used 20–35 MB, about 1% of
  the space).
- **Entries cost memory and lookup time**: 24 B per `SLocEntry` plus 4 B in the offset table; per-token entries
  (100 per injection) took 7.5 µs per injection against 0.4 µs for one entry, and `getFileID` /
  `getPresumedLoc` slow down as the entry table grows (0.2 → 2.6 µs and 0.8 → 6 µs from 10^4 to 2 × 10^7 entries).
- **Scheme** (T0 ticket INF-LOC):
  - one expansion entry per *run* of tokens that are consecutive in their spelling (a literal without
    interpolations is one run; each interpolation splits it), never one per token;
  - tokens re-injected unchanged from an earlier expansion keep their expansion locations (nested expansions)
    instead of getting new entries — this keeps receiver chains (which re-expand the receiver at every stage) from
    multiplying entries;
  - synthesized tokens (`id`, `tokenize`, string conversions) are spelled into the preprocessor's scratch buffer in
    batches, one expansion entry per batch;
  - the expansion start of an injection points at the injection site (macro name, consteval block, `@decorator`).
- **Wording**: Clang prints "expanded from macro '<token at the expansion start>'" (or "expanded from here" for
  scratch spellings), from the outermost site inward — the reverse of GCC's layout. Our kinds ("in expansion of
  macro 'name'", "in token sequence injected here", "in code queued by at_runtime here") come from a small *kind*
  field in `SrcMgr::ExpansionInfo` (it has padding room), switched on in
  `DiagnosticRenderer::emitSingleMacroExpansion` (and `Lexer::getImmediateMacroName*` return nothing for our kinds),
  and written in `SM_SLOC_EXPANSION_ENTRY` (ASTWriter/Reader) so PCH and modules keep it; `SLocEntry` stays 24 B.
- **Notes visible to `-verify`** (finding while landing INF-LOC): notes produced by `DiagnosticRenderer` from the
  expansion chain are text, not diagnostics, so `-verify` never sees them, while the converted GCC tests expect
  `expected-note {{... injected here}}`. So the injection context is *also* reported as real notes, through a new
  `CodeSynthesisContext` kind (`TokenInjection`) pushed while injected tokens are parsed and printed by
  `PrintContextStack` like template-instantiation notes; the renderer wording stays for the location chain (T1-INJECT).
  *Superseded as built:* the notes come from `DiagnosticsEngine::ProcessDiag` and the renderer uses Clang's wording
  (§5.1c, "Injection notes").
- **Receiver chains** are the only pattern near the limit: a new nested entry per stage costs 3,276 B and 72 entries
  per 8-stage call (space exhausted at 653,063 calls, measured); reusing locations costs 112 B and 8 entries
  (1.9 × 10^7 calls). Reuse it is.
- **Guard**: keep half the space for ordinary code; at 1.5 GB used, stop creating injection entries (give tokens the
  injection site's location) and warn once, instead of the fatal "ran out of source locations".

---

## 8. Classes and the open-entity edit API

### 8.1 Who may change what, and when (owner decisions of 2026-12-02, 续十三 and 续十八–续二十)

Classes complete at `}` exactly as in standard C++; there is **no deferred class completion** (decision 续十三:
deferring would change the meaning of valid standard programs, because member bodies would see declarations made
after `}`). Spike S3's audit of the deferred design is kept in `spikes/s3-completion-and-class-mutation.md` as a
note; nothing of it is built. There is no end-of-TU hook either.

The rule is "who, and when", not "what has been used" (the lookup-tracking variants 续十五/续十七 were withdrawn):

| Entity state | Who may change it | What |
|---|---|---|
| a variable, before its initializer is parsed | only its own decorators | `set_initializer`, `remove` (itself), `replace` |
| a function, before its body is parsed | only its own decorators | `set_body`, `remove` (itself), `replace` |
| a member, at its own declaration | only its own decorators | the same, on itself |
| a class, being defined (`{` … `}`) | the class's decorators, its work-queue hooks (`on_class_completing`, `on_derived`), consteval blocks in its body | **additive only**: `add_members`, `add_base`, `annotate`; a class's own decorator may `remove` or `replace` the class itself (done at `}`, before member bodies are parsed and before layout) |
| a class, complete | only `on_finalize` of the class's own decorators | non-layout additions: non-virtual member functions and member templates, static member functions, static data members, nested types, aliases, enumerators, friends (incl. hidden friends) |

- `replace(tokens)` (provisional name; decision 续二十): the declaration is discarded and the tokens are parsed in
  its place, in the same scope. They must declare an entity of the same name and kind, which receives the remaining
  decorators and the hooks already queued (`on_finalize`, `on_class_completing`, `on_derived`, `on_definition`);
  work queued by decorators of the old class's members is discarded. Model: `@a @b @c D` where `b` replaces `D` by
  `D'` is the same as the user writing `@c D'`, with `a`'s queued hooks applied to `D'`.
- `remove(self)` stays a pure removal: later decorators and hooks have nowhere to go, are discarded, and the
  expansion log records it.
- General rule (续十六): a construct whose meaning or generated code depends on a definition that is later changed
  so that re-evaluating the construct would mean something else is ill-formed, no diagnostic required. The
  implementation must still diagnose the cases that would leave the old entity in the program (an odr-used removed
  variable or function, a removed type in a member type or template argument, a pointer to it in a constant value),
  because those would produce symbol clashes or wrong code.
- New queries (续十四): `has_definition(r)` for every entity kind; `is_inline(r)` for variables, functions,
  namespaces.

Consequences for Clang:
- All edits happen while the entity is being declared, inside the parser's own flow: the decorator runs at the hook
  point (H6) and its effects apply before the parser continues. Nothing ever edits a declaration that other code has
  already seen complete, so there is no completeness third state, no `RequireCompleteType` hook, and no
  invalidation of layout or vtable caches.
- `on_finalize` additions after completion use what Clang already does for implicit members of complete classes
  (`DeclareImplicitCopyConstructor` style): `addDecl` plus a declaration-update record for PCH/modules (T6).
- The effect journal (§4) only has to undo additions (members, bases, annotations) and an entity's removal of
  itself; there is no general "undo a mutation of somebody else's declaration".

### 8.2 Edit API (`SemaOpenEntity`)

Sema: `clang/Sema/SemaOpenEntity.h`, a `SemaBase` part (`S.OpenEntity()`), in T4. All operations are called from
builtins through `TokenInjectionSema` (H4) and are journalled (§4). Each checks the "who, when" rule of §8.1 first
and diagnoses a violation.

| Operation | Function | Mechanism |
|---|---|---|
| `is_open(r)` | `bool isOpen(const Decl *)` | "would a change be accepted now" (续十, 续十二): a class being defined; a member function declared in a class being defined; a function before its body; a variable before its initializer. A namespace-scope function that is only declared is not open |
| `has_definition(r)`, `is_inline(r)` | queries | `getDefinition()` per kind; `isInlined()`/`isInline()` |
| `add_members` / injection into a class | `addMembers(CXXRecordDecl *, const TokenSequence *, SourceLocation)` | `TokenInjectionHandler::ParseInjectedMemberDeclarations` in the class's scope (§5) |
| `define_outside` / namespace injection | `addNamespaceMembers(DeclContext *, ...)` | `TokenInjectionHandler::ParseInjectedNamespaceDeclarations`; scopes rebuilt one per enclosing namespace |
| `add_base(r, spec)` | `addBase(CXXRecordDecl *, ...)` | `setBases` again, then `recomputeDefinitionData()` (S3: `IsStandardLayout` depends on member order, so an incremental update is wrong once fields exist), overriders recomputed |
| `remove(self)` | `removeSelf(Decl *)` | a member: `DeclContext::removeDecl`, class `Scope`/`IdResolver`, late-parse lists, `FieldCollector`, `UnusedPrivateFields`, then `recomputeDefinitionData()`; a class removing itself at `}`: drop the definition and its pending member bodies |
| `replace(tokens)` | `replaceSelf(Decl *, const TokenSequence *)` | remove self, parse the tokens at the declaration's place (`TokenInjectionHandler`), move the remaining decorators and queued hooks to the new entity of the same name |
| `set_body`, `set_initializer` | `setBody(FunctionDecl *, ...)`, `setInitializer(ValueDecl *, ...)` | swap the cached tokens (`LexedMethod::Toks`, `LateParsedMemberInitializer`, default-argument tokens) or the tokens before `ParseInitializer`/the function body |
| `annotate` | `annotate(Decl *, APValue)` | `CXX26AnnotationAttr` (R7); identity is the `Attr *` |
| work queue: `on_class_completing`, `on_derived`, `on_definition`, `on_finalize` | `queueClassWork`, run at the class's `}` (before `ActOnFinishCXXMemberSpecification`) or after completion (`on_finalize`) | per-`CXXRecordDecl` Sema data |

`CXXRecordDecl::recomputeDefinitionData()` (AST; ticket INF-MUT): reset the 57 bits of
`CXXRecordDeclDefinitionBits.def` and the conversion/friend/ODR state, call `setBases` again, replay `addedMember`
over the remaining declarations in declaration order, then redo the Sema-side extras (pure virtuals, MS
`abstract`, inheriting-constructor flags, overriders). Sound while the class is being defined because no implicit
special members exist yet.

---

## 9. Branches and commit series

All branches live in the one repository `/opt/clang-ti/llvm-project` (worktrees per agent, §9.3).

| Branch | Based on | Contents | State |
|---|---|---|---|
| `upstream-base` (tag `ti-base-20261202`) | — | upstream trunk `300a2bcecfda` | fixed until the first rebase |
| `r/integration` | `upstream-base` | the R series merged | phase 1 |
| `ti/t0-base` | `upstream-base` | diagnostic component, test directory, options and macros | **done** (3 commits) |
| `ti/tests-gcc` | `ti/t0-base` | `dg2lit.py` and the 466 converted tests (unsupported until features exist) | **done** (2 commits) |
| `ti/<ticket-id>` | `token-injection` | one ticket of the INF, NAT, T or TST epics (see `tickets.md`); merged into `token-injection` by the coordinator when reviewed | from phase 1 |
| `r/<ticket-id>` | `r/integration` | one ticket of the R epic | from phase 1 |
| `token-injection` | `upstream-base` | integration of everything: `r/integration` plus the merged `ti/*` series, in dependency order; only the coordinator changes it | |

### 9.1 Rules

- **One concern per commit**, message prefix `[TokenInjection]` (T) or `[Reflection]` (R), stating the fork files a
  ported piece comes from (plan §1.3).
- **Provenance** (`prior-art.md`): code ported from Barry Revzin's P4380 implementation
  (`brevzin/llvm-project`, branch `compiler-explorer/barry`, Apache-2.0 WITH LLVM-exception) keeps "Copyright 2026
  Jump Trading LLC" on the files it lands in; from clang-p2996, the Bloomberg notice; the commit message says
  `Ported from <repo>@<sha> (<path>:<lines>)` with `Co-authored-by:` the original author. Upstream PRs are real
  cherry-picks (`-x`, authorship kept). Revzin's work is ported at function level (parser side mostly unchanged,
  evaluator logic onto our R0 core); his macro model (`__macro` functions with typed parameters and overloading) is
  not ours and is not ported. Every ported or adapted file or function says so in a comment (repository, branch,
  commit, copied or adapted) and is listed in `prior-art.md` §6; the authors are not contacted (owner, 2026-12-02).
- **Macro model** (owner, 2026-12-02; milestones-r1 续二十七): macro arguments are never evaluated before the macro
  runs, the implementation receives their tokens; expression macros are declared `consteval name!(params) = impl;`,
  the parameter list serves overload resolution only, a first parameter written with `this` makes a receiver macro,
  and a reflection of the macro is a reflection of its implementation function.
- **Header-wide edits** (`DiagnosticIDs.h`, `LangOptions.def`, `StmtNodes.td`, `DeclNodes.td`, `TokenKinds.def`,
  `Sema.h`, `ASTContext.h`, `APValue.h`) are batched into the first commit of the series that needs them, so that
  later commits rebuild little. T0 makes its node-kind additions in one commit.
- **A T feature series never edits a core file**; if it needs a new hook, the hook is its own INF ticket first.
- The integration branch is disposable: rebuild it by merging, never commit to it.

### 9.2 Rebasing

- Weekly onto upstream: rebase `upstream-base`, then every series in dependency order; drop R pieces upstream has
  landed and adapt T0 (plan §2.3).
- Each series must build and pass `clang/test/TokenInjection/<its dirs>` plus `check-clang-sema`/`check-clang-parser`
  on its own.

### 9.3 Trees

One worktree and one build directory per agent: `/opt/clang-ti/wt-<name>/llvm-project` and
`/opt/clang-ti/wt-<name>/build`. The equal relative layout makes ccache (`base_dir=/opt/clang-ti`) hit across trees.
An agent switches branches inside its tree instead of making new trees.

## 10. Options, diagnostics, tests

### 10.1 Options (done, `ti/t0-base`)

| Option | Language option | Implies |
|---|---|---|
| `-ftoken-injection` | `TokenInjection` | `-freflection` |
| `-fproc-macro` | `ProcMacro` | `-ftoken-injection` |
| `-fmacro-lookup=full\|lexical` | `MacroLookup` (enum) | — |
| `-ftoken-reflections` | `TokenReflections` | `-ftoken-injection` |
| `-fdecorators`, alias `-fmetaclass` (GCC's spelling) | `Decorators` | `-ftoken-injection`; error in ObjC/ObjC++ |
| `-fsplice-ctor-dtor` | `SpliceCtorDtor` | `-freflection` |
| `-fnative-call` | `NativeCall` | `-ftoken-injection` |
| `-fnative-macro-lib=<path>` (repeatable) | `NativeMacroLibs` | `-fnative-call` |
| `-fti-test-hooks` (cc1 only) | `TokenInjectionTestHooks` | `-ftoken-injection` |

- Spellings, implications and feature-test macros (`__cpp_impl_token_injection 202410L`,
  `__cpp_impl_token_reflections 202611L`, `__cpp_impl_metaclass 202612L`) match the GCC implementation, so the
  converted tests and the libraries' `#if`s work unchanged.
- Implications are applied in `CompilerInvocation` (cc1), not by option marshalling, so `%clang_cc1` tests get them;
  all of them require C++26. The driver forwards every option to cc1.
- GCC's `-fdecorator-eager-instantiation` (extension X2, for the removed void decorators) is not ported.

### 10.2 Diagnostics (done, `ti/t0-base`)

A diagnostic component of its own, `TokenInjection` (`DiagnosticTokenInjectionKinds.td`, 500 IDs, header
`clang/Basic/DiagnosticTokenInjection.h`), usable from every library. Adding a diagnostic rebuilds only the files
that include the header, not all of Parse or Sema. Diagnostic texts are copied from our GCC implementation where the
converted tests check them (they are our texts).

### 10.3 Tests

| Directory | What |
|---|---|
| `clang/test/TokenInjection/options/` | options, implications, macros, driver forwarding (done) |
| `clang/test/TokenInjection/infra/` | T0: `TokenInjectionHandler`, effects and journal, via test-only hooks (`-fti-test-hooks`) |
| `clang/test/TokenInjection/gcc/{token-injection,decorators,modules}/` | the 466 tests converted by `dg2lit.py` (91.8% fully automatic); unsupported until features exist, then enabled per subdirectory with XFAILs |
| `clang/test/TokenInjection/<feature>/` | each T series' own tests |
| `clang/test/Reflection/<area>/` | R items (both evaluators: two RUN lines each) |

Evaluator-dependent tests run on the bytecode interpreter, named explicitly in their RUN line (principle 7).

## 11. Windows host

Target (user, 2026-12-02): the compiler runs on **Linux and Windows hosts**. Development and testing happen on Linux
for now; a Windows build is a later ticket (WIN-BUILD, WIN-NATIVE). Rule for every ticket now: nothing that assumes
a Linux host where it matters.

| Area | Design | Known gap |
|---|---|---|
| Build configuration | Linux development trees use `BUILD_SHARED_LIBS=ON` (§9.3). That is not supported with MSVC/clang-cl (Windows DLLs need explicit exports; LLVM's own Windows dylib support via `LLVM_ABI` annotations is not complete for Clang). Windows: a **static** build (Release + assertions, clang-cl + lld-link, `LLVM_ENABLE_PROJECTS=clang`) for debugging on Windows, and for releases a cross build from Linux with llvm-mingw (the recipe of `clang-p2996-builds`, x86_64 UCRT) | never built yet |
| Loading native macro libraries | only `llvm::sys::DynamicLibrary` (`getPermanentLibrary`, never closed) and `llvm::sys::path`/`fs`; one function maps a library *name* to file names per host: `lib<name>.so` (ELF), `lib<name>.dylib` (Darwin), `<name>.dll` (Windows; GCC implementation's choice). The loader always passes a full path found by its own search (`-fnative-macro-path=` directories, then the module file's directory), never a bare name, so the host's own search rules (Windows: application dir, system dirs, PATH) never apply | MinGW toolchains name DLLs `lib<name>.dll` by default: probe both on Windows (WIN-NATIVE); DLL dependencies of the library itself are found by Windows' rules (`LoadLibraryExW` with `LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR` would make them relative to the library) |
| Callbacks from native code into the compiler | **no exported compiler symbols**: a native function receives a `const tin_api *`, a versioned, append-only table of C function pointers (`version`, `size` first). The library never links against the compiler, so Windows' lack of global symbol interposition does not matter, and the same library works with any build of the compiler that has a table of at least its version | none |
| Exports of the library | its entry points are exported with `TIN_EXPORT` (`__declspec(dllexport)` on Windows, `visibility("default")` elsewhere) from `token_injection_native.h`. The compiler looks up the plain name for `extern "C"` functions, the mangled name otherwise — the mangling of the compiler's *target* ABI (Itanium for MinGW, Microsoft for `*-windows-msvc`), which must match the compiler that built the library; `extern "C"` is the recommended form | MSVC-mangled lookup untested |
| Data across the boundary | the header uses only fixed-width types (`uint32_t`, `int64_t`, `double`, pointers); no `long` (32-bit on Windows), no `bool` in C structs except where the GCC layout fixed it; static layout checks in the header tests | — |
| Paths | `llvm::sys::path` everywhere; "a library name must not contain a directory separator" accepts both `/` and `\` on Windows; diagnostics print native paths | — |
| Temporary files | `llvm::sys::fs::createTemporaryFile` / `TempFile`; tests use lit's `%t` | — |
| Processes | the compiler spawns none for token injection; tests use lit and `%clang` to build libraries | Windows lit substitutions for building DLLs (`-shared`, import libraries) are WIN-NATIVE |
| Plugins | native macros do not use Clang's `-fplugin` mechanism (which on Windows needs `LLVM_EXPORT_SYMBOLS_FOR_PLUGINS`) | — |

## 12. Changes to the plan

| Plan (v3) | Now | Why |
|---|---|---|
| H4/H5 hang off a pointer in `ASTContext` | they hang off trunk's per-evaluation `SemaProxy` (#205557): `SemaProxy::getTokenInjectionSema()` next to R0's `MetaSema` | trunk already has the channel; speculative evaluations have no proxy, which is exactly the "effects refused" mode (§4.1) |
| P6: `EvalEffects` sink applied on success, queries answer "applied + pending" | effects applied at once, journalled per outermost mandated evaluation, undone on failure | "visible immediately" needs real `Decl`s; spike verdict (§4.2) |
| P6: stateful builtins fail under `EM_IgnoreSideEffects` | refusal = no proxy / potential-constant check / UB check / speculative sub-evaluation; never `EM_IgnoreSideEffects` | the mandated `static_assert` path runs in that mode (effects spike) |
| H7: a `LateTemplateParser`-style callback | upstream #208877's `sema::TokenInjectionHandler` with our extra virtuals, one parser RAII, a Preprocessor caching RAII | shared with upstream; S2 found the caching hazard |
| P3: bind names *or* parse in the pattern context | design A only (bind, parse as non-dependent code); non-type parameters bound as expressions, never objects | design B crashes on lambdas; A needs no Sema switching (S2) |
| §5.6: injected statements spliced into `TransformCompoundStmt` via a side table | a new `InjectedTokensStmt` node | side tables do not survive PCH, dumps, other transforms (S2) |
| P8: evaluation arena + promotion, or ref-counted sequences | append-in-place token buffer with prefix views, allocated in the `ASTContext`; arena only as fallback | amortized-linear `+=` without touching `APValue`; contiguous tokens (§6) |
| H8/§5.8: deferred class completion through `RequireCompleteTypeImpl` (+ spike S3) | **dropped**: classes complete at `}`; edits by "who, when" | owner decisions 续十三, 续十八–续二十 (§8.1) |
| §9.4: `-j16`, 4 link jobs, no debug info | greedy builds (`-j16` per worker tree with 4 workers), 8 link jobs (largest job 1.2 GB), `-gline-tables-only` in split DWARF, host compiler clang-20 + lld-20, `CLANG_ENABLE_CIR=OFF`, `libc` in the sparse set | measured; trunk needs both configuration changes |
| §9.5: first build 20–30 min | 79 min at -j12 under load 35–45; CPU 6.9 h (≈18–20 min on a quiet 30-CPU machine); build dir 2.5 GB with test tools (plan: 5–6 GB) | measured (status.md) |
| §5.3/S4: speed of the evaluators unknown; maybe slower than GCC | trunk classic ≈ GCC fork per call on `println!`-style code; trunk bytecode accepts it and needs 0.41x the classic instructions | S4 + addendum |
| R10 5–8 agent-days | 8–12, staged A–D; adopt upstream ByteCode PR #189410 | constexpr-exceptions spike |
| Plan's own diagnostics `.td` inside Sema/Parse components | a separate diagnostic component `TokenInjection` | adding a diagnostic rebuilds 131 steps instead of all of Sema |
| work split by branches per feature group | a ticket tree with 4 workers; `ti/<ticket>` / `r/<ticket>` branches merged by the coordinator | user's direction of 2026-12-02 |

## 13. Questions for the owner

Answered on 2026-12-02: native interface headers under Apache-2.0 WITH LLVM-exception (yes); `-fdecorators` is the
official name, `-fmetaclass` stays as an alias; GCC's `g++.dg/reflect` tests out of tree only, 90% as a reference
value with every failure classified (missing feature / different valid diagnostic / bug); constexpr exceptions
staged, classic evaluator first, bytecode support follows upstream (adopt PR #189410, no parallel implementation).
Also decided: added members carry a content hash in their Itanium symbol names, computed exactly as GCC does
(milestones-r1 续二十三; ticket T4-HASH, waiting for GCC's specification and test vectors); macro calls inside
templates were under discussion (续二十五), so T3-DEPMAC was on hold — now unblocked, see below.

Macro calls in templates (decided; specification `recon/gcc-notes/macros-in-templates-round3.md`, from GCC's
IMPLEMENTATION_NOTES "Macros in templates (round 3)", mainline 809db572727; implemented in Clang by T3-DEPMAC from
the specification and the test list only, no GCC code): (R1) every `!` expansion in a template waits for
instantiation, dependent or not; in a block of a templated function it opens a deferred region (its block-level
statement up to the `}` of the innermost block), elsewhere an expression call waits as one expression;
declaration-producing macros at class or namespace scope expand where written. (R2) Unqualified and
namespace-qualified names in a region are looked up as of the point where the region starts, ADL at instantiation.
(R3) Macro arguments are never evaluated before the macro runs. (R4) Call forms `[: M :]!(...)`, `expr.[: M :]!(...)`,
`expr->[: M :]!(...)` (a balanced splice immediately followed by `!` and `(`, `[` or `{`) and `C::m!(...)` (friend
macros of `C`, waiting while `C` is dependent). (R5) Expanding macros inside a bracketed scope must not move its
closing bracket (ill-formed, no diagnostic required; a single expansion need not be balanced). (R6) Declaration
`template-head(opt) friend(opt) consteval name!(params) = impl;`, `this` on the first parameter makes a receiver
macro, `^^name` reflects `impl`. Known gap carried over: in an importer, a region from a module is parsed without the
definition-point limit.

Also decided (milestones-r1 续二十九–续三十二): decorators run in the order written; explicit specializations are
independent entities (no hooks of the primary run on them); partial specializations of decorated templates are an
error for now; a class template specialization can be `replace`d at instantiation, its tokens looked up by the same
definition-point rule (R2). T4-HASH still waits for GCC's content-hash specification.

Alias reflections in mangled names (decided 2026-12-02): follow GCC, `ta _ <type>` as in our GCC fork, so object
files link with GCC-compiled ones; trunk's `ta <type>` (the ABI proposal's current form) stays selectable behind a
switch (`-freflection-alias-mangling=gcc|abi-proposal`, default `gcc`; ticket R-ALIASMANGLE).
Alias template specializations write their template arguments (`ta [<prefix>] <source-name> <template-args> _
<type>`, as GCC's grammar says). The GCC fork currently drops them, so `Ignored<int>` and `Ignored<float>` collide
there; the fork gets fixed in `mangle.cc` (main session's decision, 2026-12-02). Plain aliases are byte-identical to
GCC.

Open:

4. **Bytecode interpreter by default under `-ftoken-injection`** once T1's builtins pass in it (S4 addendum: 2.5x
   cheaper on generator code)?
5. **Generic lambdas** (S2): code injected at instantiation into the body of a generic lambda cannot add captures
   (the closure is complete before its call operator is instantiated). Proposed: diagnose it.
6. **Diagnostic layout of injected code** (S6): Clang prints the error at the outermost site and "expanded from"
   notes inward; GCC prints the error at the spelling inside the literal and notes at the sites. Keep Clang's layout
   (`-verify`, SARIF and clangd rely on it) with our wording, or switch to GCC's?
7. **Packs in tokens parsed at instantiation** (S2, design A): a template parameter pack cannot be named in injected
   tokens (as in GCC, KNOWN_ISSUES 111). Keep as a limitation, or design an expansion syntax?
