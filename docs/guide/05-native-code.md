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
recompiles `main.cpp`, because `CMakeLists.txt` lists it in `OBJECT_DEPENDS` (native code can also
record it with `depends_on`, below).

The two versions are two modules with one name. The native one defines the function
(`@std::meta::native_consteval_implementation`), the target one declares a consteval function of the
same name and type (`@std::meta::native_consteval`) whose calls run it. They are matched by
qualified name, parameter types, and return type. Only functions and function templates at namespace
scope can be native, not member functions.

`import cfg;` always gives the target version, in the program and in native code alike; there is no
`native import`. A native version is seen only by the compiler. Native code that imports another
module gets that module's target version, compiled for the native machine, and may call its native
functions at compile time.

Code that needs a header of the machine that compiles goes under `__GCPP_NATIVE__`, or into a native
implementation unit (`native module cfg;`), which the target build skips. In compile-time code,
`std::meta::is_native_module()` tells the two versions apart.

### When a call runs

A native call runs only in a constant evaluation that C++ requires: a `consteval` block, a
`constexpr` or `constinit` initializer, a template argument, a `static_assert`, or a call of a
consteval function outside one. A `constexpr` function that calls native code becomes consteval, so
`const int n = count("abc");` runs it too. Each evaluation runs the call again; results are not cached.

In a template, a call that does not depend on the template parameters is evaluated once, at the
definition, and every instantiation uses that value. In a `constexpr` function template the call
runs each time the function is evaluated, because the function becomes consteval:

```cpp
template <class T> int g() { return ct::next(); }             // one call, at the definition
template <class T> constexpr int f() { return ct::next(); }   // each evaluation of f runs it
```

### Written once: `@gtl::native_eval`

`@gtl::native_eval` (`#include <gtl/native>`, or `import gtl.native;`) writes both declarations from
one function: in the native version the function as written, in the target version the consteval
declaration.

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

In the program `read_upper` is consteval, so it can be called only at compile time; the native units of
`text` itself see the ordinary function. `@gtl::native_eval` exports both by default;
`@gtl::native_eval({.export_from_target = false})` keeps the target version for the module's own code.

`@gtl::native_only` and `@gtl::target_only` keep a declaration in one version only. The dropped one is
not parsed at all, so it may use what exists only in the other version:

```cpp
@gtl::native_only std::string read_file(std::string path) { /* std::ifstream ... */ }
@gtl::target_only consteval int table_size() { return 16; }
```

## The CMake project

Nothing beyond the usual module setup, with a Ninja generator:

```cmake
find_package(gcpp REQUIRED)            # gcpp::gcpp and the target_native_* commands
add_executable(app src/main.cpp)
target_sources(app PRIVATE FILE_SET CXX_MODULES FILES src/cfg.cppm)
target_link_libraries(app PRIVATE gcpp::gcpp)
```

The build finds that `app` uses `cfg`, which has a native version. Before compiling `app`, a native
step compiles that version for the machine that compiles and links it into a shared library,
`<build>/gcpp/native/app.native.dll` (`libapp.native.so` on Linux), which the compiler loads. Every
unit is compiled only in the versions something needs. Libraries work the same way: a library's
module with both versions gives its users both, each built with the library's own options.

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

Code built by another compiler (a C library, a binary-only SDK) is used from a native module: declare
it (`extern "C"`) and link it with `target_native_link_libraries`.

### Shared libraries

An imported target is linked through CMake's own properties. For a DLL whose import library lives
elsewhere, the `IMPORTED_LOCATION` tells the compiler where to load it from:

```cmake
add_library(jvm SHARED IMPORTED)                    # the DLL is in bin/server, its import library in lib
set_target_properties(jvm PROPERTIES
  IMPORTED_LOCATION "${JAVA_HOME}/bin/server/jvm.dll"
  IMPORTED_IMPLIB   "${JAVA_HOME}/lib/jvm.lib"
  INTERFACE_INCLUDE_DIRECTORIES "${JAVA_HOME}/include;${JAVA_HOME}/include/win32")
target_native_link_libraries(native_cfg INTERFACE jvm)
```

