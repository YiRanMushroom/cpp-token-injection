# 5. Native compile-time code

[spec]: ../../recon/spec/behavior.md

The constant evaluator cannot read files, call a C library, or run fast loops over big data. Native
compile-time code can. You write the function as ordinary C++ in a module, build it as a shared
library for the machine that compiles, and the compiler loads it and calls it when the program calls
the function at compile time.

```
program (src/main.cpp)                          native code (native/cfg.cppm, a DLL)
  @std::meta::native_consteval                    @std::meta::native_consteval_implementation
  consteval R load(std::string);   ── call ──▶    R load(std::string path) { std::ifstream ... }
```

The values are copied across, never shared, and each type must be able to cross (`wire<T>`, below).

## The two sides

Native side, an ordinary module. The function is exported and has a body:

```cpp
// native/cfg.cppm
module;
#include <meta>
#include <fstream>
#include <string>
#include <utility>
#include <vector>
export module cfg;

export namespace cfg {
@std::meta::native_consteval_implementation
std::vector<std::pair<std::string, int>> load(std::string path) {
  std::vector<std::pair<std::string, int>> entries;
  std::ifstream in(path);
  // ... read name = value lines ...
  return entries;
}
}
```

Program side: the same name and types, `consteval`, no body:

```cpp
namespace cfg {
@std::meta::native_consteval consteval std::vector<std::pair<std::string, int>> load(std::string path);
}

consteval {
  for (const auto &[name, value] : cfg::load(CONFIG_FILE))
    queue_injection(^^{ constexpr int \(id(name)) = \(reflect_constant(value)); });
}
static_assert(port == 8080);
```

That is `examples/starter-native`: one constant per line of `config.txt`. A change to the file
recompiles `main.cpp`, because `CMakeLists.txt` lists it in `OBJECT_DEPENDS`.

The two functions are matched by qualified name, parameter types, and return type. Only functions and
function templates at namespace scope can be native, not member functions. A native call runs every
time it is evaluated; results are not cached.

## The CMake project

The native code is a CMake project of its own, in `native/`, built for the machine that compiles:

```cmake
# native/CMakeLists.txt
cmake_minimum_required(VERSION 3.28)
project(starter_native_code LANGUAGES CXX)
find_package(gcpp REQUIRED)                 # native_library()

add_library(cfg SHARED)
target_sources(cfg PUBLIC FILE_SET CXX_MODULES FILES cfg.cppm)
native_library(cfg)                         # cfg is native code for the compiler
```

Native libraries may link other libraries with `target_link_libraries`, as usual. Such a library
needs `native_library()` only if the program's compile-time code calls its functions directly;
otherwise it just links. How the native
project is built (compiler, target, build type) is said only by its own `native/CMakePresets.json`.
The starter has `default` (MSVC, Release) and `mingw`, and both reuse `../cmake/toolchain.cmake`.

The program's `CMakeLists.txt`:

```cmake
find_package(gcpp REQUIRED)
set(NATIVE_PRESET default CACHE STRING "preset of native/CMakePresets.json")
add_native_project(native_code SOURCE_DIR native PRESET ${NATIVE_PRESET})

add_executable(app src/main.cpp)
target_link_libraries(app PRIVATE gcpp::gcpp)
target_native_libraries(app PRIVATE native_code::cfg)   # passes the native options to app's compiles
```

`add_native_project(name SOURCE_DIR dir [PRESET p])` configures `dir` as `cmake --preset p` would
there, and builds it at every build. The preset defaults to `default`. A change in `native/` rebuilds
it and recompiles the targets that use it. The program's own preset sets `NATIVE_PRESET` (the
starter's `mingw` preset sets it to `mingw`).

The native target is independent of the program's target. MSVC native code can use MSVC-built
libraries, such as Qt's. It must use the DLL runtime (`/MD`), which CMake's default already does.

### Without CMake

Prefer CMake. By hand, the steps are:

```
clang++ <flags> --precompile geo.cppm -o geo.pcm
clang++ <flags> -shared geo.pcm -o geo.dll
clang++ <flags> main.cpp -fnative-module-file=geo.pcm -fnative-macro-lib=geo.dll
```

Both `-fnative-*` options may be repeated. Whoever imports a module whose compile-time functions need
native code passes the same options. On the MSVC target the native code also needs
`-fms-runtime-lib=dll`, and the DLL must export the native functions; `native_library()` does both
(it sets `WINDOWS_EXPORT_ALL_SYMBOLS`).

## Which types cross: `wire<T>`

