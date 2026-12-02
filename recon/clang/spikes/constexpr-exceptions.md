# Spike: constexpr exceptions (R10) for the Clang port

Scope: P3068R6 (throw/catch in constant evaluation), P3378R2 (constexpr exception types in the standard library),
P3560R2 (`std::meta::exception`; metafunctions throw on error), plus P3842R2, which revised P3068.
Plan references: §0.2 R10, §2.1, §2.2 R10, §8.3 risk 2, H5, D3, D4.

Sources read (2026-12-02):
- trunk `/opt/clang-ti/llvm-project` @ `300a2bcecfda`;
- clang-p2996 `/opt/clang-ti/clang-p2996` @ `562409c79426`;
- GCC fork `/opt/p3294/gcc` @ `7351b3ab6e7`, read only;
- open PR llvm/llvm-project#189410, read through `gh` (diff kept in the session scratchpad);
- Hana Dusíková's branch `hanickadot/llvm-project:P3068-constexpr-exceptions`, read through `gh api compare`.

Markers: **[V]** checked in source, **[U]** estimate or inference.

## 0. Summary

1. **Trunk has nothing in either evaluator** [V].
   - The classic evaluator evaluates only the try block of a `CXXTryStmt` and fails on `CXXThrowExpr`.
   - ByteCode does the same. Its `VisitCXXThrowExpr` discards the operand and emits `Invalid`.
   - `cxx_status.html` marks P3068 "No". libc++ marks P3068, P3378 and P3560 open and has no constexpr bits in `<exception>`/`<stdexcept>`.
   - The upstream `<meta>` is a 37-line resource header that contains only `is_type`.
