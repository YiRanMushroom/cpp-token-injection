# Spike: evaluator-requested effects and re-evaluation (S8, P6, P8)

Phase-0 spike for plan §4.2 (H4, H5), §5.2, §6.2 P6/P8 and §6.4 S8. It is a throwaway patch, but it is real code: it
runs in both evaluators.

- Branch `spike/effects` in `/opt/clang-ti/wt-effects/llvm-project`, base `300a2bcecfda` (upstream trunk).
- Commits:
  - `3423b7166800` "[spike] Evaluator-requested effects through SemaProxy, with a journal";
  - `32002e6e5adb` "[spike] Undo also removes the field from Sema FieldCollector; lit tests".
- Tests: `clang/test/SemaCXX/ti-spike/effects.cpp` and `s8-reevaluation.cpp`. Each runs twice, once with the classic
  evaluator and once with `-fexperimental-new-constant-interpreter`, and passes (`llvm-lit`: 2/2).
  - A regression subset also passes: `cxx2a-consteval`, `cxx2b-consteval-propagate`, `constant-expression-cxx2a`,
    `constexpr-late-instantiation`, `AST/ByteCode/builtin-functions`, `static-assert-cxx26`.
- Scratch, raw traces: `/opt/clang-ti/scratch/effects-spike/` (`s8-classic.txt`, `s8-bytecode.txt`,
  `eff-classic.txt`).

Marks: **[V]** = checked in source or by running the patch; **[U]** = estimate. Line numbers are at the spike
commit, unless they cite upstream code that the patch does not touch.

## 0. Result in one paragraph

**Clang supports the journal, not the sink.**
- Effects are applied at once, through Sema and the Parser, and recorded in an undo log.
- There is one log frame per *language-mandated* evaluation. A frame is committed on success. It is undone in
  reverse order on failure. When a frame is nested inside another evaluation, success merges it into the parent.
- The decisive reason is "visible immediately" for members added by parsing tokens. A later `members_of` in the same
  evaluation must see a real `Decl`, and only the parse creates one. A sink that applies effects after the evaluation
  would have to parse into a shadow state that every Sema query consults; that amounts to doing the effect anyway.

Trunk already has the right boundary: upstream's `SemaProxy`.
- It is passed only to language-mandated evaluations. That is the design zygoloid asked for when he rejected
  llvm/llvm-project#173537.
- So "no proxy" means "speculative, warning, folding, tooling", and our effects are refused there.

S8 shows the same counts in both evaluators. Clang does re-run some evaluations: failing ones with a proxy, non-dependent
calls in templates, default arguments per use, failed SFINAE substitutions. The journal handles all of these. Each
run is self-contained, a failed run is undone, and the re-runs used only for notes have no proxy.

The GCC-side narrowing (additions only, plus removal of the entity being declared, no deferred completion) makes the
journal simpler. Every undo becomes the reverse of an append to an entity that is still open.

## 1. What trunk already has [V]

| Item | Where |
|---|---|
| `class SemaProxy` (AST library). One virtual, `instantiateFunctionDefinition`. Upstream PR #205557 | `clang/include/clang/AST/SemaProxy.h` |
| `sema::EvalProxy : SemaProxy`, constructed on the stack per evaluation | `clang/include/clang/Sema/SemaProxy.h`, `lib/Sema/SemaProxy.cpp` |
| Mandated entry points, which take `SemaProxy&` | `Expr::EvaluateAsMandatedConstantRValue`, `EvaluateAsMandatedConstantExpr`, `EvaluateAsMandatedConstantInitializer`, `VarDecl::checkForConstantInitialization`, `evaluateConstantDestruction`, `Expr::EvaluateCharRangeAsString` (`Expr.h:686–838`, `Decl.h:1443–1487`) |
| Proxy in both evaluators, through the common base | `interp::State::getSemaProxy()` (`ByteCode/State.h:93`). `EvalInfo` derives from `State` (`ExprConstant.cpp:768`). `InterpState` takes it from `EvalSettings::SProxy` (`ByteCode/EvalSettings.h:22`, `InterpState.cpp:20–33`) |
| The 14 Sema sites that pass a proxy | immediate invocations (`SemaExpr.cpp:19047` early check in immediate-escalating contexts; `19104` `EvaluateAndDiagnoseImmediateInvocation`); ICE including `static_assert` (`SemaExpr.cpp:18730`); converted constant expressions: template arguments, `if constexpr`, `explicit(bool)`, … (`SemaOverload.cpp:6801`); constant initialization (`SemaDecl.cpp:15377`, `15387`); constant destruction (`SemaDeclCXX.cpp:17145`); `static_assert` message (`SemaDeclCXX.cpp:18585`); atomic constraints (`SemaConcept.cpp:926`) |
| Evaluations without a proxy | about 47 calls in Sema: warnings in `SemaChecking.cpp` (32), OpenMP (31 across all calls), `DiagnoseStaticAssertDetails` (`SemaDeclCXX.cpp:18458`), `isPotentialConstantExpr`, `VarDecl::evaluateValue()`; also all of CodeGen and tooling |
| PR #173537 (closed). It stored `SemaProxy` in `ASTContext` and gated on `PerformingTrialEvaluation` / `checkingPotentialConstantExpression` | rejected: the proxy belongs as an argument to mandated evaluations only; the AST must not mutate in other evaluations (zygoloid). Trunk's design follows that review |