A target that names only the import library (FindJNI's `JNI::JVM`) gets the DLL's path beside it:
`target_native_link_libraries(native_cfg INTERFACE JNI::JVM "${JAVA_HOME}/bin/server/jvm.dll")`. A
`.dll` path is not linked; it only says where the DLL is. On Linux the library's run path does the
same. On Windows, `PATH` is not searched. A library that does not load is named in the error, with the
library that needs it.

### Targets and runtimes

With the same target as the program (the default), native code can use the same libraries, such as
Qt's MSVC binaries. On Windows the native build always uses the DLL C runtime (`/MD`, `/MDd`), also
when the program links the static one; libraries it links must use that runtime too.
`GCPP_NATIVE_TARGET` (a CMake variable or target property) builds the native code for another target,
for cross compilation; the native step compiles for the machine that compiles without a second
toolchain.

### Without CMake

Prefer CMake. Another build system runs the plan step, `clang-scan-deps -format=gcpp-plan`, on the
compilation database and a `targets.json` describing the targets. It writes `plan.json`: every native
compile and link, with complete commands, and the arguments each target's compiles add
(`-fnative-macro-lib=`, `-fnative-module-dir=`). The build runs those actions, then the program's
compiles with the arguments (spec 4.6).

## Where native code runs

The compiler runs native calls in its own process by default; clangd runs them in a helper process,
so native code that crashes does not take the editor down:

```
-fnative-calls=in-process      the compiler's default
-fnative-calls=isolated        in clang-native-helper, a separate process (clangd's default)
-fnative-calls=none            no native call runs
```

A module may ask for its calls to run isolated (a runtime that installs signal handlers, a JVM), in its
interface unit:

```cpp
export native target module jreflect;
using enum std::meta::native::execution_policy;           // in_process, isolated
std::meta::native::request_execution_policy!(isolated);
```

| Global setting | Module asks `isolated` | Module asks `in_process` |
|---|---|---|
| `in-process` | isolated | in-process |
| `isolated` | isolated | isolated; in-process with `-fnative-calls-override=permissive` |
| `none` | not run | not run |

A request that is not granted gives a warning. A call starts in the compiler's working directory;
changes it makes to the directory and to the signals the compiler relies on are undone when it returns.

clangd runs native calls too, so their results show up in the editor.

## Which types cross: `wire<T>`

These cross out of the box: arithmetic types, enumerations, `std::string`, standard containers,
`pair`, `tuple`, `optional`, and `expected`, whenever their elements cross. For your own aggregate,
write `@std::meta::wire` on it. Every member must be public and must cross.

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
- `info` and token sequences cross as their native counterparts (below). Classes that hold them do not.

### Views and arguments by reference

`std::string_view` and `std::span<T>` can be parameters. The native side receives `std::string` or
`std::vector<T>` (through `translate_wire`); they cannot be returned:

```cpp
@std::meta::native_consteval consteval int count(std::string_view);     // program
@std::meta::native_consteval_implementation int count(std::string s);   // native
```

Pointer and reference parameters cross the same way, if you define `wire<const T&>` (with only `to`)
and `translate_wire<const T&>` for them (spec 4.2, 4.3). A template type argument that is a pointer or
reference is replaced the same way.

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

## Asking the compiler from native code: `std::meta::native`

During a call, native code can ask the compiler about the program with the same functions as
`std::meta`, in `namespace std::meta::native` (from `<meta>`). `native::info` is a handle valid during
the call; a program's `info` argument arrives as one. Nothing in `native` changes the program: native
code returns what it wants generated, and the consteval caller injects it.

```cpp
// src/gen.cppm, a module with both versions
#ifdef __GCPP_NATIVE__
@std::meta::native_consteval_implementation
export std::string fields_csv(std::string type_name) {
  using namespace std::meta::native;
  auto here = access_context::current();
  info t = lookup(here.scope(), type_name);           // what the name means at the call
  if (t == info{}) throw exception("no type " + type_name, here.scope());
  std::string out;
  for (info m : nonstatic_data_members_of(t, here)) out += identifier_of(m) + ",";
  return out;
}
#else
@std::meta::native_consteval export consteval std::string fields_csv(std::string);
#endif

// src/main.cpp
import gen;
struct Row { int id; std::string name; };
static_assert(fields_csv("Row") == "id,name,");
```

- `lookup(scope, name)` finds what a name means there, `info{}` when nothing.
- `depends_on(path)` records that the compilation read a file, so the build reruns it when the file
  changes. It returns the path made absolute, relative to the calling source's directory:
  `std::ifstream in(depends_on("schema/shop.txt"));`.
- `error_in_file(path, line, column, message)` reports an error in a file the native code read;
  `error_at(r, message)` at a declaration. Evaluation goes on.
- `std::meta::native::token_sequence` is the native counterpart of a token sequence: a native function
  may take `^^{ ... }` and return tokens the program injects. `gtl::split_commas`, `tokenize`, `id` and
  the other builders work on it.
- A `native::exception` that leaves the function is a `std::meta::exception` at the call.

Full rules: spec chapter 4.
