# 1. Setup

[spec]: ../../recon/spec/behavior.md

## The package

```
bin/clang++.exe, clangd.exe, clang-scan-deps.exe, lld ...
lib/cmake/gcpp/                 the CMake package (find_package(gcpp))
lib/clang/24/include/cxx/meta   <meta>: reflection and the extensions
lib/clang/24/include/gtl/       library helpers (<gtl/preprocessor>, <gtl/wire>, <gtl/map>, ...)
x86_64-w64-mingw32/             the MinGW target's runtime and libc++
README-gcpp.md                  the package's own notes
```

The flags `-std=c++26 -freflection -ftoken-injection -fdecorators` switch everything on.
`-ftoken-reflections` adds `function_body_of` and related functions (spec 1.6).

Two targets on Windows:

| | MinGW (default) | MSVC (`--target=x86_64-pc-windows-msvc`) |
|---|---|---|
| Standard library | the package's libc++ | the Microsoft STL from Visual Studio |
| Needs | nothing | Visual Studio with the C++ tools and a Windows SDK |
| Links with | MinGW libraries | Visual Studio libraries (Qt's MSVC builds, say) |
| Debugging in VS Code | DWARF (no debugger in the package) | PDB, Visual Studio debugger |

The starters use MSVC by default and offer MinGW as an extra preset. `import std;` with the MinGW
target works **from ti-t167**.

## A CMake project

Copy `examples/starter` (or `examples/starter-native` if you need [native code](05-native-code.md)).
The only CMake file you edit is `CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.28)   # 3.28: C++ modules
project(starter LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)  # build/compile_commands.json, which clangd reads
find_package(gcpp REQUIRED)            # gcpp::gcpp and the native-code commands

add_executable(app src/main.cpp)
target_link_libraries(app PRIVATE gcpp::gcpp)   # the language flags
```

Link `gcpp::gcpp` to every target that uses the extensions. It carries the four flags, including
`-std=c++26`. Do not set `CMAKE_CXX_STANDARD`; CMake has no 26 for this compiler.

The other files, which you normally leave alone:

| File | What it is |
|---|---|
| `.env` | `GCPP_ROOT=D:/gcpp-clang-win64-ucrt`, the one machine-specific path. Not committed; `.env.example` is the template. An environment variable `GCPP_ROOT` or `-DGCPP_ROOT=` takes precedence. |
| `cmake/toolchain.cmake` | Reads `GCPP_ROOT`, sets the package's `clang++`, `llvm-rc`, and `clang-scan-deps` (for modules), makes `find_package(gcpp)` work, and links MinGW programs with `-static`. The target is not chosen here. |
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
target_compile_features(mylib PUBLIC cxx_std_23)   # CMake scans modules only with C++20 or later
```

`-std=c++23` from the feature comes before `gcpp::gcpp`'s `-std=c++26`, which wins.

### Native code

See [chapter 5](05-native-code.md#the-cmake-project). In short:

```cmake
add_native_project(native_code SOURCE_DIR native)          # native/ is its own CMake project
target_native_libraries(app PRIVATE native_code::cfg)       # app's compile-time code may call it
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
on macro names. It also runs native compile-time code, so constants that come from native code are
known in the editor. **From ti-t167** native code runs in a separate helper process by default, and
clangd no longer locks the native DLLs: it reloads them when they change, so a rebuild of the native
project no longer fails while the editor is open. Also **from ti-t167**, clangd covers the files in
`native/` after one build.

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
