# metalib

> **This copy is a fork** of [YiRanMushroom/metalib](https://github.com/YiRanMushroom/metalib) at upstream commit
> `437f624` (2026-11), kept in the token-injection repository. It adds a **dual mode** (below): the same generation
> logic compiles as compile-time code on `std::meta`, or as run-time code inside a native function of the compiler
> (`std::meta::native_call`) or on a hand-built mock. Everything else is upstream metalib; with the default backend
> its tests pass unchanged.

Strongly typed wrappers over C++26 static reflection (P2996, `<meta>`). A reflection is held in a small handle
whose **kind** says what it reflects (a class type, a data member, a namespace, a template, ...); each kind offers
exactly the queries that make sense for it, as member functions.

```cpp
#include <metalib/metalib.hpp>
namespace mb = metalib;

struct point { int x; int y; double weight; };

constexpr mb::class_type cls = mb::reflect<^^point>;
constexpr mb::array_literal ints = cls.get_members<mb::data_member>(std::meta::access_context::current(),
                                                                mb::predicate::of_type<int>());
static_assert(ints.size() == 2 && ints[1].get_identifier() == "y");
static_assert(ints[0].get_type() == mb::reflect<^^int> && ints[0].get_offset().bytes == 0);
```

Header-only, one include: `<metalib/metalib.hpp>`. The complete list of kinds, abilities and functions is in
[docs/reference.md](docs/reference.md).

## Requirements

- A compiler implementing P2996 with the **consteval-only values** model (P4101, accepted as a defect report in June
  2026). Development and all tests use **GCC trunk (GCC 17)** with `-std=c++26 -freflection`.
- GCC 16.x and the bloomberg clang-p2996 fork implement the older consteval-only *type* model and reject parts of
  the library (results that mix reflections with runtime values). The CMake target still has a clang setup
  (`-freflection-latest -stdlib=libc++`) and metalib has a path for compilers without
  `std::meta::exception` (`METALIB_HAS_META_EXCEPTION=0`), but only GCC trunk is tested.
- CMake 4.3+.

## Using it

```cmake
add_subdirectory(metalib)            # or FetchContent
target_link_libraries(app PRIVATE metalib::metalib)   # adds -freflection for GCC
```

### Faster builds: header unit or module

Including `<metalib/metalib.hpp>` costs about 1.8 s per translation unit on GCC trunk. Two ways around it:

- **Header unit.** `metalib.hpp` works as a header unit (`import <metalib/metalib.hpp>;`, or include translation by
  your build system): the import itself takes about 0.6 s, a file with 30 `mb::reflect<^^x>` 1.2 s instead of 2.2 s.
- **Named modules.** With `METALIB_BUILD_MODULE=ON` (the default when metalib is the top-level project) the target
  `metalib::module` provides `import metalib;`:

```cmake
target_link_libraries(app PRIVATE metalib::module)
```

```cpp
#include <meta>      // needed: the modules export metalib's names only, and GCC looks std names up in this file
import metalib;      // or parts of it: metalib.core, metalib.reflect, metalib.codegen
```

  `metalib` re-exports three modules: `metalib.core` (kinds, abilities and everything else in
  `<metalib/core.hpp>`), `metalib.reflect` (`mb::reflect<^^x>` and registries) and `metalib.codegen` (the marks and the
  generator below). Each exports its own names only. For the same file with 30 reflections: `import metalib;` 266M,
  `import metalib.core; import metalib.reflect;` 193M, the include 301M; a file that needs only
  `import metalib.core;` starts at 134M.

  The modules need GCC trunk with
  [patches/gcc-reflect-splice-scope-comptypes.patch](patches/gcc-reflect-splice-scope-comptypes.patch): the three
  interfaces include the same headers, and without the patch GCC rejects a file that imports more than one of them
  ("conflicting imported declaration"). [patches/Dockerfile](patches/Dockerfile) builds a compiler with every patch
  of that directory applied.

  The interfaces are generated when the project is configured, by `metalib::codegen::module_generator`
  (`module_generator().append_namespace(mb::reflect<^^metalib>).build()`), which reflects on the headers. The
  headers say what a module is:

  - `[[=metalib::codegen::export_module_name("metalib")]]` on a namespace names its module, and a nested namespace
    can append a name of its own: `"core"` on the inline namespace `metalib::core` gives `metalib.core`;
  - `[[=metalib::codegen::exported]]` marks what is exported (a mark on a namespace covers everything in it;
    `exported(false)` takes a namespace or an entity out again, as for `metalib::details`);
  - `[[=metalib::codegen::inlined]]` says that a namespace is inline, which reflection cannot see;
  - `[[=metalib::codegen::inject{...}]]` adds text to an interface (this is where the `#include` of the header
    comes from).

  See [the reference](docs/reference.md#named-modules-metalibcodegen). With the header, the generator is
  included only when `METALIB_CODEGEN` is defined.
  `mb::reflect` works through the modules, and so does a registry of your own that holds
  `mb::builtin_auto_ability_registry`. Do not mix `import` with an `#include` of the headers in one file.

## Dual mode

A generator written against metalib runs at compile time or at run time, chosen by one macro before the
include (the support header [`support/token_injection.hpp`](../support/README.md) bundles all of this with the
`gtl::native` C++ layer and cppsyn):

| mode | macro | `METALIB_EVAL` | where the queries are answered | result of a generator |
|---|---|---|---|---|
| compile time (default) | none | `consteval` | `std::meta`, in the compiler | `std::meta::token_sequence` |
| run time | `METALIB_RUNTIME` (or `TOKEN_INJECTION_RUNTIME`; `METALIB_BACKEND=runtime`, `native`, `mock` mean the same) | `constexpr` | a backend chosen at run time: the compiler through the structured native interface (`tin_api`) inside a native function loaded with `-fnative-macro-lib=`, or an in-memory model built by hand (`metalib::mock::model`) | `metalib::code` → `gtl::native::token_sequence` or text |

Native: generation logic is ordinary compiled code (fast, debuggable, can read files), yet the same source as the
compile-time version. Mock: generation logic can be unit-tested and stepped through in a debugger with no
compiler involved. Apart from `METALIB_EVAL` the library code is upstream metalib.

```cpp
// generators.hpp: written once
#include <metalib/core.hpp>
#include <metalib/dual/generate.hpp>
namespace mb = metalib;

METALIB_EVAL void accessors(mb::code &out, mb::class_type cls) {
    for (mb::data_member m: cls.get_members<mb::data_member>(mb::meta::access_context::unchecked())) {
        out << m.get_type() << " const& get_" << m.get_identifier() << "() const { return this->" << m << "; }\n";
    }
}
```

```cpp
// the program (compile time): run by the compiler, or in the library
#include <metalib/dual/inject.hpp>
#include "generators.hpp"
struct Shape { geo::Inner in; float w; consteval { METALIB_INJECT(accessors, ^^Shape); } };

METALIB_DECLARE_NATIVE_GENERATOR(accessors);   // extern "C" tin_result accessors_native(...)
struct Other { int x; consteval { METALIB_INJECT_NATIVE(accessors, ^^Other); } };
```

```cpp
// the shared library (run time)
#define METALIB_RUNTIME
#include <metalib/dual/native.hpp>
#include "generators.hpp"
METALIB_NATIVE_GENERATOR(accessors)            // extern "C" tin_result accessors_native(api, args, result)
```

```cpp
// a unit test (run time)
#define METALIB_RUNTIME
#include <metalib/dual/mock.hpp>
#include "generators.hpp"
metalib::mock::model m;                        // the active backend while it lives
auto shape = m.add_class(m.global(), "Shape");
m.add_data_member(shape, "w", m.type("float"));
assert(metalib::generate(accessors, shape).str()
       == "\\(float) const& get_w() const { return this->\\(Shape::w); }\n");
```

The complete example, built and run all three ways, is [examples/dual](examples/dual) (see below).

### The pieces

- `metalib/dual/config.hpp`: the mode, `METALIB_EVAL`, `METALIB_CONSTEVAL`.
- `metalib::meta` (`metalib/dual/meta.hpp`): the reflection queries with the names and semantics of `std::meta`.
  At compile time it *is* `std::meta` (a namespace alias). At run time `meta::info` is a handle and each function
  forwards to the current backend by name through one entry point,
  `value invoke(std::string_view name, std::span<value const> args)` (values: reflection, integers, double, bool,
  string, array of reflections, access context), the shape of `tin_api::invoke`. A failed query throws
  `metalib::meta::exception`. `meta::lookup("ns::name")` finds an entity by its qualified name, the dual
  replacement for `^^ns::name`.
- `metalib::code` (`metalib/dual/code.hpp`): what a generator writes. `out << "text"` collects text, which is
  joined and lexed when something else follows or the result is taken (so `"get_" << name` is one identifier in
  both modes); `out << handle` appends an entity token, which names that entity wherever the code is
  injected, whatever is visible there; tokens and token sources are copied as they are.
- `metalib::token`, `token_source`, `error_at` / `warning_at` / `note_at` (`metalib/dual/token.hpp`) and the
  adapters `try_from<K>` / `from<K>` (`metalib/dual/adapt.hpp`): see [support/README.md](../support/README.md).
- Running a generator `METALIB_EVAL void gen(metalib::code &, K1, K2, ...)`, whose parameters after the first are
  kinds, `metalib::handle` or `meta::info` (a kind is checked with `make_reflection`, so a wrong argument
  fails with metalib's own message):
  - compile time: `metalib::generate(gen, ^^S, ...)` → `std::meta::token_sequence`; in the program
    `METALIB_INJECT` / `METALIB_GENERATED` (`metalib/dual/inject.hpp`);
  - native: `METALIB_NATIVE_GENERATOR(gen)` defines `extern "C" tin_result gen_native(...)`, its arguments are
    the entity tokens of the argument sequence, in order; in the program `METALIB_DECLARE_NATIVE_GENERATOR` and
    `METALIB_INJECT_NATIVE` / `METALIB_GENERATED_NATIVE`; `METALIB_NATIVE_MACRO(name, fn)` for a macro over
    tokens, `metalib::code fn(metalib::token_source)`;
  - mock: `metalib::generate(gen, info, ...)` → `metalib::code` (`str()` writes an entity as `\(its display
    string)`, `pieces()` gives text and entities).
- metalib's own type machinery (ability sets, kinds, `with_ability`) is computed at compile time with
  `std::meta` in both modes: only the reflections *of the program being generated for* come from the
  backend. So run-time code, too, is compiled by a C++26 compiler with reflection (`-freflection`); the library
  is still ordinary run-time code.

### The dual subset

Code shared between backends stays within:

- no `^^` (reflections come in as generator parameters; a type by name is `meta::lookup("ns::T")`), no splices
  `[: :]`, no `template for`, no `std::meta::info` or handle as a template argument, no `std::meta::` (use
  metalib members or `metalib::meta::`);
- functions are `METALIB_EVAL`; results that leave a generator are written to `metalib::code`;
- pass an access context explicitly (`meta::access_context::unchecked()` or `unprivileged()`): `current()` is
  the scope of the caller at compile time, the scope of the `native_call` in a native function, and unchecked on
  the mock;
- values of the program (`extract<T>()`, enumerator values) are not available at run time: write the entity
  (`out << enumerator`) instead of its value.

### Consteval-only

These parts are compiled only at compile time (`#if METALIB_CONSTEVAL`), because they need the
reflection as a constant or need the compiler itself:

| what | why |
|---|---|
| `reflect<^^x>`, `collect_abilities`, registries (`build_registry_from_namespace`, `builtin_auto_ability_registry`) — all of `reflect.hpp` | the reflection is a template argument; the registry is a `std::meta::info` constant read by splices. At run time use `make_reflection<K>(r)` / `try_make_reflection<K>(r)`. |
| `metalib::cache::*` | variable templates whose template argument is a handle |
| `extract<T>()` (`constant`, `typed_as<T>`), `reflect_constant`, `reflect_object`, `reflect_function`, `reflect_constant_string`, `reflect_constant_array` | values and objects of the program exist only inside the compiler |
| `get_annotations_with_type<T>()`, `predicate::of_type<T>()` | need `^^T`; the forms taking a `type` are dual |
| `global_namespace` (a `constexpr` variable) | use `get_global_namespace()`, which is dual |
| `get_current_function`, `get_current_class`, `get_current_namespace` | the evaluation scope (`access_context::current().scope()`) |
| `make_data_member_spec`, `define_aggregate` | define entities in the compiler |
| `get_source_location()` | `std::source_location` of the program cannot be made at run time |
| `metalib::codegen` (`module_generator`) | a configure-time tool that splices and reads annotations of metalib itself |
| `array_literal` as structural value (template argument, `template for`) | compile time by nature; at run time `array_literal(range)` still works as a container that lives for the program |

Parts that are dual but answer differently at run time: `is_tuple_like`/`is_variant` (used by `type_traits`)
ask the `tuple_size`/`variant_size` traits and take a failure as "no"; `typed_as<T>::check` compares the
display string of the dealiased type with that of `T`.

### The native backend and the C interface

The native backend (`metalib/dual/native.hpp`) uses the slots of version 1 of `tin_api` where there is one
(`identifier_of`, `display_string_of`, `has_identifier`, `is_type`, `is_class_type`, `is_namespace`,
`is_function`, `is_variable`, `is_nonstatic_data_member`, `is_class_member`, `type_of`, `parent_of`, `dealias`,
`members_of`, `nonstatic_data_members_of`) and `invoke` of version 2 for everything else. With a version 1
compiler, a predicate without a slot answers false and any other query fails with "needs version 2".
An access context is passed as `TIN_VALUE_ACCESS` (unchecked, unprivileged, current); the version 1 slots
`members_of` and `nonstatic_data_members_of` are used only for unchecked access. Reflection equality is handle equality: the compiler gives one handle per entity within a
call (version 2). `meta::lookup` is `invoke("lookup", "a::b")`, and `offset_of` comes back as the total number of
bits, which the facade turns into `member_offset`.

### Building

```sh
# metalib's tests (consteval backend) and the dual mock test
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=/path/to/gcc-token-injection/bin/g++
cmake --build build && ctest --test-dir build

# the dual example: mock_test and app_consteval with any compiler of the fork; with the structured
# native interface also generators_native (shared library), app_native, same_output and same_code
cmake -S examples/dual -B build-dual -G Ninja -DCMAKE_CXX_COMPILER=/path/to/g++ \
      -DTOKEN_INJECTION_INCLUDE=/path/to/gcc/contrib/token-injection/include
cmake --build build-dual && ctest --test-dir build-dual
```

`examples/dual`: `generators.hpp` (two generators: `accessors` of a class, `enum_to_string` of an enumeration),
`app.cpp` (built as `app_consteval` and `app_native`: injects both and prints the generated code),
`generators_native.cpp` (the library), `mock_test.cpp` (unit tests on the mock), `same_code.cpp` (both ways in
one translation unit, the token sequences compared with `static_assert`), `compare_outputs.cmake` (the two apps
print the same text).

## Concepts

### Handles and kinds

`metalib::handle` holds one `std::meta::info`. A kind is a `handle` plus a set of **abilities**; each ability is an
empty struct contributing member functions. Kinds are aliases:

```cpp
using class_type = basic_interface<>::with_ability<details::ability_sets::class_type>;
// ability_sets::class_type = ability_set<type, ability::record, ability::class_record>
```

- `ability_set<A...>` flattens nested sets, sorts by `std::meta::type_order` and removes duplicates, so the same
  abilities always give the same type, whatever the order or nesting.
- `X::abilities` is a kind's ability set; `X::with_ability<A...>` adds abilities (or other kinds' `::abilities`):
  `mb::class_type::with_ability<mb::ability::non_alias>`, `mb::type::with_ability<mb::member::abilities>`.
- A kind converts implicitly to any kind with a subset of its abilities (`class_type` → `type`).
- Ability functions take `this handle const &self`, so `&mb::member_function::is_const` is an ordinary function
  pointer usable as a predicate.

### Reflecting: `mb::reflect<^^x>`

`mb::reflect<R>` (a variable template, in `<metalib/reflect.hpp>`) takes the reflection as a template argument and
gives a handle with **every ability that holds for it**, so the kind does not have to be named:

```cpp
static_assert(mb::reflect<^^point::x>.get_offset().bytes == 0);   // has the abilities of a data member
constexpr mb::class_type cls = mb::reflect<^^point>;              // converts to any kind it satisfies
// constexpr mb::variable v = mb::reflect<^^point::x>;            // a type error: not a variable
```

- The result converts implicitly to the named kinds the reflection satisfies; its exact type is an implementation
  detail (it changes when abilities are added), so name a kind where a type is needed.
- It works wherever the reflection is a constant: a `^^` expression, a `constexpr std::meta::info`, the element of
  a `template for`. A reflection held in a function parameter or an ordinary variable is not a constant: use
  `mb::make_reflection<K>(r)` there.
- A value, an object or an annotation gives the typed kind (`typed_constant<T>`, `typed_object<T>`,
  `typed_annotation<T>`), whose `extract()` needs no template argument. Like every typed kind it does not convert
  to the untyped `constant`, `value`, `object` or `annotation`.
- Which abilities are tried is written down as a tree of namespaces, `metalib::builtin::auto_ability_root`
  (see [the reference](docs/reference.md#deduced-kinds-reflectr)). `mb::build_registry_from_namespace(^^ns)` reads
  such a tree into a registry (a `std::meta::info`); the header does that once, in
  `mb::builtin_auto_ability_registry`, and `mb::reflect<R>` is
  `mb::collect_abilities<R, mb::builtin_auto_ability_registry>`. A registry holds what its namespaces contained
  where it was built; it fixes where they are read and is not a cache (collecting costs the same either way).
  To add abilities of your own, build a registry that contains the built-in one
  (see [Declaring and building a registry](docs/reference.md#declaring-and-building-a-registry)):

```cpp
namespace my_abilities {
    constexpr std::meta::info builtin = mb::builtin_auto_ability_registry;
    using single_letter = my::single_letter;        // an ability with a static consteval bool check(std::meta::info)
}
constexpr std::meta::info my_registry = mb::build_registry_from_namespace(^^my_abilities);
template<std::meta::info R>
constexpr auto my_reflect = mb::collect_abilities<R, my_registry>;
```

### Narrowing

- Checked: `mb::try_make_reflection<K>(r)` (from a `std::meta::info`), `h.try_into<K>()` and `K::try_from(h)` return
  `meta_result<K>`; `K::holds(info)` tests. The failure message names the reflection and the first unmet requirement,
  e.g. `reflection 'int' is not a class type`, or `reflection '...' cannot have annotations` when only a capability
  is missing.
- `mb::make_reflection<K>(r)`, `h.into<K>()` and `K::from(h)` return `K`; each is its `try_` form followed by
  `.unwrap()` (`h.into<K>()` is `h.try_into<K>().unwrap()`), so a failure is a compile error showing the message.
- Narrowing is a member of handles only. A `meta_result` is unwrapped first:
  `t.try_substitute({mb::reflect<^^int>}).unwrap().try_into<mb::class_type>()`. The plain forms return a `handle`
  directly: `t.substitute({mb::reflect<^^int>}).into<mb::class_type>()`, `d.get_parent().into<mb::namespace_>()`.
- `k.try_attach_ability<A...>()` returns `meta_result<K::with_ability<A...>>` and `k.attach_ability<A...>()` the kind
  itself: the same handle with more abilities, checked against their requirements.
- A kind has no public constructor from a reflection: `reflect<R>` and `make_reflection<K>(r)` are the ways in.
  Unchecked construction is internal to metalib (`details::reflect_unchecked`, the friend of a private constructor).
  `K{}` holds a null reflection.

### Equality

`==` compares handles of any two kinds. If either kind has the type ability, the comparison is dealiased
(`mb::reflect<^^alias> == mb::reflect<^^target>`); otherwise it compares the reflections. Comparing with a raw
`std::meta::info` is deleted. The untyped `handle` has no `==`: narrow it first
(`d.get_parent().into<mb::class_type>() == cs`) or compare `.info`.

### Failures: `meta_result<T>` and `meta_error`

An operation that can fail comes as a pair: `try_<verb>()` returns `meta_result<T>`, and the plain name returns `T`: it
is `try_<verb>().unwrap()`, so a failure is a compile error showing the message. Names are verbs: `try_extract<T>()` /
`extract<T>()`, and `get_`, `find_` or `make_` before a noun (`try_get_parent()` / `get_parent()`,
`try_get_size()` / `get_size()`, `try_find_common_type_with()` / `find_common_type_with()`,
`try_make_data_member_spec()` / `make_data_member_spec()`): `get_` for something that already exists, `find_` for
something computed, `make_` for something constructed. An operation that cannot fail has only the plain form:
`get_members()`, `get_u8display_string()`, `get_current_namespace()`.

A failed result holds a `metalib::meta_error`, a plain value the caller can inspect: `error().message()` /
`u8message()`, `u8action()` (the failed call, e.g. `extract<long int*>()`; empty otherwise), `from()` (the
reflection), `where()`. `error().throw_()` throws it as `metalib::meta_exception` (whose `error()` gives the
`meta_error` back); `unwrap()` does that on failure, which during constant evaluation is a compile error showing the
message. Also `has_value()` and `unwrap_or(v)`. A failed result holds a reflection, so it is a consteval-only value and
cannot reach runtime; successful results of runtime-usable types can.

metalib writes every message itself and never passes on a `std::meta::exception` (it only catches them). Every
message names the reflection by its display string:

- a kind check: `reflection 'int' is not a class type`;
- a precondition a query checks itself: `reflection 'int' has no parent`, `type 'int' is not tuple-like`;
- a failed operation: `unable to <call> <preposition> '<reflection>'`, the name of the failed function with its
  operands, then the reflection and, when it has one, its type:

```text
unable to extract<long int*>() from 'seven' of type 'const int'
unable to substitute(long int) into 'template<class T>  requires  sizeof (T) == 1 struct small_box'
unable to find_common_type_with(A) from 'int'
unable to make_data_member_spec() from 'void'
error: uncaught exception of type 'metalib::meta_exception'; 'what()': 'unable to extract<long int*>() from 'seven' of type 'const int''
```

GCC's display string of a template is its template head (parameters and requires-clause, without default arguments), so
a substitution failure shows what the template expects. GCC substitutes silently, so why a substitution fails
(unsatisfied constraint, wrong argument count) is not available as text; to see the compiler's reason, write the
template-id itself, e.g. `typename [: t.info :]<long>`, where it is a constant.

### Results: vectors, materialized when needed

Queries that return several elements return `std::vector<K>`: nothing is promoted to static storage, which keeps
constant evaluation cheap. Use the result directly inside a consteval function or a constant expression
(`cls.get_members<mb::data_member>().size()`, `[0]`, range-for). A `std::vector` cannot outlive constant evaluation, so
materialize it once when it must: `array_literal` (and `string_literal` / `u8string_literal` for strings) holds the
data in static storage, is structural, and works in `template for`, as a template argument and at runtime.
`array_literal` deduces its element type from the range.

```cpp
constexpr mb::array_literal fields = cls.get_members<mb::data_member>();   // constexpr variable: materialize

template<class E>
constexpr std::string_view name_of(E v) {
    template for (constexpr mb::enumerator e : mb::array_literal(mb::reflect<^^E>.get_enumerators())) {
        if (v == e.extract<E>()) return e.get_identifier();
    }
    return {};
}
```

`metalib::cache` variable templates (below) hold materialized results.

### Queries: access context, filter, map

Member queries take `(ctx, filter, map)`, all defaulted: `ctx = std::meta::access_context::current()` (the
*caller's* scope), `filter` accepts everything, `map` is identity. The element kind is a template argument and
the order is exactly the `std::meta` order.

```cpp
using namespace mb::predicate;
cls.get_members<mb::member_function>(ctx, of_name("f") || of_operator(std::meta::op_plus));
cls.get_members<mb::data_member>(ctx, {}, mb::transform::from(&mb::data_member::get_type).and_then(...));
ns.get_members<mb::variable>();        // namespaces work the same way
```

### Cached queries (cache.hpp)

`metalib::cache::members<Scope, Kind = void, access = access::unprivileged>` is a variable template holding the result
of `Scope.get_members<Kind>(ctx)`; it is computed once per translation unit and every use refers to the same array,
which also saves compile time when the same query is repeated. `Scope` is a kind value (handles are structural), e.g.
`mb::cache::members<mb::reflect<^^S>, mb::data_member>`. A variable template cannot see the caller's scope, so the
access is `access::unprivileged` (public members) or `access::unchecked` (everything). Also `cache::bases`,
`cache::subobjects`, `cache::enumerators`, `cache::parameters`, `cache::template_arguments`. Annotations are not cached
because their result depends on where they are queried.

### Messages (message.hpp)

`metalib::message(parts...)` builds a `std::string` from text, handles (their display string), integers, bools and
chars; it can be used directly as a C++26 `static_assert` message. `to_string(h)` / `to_u8string(h)` give one
handle's display string.

```cpp
static_assert(m.get_type() == mb::reflect<^^int>, mb::message("member ", m, " must have type int, has ", m.get_type()));
// error: static assertion failed: member S::x must have type int, has double
```

### Parents

Every declaration kind has `has_parent()`, `try_get_parent()` → `meta_result<handle>` and `get_parent()` → `handle`;
narrow it yourself: `d.get_parent().try_into<mb::class_type>()` or `d.get_parent().into<mb::class_type>()`. Types
like `int` and the global namespace have no parent.

### Templates

Templates are deliberately type-erased: reflection can tell a template's kind, name, location, parent, access and
linkage, and substitute it, but not its parameter list or signature.
`template_::can_substitute(args)`, `template_::try_substitute(args)` → `meta_result<handle>` and
`template_::substitute(args)` → `handle`, then `try_into` or `into` the expected kind (class template → `type`, function
template → `function`, concept → bool `value`).
Specializations have `try_get_template()` / `get_template()` and `try_get_template_arguments()` /
`get_template_arguments()`.

### Names

`try_get_identifier()`, `try_get_display_string()` and `try_get_operator_symbol()` return
`meta_result<string_literal>` and fail for non-ASCII text; `get_identifier()`, `get_display_string()` and
`get_operator_symbol()` return the `string_literal`. `try_get_u8identifier()` and `try_get_u8operator_symbol()` return
`meta_result<u8string_literal>`; `get_u8identifier()` and `get_u8operator_symbol()` return the `u8string_literal`.
`get_u8display_string()` cannot fail and returns `u8string_literal`. `has_identifier()` /
`has_u8identifier()` test.

## Caveats worth knowing

- Annotations depend on where you ask: `get_annotations()` sees the declarations reachable from the point of the
  outermost constant evaluation. A parameter's annotations live on `function.get_parameters()[i]`, never on its type.
- `^^S && x` parses as `^^(S&&)`; write `(^^S) && x`.
- GCC trunk (gcc-17-20261122) crashes (internal compiler error) on `template_arguments_of` of a member function template
  specialization when the template was named by a qualified name: `substitute(^^S::mf, {^^int})`, then
  `get_template_arguments()`. GCC represents the qualified member name as a `BASELINK` node and `substitute` keeps it;
  `has_template_arguments` / `template_of` strip it, `template_arguments_of` does not, so an internal assertion fails.
  Reach member templates through `get_members<mb::member_template>()` / `of_name` instead, or apply the one-line fix in
  [patches/gcc-reflect-template-arguments-of-baselink.patch](patches/gcc-reflect-template-arguments-of-baselink.patch).
- GCC trunk: an `extern "C"` function reports no parent.

## Building and testing

```sh
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=/path/to/gcc-trunk/bin/g++
cmake --build build
ctest --test-dir build
```

Tests (Catch2, fetched by CMake) live in `src/test`, one executable per file. Almost all checks are
`static_assert`s, so a failing check is a compile error.

## Layout

- `src/lib/include/metalib/`: `handle.hpp` (kinds and abilities), `meta_result.hpp`, `literal.hpp`, `query.hpp`,
  `cache.hpp`, `message.hpp`, `encoding.hpp`, `codegen/marks.hpp` (the marks that describe named modules), and
  `core.hpp` (all of these); `reflect.hpp` (`reflect<^^x>` and ability registries); `metalib.hpp` (`core.hpp` and
  `reflect.hpp`); `codegen/module_interface.hpp` (the generator, included by `metalib.hpp` when `METALIB_CODEGEN`
  is defined).
- `src/lib/module/generate_module.cpp`: the program that writes the module interface at configure time.
- `src/test/`: tests.
- `docs/reference.md`: kinds, abilities and functions.
- `patches/`: fixes for compiler bugs found while developing (GCC trunk), and a `Dockerfile` that builds GCC with
  them applied.
- `.agent-toolkit/index/entries/`: design notes and investigation results kept with the project (`status.md` is
  the current state).
