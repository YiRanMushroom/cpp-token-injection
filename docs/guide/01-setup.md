# 1. Setup

[spec]: ../../recon/spec/behavior.md

## The package

```
bin/clang++.exe, clangd.exe, clang-scan-deps.exe, lld ...
lib/cmake/gcpp/                 the CMake package (find_package(gcpp)) and gcpp-toolchain.cmake
lib/clang/24/include/cxx/meta   <meta>: reflection and the extensions
lib/clang/24/include/gtl/       library headers (<gtl/tokens>, <gtl/native>, <gtl/macros>, ...)
share/gtl/, share/gcpp/         sources of the gtl modules and of std.all
x86_64-w64-mingw32/             the MinGW target's runtime and libc++
README-gcpp.md                  the package's own notes
```

The flags `-std=c++26 -freflection -ftoken-injection -fdecorators` switch everything on.
`-ftoken-reflections` adds `function_body_of` and related functions (spec 1.6).
`-fexperimental-macro-support` selects the other macro mode (below).

Two targets on Windows:

| | MinGW (default) | MSVC (`--target=x86_64-pc-windows-msvc`) |
|---|---|---|
| Standard library | the package's libc++ | the Microsoft STL from Visual Studio |
| Needs | nothing | Visual Studio with the C++ tools and a Windows SDK |
| Links with | MinGW libraries | Visual Studio libraries (Qt's MSVC builds, say) |
| Debugging in VS Code | DWARF (no debugger in the package) | PDB, Visual Studio debugger |

The starters use MSVC by default and offer MinGW as an extra preset. Use the `clang++` driver for both;
`clang-cl` is not supported.

## The macro mode

The compiler implements two versions of the language. They differ only in how templates read macro
calls and `consteval` blocks ([chapter 3](03-macros.md#macros-in-templates-two-modes)):

| Mode | How |
|---|---|
| default | nothing to write |
| permissive | `-fexperimental-macro-support` on every compile |

A module or precompiled header built in one mode cannot be used by a translation unit built in the
other, so choose for the whole build. With CMake, set the cache variable
`GCPP_EXPERIMENTAL_MACRO_SUPPORT`, before `find_package(gcpp)` or on the command line:

```
cmake -G Ninja -S . -B build -DCMAKE_TOOLCHAIN_FILE=<package>/lib/cmake/gcpp/gcpp-toolchain.cmake -DGCPP_EXPERIMENTAL_MACRO_SUPPORT=ON
```

It adds the option to `gcpp::gcpp`, so every gcpp target, `gcpp::std_all`, `gcpp::gtl` and the native
code get it. Do not set the option per target.

## A CMake project

A gcpp project is built with a Ninja generator. The package's toolchain file sets the compilers and
makes `find_package(gcpp)` work, so a new project needs only:

```
cmake -G Ninja -S . -B build -DCMAKE_TOOLCHAIN_FILE=D:/gcpp-clang-win64-ucrt/lib/cmake/gcpp/gcpp-toolchain.cmake
cmake --build build
```

Add `-DCMAKE_CXX_COMPILER_TARGET=x86_64-pc-windows-msvc` for the MSVC target. The `CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.28)   # 3.28: C++ modules
project(app LANGUAGES CXX)

find_package(gcpp REQUIRED)            # gcpp::gcpp and the native-code commands

add_executable(app src/main.cpp)
target_link_libraries(app PRIVATE gcpp::gcpp)   # the language flags
```

Link `gcpp::gcpp` to every target that uses the extensions. It carries the four flags, including
`-std=c++26`. The package turns on `CMAKE_EXPORT_COMPILE_COMMANDS`, so `build/compile_commands.json`
is there for clangd.

| Target | Gives |
|---|---|
| `gcpp::gcpp` | the language flags |
| `gcpp::gtl` | `import gtl.tokens;`, `gtl.reflect`, `gtl.native`, ..., and `import gtl;` for all |
| `gcpp::std_all` | `import std.all;`: the standard library, the C functions and everything `<meta>` adds |

### The starters

`examples/starter` and `examples/starter-native` wrap the same setup in presets. Their own
`cmake/toolchain.cmake` reads the package's location from `.env` and links MinGW programs with
`-static`:

| File | What it is |
|---|---|
| `.env` | `GCPP_ROOT=D:/gcpp-clang-win64-ucrt`, the one machine-specific path. Not committed; `.env.example` is the template. An environment variable `GCPP_ROOT` or `-DGCPP_ROOT=` takes precedence. |
| `cmake/toolchain.cmake` | Reads `GCPP_ROOT`, sets the package's `clang++`, `llvm-rc`, and `clang-scan-deps`, makes `find_package(gcpp)` work, and links MinGW programs with `-static`. The target is not chosen here. |
| `CMakePresets.json` | The configurations: `default` (Debug, MSVC), `release`, and `mingw`. |
| `cmake/vscode-settings.json.in` | The template for `.vscode/settings.json`, written when you configure. |
| `.vscode/launch.json`, `.vscode/extensions.json` | F5 debugging, and the recommended extensions. |

```powershell
cmake --preset default        # configure into build/
cmake --build build
build\app.exe
```

### Presets

A preset is one configuration. To add one, copy a preset, give it a new `name` and `binaryDir`, and
change its `cacheVariables`, for example `CMAKE_CXX_COMPILER_TARGET` (empty means MinGW) or
`CMAKE_BUILD_TYPE`. Keep `displayName` short. Explanations go into `"$comment"`, not into
parentheses in the display name:

```json
{
  "name": "mingw",
  "displayName": "Debug, MinGW",
  "$comment": "The target is left empty: the compiler's own target (MinGW); no Visual Studio needed.",
  "inherits": "default",
  "binaryDir": "${sourceDir}/build-mingw",
  "cacheVariables": { "CMAKE_CXX_COMPILER_TARGET": "" }
}
```

`"$comment"` needs presets version 10 (CMake 3.31).

### C++ modules

Modules need CMake 3.28 and `clang-scan-deps`, which the toolchain file already sets:

```cmake
add_library(mylib STATIC)
target_sources(mylib PUBLIC FILE_SET CXX_MODULES FILES src/mylib.cppm)
target_link_libraries(mylib PUBLIC gcpp::gcpp)
```

### `import std;`

Turn on CMake's `import std` support on the target:

```cmake
set_target_properties(app PROPERTIES CXX_MODULE_STD ON)
```

CMake 4.5 or later is recommended. On older CMake versions, CMake compiles the `std` module with its
own flags only, so the package's toolchain file puts gcpp's language flags into every compile of the
build (`CMAKE_CXX_FLAGS_INIT`, with `CMAKE_CXX_EXTENSIONS` off and `CMAKE_CXX_STANDARD` 26). A project
that does not use the toolchain file sets those three itself, before `project()`; a
`-DCMAKE_CXX_FLAGS=` on the command line replaces the `_INIT` value and must name the flags too. CMake
3.30 and 3.31 also want `CMAKE_EXPERIMENTAL_CXX_IMPORT_STD` set.

`import std;` gives only the standard library. What gcpp adds to `std::meta` comes from
`#include <meta>` or from `import std.all;` (`gcpp::std_all`).

### Native code

See [chapter 5](05-native-code.md#the-cmake-project). In short:

Native code is the native version of one of your modules (`export native target module cfg;`), listed
with the module sources as usual; the build compiles it and the compiler loads it. Options only the
native build needs go through `target_native_link_libraries` and the other `target_native_*` commands:

```cmake
target_sources(app PRIVATE FILE_SET CXX_MODULES FILES src/cfg.cppm)
target_native_link_libraries(app PRIVATE SQLite::SQLite3)   # only if the native code needs it
```

## VS Code and clangd

Configuring writes `.vscode/settings.json`:

```jsonc
{
  "clangd.path": "D:\\gcpp-clang-win64-ucrt\\bin\\clangd.exe",
  "clangd.arguments": ["--compile-commands-dir=${workspaceFolder}/build"],
  "C_Cpp.intelliSenseEngine": "disabled"
}
```

- **The package's clangd.** A stock clangd does not know the syntax. If the clangd extension offers to
  download one, decline.
- **`--compile-commands-dir`.** Every file, including library headers you reach with go-to-definition,
  gets the project's flags. Without it, such headers show errors.
- **IntelliSense off.** The Microsoft C++ extension does not know the syntax either. Only its debugger is used.

clangd understands everything: hover and go-to-definition work on members that decorators add and
on macro names, and completion inside `^^{ }` offers the names of the place the tokens are injected. It
also runs native compile-time code, in a separate helper process, so constants that come from native
code are known in the editor and a crash in native code does not take clangd down. clangd does not lock
the native DLLs: it loads a copy and loads a new one when they change, so a rebuild does not fail
while the editor is open.

If a dependency adds its own `-std=` (Qt adds `-std=c++17`), put a `.clangd` file next to
`CMakeLists.txt`. That matters for headers, which borrow the flags of a nearby source:

```yaml
CompileFlags:
  Remove: [-std=c++17]
Diagnostics:
  UnusedIncludes: None     # include analysis does not see uses that come from decorators
  MissingIncludes: None
```

## Debugging

`.vscode/launch.json` debugs whatever target is selected in the CMake Tools status bar, so new targets
need no change:

```jsonc
{
  "version": "0.2.0",
  "configurations": [{
    "name": "Debug selected target",
    "type": "cppvsdbg",
    "request": "launch",
    "program": "${command:cmake.launchTargetPath}",
    "cwd": "${workspaceFolder}",
    "console": "integratedTerminal"
  }]
}
```

Press F5; CMake Tools builds the target first. `cppvsdbg` is Visual Studio's debugger. It reads the PDB
files of the MSVC target (the `default` preset), which is why the starters default to MSVC. MinGW
programs carry DWARF, which it cannot read.

## Where compile time goes

`-fconsteval-profile` writes `<output>.consteval-profile.txt`: every constant evaluation (blocks,
decorators, macros, initializers) and every function they ran, with evaluator steps and time, costliest
first. Steps do not depend on the machine's load, so two reports can be compared. Native calls appear
with their time and the one-time cost of loading.
