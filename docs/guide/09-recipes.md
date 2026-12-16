# 9. Recipes

Patterns from the examples. Each one compiles as shown with ti-t232, in both macro modes.

## Enumerator names

Plain reflection, no extensions (`examples/starter`):

```cpp
template <class E>
  requires std::is_enum_v<E>
constexpr std::string_view to_string(E e) {
  template for (constexpr info en : define_static_array(enumerators_of(^^E)))
    if (e == [:en:]) return identifier_of(en);
  return "<unnamed>";
}
```

## Constants from a file

Native code reads the file, and a block injects one declaration per entry (`examples/starter-native`,
[chapter 5](05-native-code.md)):

```cpp
consteval {
  for (const auto &[name, value] : cfg::load(CONFIG_FILE))
    queue_injection(^^{ constexpr int \(id(name)) = \(reflect_constant(value)); });
}
```

## Code generation from a schema file

Native code parses `schema.txt` and returns a `@std::meta::wire` result that carries the errors; the
program reports them at their line in the file and generates a struct, column metadata, and a
function per table:

```
table users
  id: int
  email: string?
```

```cpp
// src/schema.cppm: the types in both versions, load native
export native target module schema;
import std.all;
import gtl.native;
export namespace schema {
@std::meta::wire struct column { std::string name, type; bool optional; };
@std::meta::wire struct table { std::string name; std::vector<column> columns; };
@std::meta::wire struct error { std::string file; int line; std::string text; };
@std::meta::wire struct result {
  std::vector<table> tables;
  std::vector<error> errors;           // one per bad line
};
}
namespace schema {
@gtl::native_eval export result load(std::string path) {
  std::ifstream in(std::meta::native::depends_on(path));   // recorded: a change recompiles the caller
  // ... parse the lines ...
}
}
```

`depends_on` makes the path absolute, relative to the source file of the call, and records it in the
compile's dependency file.

```cpp
// src/main.cpp
import std.all;
import gtl.tokens;
import schema;
using seq = std::meta::token_sequence;
using namespace std::meta;
struct column_info { const char* name; const char* type; bool optional; };

consteval seq cpp_type(const schema::column& c) {
  seq t = c.type == "int" ? ^^{ int } : c.type == "double" ? ^^{ double } : ^^{ \(^^std::string) };
  return c.optional ? ^^{ \(^^std::optional)<\(t)> } : t;
}

consteval {
  schema::result r = schema::load("../schema.txt");
  for (const schema::error& e : r.errors) error_in_file(e.file, e.line, 1, e.text);   // schema.txt:3:1: error: ...
  for (const schema::table& t : r.tables) {
    seq members, values;
    gtl::list_builder infos(^^{ , });
    for (const schema::column& c : t.columns) {
      members += ^^{ \(cpp_type(c)) \(id(c.name)){}; };
      infos += ^^{ ::column_info{\(str_lit(c.name)), \(str_lit(c.type)), \(reflect_constant(c.optional))} };
      values += ^^{ s += sep; s += ::sql_value(row.\(id(c.name))); sep = ", "; };
    }
    queue_injection(^^{
      struct \(id(t.name)) {
        \(members)
        static constexpr ::column_info columns[] = { \(infos) };
      };
      inline std::string insert_sql(const \(id(t.name))& row) {
        std::string s = \(str_lit("INSERT INTO " + t.name + " VALUES (")), sep;
        \(values)
        return s + ");";
      }
    });
  }
}
```

