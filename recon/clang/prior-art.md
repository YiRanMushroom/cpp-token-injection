# Prior art for the Clang port: upstream LLVM and forks with token injection

Status: survey, 2026-12-02. Markers: **[V]** checked (URL, or `file:line` at the commit named); **[U]** estimate or
unverified. Anonymous reads only (`gh` GETs, public web pages). Nothing was built.

Sparse clones (WSL, `/opt/clang-ti/scratch/prior-art/`):

| Dir | Repository, branch, commit | Size |
|---|---|---:|
| `brevzin` | brevzin/llvm-project `compiler-explorer/barry` @ `954c3daea84` (2026-12-02) | 118M |
| `xray3d` | XRay3D/clang-p2996 `p3294-token-injection` @ `6271d6cb969` (2026-10-06) | 78M |
| `spwn02-p4380` | spwn02/clang-cxx26 `cxx29-p4380-class` | 84M |
| `lock3-meta` | lock3/meta | 58M |
| `edgcpp` | edgcpp/compiler @ `368d4063` (2026-12-02) | 118M |

---

## 1. Summary

- **Reusable token-injection code exists, and it is legally copyable.**
  - **Barry Revzin's P4380 implementation** is the main one: brevzin/llvm-project, branch `compiler-explorer/barry`
    (it is the `clang_barry` compiler on Compiler Explorer).
    - What it has: token sequences, `queue_injection`, `name!(...)` macros at every position, `$`/`\(...)`
      interpolation, PCH, P2758 `__builtin_constexpr_diag`, consteval-only values, and design notes.
    - License: Apache-2.0 WITH LLVM-exception, with a "Copyright 2026 Jump Trading LLC" notice on new files [V].
    - Pushed daily [V].
  - Two smaller copyable implementations:
    - XRay3D's P3294 (bloomberg/clang-p2996 PR #359, closed by its author);
    - broly's text-based metaclasses.
  - The **EDG front end is now open source** (github.com/edgcpp/compiler, Apache-2.0 WITH LLVM-exception [V]) and
    implements P3294. It is C with a different architecture, so it gives us ideas, not code.
