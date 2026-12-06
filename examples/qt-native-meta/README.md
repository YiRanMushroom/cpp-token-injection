# Qt's meta-object builder at compile time

Compile-time code calls Qt. `qtmeta::build` is native code (`@native_consteval_implementation_as`) in the module
`qtmeta`, built for the MSVC target and linked against Qt6Core from Qt's official MSVC binaries. The compiler
runs it when `main.cpp` is compiled: Qt's `QMetaObjectBuilder` builds the meta-object of a counter (superclass
`QObject`, signal `valueChanged(int)`, slot `increment()`, property `int value` with that notify signal).

- `types.hpp`: the types that cross between the program and the native code, made wire types with
  `std::meta::wire_as`: the description (`qtmeta::description`) and the tables (`qtmeta::tables`).
- `qtmeta.cppm`: the native code. It hands the description to `QMetaObjectBuilder` and returns the meta-object's
  tables: `QMetaObject::d.data` (the header and its sections), the string table, and what Qt reads back from them
  (the method signatures, the properties).
- `main.cpp`: declares `qtmeta::build` with `@native_consteval_as` and checks the tables with `static_assert`
  (the method signatures, the property, the class name as string 0, the counts in the header). The program
  prints the revision and the size of the data table, both computed at compile time.

## Build and run

    powershell -File build.ps1 -Clang <package>\bin -Qt D:\Qt\6.12.1\msvc2022_64

Three configurations were tried:

| Command line | Native code | Program |
|---|---|---|
| (default) | MSVC target, `/MD`, `Qt6Core` | the compiler's own target (mingw) |
| `-ProgramTarget x86_64-pc-windows-msvc` | MSVC target, `/MD`, `Qt6Core` | MSVC target |
| `-Runtime debug` | MSVC target, `/MDd`, `Qt6Cored` | mingw |

The native code's target and runtime come from its module file (`qtmeta.pcm`), not from the program's command
line. Output goes to `build\<runtime>`. The compiler loads `qtmeta.dll`, so Qt's `bin` directory is on the
`PATH` while `main.cpp` is compiled.

Requirements: Windows with Visual Studio (MSVC tools and a Windows SDK), Qt for MSVC, and the Windows package of
the token-injection Clang (`clang-token-injection-win64-ucrt`).

## Two things the example needed

- **Qt's `signals` and `slots` macros.** Qt's headers define `signals` and `slots` as macros. A member of that
  name in a type the native code sees (`d.signals`) does not compile, so the description has `signal_list` and
  `slot_list`.
- **The types of the native signature are exported.** The compiler generates a translation unit that imports
  the module and calls the native function; the native code is what the module makes visible. `qtmeta.cppm`
  includes `types.hpp` in its global module fragment, so it exports the types with using-declarations
  (`using qtmeta::tables;` and so on) next to `build`.

Also: an MSVC DLL exports only what it names. `build.ps1` writes a `.def` with the native functions (those of
namespace `qtmeta`, from `llvm-nm`).
