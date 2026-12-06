# Defects of upstream Clang/LLVM found in this work

Fixes in the fork that are not part of token injection: they repair behavior of Clang or LLVM itself and can be
proposed upstream independently. Kept so that they are easy to find when merging.

Each entry: what is wrong upstream, how it shows, the fork commit, the test, the state.

This list was started on 2026-12-06 from the reports of that week and is not complete. To complete it, go
through `git log 300a2bcecfda..ti/main` for commits that touch files outside the token-injection code without
depending on it (`llvm/lib/Support`, `clang/lib/Serialization`, `clang/lib/AST/*Mangle*`, `ExprConstant.cpp`,
`clang-tools-extra/clangd`), and add what is missing. Whoever fixes such a defect adds the entry in the same
change.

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
- **Commit.** 76b5423152aa (tag ti-t127). Ten lines; independent of token injection.
- **Test.** Through the native-call tests on Windows (`native/call.cpp`, `native/exceptions.cpp`); no
  stand-alone LLVM unit test yet. An upstream patch would need one.

### 2. Microsoft ABI: the copy constructor of an exception object is not stored in module and PCH files

- **Upstream behavior.** Under the Microsoft C++ ABI, Sema records for a thrown class type which copy
  constructor copies the exception object. This table is not serialized into `.pcm`/`.pch` files. Known
  upstream as llvm-project issue 53486.
- **How it shows.** Code generated from a module file gives the type a CatchableType without a copy
  constructor. `std::current_exception()` / rethrow then copy the object bitwise; for `std::runtime_error`
  the message is freed twice: heap corruption `0xC0000374` in `__std_exception_destroy`.
- **Fix.** A new AST record that stores the table.
- **Commit.** 480f6f2c08a2 on branch `spec-native`. **Not landed** on `ti/main` as of 2026-12-06: the related
  lit runs and the Windows rerun are outstanding.
- **Test.** A module + PCH lit test (in that commit). Independent of token injection.

## Found, not fixed

### 3. `std::format` in C++26 mode with the headers in a clangd preamble

- Reproduces with plain `-std=c++26`, no token-injection option. Seen in the clangd corpus run (2026-12-06).
  Cause not found yet. Owner: clang-fe.

### 4. Constant evaluation of `std::expected<T, std::string>` with libstdc++ (GCC 17)

- `constexpr std::expected<int, std::string> e(std::unexpect, "x");` is rejected: "construction of subobject of
  object outside its lifetime". GCC accepts; clang-20 rejects the reduced case too (a class with an anonymous
  union member whose constructor calls `construct_at` on an array element in an inner anonymous union: the
  SSO buffer of libstdc++'s `std::string`).
- Not investigated further by the user's decision (2026-12-06: releases and use are with libc++). Which side is
  right by the standard was not established.

## Not upstream defects (listed to avoid confusion)

- Mangling of `std::meta::info`, reflection template arguments and the injected-member tag in
  `MicrosoftMangle.cpp`; `reflect_constant(nullptr)` in `ItaniumMangle.cpp`: these belong to reflection and
  token injection, not to upstream Clang.
- clangd crashes fixed on 2026-12-06 (token sequences in PCH, notes without a location, and others): caused by
  the fork's own AST additions.
