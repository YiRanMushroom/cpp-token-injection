# Starter: a new project with the token-injection Clang

A minimal CMake project to copy when starting something new. `src/main.cpp`
uses each extension once: reflection (the name of an enumerator), a macro
(`square!`) and a decorator (`@with_id`). It prints `green 9 w 42`.
`../starter-native` is the same plus native compile-time code.

## Start a project from it

1. Copy this directory.
2. Copy `.env.example` to `.env` and set `TI_CLANG_BIN` to the `bin` directory
   of the compiler package.
3. Build:
   ```powershell
   cmake --preset debug
   cmake --build build
   build\app.exe
   ```
4. Open the directory in VS Code with the clangd extension installed.

CMake (3.28 or newer) and Ninja are needed. Visual Studio is not.

## What you edit, what you leave

| File | Edit? | What it is |
|---|---|---|
| `CMakeLists.txt` | **yours** | An ordinary CMakeLists.txt: your targets and sources. Link `token_injection` to every target that uses the extensions; it carries the flags. |
| `src/` | **yours** | Your code. |
| `.env` | once | The one path of your machine (`TI_CLANG_BIN`). Not committed (`.gitignore`). `.env.example` is the committed template. |
| `cmake/toolchain.cmake` | no | Picks the compiler. CMake reads it before `project()`, so `CMakeLists.txt` never names a compiler. Also links programs statically and makes `add_native_library` available. Its comments say how to switch to the MSVC ABI if you link MSVC-built libraries. |
| `CMakePresets.json` | rarely | Saves typing: `cmake --preset debug` means `cmake -S . -B build -G Ninja --toolchain cmake/toolchain.cmake -DCMAKE_BUILD_TYPE=Debug`. The preset `release` builds into `build-release/`. Add a preset here if you want another configuration. |
| `cmake/vscode-settings.json.in` | no | Template that `CMakeLists.txt` copies to `.vscode/settings.json` at configure time, with the path of the package's clangd filled in. |
| `.gitignore` | no | Keeps `build/`, `.env` and the generated `.vscode/settings.json` out of git. |

Generated, never edited: `build/` (including `build/compile_commands.json`,
which clangd reads) and `.vscode/settings.json`.

## Editor (VS Code)

Configure once (`cmake --preset debug`); that writes `.vscode/settings.json`,
which:

- points the clangd extension at the package's `clangd.exe` (a stock clangd
  does not know the syntax);
- passes `--compile-commands-dir=build`, so files outside the project, such as
  library headers reached by go-to-definition, are parsed with the project's
  flags;
- turns off the Microsoft C++ extension's IntelliSense, which does not know
  the syntax either.

If a dependency adds its own `-std=` flag (Qt adds `-std=c++17`), put a
`.clangd` file next to `CMakeLists.txt` to remove it for headers:

```yaml
CompileFlags:
  Remove: [-std=c++17]
```

See `../starter-native` for native compile-time code (a library run by the
compiler), and `../qt-counter` for a larger project: Qt with the MSVC ABI,
C++ modules, and macros imported from the preprocessor.
