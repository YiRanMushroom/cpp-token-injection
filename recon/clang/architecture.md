# Clang port: architecture of the infrastructure

Status: design for phase 1, written at the end of phase 0 (2026-12-02). It refines `recon/clang-port-plan.md` §4–§5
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
4. **The parser is reached from Sema only through one interface,** `ExternalTokenParser` (§5): Sema asks for saved
   tokens to be parsed in a given context; the parser saves and restores its own state.
5. **Each T feature is separable**: its own source files, its own builtin `.td` section, its own lit directory, its
   own commit series, rebasable onto `t0/hooks` (plus the T features it is drawn above in §2).
6. **No Objective-C.** Decorators are rejected in ObjC/ObjC++ modes (done: `-fdecorators` + ObjC is an error).
7. **P4101 from the start** for consteval-only values (R11); T's APIs are all `consteval`, so T needs no special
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
| T0 | `@` as `tok::at` under `-fdecorators` (not ObjC); injection expansion registry (§7) | `TokenInjectionParser` (hook entry points, friend of `Parser`), `ExternalTokenParser` implementation | `SemaTokenInjection` (a `SemaBase` part), `TokenInjectionSema` (the evaluator-facing service on `SemaProxy`), effect journal, class lifecycle hooks | `ReflectionKind::TokenSequence`, `TokenSequence` value, builtin group `TokenInjection` in R0's dispatch | one extension record kind for token sequences, token serialization of annotation tokens | options and macros (done), diagnostic component (done) |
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
| H2 | **Builtins**: `BuiltinsTokenInjection.td` (language `TOKEN_INJECTION_LANG`), registered as one more *group* in R0's evaluator-independent metafunction dispatch (`meta::evaluate`), with entry `meta::evaluateTokenInjection(ID, MetaContext&, ArrayRef<MetaArg>, APValue&)`. One implementation for both evaluators | Basic, AST: `Meta/MetaTokens.cpp` | R0's two adapters (no T edit of `ExprConstant.cpp` / `InterpBuiltin.cpp`) | T1–T5, T7 |
| H3 | Reflection ↔ entity helpers (`ReflectionValue::getDecl()`, `makeDeclReflection`, …) | AST: `Reflection.h` (R1) | — | R1 |
| H4 | **Evaluator→Sema services and effects**: `TokenInjectionSema`, an abstract class reached from the evaluation's `SemaProxy` (`SemaProxy::getTokenInjectionSema()`, returning null when there is no Sema or token injection is off). Effects go through it and are journalled per outermost evaluation (§4) | AST: `TokenInjectionSema.h`; Sema: `SemaTokenInjection.cpp` | `SemaProxy.h` (+1 virtual), `sema::EvalProxy` | T1, T4, T5, T7 |
| H5 | Sema services for metafunctions in general (lookup, substitute, access, `RequireCompleteType`, diagnostics at a location): R0's `MetaSema` on `SemaProxy`. T uses it as R does | AST: `MetaSema.h` (R0) | — | R0 |
| H6 | **Parser hooks**: statement start, declaration start, member-declaration start, primary expression (identifier followed by `!`), postfix suffix (`.`/`->` followed by name `!`), after a consteval block, class member-specification end (before `ActOnFinishCXXMemberSpecification`), function definition before the body, init-declarator before the initializer, decorator `@` before a declaration, `}` of a deferrable class (§8.3). Each calls `TokenInjectionParser::onX(...)` | Parse: `clang/Parse/TokenInjectionParser.h` (friend class of `Parser`) | `ParseStmt.cpp`, `ParseDecl.cpp`, `ParseDeclCXX.cpp`, `ParseExpr.cpp`, `Parser.cpp`, `ParseTentative.cpp` (rule for `name !`) | T1, T2, T4 |
| H7 | **Sema→Parser**: `ExternalTokenParser` (§5) | Sema: `clang/Sema/ExternalTokenParser.h`; Parse: implemented by `TokenInjectionParser` | `Parser::Parser` / `~Parser` register and unregister it with `Sema::setExternalTokenParser` | T1, T3, T4 |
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

<!-- EFFECTS-SPIKE: journal vs sink verdict, S8 table, re-entrancy, exact interface -->

### 4.2 Effects and the journal