`sql_value` is an ordinary overload set for `int`, `double`, `std::string`, and `std::optional<T>`.
In `CMakeLists.txt`, `src/schema.cppm` is one of the module sources
([chapter 5](05-native-code.md#the-cmake-project)), and the target links `gcpp::std_all` and
`gcpp::gtl` for the two imports.

A generator that builds code from text can also give `tokenize` the text's origin, so that errors in
the generated code point into the schema ([chapter 2](02-tokens-and-injection.md#tokens-from-text-with-their-origin)).

## A Qt-style object without moc

`examples/qt-counter/include/qt_meta.hpp` generates a complete `QObject` meta-object from this:

```cpp
@qt::object
class Counter : public QObject {
public:
  explicit Counter(QObject *parent = nullptr);
  @qt::property int m_value = 0;        // value() / setValue(int) / valueChanged(int)
  @qt::property(limit) int m_max = 10;  // limit() / setLimit(int) / limitChanged(int)
  @qt::slot void increment() { setValue(value() + 1); if (value() == limit()) overflowed(); }
  @qt::signal void overflowed();        // the decorator gives the signal its body
  @qt::signal void stepped(int, int);   // unnamed parameters: passed on by reflection
};
```

The techniques it uses are general. Below is a small, self-contained version of each, from one file
(`obs::`). It prints `event 0 with 1 args`, `event 1 with 0 args`, and `3 10 value limit`.

### Markers collected by the class

Member decorators only **annotate**. The class decorator **collects** members by annotation:

```cpp
namespace obs {
struct property_tag { const char* name; };
struct event_tag {};

consteval bool is_property(info m) {
  return is_nonstatic_data_member(m) && !annotations_of_with_type(m, ^^property_tag).empty();
}
consteval std::string name_of(info m) {
  return extract<property_tag>(annotations_of_with_type(m, ^^property_tag)[0]).name;
}
```

An annotation value must be structural, so store strings with `define_static_string`.

### A decorator with an optional name

`@obs::property` and `@obs::property(limit)`, where `limit` is a bare name, not a string. The name
after `@` is a macro, which expands to a decorator object:

```cpp
struct property_decorator {
  const char* name;
  consteval decorator_result operator()(info m) const {
    std::string n = *name ? name : std::string(identifier_of(m));
    if (n.starts_with("m_")) n = n.substr(2);
    annotate(m, reflect_constant(property_tag{define_static_string(n)}));
    return keep();
  }
};
consteval seq property_macro(seq, seq args) {
  std::string name = args.empty() ? "" : std::string(display_string_of(args));
  return ^^{ @(::obs::property_decorator{\(str_lit(name))}) };
}
consteval property!(...) = property_macro;
```

### Generating members from the marked ones

```cpp
consteval decorator_result object(info cls) {
  seq ts;
  for (info m : nonstatic_data_members_of(cls, access_context::unchecked())) {
    if (!is_property(m)) continue;
    std::string n = name_of(m);
    ts += ^^{
      \(type_of(m)) \(id(n))() const { return this->\(m); }
      void \(id("set_", n))(\(type_of(m)) v) { this->\(m) = v; }
    };
  }
  return add_members(ts).with_next(on_finalize(^^finish));
}
```

A non-static member spliced into a member function needs `this->\(m)`. A bare `\(m)` is an error.

### Work that needs the complete class

Two ways to do it:

- **`on_finalize`.** It runs when the class is complete, and may still add static members and
  functions:

```cpp
consteval void finish(info cls) {
  gtl::list_builder names(^^{ , });
  for (info m : nonstatic_data_members_of(cls, access_context::unchecked()))
    if (is_property(m)) names += ^^{ \(str_lit(name_of(m))) };
  queue_injection(cls, ^^{ static constexpr const char* property_names[] = { \(names) }; });
}
```

- **A consteval call inside a generated body.** Bodies are parsed after the class is complete, so a
  call written into the body runs then and sees all members. `@qt::signal` computes the signal's index
  this way:

```cpp
consteval int event_index(info f) {
  auto ev = events_of(parent_of(f));
  for (int i = 0; i < int(ev.size()); ++i) if (ev[i] == f) return i;
  throw std::meta::exception(u8"not an event", f);
}

consteval decorator_result event(info f) {
  annotate(f, reflect_constant(event_tag{}));
  gtl::list_builder args(^^{ , });
  for (info p : parameters_of(f)) args += ^^{ \(p) };          // works for unnamed parameters
  set_body(f, ^^{ { this->fire(::obs::event_index(\(reflect_constant(f))), {\(args)}); } });
  return keep();
}
```

`\(reflect_constant(f))` puts the reflection in as a value, so the body passes `f` itself to the
function. In a class template, a `(consteval { queue_injection(...); })` inside a member function body
does the same at each instantiation. `qt_meta.hpp` generates whole bodies that way.

### Out-of-class definitions

As moc does, `qt_meta.hpp` declares the members in the class with `add_members`, then defines them
after the class from `on_finalize` with `define_outside`. To name the class there, interpolate it
(`\(c)::f`), or build the qualified name for nested classes and specializations; `class_name` in
`qt_meta.hpp` does that.

## A registry filled at program start

```cpp
std::vector<std::string>& registry() { static std::vector<std::string> r; return r; }
consteval decorator_result registered(info d) {
  at_runtime(^^{ registry().push_back(\(str_lit(display_string_of(d)))); });
  return keep();
}
@registered struct Widget { };
@registered struct Gadget { };                   // registry().size() == 2 in main
```

The entries run in no particular order: sort the registry in `main`, by name or by a priority the
decorator passes along (`registry().push_back({\(reflect_constant(prio)), ...})`).

For every specialization of a class template, a `static { }` block is enough; it runs once for each
specialization that is instantiated, in whichever translation unit:

```cpp
template <class T> struct Handler {
  static { registry().push_back(std::define_static_string(display_string_of(^^Handler<T>))); }
};
Handler<int> h1;
Handler<double> h2;                              // two more entries
```

## A decorator that takes tokens

A macro after `@` hands the user's tokens to a decorator object, through a `token_sequence` member.
`\^(args)` fills the inner literal with the macro's arguments:

```cpp
struct cases_decorator {
  token_sequence lists;                              // {1, 2}, {3, 4}
  consteval decorator_result operator()(info f) const {
    for (seq one : gtl::split_commas(lists))
      at_runtime(^^{ \(f)(\(one.subseq(1, one.size() - 2))); });
    return keep();
  }
};
consteval seq cases_impl(seq, seq args) { return ^^{ @(::cases_decorator{^^{ \^(args) }}) }; }
consteval cases!(...) = cases_impl;

@cases({1, 2}, {3, 4}) void check_sum(int a, int b) { }   // check_sum(1, 2) and check_sum(3, 4) at startup
```

## Collecting declarations

Mark declarations with an annotation and scan the namespace. The scan sees only what is declared
above it in the same translation unit:

```cpp
struct route { const char* path; };
namespace api {
  [[=route{"/users"}]] void users();
  [[=route{"/posts"}]] void posts();
}
consteval std::vector<info> routes() {
  std::vector<info> out;
  for (info m : members_of(^^api, access_context::current()))
    if (!annotations_of_with_type(m, ^^route).empty()) out.push_back(m);
  return out;
}
static_assert(routes().size() == 2);
```

## `std::hash` for every specialization

Use `on_substitution` from a decorator before the template head. See
[chapter 4](04-decorators.md#templates).

## Extending a class you do not own

Use `queue_meta_function(^^third::F, ^^with_tag)`: member functions, static members, and nested types
only. See [chapter 4](04-decorators.md#someone-elses-class-queue_meta_function).

## A macro that reports errors at the user's token

Check the arguments and call `error_at(args, "...")`. See [chapter 8](08-library.md).

## Advice for library and generator authors

**Choose `inline` per function in a module.** In a named module, a function is `inline` only when
written so (templates aside), also one defined in its class. A non-inline one is compiled once, in the
interface, and importers only call it; an `inline` one is compiled again by every importer that uses
it. Mark small hot members `inline`, so importers can inline them, and leave big run-once functions,
such as loaders and constructors of big classes, non-inline:

```cpp
export module vkw;
export struct create_info { int queues = 1; };
export class device {
  void* handle_ = nullptr;
public:
  explicit device(const create_info& info) { /* hundreds of lines: compiled in the interface */ }
  inline void* handle() const { return handle_; }          // small, hot: inline in importers
};
```

In a Vulkan wrapper generated this way, importers compiled 26-45% faster than with everything
`inline`, for 1.3 s more in the interface (measured on t232).

**Keep internals private.** A library injects its helpers as private members (with the friendship it
needs). A library that walks members (a serializer, a binding generator) handles the public ones and
skips, without an error, a member it cannot handle. There is no marker for "generated"; access is the
convention:

```cpp
for (info m : members_of(cls, ctx)) {
  if (!is_public(m)) continue;                 // other libraries' internals
  if (!bindable(m)) continue;                  // unsupported: skipped, no error
  bind(m);
}
```

**Write the return types of generated members** that other generators should see. `members_of` does
not list a member function whose `auto` return type is not deduced yet.

**Expect using-declarations and macros in `members_of`** of a namespace. They answer `false` to every
`is_...` query except `is_using_declaration` / `is_macro`, so filter by what you handle.

**Pin names.** Interpolate reflections (`\(^^std::string)`) or write `::`-qualified names, since
generated code is parsed in the user's scope, maybe in another module
([chapter 6](06-modules-and-preprocessor.md#generated-code-is-parsed-where-it-lands-lesson-from-the-qt-example)).

**Make macros easy to find.** `name!(...)` is found only by ordinary lookup. Offer the receiver form,
an operator, or tell users to write `lib::name!` or `using lib::name;`
([chapter 3](03-macros.md#where-macros-live)).

**Work in the default macro mode.** A library that compiles in the default mode works with
`-fexperimental-macro-support` too; the reverse does not hold. In templates, take dependent arguments
at `...` or unconstrained `auto` positions, and let the generated code do the type-dependent work.

**Point errors at the user's input.** `error_at(tokens, ...)` for macro arguments,
`std::meta::exception(msg, entity, where)` for declarations, `library_error(msg)` for checks inside
helpers, `tokenize(text_origin{...}, ...)` and `error_in_file` for generated code and its input files.

**Record files you read.** Native code that reads a file opens `depends_on(path)`, so the build reruns
the compile when the file changes.

**Measure.** `-fconsteval-profile` shows where a metaprogram spends its steps; `gtl::string`,
`gtl::vector` and `gtl::hash_map` are faster than the standard containers in constant evaluation, and
native code is faster still for big inputs.
