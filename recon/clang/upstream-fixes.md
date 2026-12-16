# Defects of upstream Clang/LLVM found in this work

Fixes in the fork that are not part of token injection: they repair behavior of Clang or LLVM itself and can be
proposed upstream independently. Kept so that they are easy to find when merging.

Each entry: what is wrong upstream, how it shows, the fork commit, the test, the state.

This list was started on 2026-12-06 from the reports of that week and completed the same day by going through
`git log 300a2bcecfda..ti/main` for commits that touch `llvm/lib`, `clang/lib/Serialization`,
`clang/lib/AST/*Mangle*`, `ExprConstant.cpp`, `clang/lib/AST/ByteCode`, `clang/lib/CodeGen`, `clang/lib/Lex`,
`clang/lib/Frontend`, the driver and `clang-tools-extra` without depending on token injection or reflection.
Whoever fixes such a defect adds the entry in the same change.

## Fixed in the fork

### 1. Crash recovery takes a C++ exception for a crash (Windows, mingw)

- **Upstream behavior.** On Windows the vectored exception handler of `CrashRecoveryContext` sees every SEH
  exception before the frames that would catch it, and treats any code it does not know as a crash. The codes
  of C++ exceptions thrown by mingw runtimes (libunwind/libgcc: `0x20474343`, `0x21474343`, `0x22474343`) and by
  MSVC (`0xE06D7363`) are not let through.
- **How it shows.** Code that runs inside the compiler process and throws and catches a C++ exception (here:
  native compile-time code in a loaded DLL) is reported as a compiler crash. Upstream never loads such code,
  so it does not meet the problem.
- **Fix.** `llvm/lib/Support/CrashRecoveryContext.cpp`: return `EXCEPTION_CONTINUE_SEARCH` for these codes.
  An exception nobody catches still reaches the unhandled-exception filter.
- **Commit.** 299c29c51f8c (landed by 76b5423152aa, tag ti-t127). Ten lines; independent of token injection.
- **Test.** Through the native-call tests on Windows (`native/call.cpp`, `native/exceptions.cpp`); no
  stand-alone LLVM unit test yet. An upstream patch would need one.

### 2. Microsoft ABI: the copy constructor of an exception object is not stored in module and PCH files

- **Upstream behavior.** Under the Microsoft C++ ABI, Sema records for a thrown class type which copy
  constructor copies the exception object. This table is not serialized into `.pcm`/`.pch` files. Known
  upstream as llvm-project issue 53486.
- **How it shows.** Code generated from a module file gives the type a CatchableType without a copy
  constructor. `std::current_exception()` / rethrow then copy the object bitwise; for `std::runtime_error`
  the message is freed twice: heap corruption `0xC0000374` in `__std_exception_destroy`.
- **Fix.** A new AST record `EXCEPTION_COPY_CONSTRUCTORS` (pairs of class and copy constructor): the writer
  emits the table (`ASTContext::forEachCopyConstructorForExceptionObject`), the reader enters it again in
  `UpdateSema`, so also for a module imported in the middle of a TU.
- **Commit.** 480f6f2c08a2 and 67d382889ae8 (no C++ ABI object in C) on branch `spec-native`; landed with N1
  (native code for the MSVC ABI), see the land message. Checked: lit `Modules`, `PCH`, `TokenInjection`,
  `CodeGenCXX/microsoft-abi-*` exception tests (no new failures); on Windows `native/exceptions.cpp` with native
  code built for the MSVC ABI.
- **Test.** `TokenInjection/msvc/exception-copy-ctor.cpp` (module and PCH; uses no token injection; an
  upstream patch would move it to `Modules/` or `CodeGenCXX/`).

Entries 3-8 are bytecode-interpreter defects. Upstream, the bytecode interpreter runs only with
`-fexperimental-new-constant-interpreter`; the fork evaluates with it, so it met them first. Where the commit
says so, the classic evaluator was seen to behave correctly. Entries 3-7 have a stand-alone test under
`clang/test/AST/ByteCode/` that uses neither token injection nor reflection.

### 3. Bytecode: a mutable pointer to const is read as a constant (miscompile)

- **Upstream behavior.** `CheckConstant` lets any variable of pointer-to-const type be read in a constant
  evaluation, although only the pointer itself being constant makes it usable.
- **How it shows.** A mutable `const int *p = nullptr;` (global, static or thread_local) is folded to its
  initializer: `if (!p)` becomes `if (true)` in CodeGen, even at -O0.
- **Fix.** `clang/lib/AST/ByteCode/Interp.cpp`: drop the pointer case; keep the reference case, as
  `VarDecl::mightBeUsableInConstantExpressions`.