- **None of them is on trunk, and none can be cherry-picked as commits.** All are built on clang-p2996's
  representation: `APValue` reflection data, `MetaActions`, `CXXMetafunctionExpr`, classic evaluator only (no bytecode
  support [V: no `TokenSequence` in `brevzin/clang/lib/AST/ByteCode`]), and no `SemaProxy` (their bases predate
  #205557).
  - So we port **at function level**.
  - The **parser side** carries over almost unchanged: token re-entry, scope re-rooting, macro-call recognition, raw
    argument capture, expansion locations.
  - The **evaluator side** is rewritten onto our R0 core, keeping the logic.
- **Upstream has no token or code injection at all**: no PR, no RFC [V].
  - Generative reflection features (define_aggregate and beyond) were explicitly postponed by the reflection sync-up
    (Discourse 88927, 2025-12-05 minutes) [V].
  - Endill: Clang 23 will have no reflection, Clang 24 maybe partial (Discourse 91207) [V].
  - Our infrastructure plan stays as it is: #208877's handler class plus `SemaProxy`.
- **Upstream decided not to implement constexpr exceptions in the classic evaluator** (Sirraide on #189410,
  2026-11-04) [V]. R10A/B in the classic evaluator are ours alone. #189410 (bytecode) is active and no longer a draft.

---

## 2. Upstream LLVM (llvm/llvm-project, discourse.llvm.org)

### 2.1 State of trunk [V]

- `clang/www/cxx_status.html` on main lists these papers as "No":
  - P2996, P3394, P3096, P3491, P3293
  - P3068
  - P4101R1
- P1306 is "Clang 23 Partial"; P1061 is "Clang 21".
- `BuiltinsMeta.td` holds only `is_type`.

### 2.2 Per item

Decision key:
- **adopt now**: cherry-pick into our tree keeping authorship (`git cherry-pick -x`, author preserved; plus
  `Co-authored-by` where we change it).
- **wait+rebase**: small, likely to land; we take it when it merges, or cherry-pick early only if blocked.
- **implement**: nothing usable upstream.

| Item | Upstream PR / branch | State, size, tests, last activity [V] | Conflicts | Decision |
|---|---|---|---|---|
| R1 types and aliases | [#232074](https://github.com/llvm/llvm-project/pull/232074) (Sirraide) | open, no decision; +937/−62, 25 files; 8 test files; 11-02 | 10 files with #236991 | **adopt now** (already in R1-CONTRACT); re-adapt at the weekly rebase if it lands changed |
| R1 representation | [#236991](https://github.com/llvm/llvm-project/pull/236991) | open, contested (katzdm, cor3ntin); +213/−201; no tests; 10-30 | #232074, #189410 (`Reflect.h`, `Compiler.cpp`) | **do not adopt**. Take its note on the deserialization bug (`PointerUnion` read back as a `QualType`) into R1-SER |
| R1 other kinds, R1-SER, R1-TEMPLARG, R1-TMPLKW | none | — | — | **implement** (in progress) |
| R1 ADL | [#242722](https://github.com/llvm/llvm-project/pull/242722) (katzdm) | open; +47/−2; 1 test; reviewed by cor3ntin 11-30 and katzdm 12-01 | `Sema.h`, `SemaDeclCXX.cpp` with #188665 | **adopt now** (already in R1-CONTRACT) |
| `<meta>` location | [#237637](https://github.com/llvm/llvm-project/pull/237637) | approved by Sirraide 11-17; MaskRay comment 11-30; libc++ maintainers cc'd; +157/−35; 7 tests | none | **wait+rebase** (already cherry-picked by R0-CORE; drop it at the rebase after merge) |
| R2A/R2B splices | none (changkhothuychung `ast-dump-splice-specifier`, stale 2025-04) | — | — | **implement** (port clang-p2996) |
| R0, G1–G6 metafunctions | none beyond `is_type` (#211653); tracking issue [#148123](https://github.com/llvm/llvm-project/issues/148123) (katzdm's 2025-09-04 comment gives an implementation order); LWG4576 | — | — | **implement** (port clang-p2996; Revzin extras in §3.1.6) |
| R5 define_aggregate, P3491 | none; [#115168](https://github.com/llvm/llvm-project/pull/115168) closed (superseded by SemaProxy) | generative features postponed upstream | — | **implement** |
| R6 consteval blocks | [#188665](https://github.com/llvm/llvm-project/pull/188665) (Sirraide) | open; +704/−52, 55 files; 4 tests; idle since 04-15 | #232074, #236991, #208877, #166287 (`Parser.h`, `ParseDecl*`, `TreeTransform.h`, `SemaExpr.cpp`) | **adopt now** (R6, as planned) |
| R7 annotations | [#166287](https://github.com/llvm/llvm-project/pull/166287) (zebullax) | changes requested by cor3ntin 2025-11-13; +395/−18; 1 test; 07-16 | #188665 | **adopt now as a starting point**, expect rework. Add Revzin's `annotations_of_with_type` (`954c3dae`) |
| R8 parameters P3096 | none | — | — | **implement** (fork, plus Revzin's native `parameters_of` `3fd186d6` and clang-p2996 #324) |
| R9 expansion statements, non-iterating | merged stack #169680–#169690 (`d09048a464`, 2026-07-10) and follow-ups | on trunk | — | nothing to do |
| R9 iterating | [#208877](https://github.com/llvm/llvm-project/pull/208877) (Sirraide; branch `Sirraide/string-injection`) | open; +338/−135, 23 files; 5 tests; 10-09; builds on merged #229254 (`Token` factories) | `SemaExpand.cpp` with #212319 and #245109 | **adopt now** (R9; also our H7 base) |
| R9 fixes | [#245109](https://github.com/llvm/llvm-project/pull/245109) (crash, +23/−9); [#212319](https://github.com/llvm/llvm-project/pull/212319) (changes requested) | open | #208877 | #245109 **wait+rebase**; #212319 skip |
| P1061 binding packs | #121417, merged 2025-04-09 | on trunk | — | nothing to do |
| R10A/R10B classic evaluator throw/catch | none; upstream will not do it (Sirraide on #189410, 11-04) | — | — | **implement** (only if we keep the classic evaluator for exceptions; see §5) |
| R10C bytecode catch | [#189410](https://github.com/llvm/llvm-project/pull/189410) (tbaederr) | open, not a draft; +3247/−122, 31 files; 4 tests incl. `ByteCode/exceptions.cpp`; 11-20; branch `tbaederr/perf/exceptions` pushed 12-02; prerequisites [#246812](https://github.com/llvm/llvm-project/pull/246812) (approved 12-01) and [#247165](https://github.com/llvm/llvm-project/pull/247165) (open) | #236991 | **wait+rebase**; cherry-pick #246812 + #247165 + #189410 together when R10C starts |
| R10D P3378, P3560 | none (libc++ issues #127877, #148128) | — | — | **implement** |
| R11 P4101 | none | — | — | **implement**; second reference: Revzin `25fef1b0` (§3.1.6) |
| R12 `__builtin_constexpr_diag` | none | — | — | **port from Revzin** (§3.1.6) |
| R13 serialization | incidental only | — | — | **implement** |
| Itanium mangling | itanium-cxx-abi [#208](https://github.com/itanium-cxx-abi/cxx-abi/issues/208) | open, 15 comments; 10-16 | — | **implement** per #208 |
| H4/H5 evaluator→Sema | [#205557](https://github.com/llvm/llvm-project/pull/205557), merged 10-22; no follow-ups (#234700 closed unmerged) | on trunk | — | build on it (as planned) |
| H7 Sema→Parser | #208877 (above) | — | — | build on its class (as planned) |
| Token injection, P3294, P4380, fragments | none (searched GitHub and Discourse) | — | — | **implement**, porting from §3 |

Authors' fork branches [V]:
- Sirraide: `string-injection` (#208877), `token-injection` (2026-05-16, "WIP: string injection"), `consteval-blocks`,
  `expansion-stmts*`.
- katzdm: `p2996` (stale since 2025-09), `std-meta-adl`.
- tbaederr: `exceptions`, `perf/exceptions`, `perf/reflection`, `reflect-builtins`.
- cor3ntin: `corentin/sema-proxy`.
- changkhothuychung: `ast-dump-splice-specifier`, `p3385`.

Nothing on these branches beyond the PRs above is worth taking [U].

---

## 3. Forks and other compilers

### 3.1 Barry Revzin, brevzin/llvm-project `compiler-explorer/barry` (P4380 author's implementation)

#### 3.1.1 Facts

| Field | Value |
|---|---|
| URL | https://github.com/brevzin/llvm-project/tree/compiler-explorer/barry (also `token-vector-model`, `token-sequences`, `consteval-only-values`) [V] |
| License | Apache-2.0 WITH LLVM-exception. New files carry "Copyright 2026 Jump Trading LLC" plus the LLVM SPDX header (`clang/lib/AST/ConstevalPlugin.cpp:3-7`). `P2996.md:77-78`: "new code ... is licensed under Apache 2.0 with LLVM extensions" [V]. **Copyable; keep the notices.** |
| Base | clang-p2996 `p2996` up to `2ea0a79fe7b` (2026-02-03), merged with LLVM main `dbeea291e54` (2026-06-01) in `836938df` (2026-06-03). Relative to LLVM main: 628 ahead, 29,532 behind [V `gh api .../compare`]. |
| Size | after the June merge: +68.8K/−2.2K over 530 files in clang+libcxx [V `git diff --shortstat 836938df HEAD`]. This also includes unrelated experiments: P2806 do-expressions, P3951 template strings, P4341 non-transient allocation, P4340, P3549, P2481, consteval plugins. The P4380 core commit `454f885a` (2026-04-13) is +6.6K over 81 files [V]. |
| Activity | daily; HEAD 2026-12-02 (`[P4380] Add -fdump-macro-expansions`, `std::meta::injection_context`) [V] |
| Compiler Explorer | `clang_barry` builds this branch (compiler-explorer/clang-builder `build.sh:271`) [V, from the forks agent] |
| Tests | 83 new token/macro test files after June: 57 under `libcxx/test/std/experimental/reflection`, 19 in `clang/test/Reflection`, 3 in SemaCXX, 2 in CodeGenCXX, 1 in AST, 1 in Format. Plus `clang/test/SemaCXX/cxx29-token-seq.cpp` (947 lines at `454f885a`, +1,209 since) [V] |
| Docs | `ideas/` (about 30 files): `macros.md` (1,446 lines), `hygiene.md` (1,134), `token-sequence-performance.md` (890), `macros-resugaring.md`, and review notes [V] |

#### 3.1.2 Representation [V]

- `TokenSequenceData` is an `ArrayRef<Token>` allocated in the `ASTContext` (`clang/include/clang/AST/Reflection.h:164`).
- `AppendTokenSequenceData` (`clang/lib/AST/Reflection.cpp:76`, doc at `Reflection.h:200-208`) appends in place:
  - Arrays are views of the used prefix of a growable buffer.
  - When the left operand is a whole buffer's prefix and there is room, the right operand is written past it.
    Otherwise both are copied into a new buffer with spare capacity.
  - So `+=` loops are amortized linear, copies are free, and the tokens are always contiguous.
- Types (`BuiltinTypes.def:235-243`):
  - `MetaToken` (`std::meta::token`, a scalar);
  - `TokenSequence` (`std::meta::__token_array`, the type of a literal inside `<meta>`).
- `std::meta::token_sequence` is a library type built from that array (commits `e8266dd7` and `3102ed53`: "compiler-owned
  value type, no token-array type").
- `ideas/token-sequence-performance.md:848-872` measures `vector<token>` and other models:
  - parse-time macro expansion is about 10× cheaper than per-instantiation expansion;
  - the old model had quadratic `+=`.
- Literal node: `CXXTokenSequenceExpr` (`ExprCXX.h:5714`), holding stored tokens, interpolations and parameter
  bindings. It is evaluated by the classic evaluator (`ExprConstant.cpp:24286`, `13076`) and serialized
  (`ASTWriterStmt.cpp:511`, `ASTReaderStmt.cpp:531`).

#### 3.1.3 How evaluation gets back into the parser [V]

1. The request goes into **`Expr::EvalStatus::PendingInjections`**: a vector of `TokenInjection {Loc, TargetDC, TSD,
   AS, Invocation, Terminated}` (`Expr.h:658-675`). This is not `SemaProxy`, which their base predates.
2. Sema moves the vector to `Sema::PendingInjections`.
3. **At parse time**, `Parser::DrainPendingTokenInjections` (`ParseDeclCXX.cpp:1162`) runs right after
   `ActOnConstevalBlockDeclaration` (`:1157`). It is also called from `ParseDecl.cpp:1929` and `ParseDeclCXX.cpp:1539`.
4. **At instantiation**, Sema calls the parser through a function-pointer **`SemaParserBridge`** that `Parser.cpp:90`
   installs (`Sema.h:1380-1540`). There are six callbacks: token injection, deferred injected definitions, expression
   macro, speculative expression, mem-initializer macro, deferred macro arguments. It is called from
   `SemaTemplateInstantiate.cpp:4121-4133` and `SemaReflect.cpp:4269-4276`.
5. `Parser::ProcessTokenInjections` (`ParseDeclCXX.cpp:1302-~1540`) parses the tokens:
   - Re-entry: copies the tokens, relocates their locations, appends a `;` for a terminated invocation and an `eof`,
     then `PP.EnterTokenStream(Toks, DisableMacroExpansion=true, IsReinject=true)`.
   - Target namespace or class: `Sema::ContextRAII`, scope chain re-rooted at file scope, `TemplateParameterDepth`
     reset to 0.
   - Function bodies: reuses the current block scope when it is not dependent and not instantiating. Otherwise it opens
     a temporary scope seeded with the parameters and `InjectedLocalDeclsForLookup`; statements are collected in
     `PendingInjectedStmts`.
6. Late-parsed pieces of injected members of an instantiated class (bodies, default arguments, NSDMIs, `noexcept`)
   are parsed when the class completes: `ProcessDeferredInjectedDecls` (`ParseDeclCXX.cpp:1176-1300`).

#### 3.1.4 Macros [V]

- Model:
  - `__macro` functions are `FunctionDecl`s found and overloaded like functions.
  - Parameters are expression parameters (`info`, evaluated once through `OpaqueValueExpr`) or raw `token_sequence`
    parameters (`ideas/macros.md:27-230`).
  - This **differs from ours**, where macros are ordinary `consteval` functions on `token_sequence` and
    `macro_expr` annotations. The **Sema side is therefore ideas only**: `Sema::BuildMacroInvocation`,
    `ResolveMacroCallee`, `EvaluateMacroExpansion` (`SemaExpr.cpp:7315-8700`) and
    `SemaOverload.cpp:15267-15340`.
- The **parser side matches our call syntax** (`ParseReflect.cpp`):

  | Lines | Functions |
  |---|---|
  | 604 | `ParseMacroInvocation` |
  | 654 | `ParseMemberMacroInvocation` (`expr.name!(...)`) |
  | 702 | `ParseDeclMacroInvocation` |
  | 852–983 | `isStartOfStmtMacroInvocation`, `isStartOfQualifiedMacroInvocation`, `ParseStmtMacroInvocation` |
  | 908–982 | explicit template arguments |
  | 1131–1360 | argument capture: `ParseMacroArgumentList`, `ParseMacroRawArgument` (any closing bracket, trailing commas), `ParseDeferredMacroArguments` |
  | 1392 | `makeInvocationTerminator` (the `;` belongs to the invocation) |
  | 1466 | `ParseExpressionMacroExpansion` (incl. speculative mode under a SFINAE trap for `test_expression`) |
  | 1594–1745 | mem-initializer macros |

- Also: nested macros, macro packs, expansion-depth bound (`bc3916d9`), `expand_at_instantiation`, and
  `macro_expansion_context`.

#### 3.1.5 Source locations [V]

- `Parser::relocateExpansionTokens` (`ParseReflect.cpp:1403-1462`) creates **one expansion entry per spelling buffer per
  injection**, covering every relocated token in it. The expansion range is the invocation; each token keeps its offset
  inside the expansion. This is our INF-LOC "one entry per run" scheme in a simpler form.
- `tokenize` (`ExprConstantMeta.cpp:~4820-4865`) and `ExprConstant.cpp:24472` create one expansion location **per
  token**. INF-LOC will batch these instead.
- Diagnostics use Clang's standard "expanded from" notes. There is no kind field, so we add our wording ourselves.
  `7cc69c80` and `db2bcf60` fix diagnostics and lifetime warnings through macros.

#### 3.1.6 Other pieces relevant to R items [V]

| Commit(s) | What | For |
|---|---|---|
| `386ef2ef`, `b451ec14`, `f5231523` | P2758: `__builtin_constexpr_diag(kind 0/1/2, tag, msg)` (`Builtins.td:1186-1194`), diagnostics in `DiagnosticASTKinds.td:45-75`, `-W` group, libc++ `<debugging>`, tests `SemaCXX/constexpr-diag.cpp` and `constexpr-messages.verify.cpp` (+552). The tag and message arguments are pointer+length, while GCC (`/opt/p3294/gcc/gcc/cp/constexpr.cc:2529-2575`) also accepts kind | 16 (caller's caller location) and `data()/size()` class arguments | R12 |
| `25fef1b0` (2026-04-19, +1,054/−411, 44 files) | consteval-only **values** and consteval variables. HEAD has since moved to Davis Herring's "consteval-only operations" model (`53ac6cfe`, `ideas/consteval-only-ops.md`), which is **not** P4101 | R11 reference: read `25fef1b0` only |
| `43fcdbff` `has_parent`; `ab125a55` native member queries; `3fd186d6` native type transforms and `parameters_of`; `96d0fc0d` `is_same_type`; `a80384de` `members_of` while a class is being completed; `954c3dae` `annotations_of_with_type` | metafunctions | G3, G5, R8, R7 |
| `69f5c3f5` | token sequences, macros and expansion statements survive a PCH (later than spwn02's port) | T6-SEQ, R13 |
| `256273a7`, `Sema::DumpTokenExpansion` (`SemaExpr.cpp:8658`) | `-fdump-macro-expansions` | T4-DUMP |
| `c6433d82` | `-ftime-trace` scopes for macros and metafunctions | T1 (cheap) |
| `3ae1eaa2`, `47332dcb`; `c12d2dd2`; `2b577e74` | clang-format for `^^{}` and `name!()`; clangd crash fixes; AST printing of reflections, splices, token sequences, consteval blocks and expansion statements | new tooling ticket (§5) |
| `6a36f57b`, `e0d3a8cd`, `5d5a08e5`, `7e4f6c35`, `845848a2`; `resolveCloneSource` (`ExprConstantMeta.cpp:~4876`) | `declaration_of` (declaration cloning as tokens) | T7-M10 |
| `cd3837f1`, `2790caa5`, `e5f7e74d` | `inject_members`, `on_template_defined`, `on_complete` annotation callbacks | T4-ADD (ideas) |
| `c9b665e0`, `ac3d50dd`, `1431e359`; `ConstevalPlugin.h/.cpp` (2,389 lines), `CGConstevalPlugin.cpp` (862) | native consteval plugins (`-fconsteval-plugin`, `-fconsteval-plugin-load=`): versioned host-API struct, tagged C-ABI values incl. `CEK_TokenSequence`/`CEK_MetaToken` handles | NAT-LOAD/SESSION/CALL (compare designs; ours is fixed by NAT-HDR) |

### 3.2 spwn02/clang-cxx26 (Revzin's P4380 ported to LLVM 22.1.8)

- URL: https://github.com/spwn02/clang-cxx26 [V].
- License: LLVM `LICENSE.TXT` [V]. Copyable.
- Base:
  - `cxx26` = all of llvm `release/22.x` (22.1.8) plus bloomberg p2996 up to `060be17` (2026-08-08), plus contracts.
  - Relative to LLVM main: merge base 2026-01-13, 46,945 commits behind.
  - So it is **not trunk-based**. It publishes binary releases [V].
- P4380:
  - Merge `be6103f2644` (2026-11-04): 81 commits, +16.6K/−228, 69 of them `cherry picked from` Revzin's
    `token-vector-model` [V].
  - `cxx29-p4380-class` (+3.8K): libc++ class `token_sequence` over a compiler-owned array (`libcxx/include/meta:730`),
    scalar `std::meta::token` (`BuiltinTypes.def:239-247`), `TokenSequenceStorageState` per `ASTContext`
    (`Reflection.h:41`), `__macro` a keyword only in C++29 [V].
  - `cxx29-epic-close` (+1.3K): ASTImporter, text/JSON dumpers, `-ast-print`, libclang/Python cursor kinds,
    ASTMatchers, analyzer, clangd replay test, negative tests [V].
- Not done: token PCH/module serialization (`-Wtoken-sequence-serialization`, test
  `PCH/token-sequence-not-serialized.cpp`) [V]. Revzin later did it (`69f5c3f5`).
- Tests: 54 under `libcxx/test/std/experimental/token-injection/`, about 8 clang tests [V].
- Activity: `cxx29` HEAD 2026-12-03 [V].
- Use for us:
  - the tooling commits (ASTImporter, matchers, libclang);
  - [U] the p2996 code of `cxx26` as an intermediate API adaptation (LLVM 22 vs 21) when porting clang-p2996 functions
    that clash with newer AST APIs. Example: the NNS representation change that clang-p2996 PR #249 tried to merge.

### 3.3 XRay3D P3294 (bloomberg/clang-p2996 PR #359)

- URL: https://github.com/bloomberg/clang-p2996/pull/359; branch `XRay3D/clang-p2996:p3294-token-injection` [V].
- History: opened 10-06 and closed 10-07 by the author, without review. The body says it was AI-assisted
  ("Co-Authored-By: Claude Fable 5.1") [V].
- License: SPDX Apache-2.0 WITH LLVM-exception in new-file headers [V]. Copyable.
- Base: clang-p2996 `f17c8d6` (2026-09-24); +4,957/−34, 77 files [V].
- Representation:
  - `TokenSequence : TrailingObjects<TokenSequence, Token>` (`clang/include/clang/AST/TokenSequence.h`, 113 lines),
    `ReflectionKind::TokenSequence`.
  - `tok::annot_token_value` for interpolated values; `CXXTokenSequenceExpr` with `Interpolator {Kind, TokenPos,
    FirstOperand, NumOperands}`.
  - EDG interpolator spelling: `\[a,b]`, `\[: r :]`, `\{ts}`, `\val(e)`, `\str(s)` [V].
- Back into the parser:
  - `ParseInject.cpp` (453 lines). `Parser::EnterInjectedTokens` (`:32`) pushes the tokens + `eof` (with `EofData`) +
    the current token.
  - `HandleTokenInjectionBoundarySlow` (`:78`) drains `Sema::PendingTokenInjections` (`Sema.h:15689`) from the TU,
    namespace, class and compound-statement loops.
  - `namespace_inject`: function-pointer callbacks the parser installs in Sema (`Sema.h:15726-15745`).
    `InjectTokensIntoNamespace` (`ParseInject.cpp:266`) refuses while backtracking, reopens closed namespaces and
    hands the new declarations to the `ASTConsumer`.
  - Members of class templates are parsed into the specialization at instantiation
    (`SemaTemplateInstantiate.cpp:3838`) [V].
- Locations: tokens keep their written locations. Synthesized tokens get the interpolator's location; strings go
  through `PP.CreateString`. A `CodeSynthesisContext::TokenInjection` note gives "in token sequence injected here" [V].
- Tests: 10 in `clang/test/Reflection/token-seq-*.cpp` (incl. `-pch`, `-codegen`, `-namespace-inject`), 4 libc++
  `p3294-*` [V].
- Not done: block-scope injection at function-template instantiation, injection while disambiguating, mangling,
  `name!(...)` [V].
- Also: `62add60fc2a`, `RecursiveASTVisitor` no longer traverses the declaration a `CXXReflectExpr` names (clangd
  infinite recursion) [V]; useful for R1.

### 3.4 Others

| Implementation | URL | License | Base | Model | Get back into parser | Locations | Tests | Last activity | Use |
|---|---|---|---|---|---|---|---|---|---|
| broly metaclasses | github.com/broly/clang-p2996 `feature/metaclasses` | LLVM fork; copyable | clang-p2996 2026-09-24 | `class(M) C {}`, `^^{}`, `queue_injection`; sequences as **text** | `SM.createFileID("<injected-members>")`, raw lex, `EnterTokenStream` | synthetic buffer | 4 libc++ | 2026-11-28 | ideas only (text model rejected) |
| OmerRosler/clang-injection | github.com/OmerRosler/clang-injection `FragmentExpr` | LLVM fork | clang-p2996 2025-06 | AST node holding tokens stolen from the PP cache; moves `Token.h` to Basic | none (no evaluation, no injection) | — | 1 | 2025-08-24 | none |
| Lock3 meta | github.com/lock3/meta | Apache-2.0 WITH LLVM-exception (`clang/LICENSE.TXT`) | LLVM 12 (2020) | **AST fragments** (`CXXFragmentDecl` `DeclCXX.h:4298`, `CXXFragmentExpr` `ExprCXX.h:6058`), `consteval {}`, `consteval ->` | none: `InjectionContext : TreeTransform` (`SemaInject.cpp:187`, 4,770 lines) clones the fragment AST | fragment's own locations plus a `PointOfInjection` | ~230 in `clang/test/CXX/meta` | 2021-07 | ideas only (P2996.md §"The `Sema` problem" retells it) |
| EDG | github.com/edgcpp/compiler | Apache-2.0 WITH LLVM-exception (SPDX on every file) | EDG trunk | linked list `{token_kind, position, spelling}` (`src/il_def.h:4688`) | per-scope `injections` list (`interpret.c:20954`), drained by the namespace, class and block loops via `rescan_persistent_reusable_cache` (`decls.c:14307`, `class_decl.c:34318`, `statements.c:9277`); **exactly one declaration per sequence**; `namespace_inject` pushes a namespace-extension scope (`scope_stk.c:5363`) | EDG source positions | 1 public demo | 2026-12-02 (daily) | ideas (C; different architecture). Compiler Explorer `edg-trunk-reflection` is a second semantic oracle |
| Circle | closed | — | — | `@meta` execution interleaved with the parse; `@expression`/`@statement` re-lex strings; `@macro` procedural macros [U] | re-lex text | — | — | — | ideas only |

All 55 forks of clang-p2996 were checked by branch name. `gh search code` for `queue_injection`, `token_sequence`,
`CXXTokenSequenceExpr`, `annot_token_value`, `P3294` and `P4380` found nothing else [V].

---

## 4. What we port (function level)

Rules:
- Port onto our trunk tree, not as cherry-picks: the bases differ in reflection representation, evaluator, and
  `SemaProxy`.
- Keep the source file's copyright lines (Jump Trading LLC for Revzin's new files; Bloomberg for clang-p2996-derived
  code) and the LLVM SPDX header.
- Commit message format: `Ported from brevzin/llvm-project@<sha> (<path>:<lines>), Apache-2.0 WITH LLVM-exception` and
  `Co-authored-by: <original author>`.
- Upstream PRs are real cherry-picks (`-x`, authorship kept).

| Our ticket | Port from | Pieces | Adaptation | Effect on ticket [U] |
|---|---|---|---|---|
| **INF-PARSER** (claimed, w2) | Revzin `ParseDeclCXX.cpp:1162-1540` (`DrainPendingTokenInjections`, `ProcessTokenInjections`), `:1176-1300` (`ProcessDeferredInjectedDecls`); XRay3D `ParseInject.cpp:32-120` (`EnterInjectedTokens`, boundary drain), `:266` (`InjectTokensIntoNamespace`) | scope re-rooting at file scope; `TemplateParameterDepth` reset; seeding a lookup scope for function-body injection; late-parsed member pieces at instantiation; reopening closed namespaces + `ASTConsumer` hand-off; refusing while backtracking | Methods move into #208877's `sema::TokenInjectionHandler` virtuals and our `InjectedParseScope`. Cross-check our S2 save/restore list against what Revzin saves. **Neither saves the Preprocessor caching state: our RAII stays** | smaller (−0.5 d); scope unchanged |
| **INF-LOC** | Revzin `ParseReflect.cpp:1403-1462` (`relocateExpansionTokens`) | one expansion per spelling buffer per injection, offsets kept, annotation end locations | Add our kind byte in `SrcMgr::ExpansionInfo`; split per run at interpolations as planned; batch synthesized tokens (Revzin does one per token in `tokenize`) | smaller (−0.5 d) |
| **INF-SEQ** (claimed, w1) | Revzin `Reflection.cpp:76-118` (`AppendTokenSequenceData`), `Reflection.h:164-226` | an append-in-place buffer with prefix views: amortized-linear `+=`, contiguous tokens (no flatten), free copies | Coordinator decision: offer it to w1 as an alternative to the rope. Both meet the `+=` requirement; the buffer avoids flatten-on-demand and gives `ArrayRef<Token>` directly | unchanged size; design option |
| **T0-NODES** | Revzin `CXXTokenSequenceExpr` (`ExprCXX.h:5714-~5900`), `ExprCXX.cpp` (its part), `StmtPrinter`/`StmtProfile` cases, `ASTWriterStmt.cpp:511`, `ASTReaderStmt.cpp:531` | node layout (tokens, interpolations, parameter bindings), printing, profile, serialization | Drop p2996-only fields; our `InjectedTokensStmt` stays ours | smaller (−0.25 d) |
| **T1-VALUES** | Revzin `ExprConstant.cpp:23727` (`StringizeTokenSequence`, incl. `4edc68f1` "don't run together tokens that would lex differently"), `:23839` (`MakeIdentifierTokenSequence`), `:23874` (`MakeStringLiteralTokenSequence`, escaping `472b6179`), `:23951-24248` (`InterpolateValueTokens`: bools, characters, enums, reflected types whose sugar isn't spelled `97abd427`); `MetaPunctuators.def`; `ExprConstantMeta.cpp:~4820-4865` (tokenize lexing); `Sema::ActOnTokenSequenceInterpolation` (`SemaReflect.cpp:1425-1530`); `373fe1ab` (capture locals used in interpolations at instantiation) | value→token conversion, identifier/string synthesis, stringize, punctuator table, interpolation capture rules | Into `Meta/MetaTokens.cpp` on R0's evaluator-independent core (both evaluators); token creation goes through `TokenInjectionSema` (H4), not the `ASTContext` | smaller (−1 d) |
| **T1-INJECT** | Revzin drain point (`ParseDeclCXX.cpp:1157`); XRay3D `namespace_inject`; EDG one-declaration-per-sequence check (`ec_extraneous_injected_declaration_tokens`) as a design comparison | drain after consteval blocks, `queue_injection(ns, …)` | Our design is unchanged (GCC semantics allow several declarations per sequence) | slightly smaller |
| **T2-CALL** | Revzin `ParseReflect.cpp:604-983` (`ParseMacroInvocation`, `ParseDeclMacroInvocation`, `isStartOfStmtMacroInvocation`, `ParseStmtMacroInvocation`, qualified calls, explicit template arguments), `:1131-1243` (raw argument capture), `:1392` (`makeInvocationTerminator`), `:835` (`parenthesizeDoExpression`: drop, no do-expressions) | recognition of `name!(`, `!` disambiguation, bracket forms, invocation-owned `;` | **Parser only**: Revzin's Sema (`__macro` functions, typed parameters, overload resolution) is a different macro model; our lookup, receivers and macro rounds stay ours | smaller (−0.5–1 d) |
| **T2-RECV / T2-OPER** | Revzin `ParseReflect.cpp:654` (`ParseMemberMacroInvocation`), `032eb7b0` (member and operator macros), `1a9487ca` (macro packs), `bc3916d9` (depth bound), `:1466-1593` (`ParseExpressionMacroExpansion` with the speculative mode), mem-initializer macros `:1594-1745` | parsing parts | our receiver semantics and bracketless calls stay ours | smaller (−0.5 d) |
| **T3-INST / T3-DEPMAC** | Revzin `SemaTemplateInstantiate.cpp:4121-4133` (callback at instantiation), `d371d652` (pending injections as dependent bases, so `this->name` works), `b8d1153a`, `96c8e07c` (injected declarations self-contained in depth-0 space), `b3c4b8a7`, `ParseDeferredMacroArguments` (`ParseReflect.cpp:1244-1360`) | ideas and fixes for known traps | Our design A (S2) is the same idea as Revzin's "re-root at file scope, depth 0" | same size, lower risk |
| **T4-DUMP** | Revzin `256273a7`, `Sema::DumpTokenExpansion` | `-fdump-macro-expansions` output | wording to our spec | smaller (−0.25 d) |
| **T4-ADD** | Revzin `cd3837f1` (`inject_members` callback), `e5f7e74d`, `a80384de` | ideas | — | unchanged |
| **T6-SEQ** | Revzin `69f5c3f5` (token sequences and macros in PCH) | writer/reader of tokens incl. annotation tokens | our annotation kinds; DeclID references | smaller (−0.5 d) |
| **T7-M10** | Revzin `declaration_of` commits, `resolveCloneSource` | declaration-to-tokens printing | — | smaller [U] |
| **R12** | Revzin `386ef2ef` + `b451ec14` + `f5231523` | `__builtin_constexpr_diag`, diagnostics, libc++ `<debugging>`, tests | Add GCC's kind\|16 (caller's caller location) and `data()/size()` class arguments; move into the R0 group `BuiltinsMetaDiag.td` or keep it a plain builtin | **0.5 → 0.25 d** |
| **R11** | Revzin `25fef1b0` | consteval variable mark, escalation, odr-use, CodeGen of null `info` | p2996 type bit → our P4101 walk; second reference as the milestone already says [now V] | unchanged, lower risk |
| **R7** | #166287 + Revzin `954c3dae` | `annotations_of_with_type` | — | unchanged |
| **G3/G5/R8** | Revzin `43fcdbff`, `ab125a55`, `3fd186d6`, `96d0fc0d`, `a80384de`; clang-p2996 fixes #297, #305, #307, #324, #353 | `has_parent`, native member and parameter queries, fixes | on R0 core | G3 −0.25 d (`has_parent` was "new code") |
| **R1** (follow-up) | XRay3D `62add60fc2a` | `RecursiveASTVisitor` must not traverse the declaration a `CXXReflectExpr` names | — | add to R1-PARSE follow-ups |
| **NAT-LOAD / NAT-SESSION / NAT-CALL** | Revzin `ConstevalPlugin.cpp`, `CGConstevalPlugin.cpp` | ideas: host-API version field, handle tables for `info`/`token_sequence`/`token`, "what crosses arrives intact or fails the call" (`1431e359`) | Our `tin_api` (NAT-HDR, done) differs; read before NAT-SESSION | unchanged |
| **R10A/B, R10C** | upstream #189410 (+ #246812, #247165) | bytecode catch | Upstream will not do the classic evaluator; see §5 Q1 | R10C unchanged (adopt) |

Tickets that do **not** change: R0-CORE, R0-HELPERS, R1-*, R2A/R2B, G1, G2, G4, G6, R5, R6, R9, R13, R4, INF-EFFECTS
(Revzin's `EvalStatus` list has no undo journal; our journal stays), INF-MUT, the T4-SELF/REPLACE/SPEC/RUNTIME tickets,
and the T7-REC ticket.

---

## 5. Recommendations for the coordinator (not applied to the tree)

1. **Record the provenance rule** in `architecture.md` §9:
   - Revzin's files keep "Copyright 2026 Jump Trading LLC" plus the SPDX header;
   - the commit names the source commit and lines, with `Co-authored-by`.
2. **Apply the ticket notes of §4** ("Port from" lines) to INF-PARSER, INF-LOC, T0-NODES, T1-VALUES, T1-INJECT, T2-*,
   T3-*, T4-DUMP, T6-SEQ, T7-M10, R12, R11, R7, G3, R8.
   - Sizes shrink by about 4–5 agent-days in total [U].
3. **Ask w1 (INF-SEQ)** whether to switch from the rope to Revzin's append-in-place buffer. It gives contiguous
   `ArrayRef<Token>` with the same `+=` complexity. Decide before INF-SEQ merges.
4. **New ticket TOOL-PRINT**: AST printing and dumping, clang-format and clangd hardening for `^^`, splices, `^^{}`,
   `name!()` and decorators. Sources:
   - Revzin `2b577e74`, `3ae1eaa2`, `47332dcb`, `c12d2dd2`;
   - spwn02 `cxx29-epic-close` (ASTImporter, matchers, libclang);
   - XRay3D `62add60fc2a`.
   - Waits on T1-VALUES and T2-CALL. About 1–2 days [U].
5. **Semantic oracles for tests**:
   - Compiler Explorer `clang_barry` (P4380 reference) and `edg-trunk-reflection`;
   - Revzin's 57 libc++ token tests, as a source of TST-ENABLE-TI cases where our syntax agrees (expression and
     statement macros differ in declaration form).
6. **Open questions for the user**:
   - **Q1, R10 classic evaluator**: upstream will never take constexpr exceptions in the classic evaluator. Since our
     metafunction core is evaluator-independent and the bytecode interpreter is faster for our code
     (`spikes/s4-evaluator-speed.md`), should R10A/B target only the bytecode interpreter, adopting #189410 early?
     That drops R10B.
   - **Q2, macro model divergence from P4380's author**: Revzin's `__macro` functions have typed expression parameters,
     evaluated once, plus raw `token_sequence` parameters, resolved by overloading. Our macros are raw-token `consteval`
     functions. This is a language-design question for the owner; the port above takes only representation-neutral
     parser code.
   - **Q3, D7 contact**: Revzin's and XRay3D's code is public and licensed for this. Should we tell the authors when we
     port from them?

---

## 6. What we took (attribution log)

User's rule (2026-12-02): every file or function ported or adapted from someone else's code says so (repository,
branch, commit, copied or adapted) and keeps the copyright and license notices; this table lists every such piece.
The authors are not contacted. Rows are added when a series is merged.

| Our file / function (branch, commit) | Taken from (repository, branch, commit, path:lines) | Copied or adapted | Notice kept |
|---|---|---|---|
| `clang/include/clang/AST/Reflection.h`, `clang/lib/AST/Reflection.cpp` (r/integration e5de695298c4) | bloomberg/clang-p2996 `p2996` 562409c7942, `clang/include/clang/AST/Reflection.h` (list of kinds) | adapted | Bloomberg credit in the header comment |
| upstream PRs #232074, #242722 (r/integration b331afea12c9, 3dbed890f2d5, e4cd4666db3b) | llvm/llvm-project PRs | cherry-picked, authorship kept | LLVM |
| `clang/lib/Headers/token_injection_native.h`, `.hpp`, `token_injection_wire.hpp` (token-injection 6a2e0daf75bb) | this project's GCC tree `contrib/token-injection/include` (our own code, re-licensed by the owner) | copied | LLVM header (owner's decision) |
| `clang/include/clang/Basic/DiagnosticMetaKinds.td` (r/integration via r/r0 72eefa7b3ae7) | bloomberg/clang-p2996 `p2996` 562409c7942, `clang/include/clang/Basic/DiagnosticMetafnKinds.td` | copied (C++26 subset) | Bloomberg copyright |
| `clang/include/clang/AST/MetaSema.h` (same) | same, `clang/include/clang/AST/MetaActions.h` | adapted (renamed; minus reflect_invoke/define_enum; plus traits, transforms, lookup, completion, diagnoseAt) | Bloomberg copyright |
| `clang/lib/Sema/SemaMetaImpl.h`, `SemaMetaCommon.cpp` `currentAccessScope` (same) | same, `clang/lib/Sema/SemaReflect.cpp` `MetaActionsImpl` (class shape, `CurrentCtx`) | adapted | Bloomberg copyright |
| `clang/test/Reflection/builtins/shapes.cpp` (one case) (same) | same, `clang/test/Reflection/metafunction.cpp` | adapted | comment |
| driver/header search of `clang/lib/Headers/cxx` (same) | llvm/llvm-project PR #237637 (changkhothuychung) | cherry-picked (squashed, author kept) | LLVM |
| `clang/lib/Parse/ParseTokenInjection.cpp` `InjectedParseScope::skipStrayCloseBrace`, `finishItem`, `ParseInjectedMemberDeclarations` (ti/inf-parser, INF-PARSER) | brevzin/llvm-project `compiler-explorer/barry` 954c3daea842, `clang/lib/Parse/ParseDeclCXX.cpp` `ParseTokensAsClassMembers`, `ProcessTokenInjections` | adapted (behaviour only, no code): stray `}` diagnosed and consumed; stuck-item rule; FieldCollector Start/FinishClass for a class not being parsed | comments name the source |
| `clang/lib/AST/TokenSequence.cpp` `TokenSequence::concat` and the buffer layout (ti/inf-seq 149989229439, INF-SEQ) | brevzin/llvm-project `compiler-explorer/barry` 954c3daea842, `clang/lib/AST/Reflection.cpp:64-100` `AppendTokenSequenceData`, `Reflection.h:164-226` | adapted, design only (code new: per-buffer used/capacity record, one node per sequence) | comment names the source |
| Native session design (`clang/lib/Sema/SemaNativeMacro*.cpp`, ti/main 62f776d5c878, NAT-SESSION) | brevzin/llvm-project `compiler-explorer/barry` 954c3daea842, `ConstevalPlugin.cpp:685-876` | ideas only, no code (thread-local current call, 1-based handle tables, call-owned strings, first failure kept) | — |
| constexpr exceptions in the bytecode interpreter (ti/main via w3 e83270884315, f7faa372ae76, 976d6e69f9b5, 3b73e4b93094; land 0e76f41d9524; R10A) | llvm/llvm-project PRs #246812, #247165, #189410 (open; heads ab49b35faaf3, 41d81dc4a4da, 7bc66d7be999 + 650b996e9e33) | cherry-picked, authorship kept (Timm Baeder); trunk-drift conflicts resolved, noted in the commit messages | LLVM |
| `clang/include/clang/AST/StmtTokenInjection.h`, `clang/lib/AST/StmtTokenInjection.cpp`, cases in StmtPrinter/StmtProfile/ASTReaderStmt/ASTWriterStmt (ti/main 805889315c58, T0-NODES) | brevzin/llvm-project `compiler-explorer/barry` 954c3daea842: `CXXTokenSequenceExpr` (`ExprCXX.h:5714-5802`, `ExprCXX.cpp:1993-2069`, `ComputeDependence.cpp:1054-1066`), `StmtPrinter.cpp:2982-3062`, `StmtProfile.cpp:2494-2497`, `ASTWriterStmt.cpp:511-537`, `ASTReaderStmt.cpp:531-563` | adapted (TokenSequence instead of TokenSequenceData, interpolations as slot tokens, literal parameter bindings not ported) | Jump Trading notice |
| `clang/lib/Lex/PPTokenInjection.cpp` `Preprocessor::relocateInjectedTokens` (ti/main f97a13ea6fe1, INF-LOC) | brevzin/llvm-project `compiler-explorer/barry` 954c3daea842, `clang/lib/Parse/ParseReflect.cpp:1403-1462` `Parser::relocateExpansionTokens` | adapted (per run instead of per buffer, reuse of expansion locations, kind, guard) | Jump Trading copyright in the file header |
| `clang/include/clang/AST/RecursiveASTVisitor.h` (CXXReflectExpr), test reflect-self-reference (ti/main via w3 26a4691, R1-RAV) | XRay3D/clang-p2996 (branch p3294-token-injection) 62add60fc2a, `RecursiveASTVisitor.h`, `reflect-self-reference.cpp` | adapted | LLVM |
| R12 header batch: `.td` entries for `__builtin_constexpr_diag` (ti/main via w3 f84c0d8, R12-HDR) | brevzin/llvm-project `compiler-explorer/barry` 386ef2ef, b451ec14 | adapted | LLVM |
| `__builtin_constexpr_diag` implementation: `clang/lib/AST/ByteCode/InterpBuiltinDiag.cpp`, `clang/lib/Headers/cxx/__meta/diag.h`, test `Reflection/constexpr-diag.cpp` (ti/main via w3 493019a, b6fe76c; land cd95cbb09c5c; R12) | brevzin/llvm-project `compiler-explorer/barry` 386ef2ef, b451ec14, f5231523 | adapted (bytecode interpreter only; GCC's 3-argument form added) | LLVM |
| `std::meta::exception`: `clang/lib/Headers/cxx/__meta/exception.h`, test `Reflection/exception.cpp` (ti/main via w3, land 5143294f92ac; R10D) | own (P3560 wording; no code copied) | — | LLVM |
| constexpr-erroneous evaluations: Sema parts in SemaDecl/SemaExpr/SemaOverload/SemaConcept, `clang/include/clang/Sema/ConstexprErroneous.h`; test `SemaCXX/constexpr-diag.cpp` (w3 e26c6d1e01b9, R12-ERR) | brevzin/llvm-project `compiler-explorer/barry` b451ec14 | Sema parts adapted (`Expr::isConstexprErroneous` moved to a Sema header); test copied, RUN and arity lines adapted | LLVM |
| R9 iterating expansion statements: Lex (`CreateScratchLexer`, `Preprocessor::LexTokensInString`), annotation tokens, ParseExpr/ParseStmt, SemaStmt, TreeTransform, SemaExpand, tests, docs (w2 093f7cf1bbda, author kept; land d29ba7ee2258) | llvm/llvm-project PR #208877 (Sirraide, branch Sirraide/string-injection), head cbdaf27d8dd7, net diff from merge base 5655cabbd7b7 | cherry-picked (squashed) | LLVM |
| R9 handler integration: `ParseAsExpression` as a virtual of our `sema::TokenInjectionHandler`, run in `InjectedParseScope`, always installed (w2 8f5b86459717, Co-authored-by Sirraide) | same PR | adapted | LLVM |
| G1 names and source locations: `MetaNames.cpp`, `SemaMetaNames.cpp`, `__meta/names.h`, test `Reflection/names/names.cpp` (w3 9ddc09632160) | bloomberg/clang-p2996 562409c7942: `ExprConstantMeta.cpp:2698-3036`, `:1255-1320`, `libcxx/include/meta:885-935` | adapted (has_identifier follows the standard where the fork differs; no-location reflections give a default source_location; symbol_of table corrected) | LLVM |
| G1 `display_string_of` (native, Clang's printer) | brevzin/llvm-project 59a728cc, `ExprConstantMeta.cpp` display_string_of | adapted | LLVM |
| G2 predicates: `clang/lib/AST/Meta/MetaPredicates.cpp`, `MetaSemaImpl::ensureInstantiationOfExceptionSpec` in `clang/lib/Sema/SemaMetaPredicates.cpp`, tests `Reflection/predicates/{entity-classification,member-classification,linkage-and-storage-class,is-final}.cpp` (w4 2277938f0960) | bloomberg/clang-p2996 562409c7942: `clang/lib/AST/ExprConstantMeta.cpp:4072-5676`, `clang/lib/Sema/SemaReflect.cpp:380-389`, `libcxx/test/std/experimental/reflection/{entity-classification,member-classification,linkage-and-storage-class}.pass.cpp`, `is-final.cpp` | adapted (expectations changed to the draft where the fork differs, commented) | Bloomberg copyright |
| G3 members, scopes, templates: `Meta/MetaMembers.cpp` (type_of, parent_of, has_parent, dealias, template_of, members gather), `SemaMetaMembers.cpp` (ensureInstantiated, ensureDeclarationOfImplicitMembers, hasSatisfiedConstraints), `__meta/members.h`, `__meta/access.h` access_context shell (w2 8e94862697db, cf4126d1182e; land e1e0282bf896) | bloomberg/clang-p2996 562409c7942: `clang/lib/AST/ExprConstantMeta.cpp:2318-2650, 3036-3217, 3429-3473, 5278-5320`, `clang/lib/Sema/SemaReflect.cpp:270-378`; brevzin/llvm-project `compiler-explorer/barry` 954c3daea842 (commits ab125a55, 43fcdbff, a80384de): `ExprConstantMeta.cpp:2959-3190, 4159-4183, 2305-2378, 2444-2535`, `libcxx/include/meta:1499-1526, 1546-1562` | adapted; Co-authored-by Dan Katz, Barry Revzin | Bloomberg 2024/2025, Jump Trading 2026 |
| G5 types, traits, layout part 1: `clang/lib/AST/Meta/MetaTypes.cpp`, test `Reflection/types/layout.cpp` (w4 7507ad4fd013) | bloomberg/clang-p2996 562409c7942: `clang/lib/AST/ExprConstantMeta.cpp:6188-6456` (offset_of, size_of, bit_offset_of, bit_size_of, alignment_of), `:4912-5029` (is_complete_type, is_enumerable_type), `:2652` (is_structural_type); `libcxx/test/std/experimental/reflection/layout.pass.cpp` | adapted (layout follows the draft where p2996 differs, checked against the GCC fork); Co-authored-by Dan Katz | Bloomberg notice kept |
| G4 access contexts: `Meta/MetaAccess.cpp`, `SemaMetaAccess.cpp` (isAccessible, isAccessibleBase), `__meta/access.h` (current, via, is_accessible) (w2 da941bc447fb; land ddcc470c5d96) | bloomberg/clang-p2996 562409c7942: `clang/lib/AST/ExprConstantMeta.cpp:3962-4070, 6868-7041`, `clang/lib/Sema/SemaReflect.cpp:210-268`; brevzin/llvm-project `compiler-explorer/barry` 954c3daea842: `libcxx/include/meta:1499-1544` | adapted; Co-authored-by Dan Katz, Barry Revzin | Bloomberg 2024/2025 |
| G6 substitute, extract, reflect_constant: `Meta/MetaSubstitute.cpp`, `SemaMetaSubstitute.cpp` (checkTemplateArgumentList, substitute x5), `__meta/substitute.h`, adapter `pushLValue` in `ByteCode/InterpBuiltinMeta.cpp` (w3 8de0bbb, b2da79a, 6717c75) | bloomberg/clang-p2996 562409c7942: `clang/lib/AST/ExprConstantMeta.cpp:3467-3962, 5676-5757`, `clang/lib/Sema/SemaReflect.cpp:186-201, 350-374, 391-452`, `libcxx/include/meta:1003-1037, 1484-1501` | adapted (values/objects as ConstantExpr template arguments; SFINAE-trapped substitution shared by can_substitute; class templates via CheckTemplateIdType; representability decided on the APValue; extract per P2996R13 with nested evaluations; constant_of/object_of new) | Bloomberg 2024/2025 |
| T1-LIT `^^{ ... }` literal parser: `clang/lib/Parse/ParseTokenSequence.cpp` brace balancing and `$`-form scanning (w1 c60d8656e21c) | brevzin/llvm-project `compiler-explorer/barry` 954c3daea842: `clang/lib/Parse/ParseReflect.cpp:30-330` | adapted (levels by carets, slot tokens, our lowering) | Jump Trading notice |
| R8 parameters: `clang/lib/AST/Meta/MetaParams.cpp` (gatherParameters, has_default_argument, is_explicit_object_parameter, is_function_parameter, return_type_of, variable_of), query-7 case in `MetaMembers.cpp`, `<__meta/params.h>` (ti/main 4d478436f77d) | bloomberg/clang-p2996 562409c7942: `clang/lib/AST/ExprConstantMeta.cpp:6456-6516` (get_ith_parameter_of), `:6563-6711` (has_default_argument .. variable_of); brevzin/llvm-project 3fd186d6b4b3: `ExprConstantMeta.cpp` members_gather query 7 "parameters" | adapted (draft semantics: has_default_argument false for non-parameters and asks the template's declarations; variable_of only directly in the function's body; parameters of the first declaration; aliases removed) | Bloomberg + Jump Trading notices |
| C++26 annotations `[[=expr]]`: `Attr.td` CXX26Annotation, `AttributeCommonInfo.h`, `ParsedAttr.h/.cpp`, `Parser.h`, `DeclSpec.h`, `ParseDecl.cpp`, `ParseDeclCXX.cpp`, `SemaDeclAttr.cpp`, `SemaTemplateInstantiateDecl.cpp`, `DiagnosticParse/SemaKinds.td`, `ClangAttrEmitter.cpp`, test `SemaCXX/cxx26-annotation.cpp` (w1 76acb75867e4, 6c662810acfd, author kept; adapted in 6349aa9ab88e; R7) | llvm/llvm-project PR #166287 (acassagnes/zebullax), head c0a15454717c, net diff from merge base 51b0fc4f611a | cherry-picked (squashed, split into header batch + .cpp); one trunk-drift conflict in DiagnosticParseKinds.td; instantiation adapted (shared builder, inherited copies, #138596 guard from bloomberg/clang-p2996 562409c7942 `SemaTemplateInstantiateDecl.cpp:755-763`) | LLVM |
| annotation metafunctions: `MetaAnnotations.cpp`, gather query 8 in `MetaMembers.cpp`, annotation cases in `MetaSubstitute.cpp`, `__meta/annotations.h`, test `Reflection/annotations/annotations.cpp` (w1 9cd978076178; R7) | bloomberg/clang-p2996 562409c7942 `ExprConstantMeta.cpp:6713-6795` (get_ith_annotation_of, is_annotation); brevzin/llvm-project `compiler-explorer/barry` 954c3daea842 `libcxx/include/meta` annotations_of_with_type | adapted (draft order: first declaration first, inherited copies skipped, parameters across declarations; native type filter) | Bloomberg + Jump Trading notices |
| G5-SUBST: 17 substitute-based library traits (is_swappable_with_type ... variant_alternative) in `clang/lib/Headers/cxx/__meta/types.h` (w4 876d08a7758d) | bloomberg/clang-p2996 562409c7942: `libcxx/include/meta:1714-1901, 1990-2038` | adapted | Bloomberg notice |
| R2A expression splices: `SpliceSpecifier.h`, `CXXSpliceExpr` / `CXXDependentMemberSpliceExpr`, lexer `[:` `:]`, `ParseSplice.cpp` (ParseSpliceSpecifier, ParseCXXSpliceAsExpr), member splice in ParseExpr / SemaExprMember, `SemaSplice.cpp` (BuildSpliceSpecifier, BuildReflectionSpliceExpr, CreateRefToDecl, CheckSpliceVar, normalizeSplicedMemberDecl), TreeTransform splice transforms; tests splices/{splice-exprs,splice-errors,splice-templates}.cpp (w2 e467bec74e4b, 7a2ebf5dca02, 0ca47afb7f98 and later) | brevzin/llvm-project `compiler-explorer/barry` 954c3dae (derived from clang-p2996); tests adapted from bloomberg/clang-p2996 562409c79426 (splice-exprs, splice-expr-errors, splice-templates, p2996-ex-selecting-members-pt1) | adapted (no non-dependent wrapper node, EvalProxy evaluation, operand as child) | Bloomberg + Jump Trading notices |
| R5 data_member_spec, define_aggregate, P3491: `Meta/MetaDefine.cpp`, `SemaMetaDefine.cpp`, `__meta/define.h` (w3 d61aee8, a49a55f) | bloomberg/clang-p2996 562409c7942: `ExprConstantMeta.cpp:5759-5888, 6104-6188`, `libcxx/include/meta:2335-2363, 2422-2516, 2603-2670`; brevzin/llvm-project 954c3dae: `clang/lib/Sema/SemaReflect.cpp:700-920` | adapted (option checks in the core; unnamed members stay unnamed bit-fields; injection rule checked before defining; alignas applied; P3491 arrays as template parameter objects; is_string_literal and define_static_object new) | Bloomberg 2024/2025; Jump Trading 2026 |
| R4 fork library tests: `clang/test/Reflection/library/` (50 files; w1 2ccd325c8f94) | bloomberg/clang-p2996 562409c7942: `libcxx/test/std/experimental/reflection/*.{pass,verify}.cpp` | copied (test directives replaced, `<experimental/meta>` → `<meta>`), Bloomberg headers kept | Bloomberg notice |
| R2B-NNS / R2B-TMPL splice scope specifiers and template splices: `ParseExprCXX.cpp` ParseOptionalCXXScopeSpecifier (splice branch), `SemaSplice.cpp` BuildSpliceScopeSpecifier; tests `splices/splice-namespaces.cpp` (adapted), `splice-templates-types.cpp` (copied + extended) (w3, land f1674f997839) | brevzin/llvm-project 954c3dae: `clang/lib/Parse/ParseExprCXX.cpp` ParseOptionalCXXScopeSpecifier splice branches, `clang/lib/Sema/SemaReflect.cpp` ActOnCXXSpliceScopeSpecifier | adapted (no splice NNS kind: dependent splice is a type NNS over the dependent ReflectionSpliceType) | Bloomberg + Jump Trading notices |
