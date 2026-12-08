# Starter with native compile-time code

Like `../starter`, plus native compile-time code (spec chapter 4): a function
written as ordinary C++, compiled for the machine that compiles, and run by
the compiler when the program calls it at compile time. Ordinary code can do
what the constant evaluator cannot; here it reads a file.

- `native/cfg.cppm`: the native code, the module `cfg`. `cfg::load` reads
  `name = value` lines from a file. It is marked
  `@std::meta::native_consteval_implementation` and exported.
- `src/main.cpp`: declares `cfg::load` again, without a body, with
  `@std::meta::native_consteval`. A `consteval { }` block calls it on
  `config.txt` and injects one `constexpr int` per line.
- `config.txt`: the file read while `main.cpp` compiles. Changing it recompiles
  `main.cpp`.

The program prints `max_users=64 port=8080 retries=3`.

## Build

```powershell
copy .env.example .env        # then set TI_CLANG_BIN to the package's bin directory
cmake --preset debug
cmake --build build
build\app.exe
```

## CMake

The files other than `CMakeLists.txt` are those of `../starter`; its README
says what each one does. `cmake/toolchain.cmake` makes the two commands for
native code available, so `CMakeLists.txt` only calls them:

```cmake
add_native_library(cfg FILES native/cfg.cppm)   # module files and a DLL for the host
target_native_libraries(app PRIVATE cfg)        # builds cfg first; app gets -fnative-module-file= / -fnative-macro-lib=
```

The native code's modules are listed in `add_native_library`, not in
`target_sources(... FILE_SET CXX_MODULES ...)`: they are built for the machine
that compiles and loaded by the compiler, apart from the program's own
modules, which use `target_sources` as usual. Options for the native code go
through `target_native_compile_options(cfg ...)` and the properties
`NATIVE_INCLUDE_DIRECTORIES`, `NATIVE_COMPILE_DEFINITIONS` and
`NATIVE_LINK_LIBRARIES`.

The two commands are defined in `NativeLibrary.cmake`, which ships with the
compiler package (`lib/cmake/token-injection/`). A package without it
(ti-t162 and earlier) needs `-DTI_NATIVE_LIBRARY_CMAKE=<path>` pointing at
`clang/utils/token-injection/cmake/NativeLibrary.cmake` of the compiler's
sources.

## Editor

As in `../starter`: configuring writes `.vscode/settings.json` for the
package's clangd. clangd runs the native code too (the compile commands carry
the native options), so `port` and the other constants are known in the editor.