- **Commit.** 0c3071160543 (tag ti-t042). **Test.** `AST/ByteCode/mutable-pointer-to-const.cpp`,
  `mutable-pointer-to-const-no-fold.cpp`.

### 4. Bytecode: re-creating a trivially destructible object over live storage asserts

- **Upstream behavior.** `Init`/`InitPop`/`InitElem`/`InitElemPop` placement-new the value over the storage
  even when it still holds a live value; a `Pointer` is then constructed over itself.
- **How it shows.** Assertion `!hasPointer(P)` in `Block::addPointer` (libstdc++ `views::cache_latest`,
  `std::construct_at` after `__non_propagating_cache::_M_reset`).
- **Fix.** `clang/lib/AST/ByteCode/Interp.h`: one helper `initPrimitive` assigns over initialized storage.
- **Commit.** 6b7b837a6e71 (tag ti-t020). **Test.** `AST/ByteCode/reinit-pointer.cpp`.

### 5. Bytecode: an object under construction limits the dynamic type of unrelated objects

- **Upstream behavior.** `getDynamicDecl` applies the innermost object under construction to every virtual
  call, also on an unrelated object.
- **How it shows.** Wrong dispatch, and the assertion `depth(TypePtr) >= depth(InitPtr)`, for a virtual call on
  another object from a base-subobject constructor or a default member initializer.
- **Fix.** `clang/lib/AST/ByteCode/Interp.cpp`: only the innermost construction of the same object counts, as
  `dynamic_cast` already does.
- **Commit.** 3bfbc8721204 (tag ti-t017). **Test.** `AST/ByteCode/virtual-call-construction.cpp`.

### 6. Bytecode: temporaries of a not-evaluated operand of `&&`, `||` and `?:` are destroyed

- **Upstream behavior.** Temporaries of the right operand of `&&`/`||` are destroyed even when the operand was
  not evaluated; the arms of `?:` are only right when the temporary is registered in the scope current at the
  operator.
- **How it shows.** Destructors run on objects never constructed; the evaluation fails or gives wrong values.
- **Fix.** `clang/lib/AST/ByteCode/Compiler.cpp`/`.h`: `ConditionalEvaluationScope` and
  `VariableScope::addForScopeKind`.
- **Commit.** 9fbaa04136ac (tag ti-t015). **Test.** `AST/ByteCode/conditional-temporaries.cpp`.

### 7. Bytecode: an aggregate member is not alive while its own initializers run

- **Upstream behavior.** A member initialized from a nested init list starts its lifetime only at the end of
  the aggregate initialization (`FinishInit`).
- **How it shows.** Placement new into one of its subobjects (`std::construct_at` into the SSO buffer of a
  `std::string` member, e.g. `shape s{"box", {7, "seven"}}`) fails with "construction of subobject of object
  outside its lifetime".
- **Fix.** `clang/lib/AST/ByteCode/Interp.h`: start the lifetime at `StartInit`.
- **Commit.** a74f45fcffc0 (tag ti-t049). **Test.** `AST/ByteCode/nested-aggregate-lifetime.cpp`.
- Not the same as entry 11, which is in the classic evaluator.

### 8. Bytecode: a static data member named through an object, whose value is in a PCH, does not evaluate

- **Upstream behavior.** In `clang/lib/AST/ByteCode/Compiler.cpp` (`VisitMemberExpr`) a static data member named
  through an object (`s.npos`) fails when no global exists for it yet, because its value comes from an AST file.
- **How it shows.** With plain `-include-pch`, and in clangd (its preamble is a PCH): `std::format` in C++26 mode
  gives a false error. This was "found, not fixed" item 3 of the first version of this list.
- **Fix.** One statement in `VisitMemberExpr`: `return false` becomes `return this->visitDeclRef(VD, E)`.
- **Commit.** 41a06e29b4b4 (landed by 8bf30f0e7cab, tag ti-t135). **Test.**
  `TokenInjection/infra/pch-static-member.cpp`. It lives under TokenInjection but uses no token injection; an
  upstream patch would move it to `PCH/`.

### 9. A constant variable named by a discarded-value expression is treated as odr-used

- **Upstream behavior.** [basic.def.odr]p5 (CWG712): a variable named by a discarded-value expression without
  lvalue-to-rvalue conversion is not odr-used. Clang treats `r;`, `(void)r;`, `(r, 0);`, `s.m;` as odr-uses.
  `rebuildPotentialResultsAsNonOdrUsed` already had an unused `NOUR_Discarded` case.
