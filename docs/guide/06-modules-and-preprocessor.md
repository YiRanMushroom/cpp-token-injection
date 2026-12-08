# 6. Modules and preprocessor macros

[spec]: ../../recon/spec/behavior.md

## What a module exports

Everything crosses a module boundary like ordinary C++: macros, decorators, token sequences, and
classes as their decorators left them.

```cpp
// lib.cppm
module;
#include <meta>
export module lib;
using namespace std::meta;
using seq = token_sequence;

@std::meta::macro
export consteval seq twice(seq, seq args) { return ^^{ (\(args)) * 2 }; }   // exports twice! too

export consteval decorator_result traced(info) { return add_members(^^{ int traced = 1; }); }

consteval decorator_result with_id(info) { return add_members(^^{ int id = 7; }); }
@with_id export struct Widget { };               // importers see Widget with id
```

```cpp
// user.cpp
import lib;
@traced struct T { };
int main() { Widget w; return w.id + twice!(4) + T{}.traced; }
```

A plain macro declaration is exported with `export consteval show!(int) = show_int;`.

### Generated code is parsed where it lands (lesson from the Qt example)

What a decorator or macro produces is parsed at the decorated declaration or the call, in the
importer, and names in it are looked up there. A header in the library's global module fragment does
not reach importers. So:

- **Pin names with reflections**, and the importer needs no header for them:

```cpp
@std::meta::macro
export consteval seq field(seq, seq name) {
  return ^^{ \(^^std::optional)<\(^^std::string)> \(name) = \(^^std::nullopt); };
}
```

- Non-member operators and free functions declared in the global module fragment are still not
  found from the importer: `\(^^std::string)("a") + x` fails there. Call an **exported** helper of
  the library instead. Helpers that generated code calls by name must be exported, even "detail" ones.
- Otherwise the importer includes the headers the code names. `examples/qt-counter/modules/counter.cppm`
  includes `QtCore/qobject.h` and `QtCore/qtmochelpers.h` itself, because `@qt::object` generates code
  that names Qt's macros and helpers.

### A header library as a module

Keep the header as the one source, and make the module from it:

```cpp
// qt_meta.cppm
module;
#include <meta>                  // everything qt_meta.hpp includes, in the global module fragment ...
#include <QtCore/qobject.h>
export module qt_meta;

export {
#include "qt_meta.hpp"           // ... so that this adds only the library itself, exported
}
```

### Reflection of modules

`reflect_module!(a.b)` reflects an imported module, and `current_module()` reflects the current one.
`add_module_export(^^entity)` exports an entity from code, as if declared `export`. Given a module, it
acts like `export import`. `is_exported(^^e)` tests it (spec 5.2 to 5.4).

## Preprocessor macros through a module

A named module exports no `#define`s. To give importers what a header offers only as preprocessor
macros, keep the macro definitions in the module and export C++ macros that forward to them:

```cpp
// lib.cppm
module;
#include <meta>
#include <gtl/preprocessor>
#include "legacy.h"              // #define DECLARE_HANDLE(T) struct T##_handle { T *p; const char *n = #T; };
export module lib;               //  #define WHERE __FILE__ ":" STR(__LINE__)
using namespace std::meta;

constexpr auto legacy_macros = macro_definitions_of(current_preprocessor_context());
consteval {
  queue_injection(gtl::import_macro(legacy_macros, "DECLARE_HANDLE", "declare_handle", true));
  queue_injection(gtl::import_macro(legacy_macros, "WHERE", "where", true));
}
```

```cpp
// user.cpp
import lib;
struct Window;
declare_handle!(Window)          // struct Window_handle { Window *p; const char *n = "Window"; };
const char* w = where!();        // "user.cpp" ":" "10": the importer's file and line
```

`gtl::import_macro(definitions, "PP_NAME", "new_name", exported)` returns the declaration of
`new_name!`. The forwarding macro expands with the macros the library saw, and with the translation
unit and place of the call. So `#x`, `x##y`, `__FILE__`, `__LINE__`, and `__COUNTER__` come out as if
the importer had written the preprocessor macro itself.

For anything `import_macro` does not fit, write the forwarding macro by hand with `preprocess`. Qt's
`qDebug()` is an object-like macro used as `qDebug() << x`:

```cpp
consteval token_sequence debug_impl(token_sequence, token_sequence args) {
  auto user = current_preprocessor_context();
  return preprocess(qt_macros, translation_unit_of(user), evaluation_place_of(user),
                    tokenize("qDebug()") + ^^{ << \(args) });
}
export consteval debug!(...) = debug_impl;       // qt::debug!("value" << v)
```

Write the macro name with `tokenize("NAME")`, not inside `^^{ }`, where the preprocessor would replace
it at once.

### `windows.h` and other big headers

Forwarded macros expand in the importer, so the typedefs their expansions name must reach it:

```cpp
export using ::WORD;                 // LOWORD(l) is ((WORD)(((DWORD_PTR)(l)) & 0xffff))
export using ::DWORD_PTR;
consteval { queue_injection(gtl::import_macro(c_macros, "LOWORD", "loword", true)); }
```

To keep only one header's macros, take the definitions in a partition that includes only that header:

```cpp
module;
#include <cerrno>
#include <meta>
export module cmacros:errno_defs;    // no windows.h here: its E... names stay out
export constexpr std::meta::info errno_macros =
    std::meta::macro_definitions_of(std::meta::current_preprocessor_context());
```

What cannot be forwarded (from the Qt example):

| Kind | Example | Instead |
|---|---|---|
| tested in `#if` / `#ifdef` | `QT_VERSION`, `QT_DEBUG` | the importer includes the header, or the library exports a `constexpr` value (`export constexpr int lib_version = LIB_VERSION;`) |
| keyword-like | `Q_SIGNALS:`, `emit` | spell it out: `public:`, a plain call |
| configuration the header reads | `QT_MESSAGELOGCONTEXT` | `#define` it in the library before the include; the kept definitions carry the choice to importers |

`preprocessor_definitions(defs)` lists the kept macros as name and replacement pairs, for queries.
Keeping all definitions costs little: with `windows.h` and Qt, the module file grew by 4.4%.

## Modules without CMake

```
clang++ <flags> --precompile lib.cppm -o lib.pcm
clang++ <flags> -fmodule-file=lib=lib.pcm -c user.cpp -o user.o
```

On the MSVC target an importer must be compiled with the module's `_DEBUG`, `_DLL`, and `_MT`, that
is, the same build type and `-fms-runtime-lib`. CMake does this for you.

Full rules: spec 3.8, 3.9, and chapter 5.