**How well the boundary matches "mandated vs speculative" [V].**
- It matches well. Every speculative evaluation the spike observed had no proxy:
  - warnings on `==` / `>` in `static_assert` conditions;
  - the re-evaluation in `DiagnoseStaticAssertDetails`;
  - the potential-constant checks of constexpr and consteval functions.
- Inside a mandated evaluation there are speculative sub-evaluations (`__builtin_constant_p`). The evaluator's own
  speculation depth detects them (§3).
- Constant initialization of a non-constexpr global (`int j1 = j(24);`) *is* mandated and has a proxy, so effects
  apply there if the initializer turns out constant. #173537 treated this as "trial evaluation". For us it is harmless,
  because real effects are consteval and reachable only from consteval blocks, decorators and macros.
- `EvaluationMode::IgnoreSideEffects` is **not** a speculative signal. The mandated ICE path, which `static_assert`
  uses, evaluates in that mode (`ExprConstant.cpp:22496–22502`). Refusing effects in `EM_IgnoreSideEffects`, as the
  plan proposed, would break `static_assert`.

## 2. S8: how many times is each evaluation run [V]

Method:
- `__builtin_ti_test_count(k)` is constexpr, not consteval, so it sees every evaluation that reaches it.
- In a mandated evaluation it increments counter `k`. Otherwise it prints `refused(<reason>)` and fails quietly.
- `f` is `consteval int f(int k) { return COUNT(k); }`; `cf` is the constexpr version.
- Command: `-std=c++26 -fsyntax-only`. **The classic evaluator and ByteCode gave identical traces.**

| # | Code | Mandated runs (with a proxy) | Runs without a proxy (refused) | Remark |
|---|---|---|---|---|
| a | `void a() { (void)f(1); }` | 1 | 0 | |
| b | `static_assert(f(2) > 0)`; `static_assert(cf(3) > 0)`; `static_assert(COUNT(4) > 0)` | 1 each | 2 each, all **before** the mandated run | warnings on the comparison evaluate the operands without a proxy |
| c | `constexpr int c = f(5)` / `cf(6)` / `COUNT(7)` | 1 each | 0 | C++23+: an immediate invocation inside the initializer of a constant-initialized variable is not evaluated separately (`HandleImmediateInvocations`, `SemaExpr.cpp:19266`) |
| d | `S<f(8)>`, `S<cf(9)>`, `S<COUNT(19)>` | 1 each | 0 | |
| e | default argument `void e(int x = f(10))`, called twice | **2** (once per use, 0 at the declaration) | 0 | an effect in a default argument runs per call site |
| e | default member initializer `int m = f(11)`, 3 objects constructed | 1 | 0 | evaluated once, when the implicit constructor is defined, i.e. **after the class is complete** |
| f | `if constexpr (f(12) > 0)` in a function template, instantiated once | **2** (definition + instantiation) | 3 | a non-dependent condition is evaluated again in each instantiation |
| f | `if consteval { COUNT(13) }` in constexpr `fc()`: `constexpr int v = fc()` and `int rt = fc()` | 1 + 1 | 0 | the constant-initialization attempt of a non-constexpr global is mandated and takes the consteval branch |
| g | `constexpr int g1 = fail(14)`: consteval call, fails | **2**, both fail and are undone | 1 | constant initialization fails, then the immediate invocation is evaluated alone, to diagnose it. Two errors are printed |
| g | `static_assert(f(15) == 1000)`: evaluates, value false | 1 (committed) | 2 before + **2 after** | the re-evaluation for the "expression evaluates to" note has no proxy, so **that note is lost** (checked against the same code without the builtin) |
| g | `constexpr int g3 = cf(20) + fail(21)` | `cf(20)`: 1; `fail(21)`: 2 (fail) | 1 | same pattern as `g1` |
| g | `static_assert(cf(22) == 1000)` | 1 | 4 | |
| h | `template<class T> int h() { return f(16) + f(17 + sizeof(T)*0); }` with `h<int>` used twice and `h<long>` once | non-dependent `f(16)`: **3** (definition + 1 per specialization); dependent: 2 (1 per specialization) | 2 | `h<int>` twice is one specialization (memoized) |
| i | `concept K = requires { typename Tag<failer<T>(18)>; }`: `!K<int>`, `K<char>`, then `!K<int>` again | 1 (fails, undone) + 1 (committed) + **0** | 0 | constraint satisfaction is cached |
| i | SFINAE `template<class T, int = failer<T>(23)> int sf(T)`: `sf(1)`, `sf('c')`, `sf(2)` | **3**: fail, ok, fail again | 0 | a failed substitution is not cached, so it is re-run per call |
| j | `int j1 = j(24)`; `const int j2 = j(25)` (constexpr `j`) | 1 each | 0 | constant-initialization attempt |

