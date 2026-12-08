# Starter with native compile-time code

Like `../starter`, plus native compile-time code (spec chapter 4): functions
written as ordinary C++, compiled for the machine that compiles, and run by
the compiler when the program calls them at compile time. Ordinary code can
do what the constant evaluator cannot; here it reads a file.

The program prints `max_users=64 port=8080 retries=3`.

## Build

```powershell
copy .env.example .env        # then set GCPP_ROOT to the top directory of the gcpp package
cmake --preset default
cmake --build build
build\app.exe
```

`default` compiles the program and the native code for the MSVC ABI (Visual
Studio needed); `mingw` compiles both for the compiler's own target.

## Layout

```
CMakeLists.txt            the program (yours)
src/main.cpp              calls cfg::load at compile time
config.txt                read while main.cpp compiles; a change recompiles main.cpp
native/                   the native project: a CMake project of its own
  CMakeLists.txt          its libraries (yours)
  CMakePresets.json       how it is compiled (compiler, target)
  cfg.cppm                the native code, the module cfg
CMakePresets.json, cmake/, .env.example, .gitignore   as in ../starter
```

### The native project (`native/`)

Ordinary CMake. A native library is a shared library whose modules are given
with `target_sources`; `native_library()` marks it as code the compiler calls.
Native libraries may use one another, and other libraries, with
`target_link_libraries`.

```cmake
find_package(gcpp REQUIRED)                       # native_library()
add_library(cfg SHARED)
target_sources(cfg PUBLIC FILE_SET CXX_MODULES FILES cfg.cppm)
native_library(cfg)
```

How it is compiled is said only by its presets, `native/CMakePresets.json`:
`default` targets the MSVC ABI (it can link libraries built with Visual
Studio), `mingw` the compiler's own target. Both use `../cmake/toolchain.cmake`,
so the compiler comes from the same `.env`. The native code may be built for
any target that runs on this machine, whatever the program is compiled for.
Another configuration is another preset there.

In `cfg.cppm`, a function the compiler calls is exported and marked
`@std::meta::native_consteval_implementation`.

### The program (`CMakeLists.txt`)

```cmake
find_package(gcpp REQUIRED)                                      # gcpp::gcpp, add_native_project, target_native_libraries
add_native_project(native_code SOURCE_DIR native PRESET ${NATIVE_PRESET})   # configures and builds native/ with that preset
add_executable(app src/main.cpp)
target_link_libraries(app PRIVATE gcpp::gcpp)                    # the language flags
target_native_libraries(app PRIVATE native_code::cfg)            # app is compiled with cfg as its native code
```

`NATIVE_PRESET` is `default` unless the program's preset sets it (`mingw` sets
it to `mingw`). In `src/main.cpp`, the function is declared again without a
body and marked `@std::meta::native_consteval`; calling it at compile time
runs the native one.

A change in `native/` rebuilds the native project and recompiles `main.cpp`;
a build with no change recompiles nothing.

## Editor

As in `../starter`: configuring writes `.vscode/settings.json` for the
package's clangd. clangd runs the native code too, so `port` and the other
constants injected from `config.txt` are known in the editor.

Debugging: `.vscode/launch.json` has one configuration that runs the target
selected in the CMake Tools status bar (`${command:cmake.launchTargetPath}`),
so new targets need no change. Press F5; CMake Tools builds the target first.
It uses the Visual Studio debugger of the C/C++ extension, which reads the PDB
files of the preset `default` (MSVC ABI); programs of the preset `mingw` carry
DWARF, which it cannot read. `.vscode/extensions.json` lists the three
extensions used.