2. **Upstream work is in flight on two tracks, not one.**
   - **ByteCode:** PR **#189410** "[clang][bytecode] Support compile-time exceptions" by `tbaederr`, the ByteCode maintainer.
     - Open since 2026-03-30, last pushed 2026-11-20.
     - Size: +3,247/−122, of which about 1,066 lines are non-test and 2,181 are the test.
     - Under review by efriedma and zwuis; not approved. It gates exceptions on `CPlusPlus26 && CXXExceptions`.
   - **Classic:** Hana Dusíková's prototype, about 1,500 Clang lines, 2024–2025.
     - `Sirraide` took it over in April 2026 (#118386); no public PR yet.
     - The prototype is 35 commits on a base about 106k commits behind main.
3. **clang-p2996 has none** [V].
   - Issue bloomberg/clang-p2996#356 is open.
   - Its metafunctions report errors as hard notes through a `Diagnoser` callback: 106 call sites, 46 `metafn_*` notes.
   - Its `<meta>` has no `exception` class.
4. **GCC has a complete implementation** of about 1,900 compiler lines (1,636 in the core commit plus about 260 in follow-ups), with 25 tests.
   - Most of that size is mechanical threading of `jump_target`. The real logic is about 900 lines.
   - It leans on GCC's Itanium-ABI lowering already present in its IL: `__cxa_*` calls and EH-only cleanups. Clang's AST has neither, so a Clang implementation must model throw, catch and EH-only cleanups itself.
5. **What we actually need is narrower than the full papers.**
   - The library throws `std::meta::exception` and a few library types (`tin::exception`, `parse_error`).
   - It catches `std::meta::exception`, `std::exception`, `token_error` and `...`.
   - It never uses `exception_ptr`, `current_exception`, `rethrow_exception`, `uncaught_exceptions`, `nested_exception` or `throw;` [V, grep].
   - metalib and support **already compile their probing catches away on Clang**: `METALIB_HAS_META_EXCEPTION` defaults to 0 under `__clang__` (`metalib/src/lib/include/metalib/handle.hpp:23-29`, `support/token_injection.hpp:1935-1941`).
6. **Estimate: revise R10 from 5–8 to 8–12 agent-days for both evaluators** [U]. Breakdown:
   - classic evaluator: 4–6;
   - ByteCode: 2–3 if we adopt #189410, 4–5 if we write it ourselves;
   - P3560 compiler side: 1;
   - minimal libc++ P3378 for `std::exception`: 0.5, or 1.5–2 for the full paper.
7. **Recommendation:** stage it.
   - **Stage A** (both evaluators, 1.5–2 days): throw, plus the "uncaught exception of type T: what()" diagnostic, plus metafunctions that throw. This alone covers the 15 negative tests that expect "uncaught exception" and every library throw path.
   - **Stage B** (3–4 days): catch and unwinding in the classic evaluator.
   - **Stage C** (2–3 days): ByteCode by adopting #189410 and extending it.
   - Bytecode-only first is tempting because #189410 exists and is written by the maintainer, but it does not fit the plan: trunk's default evaluator is classic, and upstream reflection builtins exist in both (§6).

## 1. What exists upstream

### 1.1 Trunk @ 300a2bcecfda [V]

**Classic `ExprConstant.cpp`**
- `CXXTryStmt` (`ExprConstant.cpp:6546-6548`): "Evaluate try blocks by evaluating all sub statements". Handlers are ignored.
- `CXXThrowExpr` has no `Visit` method in `ExprEvaluatorBase`, so it hits the generic "not a constant expression" path. The only mention is the ICE classifier at `:23098`.
- `EvalStmtResult` (`:5696-5709`): `ESR_Failed, ESR_Returned, ESR_Succeeded, ESR_Continue, ESR_Break, ESR_CaseNotFound`.

**ByteCode**
- `Compiler<Emitter>::VisitCXXThrowExpr` (`ByteCode/Compiler.cpp:3860-3865`): discards the operand, then `emitInvalid`.
- `visitCXXTryStmt` (`:7611-7614`): "Ignore all handlers".

**Status pages and libraries**
- `clang/www/cxx_status.html:372-373`: P3068R6 "No".
- `__cpp_constexpr_exceptions` is not defined: there is no hit in `lib/Frontend/InitPreprocessor.cpp`.
- `libcxx/docs/Status/Cxx26Papers.csv`:
  - `:96` P3068R6 open, #118386;
  - `:108` P3378R2 open, #127877;
  - `:148` P3560R2 open, #148128;
  - `:147` P3557R3 also depends on it.
- `libcxx/include/version:649`: `__cpp_lib_constexpr_exceptions` is commented out.
- In `libcxx/include/__exception/exception.h:75-82` and `stdexcept:79-107`, `exception::~exception()` and `what()` are declared out of line. They live in the dylib (`_LIBCPP_EXPORTED_FROM_ABI`). `logic_error` stores a `__libcpp_refstring` with out-of-line members. None of it is constexpr.
- `clang/lib/Headers/meta`: 37 lines, `std::meta::info` and `is_type` only, from #211653 (2026-10-29).
- `__builtin_meta_is_type` is implemented in both evaluators: `ExprConstant.cpp:11475`, `ByteCode/InterpBuiltin.cpp:4813,6979`. Upstream writes reflection builtins twice.

### 1.2 Open PRs and issues [V, `gh`]

| Item | State | Notes |
|---|---|---|
| llvm#189410 `[clang][bytecode] Support compile-time exceptions` (tbaederr) | open, last update 2026-11-20 | 31 files, +3,247/−122. New `ByteCode/Exceptions.{h,cpp}` (179 lines), Compiler.cpp +441, Interp.cpp +180, Interp.h +94, Opcodes.td +32, test 2,181 lines with 135 `static_assert`s. Tests taken from Hana's fork. On 2026-07-02 support for `__builtin_uncaught_exceptions`/`__builtin_current_exception` was removed again, "since they also require a codegen side". |
| llvm#118386 P3068R6 issue | open | Sirraide 2025-04: planned to implement; Hana said she would upstream hers. Sirraide 2026-04-08: "I'll pick up the implementation of this as she doesn't really have time". Sirraide also wrote, on #189410 (2026-04-16), that he took over "the main constexpr exceptions patch". |
| llvm#127877 P3378R2, #148128 P3560R2, #111868 (libc++: moving public API names out of the dylib without breaking ABI; linked as related) | open | — |
| `hanickadot/llvm-project` branch `P3068-constexpr-exceptions` | last commit 2025-09-09, 35 commits | Classic evaluator plus libc++. The diff against its merge base: `ExprConstant.cpp` +810/−58, `ExprCXX.cpp` +343 (handler matching "ported from clang-analyzer exception code"), `Builtins.td` +99, `SemaConcept.cpp` +61, `SemaDecl.cpp` +44, plus small AST bits. libc++ about +450 (`stdexcept` +137/−52, `exception_ptr.h` +72/−21, `__config` +25, `exception.h` +20). |
| Sirraide's GitHub fork | — | No exception branch visible (only `cuda-exceptions`). Sirraide's recently merged `APValue::visit()` (#230243) may be groundwork [U]. |

### 1.3 Hana's classic-evaluator design (prototype; read to learn, not to copy) [V]

- **State:** `EvalInfo` gains two stacks, `UncaughtExceptions` and `ActiveExceptions`. Each entry holds the `CXXThrowExpr`, the `APValue*` of the heap object, a pointer `APValue` and the type.
  - `CurrentlyUnrollingException()` means `!UncaughtExceptions.empty() && !hasActiveDiagnostic()`.
- **Throw:**
  - `VisitCXXThrowExpr` calls `Info.createHeapAlloc(E, type, LV)`, which is the `new` heap with the throw as the allocation expression.
  - It then runs `EvaluateInPlace`, pushes onto `UncaughtExceptions` and returns `false`.
  - A bare `throw;` re-pushes the top of `ActiveExceptions`.
- **Propagation** reuses the failure path: `false` / `ESR_Failed`.
  - `noteSideEffect()` returns false while unrolling.
  - **`~ScopeRAII` calls `destroy(Info.CurrentlyUnrollingException())`**, so the scopes the failure path already unwinds run destructors instead of dropping them.
  - Uninitialized cleanup slots (call arguments) are skipped.
- **Try:**
  - The try block runs inside its own `BlockScopeRAII`.
  - If it returns `ESR_Failed` with a pending exception, the handlers are scanned with `isCompatibleHandler`.
  - On a match, the exception moves to `ActiveExceptions` and a temporary is created for the catch variable. By-value and by-reference catches are bound naively ("TODO handle conversions and copies properly").
  - After the handler, the heap object is destroyed and freed ("FIXME don't deallocate in rethrowing").
- **Uncaught:** `~EvalInfo` calls `CheckUnhandledExceptions()`. `DiagnoseUnhandledException` calls `what()` through `HandleFunctionCall` when the type has one (`TryAccessWhat`).
- The prototype mixes in unrelated features (`musttail`, `constexpr_print_str`, debug tools) and uses `std::stack`/`std::function`. It is a proof of concept, not a base to rebase.

## 2. clang-p2996 [V]

- `ExprConstant.cpp:5988-5990`: same try-block-only code as trunk. `CXXThrowExpr` is only in the ICE switch at `:17676`.
- `libcxx/include/meta`: no `exception` class. Metafunctions are `__metafunction(detail::__metafn_*, ...)` calls.
- Errors: `ExprConstantMeta.cpp` reports failures through `Diagnoser(Loc, diag::metafn_...)` (106 call sites). The 46 notes live in `clang/include/clang/Basic/DiagnosticMetafnKinds.td`, e.g. `metafn_expected_reflection_of`, `metafn_cannot_introspect_type`. The evaluation fails with a note, so the program is ill-formed and the error cannot be caught.
- Issue bloomberg/clang-p2996#356 "P3068R6 (exception throwing in constant evaluation) is not implemented" is open.
- **Consequence:** porting the fork's metafunctions gives exactly the "hard error" convention for free. Each `Diagnoser` call site is also where P3560 would throw, so its message text is the `what()` string.

## 3. GCC's implementation (from a read-only study; no code copied)

**Commits** [V]:

| Commit | Change | Lines |
|---|---|---|
| `baaee10123d` (2025-07-10, Jakub Jelinek) | P3068R5 core | compiler +1,636/−292 (`constexpr.cc` +1,513/−290, `call.cc` +50, `cp-tree.h` +29, `except.cc` +16, `decl.cc` +12); libstdc++ +171/−40; tests +1,999 (`g++.dg/cpp26/constexpr-eh{1..25}.C`) |
| `62c126db6b6` | P3378R2 | libstdc++ only, +1,265/−407; tests +345 |
| `2b6c8467fee` (2026-04-03) | P3842R2 | +121 |
| about 10 small commits | follow-ups (pointer-to-member catch, rethrow call caching, TARGET_EXPR temporaries, `-fno-exceptions` with reflection) | about +140 |

The P3842R2 commit makes `std::current_exception()`/`std::uncaught_exceptions()` **non-constexpr again**. It adds `__builtin_current_exception` and `__builtin_uncaught_exceptions`, which fold at compile time or become runtime calls during gimplification, and makes `nested_exception` non-constexpr again.

**Design** (line numbers refer to `gcc/cp/constexpr.cc` @ `7351b3ab6e7`) [V]:
- **Representation:**
  - GCC evaluates its own Itanium lowering of `throw` and `catch`.
  - `__cxa_allocate_exception`, `__cxa_throw`, `__cxa_begin_catch`, `__cxa_end_catch`, `__cxa_rethrow`, `__cxa_get_exception_ptr`, the `__cxa_bad_*` functions and `std::rethrow_exception` are constexpr builtins:
    - recognized by `cxx_cxa_builtin_fn_p` (1935-1970);
    - evaluated by `cxx_eval_cxa_builtin_fn` (2013-2500, about 490 lines).
  - The exception object is an artificial heap `VAR_DECL` (`char[n]`, re-typed on the cast to `T*`), the same scheme as constexpr `new`. It carries a reference count (`DECL_EXCEPTION_REFCOUNT`) for `exception_ptr` sharing.
  - Global state lives in `constexpr_global_ctx` (1197-1215): a stack of caught exceptions and an uncaught counter.
- **Propagation:**
  - The in-flight exception is a new kind of `*jump_target`, alongside break, continue and return; the test is `throws()` at 1484.
  - Statement lists stop on it (10306-10316). `cxx_eval_constant_expression` skips work while it is set (10797-10817).
  - A call that throws is not cached and hands the target to its caller (6070-6077).
  - The core commit's size is mostly this mechanical threading of `jump_target` through every eval function.
- **Handlers:**
  - `TRY_BLOCK` (11269-11303) takes the first `HANDLER` for which `handler_match_for_exception_type` (`call.cc:1739-1786`, about 48 lines) returns true.
  - The matcher implements [except.handle]/3: `...`; same type ignoring top-level cv; public unambiguous base; `nullptr_t` to pointer or pointer-to-member; pointer conversions limited to identity, qualification, function-pointer and derived-to-base.
- **Unwinding** has no separate unwinder. GCC's IL already contains EH-only cleanups (`CLEANUP_STMT` with `CLEANUP_EH_ONLY`, `CLEANUP_POINT_EXPR`, `TRY_CATCH_EXPR`, `TRY_FINALLY_EXPR`; 11305-11434), and the evaluator runs them when throwing.
  - Partially constructed objects are covered by the same front-end cleanups.
  - A cleanup that throws while an exception is in flight is reported as `std::terminate` ("destructor exited with an exception"; `merge_jump_target` at 10758).
- **Escaping the constant expression:**
  - `diagnose_uncaught_exception` (1830) prints "uncaught exception of type T; what(): '...'".
  - `exception_what_str` (1727-1801) checks whether the type derives from `std::exception`, evaluates a `what()` call and reads the string. Otherwise it prints the value.
  - A leaked exception object gets its own error.
- **noexcept:** `MUST_NOT_THROW_EXPR` (11348-11379) diagnoses `std::terminate`. Flags set in `except.cc` choose the note: noexcept function, destructor during unwinding, or handler copy.
- **Function-try-blocks:** no special code. The front end lowers them, and the implicit rethrow at the end of a constructor/destructor handler is an ordinary rethrow.
- **Reflection (P3560):**
  - `reflect.cc:1180` `throw_exception(loc, ctx, msg, from, ...)` is the single entry point, with about 90 call sites.
  - `get_meta_exception_object` (1114-1173) looks up `exception` in `std::meta`, builds a direct-init braced list `{string literal, from}`, and lets `finish_compound_literal` choose the constructor. `where` is left to its default argument.
  - `cxa_allocate_and_throw_exception` (`constexpr.cc:5395-5428`) evaluates the construction into a fresh heap decl and sets it as `*jump_target`.
  - Inside a template the result is "not constant". With `-fno-exceptions` it is an error "should throw std::meta::exception; what(): …".
- **libstdc++ `<meta>:92-141`:**
  - `class exception : public std::exception` holds `string`, `u8string`, `info` and `source_location`.
  - Consteval constructors take `(u8string_view | string_view, info, source_location where = current())`.
  - `what()` is constexpr; `u8what()`, `from()` and `where()` are consteval.
  - The libstdc++ P3378 parts and `exception_ptr` turn on only when `__cpp_constexpr_exceptions >= 202411L` and `__has_builtin(__builtin_eh_ptr_adjust_ref)` / `__builtin_current_exception` are available (`libsupc++/exception_ptr.h:121,246,263,349`). If Clang defines the macro, it must also provide those builtins, or libstdc++ 16 will not compile in constant evaluation [V for the gating, U for the consequence].

**Takeaway:** GCC's design fits GCC because its IL already says where EH-only cleanups run. Clang computes that only in CodeGen (`EHScopeStack`). Each Clang evaluator therefore has to re-derive which subobjects and temporaries to destroy on the exceptional path. That is the main source of risk in §6.

## 4. Design for Clang

### 4.1 Common pieces (shared by both evaluators)

- **Handler matching**, one function in `clang/lib/AST`, for example `bool handlerMatches(ASTContext&, QualType Handler, QualType Thrown, unsigned &BaseOffsetOrPath)`. It implements [except.handle]/3: `...`, same type ignoring cv and references, public unambiguous base (`CXXBasePaths`), `nullptr_t`, and pointer/pointer-to-member conversions (qualification, function pointer, derived-to-base).
  - #189410 has one in `ByteCode/Exceptions.cpp` (`ExceptionTableEntry::canCatch`, about 110 lines) [V].
  - Hoisting it to the AST lets the classic evaluator share it. That is a natural upstream request.
  - About 150 lines with tests [U].
- **Escape diagnostic:** "uncaught exception of type T: 'what()'".
  - When T derives from `std::exception`, call `what()` in a nested evaluation and read the string.
  - Otherwise print the APValue (#189410 prints the value, with "FIXME: Call what() instead(?)" in its test).
  - The diagnostic text should match GCC's closely enough that our GCC tests' `dg-error "uncaught exception of type 'std::meta::exception'; 'what..': '…'"` map onto lit `expected-error`/`expected-note` patterns with no semantic rewrite. 15 of our test files depend on this text (§5.3).
- **Language gate and feature macro:** gate on `CPlusPlus26 && CXXExceptions` (as #189410 does) and define `__cpp_constexpr_exceptions 202411L` only when **both** evaluators support catch. Until then, keep the macro undefined so libstdc++ 16 and libc++ stay on their non-constexpr paths.
- **Not needed after P3842R2:** `std::current_exception`/`std::uncaught_exceptions` in constant evaluation. If libstdc++ compatibility matters, add `__builtin_current_exception`/`__builtin_uncaught_exceptions`/`__builtin_eh_ptr_adjust_ref` later. Our code uses none of them.
- **Kept by P3068:** `exception_ptr`, `make_exception_ptr` and `rethrow_exception`. That is library work plus one refcount builtin, and low priority for us.

### 4.2 Classic evaluator (`ExprConstant.cpp`)

**Representing the in-flight exception.**
- Add a `DynAllocKind::Exception` heap allocation (`DynAlloc`, `ExprConstant.cpp:728`), created with `createHeapAlloc` (`:1921`) and the `CXXThrowExpr` as allocation expression. Constexpr `new` already gives the object an lvalue base, a lifetime and leak checking (`CheckMemoryLeaks`, `:2652`).
- Hold `EvalInfo::Pending` (the base, its type and the throw expression), plus a small vector of caught exceptions (the handler stack, needed for `throw;`), plus `UncaughtCount`.
- Speculative and nested evaluations (`SpeculativeEvaluationRAII`, `FoldConstant`, the `__builtin_constant_p` path) must save and restore that state, as Hana's `backupExceptionStatus` does.

**Propagation through expressions.**
- Expression visitors return `bool`, so an `ESR_Throw` cannot reach them. The only practical carrier is "`false` plus a pending exception". This is GCC's `jump_target` without threading a parameter through every function, which is where GCC spent most of its 1,500 lines.
- What makes that safe: `false` already means "stop now" in real evaluations. `State::keepEvaluatingAfterFailure()` (`ByteCode/State.cpp:209-222`) and `keepEvaluatingAfterSideEffect()` (`:224-238`) only continue in potential-constant-expression and UB-checking modes. They are the two choke points, and both must return false while an exception is pending.
- About 33 `noteFailure()` sites in `ExprConstant.cpp` [V, grep] go through those choke points and need no change.
- Remaining audit: sites that turn `false` into a different diagnostic or retry. Examples are `EvaluateAsRValue` fallbacks, `tryEvaluate*`, the `checkingPotentialConstantExpression` paths, and `CheckConstantExpression` after failure. Expect 20–40 sites [U].
- **Rule:** while an exception is pending, no new diagnostic may be emitted and `hasActiveDiagnostic()` must stay false. The exception is not a failure until it escapes.

**Statements: should there be an `ESR_Throw`?**
- Yes, at statement level, as a readability aid.
- `EvaluateStmt` returns `ESR_Thrown` whenever an expression fails while `Pending` is set. A `CompoundStmt` already skips `Scope.destroy()` on `ESR_Failed` (`:6212`, `if (ESR != ESR_Failed && !Scope.destroy())`). With `ESR_Thrown`, the condition becomes "destroy with destructors, then propagate `ESR_Thrown`".
- `ESR_Thrown` is not enough by itself: unwinding must also run the cleanups of every enclosing full-expression and call that is exiting through `false`.

**How cleanups run today.**
- For `return` (`:6187-6201`), a `FullExpressionRAII` is destroyed explicitly with destructors (`Scope.destroy()`), and `ESR_Returned` goes up. Every enclosing `BlockScopeRAII` calls `destroy()` on the normal path.
- On failure, `~ScopeRAII` calls `destroy(false)` (`:1208-1210`): cleanups are dropped without running destructors.
- Hana's key trick: run destructors in `~ScopeRAII` when an exception is pending, i.e. `destroy(/*RunDestructors=*/Pending)`. It covers the block, full-expression and call scopes (`BlockScopeRAII`/`FullExpressionRAII`/`CallScopeRAII`, `:1244-1246`) with one change. Destructors that run there use the `Cleanup::endLifetime` path as on `return`.
- **New: partially constructed objects.**
  - `HandleConstructorCall` (`:7373` onwards) returns on the first failing base or member initializer (`:7408`, `:7567-7578`) with no record of what is already built [V].
  - On the exceptional path, the already-initialized bases and members must be destroyed in reverse order. This rule ([except.ctor]) lives only in CodeGen today (`CGClass.cpp` EH cleanups).
  - The same applies to array element initialization (`ArrayInitLoopExpr`, `InitListExpr` for arrays: destroy elements `0..i-1`) and to aggregate initialization.
  - In a `new`-expression whose initializer throws, the allocation must be freed (erase from `HeapAllocs`).
  - **This is the largest correctness risk.** It touches about 6 places and about 200 lines [U].

**Try/catch.**
- In `EvaluateStmt` for `CXXTryStmt`, evaluate the try block in a `BlockScopeRAII`. On `ESR_Thrown`, finish unwinding that scope, then scan `handlers()` with the shared matcher.
- On a match:
  - mark the exception caught (`Pending` → handler stack; `UncaughtCount--`);
  - bind the `CXXCatchStmt::getExceptionDecl()`:
    - a reference becomes an lvalue to the heap object, adjusted to the base subobject;
    - a by-value catch copy-initializes from it. A copy constructor that throws there is `terminate`;
    - a pointer catch converts the pointer;
  - evaluate the handler in its own scope;
  - at the end, destroy and free the exception object, unless it was rethrown;
  - pop the handler stack.
- If no handler matches, return `ESR_Thrown`.

**Other cases.**
- **Rethrow `throw;`:** re-pend the innermost caught exception. With no caught exception, diagnose "rethrow with no active exception".
- **Function-try-blocks** (the body is a `CXXTryStmt`):
  - For constructors, member-initializer exceptions must also be caught. Hence the base and member initialization loop has to run inside the try. The handler must see the members already destroyed.
  - For constructors and destructors, reaching the end of the handler rethrows implicitly.
  - For ordinary functions, flowing off the end of the handler is like flowing off the end of the function.
  - About 60 lines [U]. #189410 handles these in ByteCode (`compileConstructor`/`compileDestructor`, tests `ThrowingCtorInitializers`, `ThrowingDtors`) [V].
- **noexcept violation:** when `HandleFunctionCall` returns with `Pending` and the callee's prototype cannot throw, report "uncaught exception in noexcept function", i.e. `std::terminate`. That covers implicit noexcept destructors too.
- **Throw while unwinding:** a destructor that throws while an exception is pending is also `terminate`; #189410 has a note for it.
- **Escape:**
  - The top-level evaluation entry points (`EvaluateAsConstantExpr`, `EvaluateAsInitializer`, the `ConstantExpr` paths, `CheckConstantExpression` callers) diagnose a pending exception before the generic note.
  - In `checkingPotentialConstantExpression` mode, a throw makes the result "maybe", as any other failure does.
  - Concept satisfaction: Hana made an exception in a constraint act as a substitution failure (`SemaConcept.cpp` +61). Check what P3068 says before copying that [U].
- **Templates and dependent code:** unchanged. A throw in a value-dependent context is never evaluated.

### 4.3 ByteCode (`clang/lib/AST/ByteCode/`)

**Trunk today** [V]: `visitCXXTryStmt` exists but only visits the try block (`Compiler.cpp:7611`). Destructors on scope exit are emitted at compile time:
- `LocalScope::destroyLocals` (`:135-160`) emits `Destroy` ops;
- `visitReturnStmt` (`:7020`) calls `emitCleanup()` (`:8817`), which walks the `VarScope` chain.
There is no runtime unwinder.

**#189410 design** [V, from the diff]:
- **Representation:** `InterpState::ThrownValue` (`ThrowValue`) is a single slot holding type, `Block*`, location, `PrimType`, base-cast offset, and `Caught`/`Active` flags.
  - `AllocException` allocates a dynamic block. The operand is initialized into it.
  - `SaveException` records it, and diagnoses "throw while another exception is already active" if the previous one is not caught.
- **Exception tables (JVM style):** each `Function` carries `ExceptionTableEntry{CodeStart, CodeEnd, Target, CatchType}`. `ThrowTrap` records the stack height at try entry.
- **Throwing:**
  - `Throw` and `Catch` call `catchException`. It looks up a handler for the current PC.
    - If there is one, it trims the operand stack to the trap height, computes a base offset with `collectBaseOffset`, and jumps.
    - If there is none, it jumps to an `AfterRet` op at the end of the function. If the function is `noexcept`, it diagnoses "uncaught exception in noexcept function".
  - At the bottom frame it diagnoses "uncaught exception of type T: 'value'".
- **Unwinding locals:** after every call to a function that can throw, the compiler emits `HasException` / `JumpFalse` / *inline destroy code for every scope up to the nearest Try scope* / `Catch` (`emitCallCatchEpilog`). Same for throwing constructors and destructors.
  - This is compile-time unwinding, so destructors run with exactly the same machinery as `return`. The cost is code size at each call site that can throw.
- **Catch scope:** `CatchExceptionScope` destroys the exception object when the handler scope ends (`DestroyException`).
- **Rethrow:** `ReThrow`. Function-try-blocks for constructors and destructors are compiled specially.
- **New opcodes:** `AfterRet`, `Throw`, `ReThrow`, `SaveException`, `GetExceptionValue` (typed), `GetPtrExceptionValue`, `AllocException`, `ThrowTrap`, `DestroyException`, `Catch`, `HasException`.

**Gaps in #189410 for our needs:**
- `what()` in the uncaught diagnostic (FIXME in its test).
- One `ThrownValue` slot. A caught exception is overwritten by a new throw inside the handler, so `throw;` after a nested try/catch inside a handler would rethrow the wrong object [U, inferred from `SaveException`].
- No partially-constructed-member destruction test (only `ThrowInCtor` and `ThrowingCtorInitializers` with function-try-blocks) [V for the test list, U for behaviour].
- No metafunction throw.
- No `exception_ptr`.
- Statement expressions are `Unsupported`.

**Recommendation for ByteCode:** take #189410 into our tree (it is LLVM-licensed upstream work by the maintainer; keep authorship) and add only what we need: `what()`, the metafunction throw hook, and a handler stack.

## 5. `std::meta::exception` (P3560) and what the compiler must provide

### 5.1 Library side (our `<meta>` resource header, R4)

`class exception : public std::exception` with:
- members: `u8string`, `string`, `info from`, `source_location where`;
- consteval constructors from `(u8string_view, info, source_location = current())` and `(string_view, info, source_location = current())`;
- constexpr `what()`; consteval `u8what()`, `from()`, `where()`.

This needs **constexpr `std::exception`** (constructor, virtual destructor, `what()`) from the standard library in use:
- **libc++ trunk:** not constexpr, defined in the dylib (§1.1). Minimal patch, the approach of Hana's `exception.h`: under C++26, define `exception()`, `~exception()` and `what()` as constexpr inline in the header. The dylib still builds its out-of-line copies in older modes. The vtable key function moves, which is the ABI question behind #111868. Our patch would be about 50 lines and 0.5 day; upstream acceptance is the libc++ maintainers' call.
- **libstdc++ 16:** constexpr `std::exception` only when the compiler defines `__cpp_constexpr_exceptions`.
- **Fallback if neither is ready:** make `std::meta::exception` a standalone class in our header (not derived from `std::exception`). Catching it as `std::exception` would then not work. Our library has two `catch (const std::exception &e)` sites, in runtime/native code only (`support/token_injection.hpp`, `metalib/.../token_injection_native.hpp`) [V].

### 5.2 Compiler side: metafunction builtins that throw

A failing builtin must allocate a `std::meta::exception`, run its constructor with the message, the `from` reflection and a source location, and make it the pending exception, in both evaluators.

**Recommended mechanism: a library hook function, not compiler-built construction.**
- `<meta>` declares one non-template helper:
  `[[clang::meta_exception_thrower]] consteval void __throw_meta_exception(const char8_t *msg, size_t len, info from, source_location where) { throw exception(u8string_view(msg, len), from, where); }`
  (the attribute name is illustrative).
- The builtin "calls" the helper as an ordinary constexpr function call: `HandleFunctionCall` in classic, `Call` in ByteCode. The throw then happens in normal code with the machinery of §4.
- The message is a synthesized `char8_t` string literal, as fork metafunctions already create string results.
- `where` is the location of the metafunction call: build the `source_location::__impl` object the way `SourceLocExpr`/`__builtin_source_location` does. This is AST-level (`UnnamedGlobalConstantDecl`); no Sema is involved.

**Sema service needed (H5).**
- Only a one-time lookup: find the helper (or `std::meta::exception`) and cache its `FunctionDecl*` in `ASTContext`.
- Precedents: Sema already does this for `std::source_location::__impl` (for `__builtin_source_location`) and for the comparison-category types cached in `ASTContext`.
- Do it when the first `__builtin_meta_*` call is checked in Sema, or when the attribute is seen.
- Because the helper is a non-template inline consteval function defined in the header, the constexpr specializations it uses (the `u8string` constructor and the like) are instantiated when its body is parsed. **No overload resolution or instantiation is needed at evaluation time** [U, reasoning from how Sema eagerly instantiates constexpr callees].

**Edge cases.**
- Without the helper (`<meta>` not included, or a user `<meta>` without it), fall back to today's hard `metafn_*` note.
- With `-fno-exceptions`, emit the note with the message, as GCC does ("should throw std::meta::exception; what(): …").
- Inside a template or a value-dependent context, nothing is evaluated.

**Alternative:** construct the object in the evaluator. Sema would pre-build a `CXXConstructExpr` template with `OpaqueValueExpr` arguments and store it in `ASTContext`; the evaluator would bind the arguments. That works too, but is more code in both evaluators. The hook makes a P3560 error just a function call.

**Per-metafunction work.** Every fork `Diagnoser(...)` site becomes `throwMetaException(Info, Loc, msg, from)`. That is mechanical at about 106 sites, but each site needs a message and a `from` reflection. Keep the `metafn_*` text as the message. Do this as part of porting R3 rather than as a separate pass.

### 5.3 What our tests need [V, grep over the GCC fork's tests]

- **Catching in constant evaluation (needs Stage B):** 10 test files.
  - `token-injection/`: `macro-expr-pack-args`, `macro-query-source-text`, `wire-compile-time` (uses `e.what()`), `token-bound-elements`, `immediate-neg` (`catch (...)`), `token-queries-neg`, `meta-invoke-neg` (also `catch (int)`), `source-text-of`;
  - `decorators/`: `declaration-tokens`, `set-initializer`.
  - The try/catch in `decorators/set-body-replace.C` and `set-body-ctor.C` is inside injected runtime function bodies and needs only codegen.
- **Uncaught-exception diagnostics (Stage A is enough):** 15 test files with `dg-error "uncaught exception…"`, most matching the `what()` text:
  - `token-injection/`: `macro-error`, `macro-expr-template-id-stream-neg`, `macro-expansion-context`, `receiver-neg-forms`, `macro-expr-exit-tuple-index`, `meta-invoke-neg`, `source-text-of`, `macro-expr-neg-use`, `macro-exception-chain`, `token-queries-neg`;
  - `decorators/`: `neg-templates`, `neg-templates-remove`;
  - and others.
- **GCC `g++.dg/reflect`** (666 files, part of the milestone's test set): 44 catch, 14 "uncaught exception".
- **Library:**
  - The probing catches in metalib `handle.hpp` (`type_if_any`, `attempt`, `being_defined`, and others) and `support/token_injection.hpp` are already behind `METALIB_HAS_META_EXCEPTION`, which is 0 on Clang. On Clang they currently degrade: no type in messages, and "being defined" probes answer no.
  - The unconditional try/catch sites, which turn into hard errors if the metafunction fails, are:
    - `support/derive.hpp:40-46` (around `annotations_of`/`type_of`);
    - `examples/mixin/mixin.hpp` (2);
    - one `catch (std::meta::exception const &)` in `support/token_injection.hpp`.
  - metalib's own tests catch `meta_exception`/`parse_error` at run time.

## 6. Size, risks, staging

### 6.1 Size

| Part | Lines (non-test) | Test lines | Agent-days | Evidence |
|---|---:|---:|---:|---|
| Shared handler matcher plus escape diagnostic with `what()` | 250–300 | 200 | 0.5–1 | #189410 `canCatch` about 110 lines; GCC `exception_what_str` and diagnostics about 160 |
| Classic: pending state, choke points, `~ScopeRAII` unwinding, `ESR_Thrown` in statements, throw and rethrow, try/catch and binding, noexcept/terminate, escape | 700–900 | 1,000+ (reuse #189410's test) | 3–4 | Hana +810/−58 in `ExprConstant.cpp` for a less complete version |
| Classic: partially constructed objects, arrays, `new` cleanup, function-try-blocks | 200–300 | 300 | 1–1.5 | new; CodeGen's EH cleanups as the specification |
| ByteCode: adopt #189410, rebase, review fixes | 1,066 (theirs) | 2,181 (theirs) | 1–1.5 | PR diff |
| ByteCode: our additions (`what()`, handler stack, partial construction, metafunction throw) | 200–400 | 300 | 1–1.5 | — |
| ByteCode from scratch, if #189410 stalls or diverges | 1,200–1,500 | 2,000 | 4–5 | — |
| P3560: helper hook, `ASTContext` cache, Sema lookup, throw call from builtins (both evaluators), `<meta>` class | 250–350 | 200 | 1 | GCC `reflect.cc` 1114-1180 about 120 lines |
| libc++ minimal P3378 (`exception`, `bad_exception`, `bad_alloc`) | about 50 | 50 | 0.5 | Hana `exception.h` +20/−6 |
| libc++ full P3378 (`logic_error`/`runtime_error` family with constexpr string storage, `__throw_*`, `bad_cast`, `bad_optional_access`, …) plus `exception_ptr` | 450–600 | 300 | 1.5–2 | Hana's libc++ about +450; libstdc++ +1,265 |
| `__cpp_constexpr_exceptions`, `cxx_status`, release notes | 20 | — | — | — |
| **Total, both evaluators, minimal libc++** | **about 1,700–2,300 ours + 1,066 adopted** | | **8–12** | plan said 5–8 |

GCC needed about 1,900 compiler lines. Clang needs two evaluators and must derive its own EH cleanups, but avoids threading `jump_target` everywhere by using "false plus pending state". So a similar size per evaluator is consistent [U].

### 6.2 Risks

1. **EH-only cleanups are not in Clang's AST.**
   - Partially constructed objects, arrays, aggregates, `new` with a throwing initializer, lifetime-extended temporaries and function-try-block member destruction all have to be re-derived in each evaluator.
   - Bugs here are leaks ("allocation not deleted"), double destruction, or destructors that do not run.
   - GCC needed follow-up fixes in the same area (TARGET_EXPR temporaries, PR124145/PR124755).
2. **Reusing the failure path.**
   - Any place that turns `false` into "try something else" or emits a diagnostic would swallow or misreport an exception: speculative evaluation, folding fallbacks, `__builtin_constant_p`, `checkingPotentialConstantExpression`, `EvaluateForOverflow`.
   - Mitigation: the two choke points, a "no diagnostic while pending" assertion, and an audit list. Expect a long tail of crashes caught by asserts [U].
3. **Upstream overlap on two fronts.**
   - Sirraide's classic patch is unpublished, so its design is unknown. #189410's design may change in review.
   - Ours will likely be replaced. Mitigation: per-paper commits, the same diagnostics text as #189410, and the shared matcher in the AST so that rebasing onto upstream later is mostly deleting our version.
4. **libc++ ABI for constexpr `std::exception`.** The key function and dylib symbols (#111868) could keep upstream libc++ from taking a simple patch. Mitigation: carry our patch, or use the standalone-class fallback (§5.1).
5. **libstdc++ interaction.** Defining `__cpp_constexpr_exceptions` switches libstdc++ 16 to code that needs `__builtin_eh_ptr_adjust_ref` and `__builtin_current_exception`. Keep the macro off until those builtins exist, or until we decide libstdc++ is unsupported.
6. **Performance.**
   - ByteCode's per-call `HasException` check and inline cleanup code grow code size for every call that can throw in C++26 with exceptions on. Measure on our heavy consteval workloads (spike S4).
   - Classic cost is negligible on the non-throwing path [U].
7. **Concepts and SFINAE semantics** of an exception escaping a constraint or a template argument. Small and specification-driven; check before shipping.

### 6.3 Staged plan

- **Stage A, "throw and report"**, both evaluators, 1.5–2 agent-days.
  - `CXXThrowExpr` allocates and initializes the object, then stops the evaluation with the escape diagnostic (`what()` via a nested evaluation, else the value).
  - Metafunction builtins throw through the `<meta>` helper, so they diagnose identically.
  - No catch: `CXXTryStmt` keeps evaluating only the try block, so any throw escapes.
  - Covers the 15 "uncaught exception" negative tests and all library throw paths.
  - This **is** the temporary convention of §8.3. It is stronger than "hard errors" because the message carries `what()`, as on GCC.
- **Stage B, classic catch and unwinding**, 3–4 agent-days.
  - Pending state, `ESR_Thrown`, `~ScopeRAII` unwinding, handlers, rethrow, noexcept/terminate, function-try-blocks, partial construction.
  - Turn on `METALIB_HAS_META_EXCEPTION` for our Clang (the `__clang__` default becomes `__cpp_constexpr_exceptions`-or-our-macro).
  - Unblocks the 10 catching tests and the library's probing catches.
- **Stage C, ByteCode catch**, 2–3 agent-days. Adopt #189410, then add `what()`, the handler stack, partial construction and the metafunction hook.
- **Stage D, libraries**, 1–2 agent-days. Full P3378 in libc++ (or as needed), `exception_ptr`, the feature macros, and optionally the libstdc++ builtins.

**If R10 slips past C26-c, the convention is Stage A.**
- It blocks the 10 catching tests, the 44 catching GCC `reflect` tests, and the unconditional catches in `support/derive.hpp` and `examples/mixin`.
- metalib/support keep working with `METALIB_HAS_META_EXCEPTION=0`, with the degraded probes noted in §5.3.
- Stage A alone already provides the `what()` text, and with it the decorator and macro negative tests.

### 6.4 Is bytecode-only first attractive?

- **For:**
  - #189410 is written, tested (135 `static_assert`s) and by the ByteCode maintainer, so the ByteCode half is about 2–3 agent-days instead of 4–5.
  - ByteCode's compile-time unwinding reuses the `return` cleanup machinery, so it is less fragile than reusing the classic failure path.
  - If spike S4 makes T bytecode-first (D3), the exception work lines up with it.
- **Against:**
  - Trunk's default evaluator is classic. Upstream writes reflection builtins in both evaluators (`is_type`).
  - A bytecode-only R10 would force `-fexperimental-new-constant-interpreter` on every catching test and on our library, contrary to D3's "both for R".
  - #189410 is not merged, its review is slow (open 8 months), and it does not yet cover our needs (`what()`, the metafunction hook).
- **Verdict:**
  - Keep Stage A in both evaluators: it is cheap and shared.
  - Then do whichever catch implementation is cheaper first. That means ByteCode (adopt #189410) first **only if** S4 picks bytecode-first for T. Otherwise classic first as planned, with ByteCode immediately after, since its cost is low once #189410 is adopted.
  - Either way, watch #189410 and Sirraide's classic patch weekly and switch to upstream's version when one lands.