- **How it shows.** A constexpr local named that way in a lambda without capture-default, or in a consteval
  block, is rejected ("cannot be implicitly captured"). GCC accepts (g++.dg/reflect/expr10.C).
- **Fix.** `Sema::CheckDiscardedValueOperand` (Sema.h, SemaExpr.cpp, SemaExprCXX.cpp); CodeGen `CGExpr.cpp`
  emits a `NOUR_Discarded` reference like a `NOUR_Constant` one. Not a bytecode fix.
- **Commit.** a7aada61c927 (tag ti-t030). **Test.** `CXX/basic/basic.def.odr/p5-discarded.cpp`,
  `CodeGenCXX/lambda-discarded-constant.cpp`; `CXX/drs/cwg7xx.cpp` (the cwg712 FIXME expectations removed, status
  "24", row in `cxx_dr_status.html` updated; cfe8defdad11).

### 10. Fixes to the cherry-picked upstream PR llvm/llvm-project#189410 (bytecode exceptions)

The fork cherry-picked the open upstream PR #189410 (compile-time exceptions in the bytecode interpreter;
976d6e69f9b5, 3b73e4b93094, f7faa372ae76). These fixes are to that PR's code, not to trunk; they belong
to the PR's review.

- d86dd8e7ca95 (branch `spec-native`, landed with N1): the PR asks `FunctionProtoType::canThrow()` of
  functions whose exception specification is still unresolved; the interpreter has no Sema to resolve it, so
  it asserts ("should not call this with unresolved exception specs"). Seen in code generated from a module
  file: a destructor chosen among constrained destructors (`std::expected<double, std::string>` with the
  Microsoft STL). Now an unresolved specification may throw (`interp::Function::mayThrow`). Test
  `AST/ByteCode/unresolved-exception-spec-module.cppm`.

- a0562a9465b8 (landed by 138ceddb421a): an uncaught exception is reported with the call stack of the throw: the "in call to" notes of
  the frames the exception left, captured when it was thrown (`ThrowValue::CallStack`, `State::captureCallStack`),
  as other evaluation failures have. Tests: the `AST/ByteCode/exceptions*.cpp` expectations,
  `TokenInjection/spec/exception-chain.cpp`.

- 60f29280bc04 (tag ti-t049): a by-value class parameter is registered in the call scope only after its
  initializer, so an exception while building the argument does not destroy a parameter never constructed.
  Test `AST/ByteCode/exceptions-call-args.cpp`.
- 00ff6b5026af (tag ti-t015): an exception is attributed to the frame it propagates through, so a destructor
  that calls a function while a frame unwinds does not report "uncaught exception in noexcept function".
  Test `AST/ByteCode/exceptions-unwind-calls.cpp`.

### 12. Bytecode: the value of a primitive array has no array filler

- **Upstream behavior.** `Pointer::toRValue` (`clang/lib/AST/ByteCode/Pointer.cpp`) turns an array into an
  `APValue` with every element explicit. The classic evaluator keeps the elements not written as the array
  filler.
- **How it shows.** clangd hover on `{1}` initializing `int a[10]` shows `{1, 0, ...}` instead of `{1}`
  (ClangdTests `Hover.Structured`); `-ast-dump` shows ten elements instead of one and a filler. Upstream meets
  it only with `-fexperimental-new-constant-interpreter`.
- **Fix.** Trailing zeros of a primitive array become the filler.
- **Commit.** a0562a9465b8 (landed by 138ceddb421a). **Test.** `AST/ByteCode/array-filler-value.cpp` (both evaluators), ClangdTests
  `Hover.Structured`.

### 13. Bytecode: casting the address of a declaration to a pointer to an incomplete class is not evaluated

- **Upstream behavior.** `PtrPtrCast` (`clang/lib/AST/ByteCode/Interp.cpp`) fails for an opaque pointer when the
  target pointee has no layout, even at offset 0, where no layout is needed.
- **How it shows.** `struct Foo; int bar; auto baz = (Foo *)&bar;`: clangd hover has no value; the ClangdTests
  `Hover.ForwardStructNoCrash` dereferences the missing value and aborts the whole test binary. The classic
  evaluator gives `&bar`.
- **Fix.** At offset 0 the pointer keeps its type; any other offset still fails (`AST/ByteCode/const-eval.c`
  line 195 stays an error).
- **Commit.** a0562a9465b8 (landed by 138ceddb421a). **Test.** ClangdTests `Hover.ForwardStructNoCrash`.

### 15. clangd: completion aborts on a commented declaration of a module clangd built