(to be completed from the effects spike)

---

## 5. Sema→Parser: `ExternalTokenParser`

<!-- S2: interface, binding of names at instantiation, state save/restore list, placeholder node -->

---

## 6. Token sequences: representation, ownership, lifetime

### 6.1 The value

`std::meta::token_sequence` is a library class holding one `std::meta::info` whose reflection kind is
`ReflectionKind::TokenSequence` (H1). The operand is a `const TokenSequence *`.

`TokenSequence` (AST: `clang/AST/TokenSequence.h`) is **immutable and persistent** (a rope):
- a *leaf* holds an array of `clang::Token` (24 bytes each, as the parser uses them);
- a *concatenation* holds two children and the total length;
- `ArrayRef<Token> TokenSequence::tokens() const` flattens on first use and caches the result in the node.

So `ts += x` in a loop is O(1) per append and the memory used is linear in the number of tokens ever appended, not
quadratic (plan P8's worry about `+=` loops). Identity: two sequences are equal when their flattened token lists are
equal token by token (kind, spelling, annotation value, flags); `Profile` hashes the same. Equal sequences need not
share a node.

**Ownership.** Nodes are allocated in a `TokenSequenceContext` owned by the `ASTContext` (a bump allocator) and live
until the end of the translation unit, like everything else in the AST. No reference counting, no copy into
`APValue`: `APValue::ReflectionData` stays a plain `{kind, pointer}` pair (R1's contract) and the bytecode
`interp::Reflect` likewise. Decision reasons: the persistent representation removes the quadratic growth that made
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
  that owns a leaf `TokenSequence` of the literal's tokens plus the interpolation sub-expressions; evaluating it
  builds a new sequence with the interpolated pieces substituted.
- Queued injections hold `const TokenSequence *`. At the drain point the parser flattens the sequence and enters it
  with `Preprocessor::EnterTokenStream(Toks, /*DisableMacroExpansion=*/true, /*IsReinject=*/true)` followed by an
  `eof` token whose data pointer identifies the injection (the `ParseLexedMethodDef` pattern); the tokens are owned by
  the sequence, so the stream does not own them.
- Token sequences referring to declarations by pointer are serialized by `DeclID` (H10, T6).

---

## 7. Source locations of injected tokens

<!-- S6 -->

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
| `add_members` / injection into a class | `addMembers(CXXRecordDecl *, const TokenSequence *, SourceLocation)` | `ExternalTokenParser::parseMemberDeclarations` in the class's scope (§5) |
| `define_outside` / namespace injection | `addNamespaceMembers(DeclContext *, ...)` | `ExternalTokenParser::parseNamespaceDeclarations`; scopes rebuilt one per enclosing namespace |
| `add_base(r, spec)` | `addBase(CXXRecordDecl *, ...)` | `setBases` again, then `recomputeDefinitionData()` (S3: `IsStandardLayout` depends on member order, so an incremental update is wrong once fields exist), overriders recomputed |
| `remove(self)` | `removeSelf(Decl *)` | a member: `DeclContext::removeDecl`, class `Scope`/`IdResolver`, late-parse lists, `FieldCollector`, `UnusedPrivateFields`, then `recomputeDefinitionData()`; a class removing itself at `}`: drop the definition and its pending member bodies |
| `replace(tokens)` | `replaceSelf(Decl *, const TokenSequence *)` | remove self, parse the tokens at the declaration's place (`ExternalTokenParser`), move the remaining decorators and queued hooks to the new entity of the same name |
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
| `clang/test/TokenInjection/infra/` | T0: `ExternalTokenParser`, effects and journal, via test-only hooks (`-fti-test-hooks`) |
| `clang/test/TokenInjection/gcc/{token-injection,decorators,modules}/` | the 466 tests converted by `dg2lit.py` (91.8% fully automatic); unsupported until features exist, then enabled per subdirectory with XFAILs |
| `clang/test/TokenInjection/<feature>/` | each T series' own tests |
| `clang/test/Reflection/<area>/` | R items (both evaluators: two RUN lines each) |

Every evaluator-dependent test runs both evaluators (`-fexperimental-new-constant-interpreter` as a second RUN line),
following upstream's reflection tests.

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

## 13. Questions for the owner
