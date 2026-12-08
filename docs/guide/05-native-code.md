# 5. Native compile-time code

[spec]: ../../recon/spec/behavior.md

The constant evaluator cannot read files, call a C library, or run fast loops over big data. Native
compile-time code can. Native code is a version of one of the program's modules: the same source,
compiled for the machine that compiles. The compiler loads it and calls it when the program calls the
function at compile time.

```
src/cfg.cppm, target version (the program's)       src/cfg.cppm, native version (in the compiler)
  @std::meta::native_consteval                       @std::meta::native_consteval_implementation
  consteval R load(std::string);     ── call ──▶     R load(std::string path) { std::ifstream ... }
```

The values are copied across, never shared, and each type must be able to cross (`wire<T>`, below).

## A module with two versions

The module declaration says which versions a module has: `target` (the default), `native`, or both. In
a module with both, `__GCPP_NATIVE__` is defined only in the native version, so one file holds both
sides:

```cpp
// src/cfg.cppm
native target module;                  // the global module fragment, introduced with the same words
#include <meta>
#include <string>
#include <utility>
#include <vector>
#ifdef __GCPP_NATIVE__
#include <fstream>
#endif
export native target module cfg;

namespace cfg {
#ifdef __GCPP_NATIVE__
@std::meta::native_consteval_implementation
export std::vector<std::pair<std::string, int>> load(std::string path) {
  std::vector<std::pair<std::string, int>> entries;
  std::ifstream in(path);
  // ... read name = value lines ...
  return entries;
}
#else
@std::meta::native_consteval
export consteval std::vector<std::pair<std::string, int>> load(std::string path);
#endif
}
```

The program imports the target version, as for any module, and calls the function at compile time:

```cpp
// src/main.cpp
import cfg;

consteval {
  for (const auto &[name, value] : cfg::load(CONFIG_FILE))
    queue_injection(^^{ constexpr int \(id(name)) = \(reflect_constant(value)); });
}
static_assert(port == 8080);
```

That is `examples/starter-native`, except that its `cfg.cppm` writes `load` once with
`@gtl::native_eval` (below): one constant per line of `config.txt`. A change to the file
recompiles `main.cpp`, because `CMakeLists.txt` lists it in `OBJECT_DEPENDS`.

The two versions are two modules with one name. The native one defines the function
(`@std::meta::native_consteval_implementation`), the target one declares a consteval function of the
same name and type (`@std::meta::native_consteval`) whose calls run it. They are matched by
qualified name, parameter types, and return type. Only functions and function templates at namespace
scope can be native, not member functions. A native call runs every time it is evaluated; results are
not cached.

`import cfg;` is the target version; `native import cfg;` would be the native version. Native code
uses `native import` to use other native modules of the program. A target unit should not write it
for a module it also imports: both versions declare `cfg::load`, and the program would break the
one-definition rule.

Code that needs a header of the machine that compiles goes under `__GCPP_NATIVE__`, or into a native
implementation unit (`native module cfg;`), which the target build skips.

### Written once: `@gtl::native_eval`

`@gtl::native_eval` (`#include <gtl/native>`) writes both declarations from one function: in the native
version the function as written, in the target version the consteval declaration.

```cpp
// src/text.cppm
native target module;
#include <gtl/native>
#include <fstream>
#include <string>
export native target module text;

@gtl::native_eval export std::string read_upper(std::string path) {
  std::ifstream in(path);
  std::string s(std::istreambuf_iterator<char>(in), {});
  for (char &c : s) c = std::toupper(c);
  return s;
}
```

```cpp
// src/main.cpp
import text;
constexpr const char *banner = define_static_string(read_upper("banner.txt"));   // runs natively
```

In the program `read_upper` is consteval, so it can be called only at compile time; native code that
writes `native import text;` gets the ordinary function.

## The CMake project

Nothing beyond the usual module setup:

```cmake
find_package(gcpp REQUIRED)            # gcpp::gcpp and the target_native_* commands
add_executable(app src/main.cpp)
target_sources(app PRIVATE FILE_SET CXX_MODULES FILES src/cfg.cppm)
target_link_libraries(app PRIVATE gcpp::gcpp)
```

The dependency scanner sees that `app` imports `cfg`, which has a native version, so the build compiles
that version into a shared library, the target `app.gcpp-native`, before the units that need it, and
the compiler loads it. Every target that links `gcpp::gcpp` gets such a native build; a unit nobody
needs natively is compiled empty there. Libraries work the same way: a library's module with both
versions gives its users both, each built with the library's own options.