- **Upstream behavior.** `getDeclComment` (`clang-tools-extra/clangd/CodeCompletionStrings.cpp`, both branches)
  asserts that a completion comment never comes from a loaded AST file, assuming the only AST file is the
  preamble, which clangd writes without comments. A module that clangd builds with
  `--experimental-modules-support` keeps the comments of its declarations.
- **How it shows.** `export module q; export { // Writes things.` + `int written_fn(int); }`, and in an
  importer complete `wri`: clangd (assertion build) aborts in `getDeclComment`. Release builds are not affected:
  the comment is read from the module's source, as hover already does.
- **Fix.** The assertion goes; the comment is formatted as any other.
- **Commit.** efe3b54d1e56 (ti/main efe3b54d1e56). **Test.** Measured with clangd over LSP (modules support, module
  with a commented declaration); no ClangdTests test, since the modules-support tests need a module scanner
  setup.

### 16. clangd: a diagnostic note inside a macro expansion has no file name

- **Upstream behavior.** `StoreDiags` (`clang-tools-extra/clangd/Diagnostics.cpp`, FillDiagBase) takes a
  diagnostic's or note's file from `SM.getFileID(Info.getLocation())`. For a location in a macro expansion that is
  the expansion's entry, which has no file, while the line and column come from the file location
  (`diagnosticRange` uses `getFileLoc`).
- **How it shows.** Header `#define DECL(n) int n(int);` `DECL(foo_fn)`, main file `int x = foo_f(1);`: the
  diagnostic's text says `:2:6: note: 'foo_fn' declared here`, without the header's name. In the fork it shows for
  every declaration made by a macro call or injection.
- **Fix.** The file comes from `SM.getFileLoc(Info.getLocation())`, the location the range is taken from.
- **Commit.** 24c86679b2d9 (ti/main 70a030b7bcf8). **Test.** Measured over LSP (the macro case above, before and
  after); ClangdTests unchanged (1507 pass).

### 17. clangd: Extract Variable crashes on a postfix `++`/`--` operator call

- **Upstream behavior.** `ExtractVariable.cpp`, `ParsedBinaryOperator::parse`, takes a `CXXOperatorCallExpr` as a
  binary operator when `isInfixBinaryOp()` is true, then calls `BinaryOperator::getOverloadedOpcode`. For a postfix
  `operator++(int)` / `operator--(int)` call `isInfixBinaryOp()` is true (two arguments: the dummy `int` counts),
  but `getOverloadedOpcode(OO_PlusPlus)` has no binary opcode and hits `llvm_unreachable`.
- **How it shows.** Plain C++, no fork features: `struct C { C &operator++(); C operator++(int); };
  void f(C c) { c++; }`; `clangd --check` (or a code-action request with the cursor on `c++`) aborts with
  "UNREACHABLE executed at clang/lib/AST/Expr.cpp:2182". In the fork three TokenInjection tests showed it
  (inject-exit-iterator-interface.cpp, inject-postfix-increment.cpp, inject-postfix-increment-context.cpp).
- **Fix.** `parse` returns false for `OO_PlusPlus` and `OO_MinusMinus` before asking for the binary opcode.
- **Commit.** 7b01dce1eca9 (ti/main d0f041a06af3). **Test.** ExtractVariableTests (`int f(C c) { return [[c++]] + 1; }`
  available, no crash); `clangd --check` over the TokenInjection corpus: the three crashes gone.

### 18. Bytecode: Context entry points bump EvalID and never restore it

- **Upstream behavior.** `clang/lib/AST/ByteCode/Context.cpp`: each entry point (evaluateAsInitializer and the
  others) increments `EvalID` and leaves it incremented. A nested `evaluateAsInitializer`, for example from
  `Compiler::visitDeclRef` on a global whose bytecode global is not created yet (its declaration came from a PCH),
  leaves the outer evaluation with a different ID, so the outer evaluation's later allocations carry a foreign ID
  and reads of mutable members in them fail.
- **How it shows.** In clangd with the Debug MSVC STL: a false error on a mutable member when a constexpr global from
  the preamble is first used inside a function's evaluation.
- **Fix.** An `EvalIDScope` in every entry point restores the previous ID; new IDs come from a monotonic counter.
- **Commit.** ti/main d6ce0a930ff3 (land 42, ti-t152). **Test.** TokenInjection/infra/pch-mutable-evalid.cpp; AST/ByteCode.

### 19. syntax::TokenBuffer::spelledTokenContaining reads past the end of the token array