These cross out of the box: arithmetic types, enumerations, `std::string`, standard containers,
`pair`, `tuple`, `optional`, and `expected`, whenever their elements cross. For your own aggregate,
write `@std::meta::wire` on it. Every member must be public and must cross:

```cpp
// geo_types.hpp: included by the program and exported by the native module
#pragma once
#include <meta>
#include <string>
#include <vector>

namespace geo {
  @std::meta::wire struct point { double x, y; };
  @std::meta::wire struct shape { std::string name; std::vector<point> pts; };
}
```

Share the types through one header, say `include/geo_types.hpp`. The program includes it, and the
native module exports it (the headers it pulls in are already in the global module fragment). Both
CMake projects add the directory: `target_include_directories(app PRIVATE include)` and, in `native/`,
`target_include_directories(geo PRIVATE ../include)`.

```cpp
// geo.cppm
module;
#include <meta>
#include <string>
#include <vector>
export module geo;

export {
#include "geo_types.hpp"
}

export namespace geo {
  @std::meta::native_consteval_implementation
  double area(shape s) { /* shoelace formula */ }
}
```

```cpp
// main.cpp
#include "geo_types.hpp"
namespace geo { @std::meta::native_consteval consteval double area(shape); }

consteval geo::shape tri() { return {"triangle", {{0, 0}, {4, 0}, {0, 3}}}; }
static_assert(geo::area(tri()) == 6.0);
```

- A class you cannot change: `gtl::implement_wire<third::vec3>!();` at namespace scope
  (`#include <gtl/wire>`). The native module must still export the type, for example
  `export namespace third { using third::vec3; }`.
- Anything else: specialize `std::meta::wire<T>` with `to` and `from` by hand (spec 4.2).
- `info` and token sequences do not cross. Send text as a `std::string`.

### Views and arguments by reference

`std::string_view` and `std::span<T>` can be parameters. The native side receives `std::string` or
`std::vector<T>` (through `translate_wire`); they cannot be returned:

```cpp
@std::meta::native_consteval consteval int count(std::string_view);     // program
@std::meta::native_consteval_implementation int count(std::string s);   // native
```

**From ti-t167**, pointer and reference parameters cross the same way, if you define
`wire<const T&>` (with only `to`) and `translate_wire<const T&>` for them (spec 4.2, 4.3). With
ti-t166 they are rejected ("pointers do not cross").

## Getting a string into the program

A native function returns `std::string`. A `std::string` cannot survive into run time, so wrap it
with `define_static_string`:

```cpp
@std::meta::native_consteval consteval std::string describe(shape);
constexpr const char* desc = define_static_string(geo::describe(tri()));   // "triangle with 3 points"
```

For a vector, use `define_static_array`. For declarations, inject them, as the config example does.

## Templates

Template arguments are passed along. The native template is instantiated on demand and cached in
`-fnative-cache-path` (an implementation default if not given):

```cpp
@std::meta::native_consteval template <class... Args> consteval std::string fmt(std::string f, Args... args);
static_assert(geo::fmt("{} {}", 1, 2.5) == "1 2.5");
```

```cpp
@std::meta::native_consteval_implementation
template <class... Args> std::string fmt(std::string f, Args... args) {
  return std::vformat(f, std::make_format_args(args...));
}
```

## Errors

Return `std::expected` from a function that can fail:

```cpp
@std::meta::native_consteval consteval std::expected<int, std::string> parse(std::string);
static_assert(!geo::parse("x").has_value());
```

An exception whose type crosses (a `@std::meta::wire` struct) is rethrown at the call and can be
caught in consteval code. Any other exception is a compile error.

Mismatches are reported at the call: no native code was given, no function of that name, or a
different signature (the error lists the ones that exist).

## Another name

Either decorator may take a qualified name: the name under which **this** function is known. The
other side then matches that name:

```cpp
// native
export namespace fast {
  @std::meta::native_consteval_implementation(geo::perimeter_points)
  int points_impl(geo::shape s) { return int(s.pts.size()); }
}
// program
namespace app {
  @std::meta::native_consteval(geo::perimeter_points) consteval int points(geo::shape);
}
```

**From ti-t167**: a name with a leading `::` (with ti-t166 write it without), and a name equal to the
function's own qualified name, which then declares nothing more (ti-t166 reports a redeclaration).

## Where it runs

The native code runs on the machine that compiles, inside the compiler process with ti-t166.
**From ti-t167** it runs in a separate helper process by default, for clang as for clangd, so native
code that crashes does not take the compiler down. clangd runs native calls too, so their results show
up in the editor.

Full rules: spec chapter 4.
