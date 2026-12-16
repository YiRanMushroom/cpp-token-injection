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

`default` compiles for the MSVC ABI (Visual Studio needed); `mingw` for the
compiler's own target. The native code is compiled for the same target as the
program.

## Layout

```
CMakeLists.txt            the program (yours)
src/cfg.cppm              the module cfg: a target version and a native version
src/main.cpp              imports cfg and calls cfg::load at compile time
config.txt                read while main.cpp compiles; a change recompiles main.cpp
CMakePresets.json, cmake/, .env.example, .gitignore   as in ../starter
```

## Native code is a version of a module

A module can have a target version, the one the program uses, and a native
version, which the compiler runs. `src/cfg.cppm` declares both:

```cpp
native target module;                 // the global module fragment of both versions
#include <gtl/native>
...
export native target module cfg;

namespace cfg {
@gtl::native_eval
export std::vector<std::pair<std::string, int>> load(std::string path) { ... }
}
```

The two versions are separate modules with one name. `@gtl::native_eval`
writes `load` into both from this one function: in the native version the
function as written, in the target version a consteval function of the same
name and type whose calls run the native one. `src/main.cpp` writes
`import cfg;` (the target version) and calls `cfg::load` in a `consteval`
block. There is no `native import`: `import` always gives the target version,
also in native code; the program reaches native code through `@gtl::native_eval`.

Written by hand, the same module uses `__GCPP_NATIVE__`, defined only in the
native version:

```cpp
#ifdef __GCPP_NATIVE__
@std::meta::native_consteval_implementation
export std::vector<std::pair<std::string, int>> load(std::string path) { ... }
#else
@std::meta::native_consteval
export consteval std::vector<std::pair<std::string, int>> load(std::string path);
#endif
```

That form is needed when the two versions differ, for example when the
target version takes a `std::string_view` (docs/guide/05-native-code.md).

## The build

```cmake
find_package(gcpp REQUIRED)            # gcpp::gcpp and the target_native_* commands
add_executable(app src/main.cpp)
target_sources(app PRIVATE FILE_SET CXX_MODULES FILES src/cfg.cppm)
target_link_libraries(app PRIVATE gcpp::gcpp)
```

Nothing else is needed. A plan step (`clang-scan-deps` on
`compile_commands.json`) sees that `app` imports `cfg`, which has a native
version, so the build compiles cfg's native version into a shared library
(`build/gcpp/native/app.native.dll`) before compiling `main.cpp`, and the
compiler loads it. Each source is compiled once per version and machine it is needed
in; the compiles nothing needs are empty and cheap. The package needs a Ninja
generator, which the presets use. The native build takes the program's
options. What only the native code needs goes through the
`target_native_*` commands (`target_native_link_libraries`,
`..._compile_definitions`, `..._compile_options`, `..._include_directories`,
`..._link_options`), with `PRIVATE`, `PUBLIC` or `INTERFACE` as usual. An
INTERFACE library can carry them for every target that links it:

```cmake
add_library(native_cfg INTERFACE)
target_native_link_libraries(native_cfg INTERFACE SQLite::SQLite3)
target_link_libraries(app PRIVATE native_cfg)
```

The program's own link libraries are not linked into the native code.

A change in `src/cfg.cppm` rebuilds the native code and recompiles
`main.cpp`; a change in `config.txt` recompiles `main.cpp`.

## Editor

As in `../starter`: configuring writes `.vscode/settings.json` for the
package's clangd. clangd runs the native code too, so `port` and the other
constants injected from `config.txt` are known in the editor.
`compile_commands.json` has one entry per source, the program's compile of
its target version, and clangd uses it.

Debugging: `.vscode/launch.json` has one configuration that runs the target
selected in the CMake Tools status bar (`${command:cmake.launchTargetPath}`),
so new targets need no change. Press F5; CMake Tools builds the target first.
It uses the Visual Studio debugger of the C/C++ extension, which reads the PDB
files of the preset `default` (MSVC ABI); programs of the preset `mingw` carry
DWARF, which it cannot read. `.vscode/extensions.json` lists the three
extensions used.