- **Upstream behavior.** `clang/lib/Tooling/Syntax/Tokens.cpp`: when the location is after the last spelled token of
  its file, the end pointer returned by the lower-bound search is dereferenced.
- **Fix.** Check for the end before the dereference.
- **Commit.** ti/main d6ce0a930ff3 (land 42, ti-t152).

### 20. clangd: header/source switch resolves an empty Definition URI

- **Upstream behavior.** `HeaderSourceSwitch.cpp`, `getCorrespondingHeaderOrSource`: for a symbol that is only
  declared, the index gives an empty `Definition` location; resolving its URI logs "Scheme must be provided in URI".
- **Fix.** Skip empty Definition locations.
- **Commit.** ti/main d6ce0a930ff3 (land 42, ti-t152).

### 21. clangd: findImplementors converts an empty Definition

- **Upstream behavior.** `XRefs.cpp`, `findImplementors`: for an override that has no definition in the index, the
  empty `Definition` is converted and logs "Failed to convert location".
- **Fix.** An empty Definition is not converted.
- **Commit.** ti/main d6ce0a930ff3 (land 42, ti-t152).

### 22. Aggregate CTAD with designated initializers fails inside a template

- **Upstream behavior.** `SemaInit.cpp`, `CheckDesignatedInitializer`: at instantiation, a designator already
  resolved to a field of the deduced specialization (`A<int>::p`) is reused on the pattern, so the aggregate
  deduction guide gets `int` instead of `P`.
- **How it shows.** Plain C++: aggregate class template argument deduction with designated initializers inside a
  function template gives "no viable constructor or deduction guide" at instantiation.
- **Fix.** Such a designator is looked up again by name.
- **Commit.** ti/main 97e98f63e4ab (land 43, ti-t153). **Test.** SemaTemplate/ctad-aggregate-designated-in-template.cpp.

### 23. Code completion: a default argument written by a macro has empty text

- **Upstream behavior.** `SemaCodeComplete.cpp`, `GetDefaultValueString`: the default argument's text is taken from
  the source; when the expression comes from a `#define`, that text is empty, so completion and signature help show
  `= ` with nothing after it.
- **Fix.** Pretty-print the expression when its source text is not available for a macro location.
- **Commit.** ti/main 5359525c650d (land 44, ti-t156). **Test.** `#define MAKE_DEF int macro_def(int m = 7)` ...

### 24. clangd: module dependency scans keep stale file contents

- **Upstream behavior.** `ProjectModules`: a stored `DependencyScanningService` caches file contents across scans, so
  an edit to a module interface is not seen until clangd restarts.
- **Fix.** A fresh service per scan, in directives mode, over clangd's VFS.
- **Commit.** ti/main 5359525c650d (land 44, ti-t156).

### 25. clangd: "Built prerequisite modules" logged for every preamble

- **Upstream behavior.** `Preamble.cpp` logs it even when no module is required.
- **Fix.** Log only when prerequisites are required.
- **Commit.** ti/main 5359525c650d (land 44, ti-t156).

### 26. Address of a label outside a function body crashes (Sema::ActOnPopScope assertion)

- **Upstream behavior.** A member's exception specification is parsed after the class is complete, inside a temporary
  function scope (`ParseScope FnScope(this, Scope::FnScope)`, no DeclScope). The GNU address-of-label `&&e` passes the
  parser's "inside a function" check (`getFnParent`), `LookupOrCreateLabel` declares the label in that scope, and
  `ActOnPopScope` asserts "Scope shouldn't contain decls!". A local-class member's default argument
  (`void f(void *p = &&e)`) or initializer (`int x = sizeof(&&e)`) gives the label the class as its context and hits
  the AS_none access assertion.
- **How it shows.** `struct D { void f() noexcept(&&e); };` crashes. In practice: MSVC `<ranges>` (14.50) after a
  failed `#include <windows.h>`: a failed earlier operand leaves `&& is_nothrow_...` parsed as `&&label` inside
  `std::ranges::chunk_view`.
- **Fix.** `ParseExpr.cpp`, `tok::ampamp`: `err_address_of_label_outside_fn` also when the function scope holds no
  declarations, or when `CurContext` (outside expansion statements) is not a function. GCC also rejects the
  namespace-scope class case. Divergence: GCC accepts a local-class member's `noexcept(&&e)` as the enclosing
  function's label; Clang now rejects it.
- **Commit.** ti/main d154f909fc3a (ti-t163). **Test.** Parser/address-of-label-outside-body.cpp.

### 27. Tokens lost when the tentative parse in isConstructorDeclarator reverts (before C++17)

