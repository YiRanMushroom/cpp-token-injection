# 9. Recipes

Patterns from the examples. Each one compiles as shown with ti-t166.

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
program reports them and generates a struct, column metadata, and a function per table:

```
table users
  id: int
  email: string?
```

```cpp
// include/schema_types.hpp: included by main.cpp, exported by native/schema.cppm
namespace schema {
@std::meta::wire struct column { std::string name, type; bool optional; };
@std::meta::wire struct table { std::string name; std::vector<column> columns; };
@std::meta::wire struct result {
  std::vector<table> tables;
  std::vector<std::string> errors;     // "file:line: message", one per bad line
};
}
// native/schema.cppm:  @std::meta::native_consteval_implementation result load(std::string path);
```

```cpp
// src/main.cpp
namespace schema { @std::meta::native_consteval consteval result load(std::string path); }
struct column_info { const char* name; const char* type; bool optional; };

consteval seq cpp_type(const schema::column& c) {
  seq t = c.type == "int" ? ^^{ int } : c.type == "double" ? ^^{ double } : ^^{ \(^^std::string) };
  return c.optional ? ^^{ \(^^std::optional)<\(t)> } : t;
}

consteval {
  schema::result r = schema::load(SCHEMA_FILE);
  for (const std::string& e : r.errors) std::constexpr_error_str("schema", e);
  for (const schema::table& t : r.tables) {
    seq members, values;
    list_builder infos(^^{ , });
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
In `CMakeLists.txt`, besides the native project and the include directory in both projects
([chapter 5](05-native-code.md#which-types-cross-wiret)):

```cmake
set(SCHEMA_FILE ${CMAKE_CURRENT_SOURCE_DIR}/schema.txt)
target_compile_definitions(app PRIVATE SCHEMA_FILE="${SCHEMA_FILE}")
set_source_files_properties(src/main.cpp PROPERTIES OBJECT_DEPENDS ${SCHEMA_FILE})
```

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
  list_builder names(^^{ , });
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
  list_builder args(^^{ , });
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

## A decorator that takes tokens

A macro after `@` hands the user's tokens to a decorator object, through a `token_sequence` member.
`\^(args)` fills the inner literal with the macro's arguments:

```cpp
struct cases_decorator {
  token_sequence lists;                              // {1, 2}, {3, 4}
  consteval decorator_result operator()(info f) const {
    for (seq one : split_commas(lists))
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