What this means for P6:
- **(1)** A successful mandated evaluation is never repeated for the same occurrence. The `ConstantExpr` cache,
  the `EvaluatedStmt` cache and the satisfaction cache each hold it.
- **(2)** Re-runs come in three kinds:
  - re-runs **with** a proxy: a failure re-diagnosed (`g`); re-instantiation (`f`, `h`); default arguments per use
    (`e`); un-cached SFINAE (`i`);
  - re-runs **without** a proxy, for notes and warnings.
- **(3)** The only re-runs of a *successful* evaluation of one occurrence are the no-proxy ones, so effects are never
  applied twice by a re-evaluation. The `E` test checks this.
- **(4)** Repeated runs across instantiations, default-argument uses and SFINAE attempts are distinct occurrences.
  Each one really requests its effect again. This is semantics to define (idempotence, or forbidding effects there),
  not a Clang trap. Our rules allow effects only in consteval blocks, decorators and macros, which are not in default
  arguments.

## 3. The patch: recommended interface (names, library, reachability) [V]

| Piece | Library | Spike name / where | Recommendation |
|---|---|---|---|
| Effect interface | **AST** (no AST→Sema dependency) | `class TokenInjectionActions` in `clang/AST/TokenInjectionActions.h`. Methods: `beginEvaluation()`, `endEvaluation(bool)`, `testCount`, `addMembers(CXXRecordDecl*, StringRef, SourceLocation)` | keep: one sub-interface per feature area (H5's `TokenInjectionActions` next to whatever R adds). Real methods: `addMembers`, `addBase`, `annotate`, `removeSelf`, `queueInjection`, plus queries that need Sema |
| Reachability | AST | one virtual on upstream's class: `SemaProxy::getTokenInjectionActions()`, default `nullptr` (`AST/SemaProxy.h`) | the same. Do **not** put a pointer in `ASTContext` (the #173537 review) |
| Implementation, journal | **Sema** | `sema::TIEffects` (`Sema/SemaTISpike.h`, `lib/Sema/SemaTISpike.cpp`), owned by `Sema`; `EvalProxy::getTokenInjectionActions()` returns it when `-fti-spike` is on | the same, with typed undo entries per effect kind |
| From `EvalInfo` | AST | `Info.getSemaProxy()->getTokenInjectionActions()`, in `tispike::effectsHost(const interp::State&, bool Speculative, const char*&)` (`lib/AST/TISpikeEval.cpp`), called from `IntExprEvaluator::VisitBuiltinCallExpr` (`ExprConstant.cpp:17262`) | shared code takes `interp::State&`. It works for both evaluators because the proxy, `CheckingPotentialConstantExpression` and `CheckingForUndefinedBehavior` all live in `State` |
| From `InterpState` | AST/ByteCode | `S.getSemaProxy()`, from `InterpretBuiltin` (`InterpBuiltin.cpp:4825`); arguments read from the AST (`Compiler.cpp:6434`) | the same |
| Speculative detection, classic | | no proxy; `checkingPotentialConstantExpression()`; `checkingForUndefinedBehavior()`; `EvalInfo::SpeculativeEvaluationDepth != 0` (`__builtin_constant_p`, …) | the same. **Not** `EM_IgnoreSideEffects` (§1) |
| Speculative detection, ByteCode | | the same `State` flags; `InterpState::SpeculationDepth != 0` | the same |
| Refusal | | return `false` **without a note** | required: `isPotentialConstantExpr` of a consteval or constexpr function then still accepts it. The `K` test has non-template functions with an effect; none is rejected as "never produces a constant expression" |
| Frames | AST entry points | `EffectFrameRAII` in the three `EvaluateAsMandated*` entry points (`ExprConstant.cpp:22460`, `22523`, `22761`, `22847`). Success = returned true && `!HasSideEffects` && `!DiagEmitted` | **move the commit decision to the Sema call sites** (or into `EvalProxy`). They know the real success criterion: `Notes.empty()`, `RequireInt`, `CantFold`, … |
| Sema→Parser | Sema/Parse | `Sema::TIParseMembers` callback, set in `Parser::Parser` and cleared in `~Parser`; `Parser::ParseTIInjectedMembers` (`lib/Parse/ParseTISpike.cpp`) | modeled on `LateTemplateParser` (H7) |
| Queries | AST | `member_count` reads `RD->decls()` and needs no proxy | read-only queries work in every evaluation (they then also work in the no-proxy note re-runs) |

How the parse runs (`ParseTISpike.cpp`):
1. Raw-lex the string into its own `FileID`, included at the builtin call. Diagnostics then show
   `In file included from x.cpp:59: <ti-injected>:1:5: error: …`.
2. Make a token array of the tokens + an eof sentinel + the saved current `Tok`. `PP.EnterTokenStream` gets a
   **PP-owned copy**: the token lexer is popped only by the next `Lex` after the sentinel, which happens after the
   callback returns.
3. Push a fresh `ClassScope` whose entity is RD, plus `Sema::ContextRAII(RD)`, plus a potentially-evaluated
   context.
4. Loop `ParseCXXClassMemberDeclarationWithPragmas` until the sentinel.

Allowed only if RD is the class at the top of the Parser's `ClassStack`. Popping the fresh scope takes the new names
out of `IdResolver`. Lookup in later members still finds them through the DeclContext (test `A2`: `int after = x;`).

## 4. Effect tests (`ti-spike/effects.cpp`, both evaluators) [V]

| Test | Result |
|---|---|
| `struct A { static_assert(add_x<A>() == 1); }`. `add_x` counts the members, adds `int x;`, counts again | the later query sees the new member (difference 1). Afterwards `sizeof(A) == 4` and `a.x` works. The 2 no-proxy warning evaluations before it are refused |
| From a static constexpr data member initializer (`A2`) | works; a later member's NSDMI refers to `x` |
| Effect, then failure (`B`) | rolled back. The evaluation runs twice (§2 g), and each run adds and undoes. `sizeof(B) == sizeof(int)` |
| Failure in a requires-expression inside the class (`D`). `ok<int>` adds `w` and fails; `ok<char>` adds `w` and succeeds | the first `w` is undone and the program continues. The second `w` does not clash; `sizeof(D) == 4` |
| No double application on the re-evaluation for notes (`E`, a failed `static_assert`) | one `x`. The `DiagnoseStaticAssertDetails` run is refused (no proxy) |
| Nested immediate invocations `add_y<G>(add_x<G>())` | **one** evaluation, one frame with both effects (nested immediate invocations are folded into the outer one, `RemoveNestedImmediateInvocation`). In `fail_outer<G>(add_y3<G>(0))` the inner one succeeded, but both effects are undone when the outer fails |
| Re-entrancy, case 1: the injected text needs constant evaluation (`static constexpr int k = member_count(H)`) | the nested evaluation runs inside the parse. It **sees the declaration being parsed** (`k == 2`: `h` and `k` itself) |
| Re-entrancy, case 2: injected text that itself injects (`static_assert(add_member(H, "int q;"))`) | a nested frame (depth 1) succeeds and merges into the outer frame; the outer frame commits both |
| Re-entrancy, case 3: same, but the outer evaluation fails after the nested one succeeded (`H2`) | both undone. The nested entry is undone first, then the outer one, which skips decls that are already gone |
| Class not open (`I`, complete) | refused with a note; nothing changes |
| NSDMI `int m = add_x<J>();` | never evaluated while `J` is open. NSDMI immediate invocations run when a constructor uses them (§2 e), after `}` |
| Non-template consteval / constexpr functions containing the effect (`K`) | accepted, and both effects apply |

**Bug found in the first version (shows why journals are hard to make complete):**
- The first undo removed the decl from the DeclContext and restored the definition bits.
- But Sema's `CXXFieldCollector` still held the removed field. At `}`, `ActOnFields` saw a removed field marked invalid
  and **marked the whole class invalid** (`sizeof == 1`).
- Fixed in `32002e6e5adb` with `CXXFieldCollector::RemoveFromCurrent`.

## 5. Verdict: sink vs journal

**Journal.**

1. **Visible immediately** (owner rule, 2026-12-02):
   - A member added by parsing tokens is a `Decl` that exists only after the parse. `members_of`, `is_open`, name
     lookup, `RequireCompleteType`, substitution and layout all need the real object.
   - A sink would have to answer every one of them as "applied + pending". For token-parsed members that means
     parsing into a shadow state, which is the effect itself, without the normal path.
   - Annotations could be pending in a sink, but they would still need a merged view in `annotations_of`.
   - The journal uses the normal Sema path and needs only an inverse per effect kind.
2. **Re-evaluation does not break the journal (S8):**
   - successful mandated evaluations are cached per occurrence;
   - mandated re-runs come only after failure (and that frame was undone) or are new occurrences;
   - note re-runs have no proxy and are refused.
3. **Speculation is caught before it starts:** no proxy, or the potential-constant / UB-check flags, or the speculation
   depth. So the journal never sees speculative evaluations.
4. **Nesting is natural:** a stack of frames, merged on success. Re-entrant parses that evaluate constants are just
   nested frames (§4).

**Effect of today's GCC-side narrowing on the journal.** The narrowing: an entity is changed only by its own
decorators during its own declaration; class-level work is additive only (`add_members`, `add_base`, `annotate`);
classes complete at `}`. It simplifies the journal substantially [V for members, U for the rest]:
- **Every undo is the reverse of an append to an entity that is still open.** The journal can be a LIFO list of
  typed entries, with no dependencies between entities:
  - `AddedMembers{RD, decls, definition bits}`: `removeDecl` + `FieldCollector` + bits + `setInvalidDecl`.
    Implemented and tested.
  - `AddedBase{RD, old Bases/NumBases, bits}`: restore the old base array; the definition-bits snapshot already
    covers the flags `setBases` accumulates. [U]
  - `AddedAnnotation{Decl, Attr*}`: `dropAttr` of exactly that `Attr*` (attributes have identity). [U]
  - `RemovedSelf{Decl}`: the entity's own decorator removed it; undo re-adds it to its DeclContext, or better, mark
    it "removed" and apply the mark when the declaration ends. [U]
- **Nothing complete is ever mutated.** So the journal never has to invalidate caches that exist only for complete
  classes: record layout, `SpecialMemberCache`, key functions, visible conversions, ODR hash, or `ASTWriter` update
  records.
- **No deferred completion**, so there is no "re-open" state to undo.
- What remains hard is Sema/Parser *side lists* of the open class: `FieldCollector` (fixed), the parser's late-parse
  lists for member function bodies and NSDMIs, and lazily-declared-implicit-member flags (inside the bits). Each new
  additive effect must list its side lists.

## 6. P8: memory and ownership [V for the facts, U for the design]

- **Tokens entered into the preprocessor must outlive the evaluation.** The token lexer is popped on the next `Lex`
  after the sentinel, which comes after the evaluation returns. So the PP owns a copy
  (`EnterTokenStream(std::unique_ptr<Token[]>, …)`).
  - For `add_members` the tokens are consumed *during* the evaluation, so they need no `ASTContext` copy.
  - Their locations point into a new `SourceManager` buffer per injection, and that buffer is permanent. A failing
    evaluation that is re-run (§2 g) creates it twice. That is unbounded `SourceManager` growth per re-run (small; S6
    measures the costs).
- **Token-sequence values built during an evaluation** belong in an arena owned by the journal frame. The frame is
  exactly the outermost mandated evaluation; a nested frame chains to its parent or merges its arena on success.
- **"Promote what escapes" has natural points:**
  1. The result walk that every mandated evaluation already does: `CheckConstantExpression` /
     `CheckEvaluationResult` in `doEvaluateConstantExpr` and `doEvaluateInitializer`; ByteCode's `EvaluationResult`
     checks (`EvaluationResult.cpp:154ff`). P4101's consteval-only-value checks walk the same value. One walk can
     check consteval-only-ness and copy escaping sequences into the `ASTContext` (results stored in `ConstantExpr`,
     `EvaluatedStmt`, template arguments).
  2. Journal commit, for queued injections and `at_runtime` statements. The frame owns them; on outermost commit
     they move to the parser's queue.
  3. Undo, which frees the frame's arena together with its entries.
- Reference counting (`TokenSequence : RefCountedBase`, with `APValue` holding a reference) is the alternative if the
  walk turns out too intrusive for ByteCode `Pointer`s.

## 7. Risks and open points

- **Diagnostics from an undone parse cannot be withdrawn.** Errors in injected code are printed even if the
  evaluation is undone, and twice when Clang re-runs a failing evaluation (§2 g).
- **Inside a SFINAE context, errors in injected code are suppressed.** They count as substitution failures (`D`: the
  undo works, but a typo in injected code would silently make the substitution fail).
- **Notes lost.** The "expression evaluates to …" note of a failed `static_assert` disappears when the operands
  contain an effect, because the note re-evaluation has no proxy. Fix: replay cached values, or let note evaluations
  run read-only queries but refuse effects (queries already work without a proxy).
- **The success criterion lives in the wrong place in the spike.** The commit is decided at the AST entry point;
  callers (`CheckConvertedConstantExpression` with `RequireInt`, `VerifyIntegerConstantExpression` with MS warnings)
  can still reject. The real implementation should commit at the 14 Sema call sites, or let `EvalProxy` own the
  frame.
- **`checkForConstantInitialization` of non-constexpr globals** carries a proxy; so does the early immediate-invocation
  check in immediate-escalating contexts, whose failure only escalates the function. Both are mandated, and a failure
  is undone. But the early check means an effect inside an immediate-escalating context runs, is undone, and runs
  again later.
- **Effects in templates, default arguments and SFINAE retries repeat per occurrence** (§2). Either our rules forbid
  them there (the current plan: effects only in consteval blocks, decorators, macros) or effects must be idempotent.
- **Re-entrancy ordering:** a nested evaluation sees the partially parsed declaration (`k` counts itself). That needs
  a rule, as in GCC.
- **Not tested:**
  - an evaluation while the preprocessor is backtracking (tentative parsing);
  - an injection target that is not the innermost class being parsed (re-entering an enclosing class's scope);
  - member functions with bodies (late-parse lists after undo);
  - `add_base` / `annotate` / self-removal undo;
  - modules.
- **Upstream alignment:** one virtual on upstream's `SemaProxy`, as the hook, is the minimal core footprint. Frames
  (begin/end) could become a generic `SemaProxy` facility, since upstream reflection's `define_aggregate` will need
  the same commit/undo discipline. Until then, keep them in our sub-interface.

## 8. Patch inventory (commit `3423b7166800` + `32002e6e5adb`)

New files:
- `include/clang/AST/TokenInjectionActions.h`
- `include/clang/Basic/BuiltinsTISpike.td`
- `include/clang/Sema/SemaTISpike.h`
- `lib/AST/TISpikeEval.{h,cpp}`
- `lib/Sema/SemaTISpike.cpp`
- `lib/Parse/ParseTISpike.cpp`
- `test/SemaCXX/ti-spike/{effects,s8-reevaluation}.cpp`

Edits:
- `AST/SemaProxy.h`: 1 virtual
- `Sema/SemaProxy.{h,cpp}`: the override
- `ExprConstant.cpp`: dispatch + frame RAII, about 70 lines
- `ByteCode/InterpBuiltin.cpp`: one case block; `ByteCode/Compiler.cpp`: one case
- `Builtins.h`: `LanguageID` widened to `uint32_t`, `TI_SPIKE_LANG`
- `Builtins.cpp`, `Builtins.td`: include
- `LangOptions.def` and `Options.td`: `-fti-spike`
- `DeclCXX.{h,cpp}`: definition-bits snapshot
- `CXXFieldCollector.h`: `RemoveFromCurrent`
- `Sema.h` and `Sema.cpp`: callback, journal pointer
- `Parser.h` and `Parser.cpp`: callback install
- 3 CMakeLists

Cost note:
- Adding builtins changes the builtin ID enum included by almost all of clang, so the first build is a full clang
  rebuild (about 50 min at -j8 on the loaded machine; incremental rebuilds take minutes).