- **Upstream behavior.** In `isConstructorDeclarator`'s reverting tentative parse, `A<int>` is annotated starting at the
  parser's current token. On backtrack upstream restores `Tok = 'A'` but resumes the token cache after the annotation,
  so `<int>` disappears: for `template <typename T> class B : T  A<int> { };` the AST has `VarDecl A 'int'` with the
  `{}` as initializer. Upstream's own test `Parser/backtrack-off-by-one.cpp` encodes this in its pre-C++17
  expectations ("expected ';' after top level declarator", "a type specifier is required").
- **Why the fork differs.** The fork keeps the current token inside the backtrack window
  (`EnableBacktrackAtCurrentToken`, needed for token injection), so the annotation survives and `A<int>` is one type in
  every mode, giving "expected unqualified-id" -- upstream's own C++17 expectation.
- **Test.** `Parser/backtrack-off-by-one.cpp` now expects the C++17 result in all modes (all RUN lines kept), with a
  comment saying why. Accepted by the main session on 2026-12-07 as the fix of a clear upstream defect, not an
  exclusion.
- **Commit.** ti/main dc51366304ed (ti-t164).

### 28. clang-format: code after a broken trailing line comment is aligned under the comment

- **Upstream behavior.** When a trailing line comment is too long and is broken, `breakProtrudingToken`
  (`clang/lib/Format/ContinuationIndenter.cpp`) sets the state's `LastSpace` to the comment's start column. A line
  comment ends its line, so that column leaks into what follows: in
  `[[deprecated("...")]] // long comment` followed by a declaration, the declaration is indented under the
  comment's continuation, and formatting the result again moves it back (not idempotent). Reproduced with
  upstream clang-format 21.1.7 (native review R24).
- **Fix.** Update `LastSpace` only for tokens other than line comments (3 lines).
- **Test.** FormatTest `BrokenCommentAfterAttribute` in the fork; the upstream patch has a plain C++ copy,
  `BrokenLineCommentAfterAttribute`. Shown on the fork's build with the fix taken out: the declaration lands under
  the comment.
- **Commit.** Fork: a95017e588f3 (TOOL-CLANG-FORMAT piece 1). Upstream patch ready, not sent (upstream filing
  postponed by the user, 2026-12-15): `/opt/clang-ti/scratch/w8/upstream/0001-clang-format-Don-t-align-code-after-a-broken-trailin.patch`
  (commit 513bbe94ed5b on the upstream base 300a2bcecfda).

### 29. Windows: a child process inherits the redirect handles of children started by other threads

- **Upstream behavior.** `llvm::sys::Execute` (`llvm/lib/Support/Windows/Program.inc`) opens redirect files as
  inheritable handles, without `FILE_SHARE_DELETE`, and starts the child with `bInheritHandles=TRUE`, so the child
  inherits every inheritable handle of the process. When two threads start redirected children at the same time,
  each child can inherit the other's redirect files and keep them open while it runs.
- **How it shows.** Deleting a redirect file after its own child has ended fails (`ERROR_SHARING_VIOLATION`) while
  another child runs. Here the native compiles run in parallel from a thread pool and left `cache/tmp/*.out`
  behind (native review N14).
- **Fix.** With redirects, the child inherits only its three standard handles (`STARTUPINFOEXW` with
  `PROC_THREAD_ATTRIBUTE_HANDLE_LIST`), the way Python's `subprocess` does.
- **Test.** No lit test (Windows only, timing-dependent). Measured with 8 threads that each run 25 redirected
  `cmd /c echo` children through `ExecuteAndWait` and remove their output, on Windows 11 with an llvm-mingw build of
  LLVMSupport: 187 and 165 of 200 removes failed before, 0 after. An upstream patch would need a unit test
  (`unittests/Support/ProgramTest.cpp`).
- **Commit.** ti/main ed944890ea96. Upstream filing postponed by the user.

### 30. CodeGen: a catch of `_Float16` needs a type_info no clang-built runtime defines

- **Upstream behavior.** `typeInfoIsInStandardLibrary` (`clang/lib/CodeGenUtils/ItaniumCXXABIUtils.cpp`) counts
  `_Float16` and `__ibm128` among the fundamental types whose type_info the C++ runtime defines. A use of their
  type_info (a catch clause, `typeid`) is therefore an external reference (`_ZTIDF16_`). But
  `EmitFundamentalRTTIDescriptors` (`clang/lib/CodeGen/ItaniumCXXABI.cpp`), which emits the descriptors into
  libc++abi when it is built, lists neither, although a comment in each function asks the two lists to agree.