The native build takes the program's options. What only the native code needs goes through the
`target_native_*` commands, `PRIVATE`, `PUBLIC` or `INTERFACE` as usual:

| Command | For the native build |
|---|---|
| `target_native_link_libraries` | libraries the native code links |
| `target_native_compile_definitions` | macros |
| `target_native_compile_options` | compiler options |
| `target_native_include_directories` | include directories |
| `target_native_link_options` | linker options |

The native build links only what these commands name, plus the native builds of the targets it links;
the program's other link libraries are not native code. An INTERFACE library can configure the native
builds of everything that links it:

```cmake
find_package(SQLite3 REQUIRED)
add_library(native_cfg INTERFACE)
target_native_compile_definitions(native_cfg INTERFACE SQLITE_THREADSAFE=1)
target_native_link_libraries(native_cfg INTERFACE SQLite::SQLite3)

add_executable(app src/main.cpp)
target_sources(app PRIVATE FILE_SET CXX_MODULES FILES src/sql.cppm src/sql_impl.cpp)
target_link_libraries(app PRIVATE gcpp::gcpp native_cfg)
```

Shared libraries the native code needs are found through their run paths; on Windows the package passes
their directories to the compiler. If one does not load, the error names it and the library that needs
it. Code built by another compiler (a C library, a binary-only SDK) is used from a native module: declare
it (`extern "C"`) and link it with `target_native_link_libraries`.

With the same target as the program (the default), native code can use the same libraries, such as
Qt's MSVC binaries. On the MSVC target it must use the DLL runtime (`/MD` or `/MDd`), which CMake's
default already does. `GCPP_NATIVE_TARGET` (a CMake variable or target property) builds the native code
for another target, for cross compilation; it is then configured as a separate build for the machine
that compiles.

### Without CMake

Prefer CMake. Another build system does what CMake does: it gives every source to the dependency
scanner (`clang-scan-deps`, P1689 format), which reports each compile the module versions need, in
order and with options, including the compiles of native versions and the shared library they go into.
A compile of the program is then given the module files as usual (`-fmodule-file=`) plus the native
module files and libraries (`-fnative-module-file=`, `-fnative-macro-lib=`; both may be repeated).

## Which types cross: `wire<T>`

These cross out of the box: arithmetic types, enumerations, `std::string`, standard containers,
`pair`, `tuple`, `optional`, and `expected`, whenever their elements cross. For your own aggregate,
write `@std::meta::wire` on it. Every member must be public and must cross:

Declared outside `#ifdef __GCPP_NATIVE__`, the types are in both versions of the module, so both
sides have them:

```cpp
// src/geo.cppm
native target module;
#include <meta>
#include <string>
#include <vector>
export native target module geo;

export namespace geo {
  @std::meta::wire struct point { double x, y; };
  @std::meta::wire struct shape { std::string name; std::vector<point> pts; };
}

namespace geo {
#ifdef __GCPP_NATIVE__
  @std::meta::native_consteval_implementation
  export double area(shape s) { /* shoelace formula */ }
#else
  @std::meta::native_consteval export consteval double area(shape);
#endif
}
```

```cpp
// src/main.cpp
import geo;

consteval geo::shape tri() { return {"triangle", {{0, 0}, {4, 0}, {0, 3}}}; }
static_assert(geo::area(tri()) == 6.0);
```

- A class you cannot change: `gtl::implement_wire<third::vec3>!();` at namespace scope
  (`#include <gtl/wire>`), in both versions of the module that uses it.
- Anything else: specialize `std::meta::wire<T>` with `to` and `from` by hand (spec 4.2).
- `info` and token sequences do not cross. Send text as a `std::string`.

### Views and arguments by reference

`std::string_view` and `std::span<T>` can be parameters. The native side receives `std::string` or
`std::vector<T>` (through `translate_wire`); they cannot be returned:

```cpp
@std::meta::native_consteval consteval int count(std::string_view);     // program
@std::meta::native_consteval_implementation int count(std::string s);   // native
```

Pointer and reference parameters cross the same way, if you define `wire<const T&>` (with only `to`)
and `translate_wire<const T&>` for them (spec 4.2, 4.3).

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

The name may start with `::`. A name equal to the function's own qualified name declares nothing more.

## Where it runs

The native code runs on the machine that compiles, in a separate helper process by default, for clang
as for clangd, so native code that crashes does not take the compiler down. clangd runs native calls too, so their results show
up in the editor.

Full rules: spec chapter 4.
