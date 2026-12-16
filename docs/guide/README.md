# Generative C++ (gcpp): developer guide

gcpp is C++26 with reflection plus a few extensions, implemented in a Clang fork. You write code that
writes code, in ordinary C++ that runs at compile time:

| Feature | What you write | What it does |
|---|---|---|
| Token sequences | `^^{ int \(name) = 0; }` | a piece of source code as a value |
| Injection | `consteval { queue_injection(tokens); }` | puts those tokens into the program |
| Macros | `square!(x)`, `obj.len!()`, `GL_TRIANGLES` | a consteval function that returns tokens, called like a function |
| Decorators | `@with_id struct W { };` | a consteval function that receives the declaration and changes or extends it |
| Native code | `@gtl::native_eval` | compile-time functions written as ordinary compiled C++ (files, libraries) |
| Preprocessor import | `gtl::import_c_macros(...)` | turns a header's `#define`s into macros a module can export |
| `structural_interface` | a trait specialization | classes with private members as template arguments |
| Smaller additions | `static { }`, `({ ... })`, `operator return void` | run once; block expressions; a value for falling off the end |

All of it builds on standard C++26 reflection (`^^T`, `[: r :]`, `std::meta::info`, `template for`).

The guide shows how to write it. The specification has the full rules, in two versions: the default
language, `recon/spec/archive/behavior-restrictive.md`, and the one `-fexperimental-macro-support`
turns on, `recon/spec/behavior.md`. They differ only in how templates read macros
([chapter 3](03-macros.md#macros-in-templates-two-modes)).

## Install

1. Unpack `gcpp-clang-win64-ucrt.zip` anywhere, for example `D:\gcpp-clang-win64-ucrt`.
2. For CMake projects, install CMake 3.28 or newer (3.31 for the starters' presets) and Ninja. For the
   MSVC target (the starters' default), install Visual Studio with the C++ tools; Clang finds it by
   itself.
3. In VS Code, install the extensions clangd, CMake Tools, and C/C++ (only its debugger is used).

One file, from the command line:

```
D:\gcpp-clang-win64-ucrt\bin\clang++ -std=c++26 -freflection -ftoken-injection -fdecorators -static hello.cpp -o hello.exe
```

The default target is MinGW, with everything in the package. `-static` makes the program run
without the package on the `PATH`. Add `--target=x86_64-pc-windows-msvc` for the Microsoft ABI.

## Five minutes

```cpp
#include <meta>
#include <print>

using namespace std::meta;

// A macro: square!(x) becomes ((x) * (x)).
consteval token_sequence square_impl(token_sequence, token_sequence args) {
  return ^^{ ((\(args)) * (\(args))) };
}
consteval square!(...) = square_impl;

// A decorator: @with_id adds a member to the class.
consteval decorator_result with_id(info) { return add_members(^^{ int id = 42; }); }

@with_id struct widget { int size = 3; };

// Injection: declarations written by code.
consteval {
  for (int i = 1; i <= 3; ++i)
    queue_injection(^^{ constexpr int \(id("level_", i)) = \(reflect_constant(i * 10)); });
}

int main() {
  widget w;
  std::println("{} {} {}", square!(1 + 2), w.id, level_3);   // 9 42 30
}
```

A new CMake project needs only the package's toolchain file:

```
cmake -G Ninja -S . -B build -DCMAKE_TOOLCHAIN_FILE=D:/gcpp-clang-win64-ucrt/lib/cmake/gcpp/gcpp-toolchain.cmake
```

Or start from a starter, which adds presets and VS Code settings:

```powershell
robocopy examples\starter myproject /E /XD build build-mingw build-release   # or starter-native
cd myproject
copy .env.example .env                       # set GCPP_ROOT=D:/gcpp-clang-win64-ucrt
cmake --preset default                       # MSVC ABI; `cmake --preset mingw` needs no Visual Studio
cmake --build build
build\app.exe                                # green 9 w 42
```

Open the folder in VS Code. Configuring has already written `.vscode/settings.json`, which points
clangd at the package's own clangd. F5 builds and debugs the target selected in CMake Tools.
[Setup](01-setup.md) explains each file.

## Contents

1. [Setup](01-setup.md): the package, the macro mode, CMake, `import std`, VS Code and clangd, debugging, profiling
2. [Token sequences and injection](02-tokens-and-injection.md): `^^{ }`, `\( )`, `consteval { }`, `queue_injection`, `is_well_formed`, `current_input`
3. [Macros](03-macros.md): `name!(...)`, receivers, overloads, macros without `!`, operator macros, the two template modes
4. [Decorators](04-decorators.md): `@d`, when they run, what they return, templates, `replace`, `static { }`
5. [Native compile-time code](05-native-code.md): `@gtl::native_eval`, `wire<T>`, the CMake project, execution policy, `std::meta::native`
6. [Modules and preprocessor macros](06-modules-and-preprocessor.md): exporting macros and decorators, `import_c_macros`, `import_macro`, `IF!`
7. [`structural_interface`](07-structural-interface.md): class types with private members as template arguments
8. [Library helpers](08-library.md): `std::meta` helpers and queries, `gtl`
9. [Recipes](09-recipes.md): patterns from the examples, and advice for library and generator authors
10. [Pitfalls](10-pitfalls.md): the non-obvious ones

## Versions

The guide matches ti-t232. The package's `VERSION` file holds the fork's commit hash and build date
(`5888930ba284 2026-12-16...`), not the tag.

## Examples in the repository

| Directory | Shows |
|---|---|
| `examples/starter` | a minimal CMake project: reflection, a macro, a decorator |
| `examples/starter-native` | the same plus native code that reads a config file while compiling |
| `examples/qt-counter` | Qt Widgets without moc: decorators generate the meta-object; C++ modules; Qt's preprocessor macros through a module |
| `examples/mixin` | decorators and token reflections patching a class (Linux, libstdc++) |