- **How it shows.** `try { ... } catch (_Float16) {}` does not link against a libc++abi built by clang:
  "undefined symbol: typeinfo for _Float16". llvm-mingw's runtime has `_ZTIg`, `_ZTIn` and `_ZTIo` but no
  `_ZTIDF16_`. Here std::meta's native catch clause failed to link on mingw (t226 Windows smoke, raw-memory.cpp).
- **Fix.** Their type_info is emitted where it is used (`linkonce_odr`), as for `__bf16`, so it works with any
  runtime. The other fix, adding them to `EmitFundamentalRTTIDescriptors`, would help only runtimes built later.
- **Test.** `clang/test/CodeGenCXX/rtti-float16-local.cpp` (x86_64 mingw and Linux, ppc64le).
- **Commit.** ti/main 3c173da5ec73. Upstream filing postponed by the user.

### 31. Bytecode interpreter: a range-based for destroys its loop variable twice after `continue`

- **Upstream behavior.** `Compiler::visitCXXForRangeStmt` (`clang/lib/AST/ByteCode/Compiler.cpp`) registers the
  loop's break and continue targets (`LoopScope`) before the scope of the loop variable. So a `continue` in the
  body destroys the loop variable and jumps to the increment, and the end of the iteration destroys it again.
  The loop variable was also destroyed after `++__begin`, not before it. `visitForStmt` registers its targets
  inside the iteration's scope and is correct. Upstream main is unchanged at c120945cedc6 (2026-12-15).
- **How it shows.** Valid code is rejected. `consteval int f() { int n = 0; for (std::string op : {"+", "-"})
  { if (op == "+") continue; ++n; } return n; } static_assert(f() == 1);` fails with "read of object outside its
  lifetime" in `op.~basic_string()`. Any by-value loop variable with a destructor fails the same way; without
  the `continue` it works. The tree walker (`-fno-experimental-new-constant-interpreter`) accepts it. Found in a
  usability study of generator code.
- **Fix.** The targets are registered inside the loop variable's scope. `continue` goes to a label that destroys
  the loop variable and then increments, as [stmt.ranged] orders it. `break` goes to a label that destroys it
  and then leaves the loop, so the exit through the condition does not destroy it.
- **Test.** `clang/test/AST/ByteCode/gcpp-range-for-continue-dtor.cpp`, with both interpreters: `continue` and
  `break`, the order of destruction, and nested loops.
- **Commit.** ti/main 3646b58a561c. Upstream filing postponed by the user.

## Found, not fixed

### 11. Constant evaluation of `std::expected<T, std::string>` with libstdc++ (GCC 17)

- `constexpr std::expected<int, std::string> e(std::unexpect, "x");` is rejected: "construction of subobject of
  object outside its lifetime". GCC accepts; clang-20 rejects the reduced case too (a class with an anonymous
  union member whose constructor calls `construct_at` on an array element in an inner anonymous union: the
  SSO buffer of libstdc++'s `std::string`).
- Not investigated further by the user's decision (2026-12-06: releases and use are with libc++). Which side is
  right by the standard was not established.

### 14. Bytecode interpreter: wrong results in upstream Clang's own constant-evaluation tests

- **Upstream behavior.** With `-fexperimental-new-constant-interpreter`, upstream Clang at 300a2bcecfda fails
  these tests in a way that is wrong behaviour, not just different notes (checked 2026-12-06; the fork, which
  evaluates with the interpreter by default, fails them identically):
  - `SemaCXX/builtin-constant-p.cpp`: wrong values (`mutate1() == 10` and `mutate6(true) == 10` evaluate to
    21; `__builtin_constant_p(ptr_to_int(&x))` is true); a valid destructor call is rejected (line 150).
  - `SemaCXX/constant-expression-cxx11.cpp`: rejects valid code (lines 733, 1575 mutable member copy, 2146
    union member call) and accepts invalid code (line 1420 real component past the end, 2644).
  - `SemaCXX/constant-expression-cxx14.cpp`: wrong value, `static_assert(!f())` fails (line 1017).
  - `SemaCXX/constant-expression-cxx2a.cpp`: accepts invalid `constinit` initializations that change the active
    union member (lines 1393, 1407, 1409).
  - `CXX/expr/expr.const/p2-0x.cpp`: wrong value, `&a[2][0] == &a[1][3]` is false (line 224).
  - `CXX/drs/cwg28xx.cpp`: accepts an invalid `static_assert` in C++11-23 (line 77).
  - `SemaCXX/builtin-object-size-cxx14.cpp`: rejects valid `__builtin_object_size` uses (lines 110, 115).
  - `SemaCXX/constexpr-vectors-access-elements.cpp`: rejects a valid vector element access (lines 62-64) and
    accepts invalid ones (lines 40, 69).
