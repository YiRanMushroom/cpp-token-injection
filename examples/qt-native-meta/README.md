# Qt's meta-object builder at compile time

Compile-time code calls Qt. `qtmeta::build` is native code in the module `qtmeta`, linked against Qt6Core
from Qt's official MSVC binaries. The compiler runs it when `main.cpp` is compiled: Qt's `QMetaObjectBuilder`
builds the meta-object of a counter (superclass `QObject`, signal `valueChanged(int)`, slot `increment()`,
property `int value` with that notify signal).

- `types.hpp`: the types that cross between the program and the native code, made wire types with
  `std::meta::wire_as`: the description (`qtmeta::description`) and the tables (`qtmeta::tables`).
- `qtmeta.cppm`: the module in two versions (`export native target module qtmeta;`). The native version hands
  the description to `QMetaObjectBuilder` and returns the meta-object's tables: `QMetaObject::d.data` (the
  header and its sections), the string table, and what Qt reads back from them (the method signatures, the
  properties). The target version declares `build` with `@std::meta::native_consteval`.
- `main.cpp`: imports `qtmeta` and checks the tables with `static_assert` (the method signatures, the
  property, the class name as string 0, the counts in the header). The program prints the revision and the
  size of the data table, both computed at compile time.

## Build and run

```
cmake -G Ninja -S . -B build -DCMAKE_TOOLCHAIN_FILE=<package>/lib/cmake/gcpp/gcpp-toolchain.cmake ^
  -DCMAKE_CXX_COMPILER_TARGET=x86_64-pc-windows-msvc -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_PREFIX_PATH=D:/Qt/6.12.1/msvc2022_64
cmake --build build
build\app.exe
```

It prints `OK (meta-object built at compile time: revision 13, 35 ints of data)` with Qt 6.12.

The build compiles qtmeta's native version into the native library and the compiler loads it while it
compiles `main.cpp`. Only the native version uses Qt, so Qt is a native link library:

```cmake
find_package(Qt6 REQUIRED COMPONENTS Core CorePrivate)
target_native_link_libraries(app PRIVATE Qt6::Core Qt6::CorePrivate)
```

Qt6Core is an imported shared library, so the compiler finds `Qt6Core.dll` from the target; nothing goes on
the `PATH`. The native code is compiled for the program's target, here MSVC, which Qt's binaries need.

Requirements: Windows with Visual Studio (MSVC tools and a Windows SDK), Qt for MSVC, CMake 3.28 and Ninja,
and the gcpp package (`gcpp-clang-win64-ucrt`).

## Two things the example needed

- **Qt's `signals` and `slots` macros.** Qt's headers define `signals` and `slots` as macros. A member of that
  name in a type the native code sees (`d.signals`) does not compile, so the description has `signal_list` and
  `slot_list`.
- **The types of the native signature are exported.** The compiler generates a translation unit that imports
  the module and calls the native function; the native code is what the module makes visible. `qtmeta.cppm`
  includes `types.hpp` in its global module fragment, so it exports the types with using-declarations
  (`using qtmeta::tables;` and so on).
