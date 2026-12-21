# Starter: a new Generative C++ (gcpp) project

A minimal CMake project to copy when starting something new. `src/main.cpp`
uses each extension once: reflection (the name of an enumerator), a macro
(`square!`) and a decorator (`@with_id`). It prints `green 9 w 42`.
`../starter-native` is the same plus native compile-time code.

## Start a project from it

1. Copy this directory.
2. Copy `.env.example` to `.env` and set `GCPP_ROOT` to the top directory of
   the gcpp package.
3. Build:
   ```powershell
   cmake --preset default
   cmake --build build
   build\app.exe
   ```
4. Open the directory in VS Code with the clangd extension installed.

CMake (3.31 or newer: the presets file has comments) and Ninja are needed.
The preset `default` compiles for the MSVC ABI, so programs can link libraries
built with Visual Studio; it needs Visual Studio installed. The preset `mingw`
uses the compiler's own target and needs no Visual Studio. `CMakePresets.json`
says in its comments how to write another preset.

## What you edit, what you leave

| File | Edit? | What it is |
|---|---|---|
| `CMakeLists.txt` | **yours** | An ordinary CMakeLists.txt: your targets and sources. `find_package(gcpp REQUIRED)` gives the target `gcpp::gcpp`, which carries the language flags (`-std=c++26 -freflection -ftoken-injection -fdecorators`); link it to every target that uses the extensions. |
| `src/` | **yours** | Your code. |
| `.env` | once | The one path of your machine (`GCPP_ROOT`). Not committed (`.gitignore`). `.env.example` is the committed template. |
| `cmake/toolchain.cmake` | no | Picks the compiler. CMake reads it before `project()`, so `CMakeLists.txt` never names a compiler. It finds the package from `.env` and uses the package's own toolchain file, which also makes `find_package(gcpp)` and `import std` work; it links MinGW programs statically. |
| `CMakePresets.json` | to add configurations | The configurations: `cmake --preset default` means `cmake -S . -B build -G Ninja --toolchain cmake/toolchain.cmake -DCMAKE_CXX_COMPILER_TARGET=x86_64-pc-windows-msvc -DCMAKE_BUILD_TYPE=Debug`. `release` builds into `build-release/`, `mingw` (the compiler's own target) into `build-mingw/`. Its comments say how to write another. |
| `cmake/vscode-settings.json.in` | no | Template that `CMakeLists.txt` copies to `.vscode/settings.json` at configure time, with the path of the package's clangd filled in. |
| `.vscode/launch.json`, `.vscode/extensions.json` | no | Debugging the selected target with F5, and the recommended extensions (see Editor). |
| `.gitignore` | no | Keeps `build/`, `.env` and the generated `.vscode/settings.json` out of git. |

Generated, never edited: `build/` (including `build/compile_commands.json`,
which clangd reads) and `.vscode/settings.json`.

## Editor (VS Code)

Configure once (`cmake --preset default`); that writes `.vscode/settings.json`,
which:

- points the clangd extension at the package's `clangd.exe` (a stock clangd
  does not know the syntax);
- passes `--compile-commands-dir=build`, so files outside the project, such as
  library headers reached by go-to-definition, are parsed with the project's
  flags;
- turns off the Microsoft C++ extension's IntelliSense, which does not know
  the syntax either.

Debugging: `.vscode/launch.json` has one configuration that runs the target
selected in the CMake Tools status bar (`${command:cmake.launchTargetPath}`),
so new targets need no change. Press F5; CMake Tools builds the target first.
It uses the Visual Studio debugger of the C/C++ extension, which reads the PDB
files of the preset `default` (MSVC ABI); programs of the preset `mingw` carry
DWARF, which it cannot read. `.vscode/extensions.json` lists the three
extensions used.

If a dependency adds its own `-std=` flag (Qt adds `-std=c++17`), put a
`.clangd` file next to `CMakeLists.txt` to remove it for headers:

```yaml
CompileFlags:
  Remove: [-std=c++17]
```

See `../starter-native` for native compile-time code (a library run by the
compiler), and `../qt-counter` for a larger project: Qt with the MSVC ABI,
C++ modules, and macros imported from the preprocessor.