- The other 18 tests that fail with the interpreter differ only in notes, step counts or the "never produces a
  constant expression" warning; they are listed in `/opt/clang-ti/scratch/coord/INTEGRATION.md` and excluded
  from the fork's tag runs by name. Not investigated further; owner: none yet.

### 32. Bytecode interpreter: CodeGen tests that fail with it

- **Upstream behavior.** Upstream Clang at 300a2bcecfda built with `CLANG_USE_EXPERIMENTAL_CONST_INTERP=ON`
  (the fork's default interpreter), checked 2026-12-15 with `/opt/clang-ti/build`; both pass with
  `-fno-experimental-new-constant-interpreter`. The fork fails them identically.
  - `CodeGenCXX/cxx11-initializer-aggregate.cpp` runs out of memory ("LLVM ERROR: out of memory" after 325 s,
    2.7 GB) on `unsigned char data_1[1024 * 1024 * 1024 * 2u] = { 0 };` and the other 2 GB zero-filled
    arrays: `Pointer::toRValue` (clang/lib/AST/ByteCode/Pointer.cpp) makes the APValue of an array with
    every element (`APValue(UninitArray, NumElems, NumElems)`), never with a filler, from
    `Context::evaluateAsInitializer`. The tree walker gives the filler and compiles the test in 0.15 s. Upstream
    main c120945cedc6 (2026-12-15) still builds every element.
  - `CodeGenCXX/alloc-size.cpp`: `__builtin_object_size(my_malloc(sizeof(T)), 0)` on a function with
    `alloc_size` is not folded (no `ret i32 16`, lines 26, 34, 65, 85, 98, 104), the same gap as
    `SemaCXX/builtin-object-size-cxx14.cpp` in 14.
- `__builtin_object_size` falls back to run-time `llvm.objectsize`: alloc-size waits for upstream. Owner: none.
- **Fork fix for the first (FIX-BC-ARRAY-FILLER, ti/main 741e3a41b79f).** The fork evaluates with the
  interpreter by default, so it fixes the array filler (main, 2026-12-15): `Compiler::visitInitList` and
  `visitZeroArrayInitializer` store a primitive array's filler once into all remaining elements (new opcode
  `InitElems`), and `toRValue` finds the trailing zeros on the elements and makes the rest the APValue's filler.
  A 256 MB `unsigned char` array: 72 s / 29.7 GB -> 0.4 s / 0.4 GB; cxx11-initializer-aggregate.cpp passes
  (20 s, 14 GB per RUN line, the globals' own blocks). Arrays of classes still go element by element.
- **Known limit, not to be fixed (main, 2026-12-15: the user considers huge constant arrays not worth more work,
  "本来就不应该写那么大的数组").** The interpreter keeps every element of a constant array in its block, so memory
  grows with the array, not with what was written. Each array of cxx11-initializer-aggregate.cpp compiled alone
  (Linux WSL2, wt-w8 RelWithDebInfo with assertions, machine under load):
  - a 2 GB `unsigned char` array: about 3 s and 2.7 GB;
  - `unsigned char[1024][1024][1024]`: 1.34 GB;
  - the tree walker: 0.06 s and 84 MB for each.
  Arrays of classes are still filled element by element. 4M elements of `struct S { int x; }`: 2.37 s and
  866 MB; of a 3-member class, 8.83 s and 1.98 GB; the tree walker: 0.05 s and 84 MB. An array over the
  interpreter's 4 GB block limit (the test's struct and pointer arrays) is not evaluated at all: the variable is
  initialized at run time, and `constinit` on it would be an error that the tree walker does not give.
  cxx11-initializer-aggregate.cpp stays on the known-fail filter. A copy-based fill for classes was tried and
  dropped; its patch is `/opt/clang-ti/scratch/w8/filler-record-dropped.patch` (WSL).

## Not upstream defects (listed to avoid confusion)

- `return` out of a statement expression in the bytecode interpreter (2ed87fa23de5): only under
  `-ftoken-injection`; upstream's diagnostic is kept.
- Mangling of `std::meta::info`, reflection template arguments and the injected-member tag in
  `MicrosoftMangle.cpp`; `reflect_constant(nullptr)` in `ItaniumMangle.cpp`: these belong to reflection and
  token injection, not to upstream Clang.
- clangd crashes fixed on 2026-12-06 (token sequences in PCH, notes without a location, and others): caused by
  the fork's own AST additions.
