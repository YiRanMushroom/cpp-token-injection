# 4. Decorators

[spec]: ../../recon/spec/behavior.md

A decorator is a consteval function `decorator_result d(info entity)`. Write `@d` before a declaration,
and `d` runs on it while it is being defined. It can read the declaration through reflection, add
members, give a function its body, declare things after it, attach hooks for later, or replace it.

```cpp
using namespace std::meta;

consteval decorator_result with_id(info) { return add_members(^^{ int id = 42; }); }

@with_id struct widget { int size = 3; };        // widget has id
```

Classes, functions, variables, members, aliases, enumerations, concepts, namespaces, namespace
aliases, friend declarations, templates, and explicit specializations can be decorated, and
enumerators (spec 7.5). Several decorators run left to right, and each sees what the ones before it did.

## Arguments

A decorator takes only the `info`. For arguments, write an expression whose value is callable with
the `info`: an object with `operator()`, or a lambda returned by a function.

```cpp
struct tag_with {
  int k;
  consteval decorator_result operator()(info) const {
    return add_members(^^{ static constexpr int tag = \(reflect_constant(k)); });
  }
};
consteval tag_with tag(int k) { return tag_with{k}; }

@tag(4) struct T1 { };                 // tag(4) is evaluated; the result is the decorator
@tag_with{.k = 6} struct T2 { };       // a braced initializer works too
```

One name can serve both `@p` and `@p("name")`, because overload resolution picks the function that
accepts the `info`:

```cpp
namespace prop {
  consteval decorator_result named(info m) { /* name from the member */ return keep(); }
  consteval auto named(std::string_view name) {
    return [=](info m) consteval -> decorator_result { /* ... */ return keep(); };
  }
}
struct C {
  @prop::named int m_value = 1;
  @prop::named("count") int m_n = 2;
};
```

To take a bare name rather than a string (`@qt::property(limit)`), make the name after `@` a macro
that expands to a decorator. See [Recipes](09-recipes.md#a-decorator-with-an-optional-name).
A decorator object may hold the user's tokens: a `token_sequence` member works
([Recipes](09-recipes.md#a-decorator-that-takes-tokens)).

## Reporting errors

Throw `std::meta::exception` with the message and the entity. The error is reported at its `where()`,
by default where the exception was made; pass a location to point elsewhere:

```cpp
consteval decorator_result counter(info v) {
  if (!is_variable(v) || type_of(v) != ^^int)
    throw std::meta::exception(u8"@counter needs an int variable", v, source_location_of(v));
  return keep();
}
@counter double avg = 0;          // error: @counter needs an int variable, at `double avg`
```

A thrown `const char*` or `std::string` prints as an unreadable value. `error_at(r, msg)` reports at
a declaration, `error_at(tokens, msg)` at a token, and evaluation goes on. Errors from the reflection
functions are `std::meta::exception` too, and consteval code can catch them:

```cpp
consteval std::size_t size_or_zero(info t) {
  try { return size_of(t); } catch (const std::meta::exception&) { return 0; }
}
```

## When it runs

| Decorated | Runs | State then |
|---|---|---|
| class definition | at the closing `}` | all written members declared; no layout; member function bodies not parsed yet |
| function | after the declarator | body not parsed |
| variable | after the declarator | initializer not parsed |
| member | after its own declaration | class still open |

Two consequences you use all the time:

- Member function bodies are parsed after the class's decorators, so they can use members the
  decorators added: `@count struct P { int x, y; int get() { return n; } };`.
- The class is not complete inside its decorator, so `size_of` fails. Do that work in `on_finalize`.

For a class, the order is: member decorators, the class's own decorators, `on_class_completing` hooks,
completion, then `on_finalize` (spec 8.3).

## What a decorator returns

| Result | Effect |
|---|---|
| `keep()` | nothing more |
| `add_members(tokens)` | members at the end of the class (public in a `struct`, private in a `class`) |
| `define_outside(tokens [, ^^ns])` | declarations after the entity, in its namespace |
| `on_finalize(^^fn)` | `fn(entity)` once nothing will change anymore (a class is complete) |
| `on_definition(^^fn)` | `fn` when the entity gets its definition |
| `on_class_completing(^^fn)` | from a member's decorator: `fn(class)` at the class's `}`, still open |
| `on_derived(^^fn)` | `fn` runs as a decorator on every class derived from this one |
| `on_instantiation(^^fn)`, `on_substitution(^^fn)` | for each specialization of a template |
| `replace(tokens)`, `discard()` | replace the declaration, or hide it |
| `then(d)` | run decorator `d` next |

Join several with `.with_next`:

```cpp
consteval decorator_result both(info) {
  return add_members(^^{ int v = 7; }).with_next(define_outside(^^{ int helper() { return 8; } }));
}
```

`define_outside` can define members out of class, using the reflection as the class name:
`^^{ int \(c)::f() { return 5; } }`. On a definition it takes effect after `on_finalize`; on a
declaration that is not a definition (`@d struct S;`) it takes effect right after it.

`on_finalize` functions may return `void` and still add members, within limits (see below):

```cpp
consteval void fin(info c) {
  queue_injection(c, ^^{ static constexpr std::size_t bytes = \(reflect_constant(size_of(c))); });
}
consteval decorator_result sized(info) { return on_finalize(^^fin); }
@sized struct S2 { int a; double b; };           // S2::bytes == 16
```

Inside a decorator, `queue_injection(tokens)` means `define_outside(tokens)`, and
`queue_injection(cls, tokens)` adds members to the class `cls`. That is how a **member's** decorator
adds to its class; the tokens go right after the member, so data members keep that order:

```cpp
consteval decorator_result acc(info m) {
  queue_injection(parent_of(m), ^^{ int get() const { return \(id(identifier_of(m))); } });
  return keep();
}
struct G { @acc int v = 4; };                    // G::get()
```

`is_well_formed` and `try_queue_injection` are errors in a decorator or a hook: their tokens have no
place yet to be checked against.

## Operations a decorator calls directly

These take effect at once:

| Call | Effect |
|---|---|
| `annotate(e, reflect_constant(v))` | as if `[[= v]]` were written on `e`; read back with `annotations_of_with_type` |
| `set_body(f, ^^{ { ... } })` | gives the function its body; the written body is never parsed |
| `set_initializer(v, ^^{ = 42 })` | gives a variable its initializer, or a parameter its default argument |
| `add_base(c, ^^Base)` | adds a public base while the class is open; `define_base(^^Base, {.is_virtual = true})` for more |
| `remove(annotation)` | removes an annotation (only the entity's own decorator) |

A body set by a decorator refers to parameters by reflection, which also works for unnamed parameters:

```cpp
consteval decorator_result fwd(info f) {
  info p = parameters_of(f)[0];
  set_body(f, ^^{ { return \(p) + 1; } });
  return keep();
}
@fwd int inc(int);                               // inc(2) == 3
```

Annotations are the usual way for member decorators to mark members that a class decorator collects
later. See [Recipes](09-recipes.md#markers-collected-by-the-class).

## `replace` and `discard`

`replace(tokens)` throws the written declaration away and parses the tokens in its place. They must
declare an entity of the same name and kind. Only the entity's own decorator may do it, and only on
its first declaration. Hooks and annotations attached before carry over (spec chapter 11).

```cpp
consteval decorator_result empty(info c) {
  return replace(^^{ struct \(id(identifier_of(c))) { int only = 1; }; });
}
@empty struct N { int ignored; void f() { this is never parsed } };
```

`std::meta::decl_of(r)` gives the tokens that begin a declaration of the same kind as `r`, up to its
name: `struct N`, `using A`, `constexpr int v`, or a function's whole declarator. Use it to replace a
specialization of a template (decorator after the head), which has no name of its own to write:

```cpp
consteval decorator_result widen(info c) { return replace(^^{ \(decl_of(c)) { long v = 7; }; }); }
template <class T> @widen struct V { T v; };
static_assert(std::is_same_v<decltype(V<int>{}.v), long>);
```

For a variable, `decl_of` keeps its type; to change it, write the name interpolated: `long \(v) = 7;`.

`discard()` processes the entity and then hides its name.

## Decorators on the tokens

A decorator whose parameter is a `token_sequence` runs **before** the declaration is parsed and
receives its tokens:

```cpp
consteval decorator_result make_static(token_sequence decl) { return replace(^^{ static inline \(decl) }); }
struct S { @make_static int counter = 3; };      // parsed as  static inline int counter = 3;
```

A macro may also follow `@`. `@m(args)` is the call `m!(args)`, and `@m` without brackets is `m!()`.
The tokens it returns stand in front of the declaration. Macros run first, then token decorators, then
`info` decorators (spec 8.1, 13). A macro and a namespace may share a name, so one library can offer
`@test` (the macro `test!`) and `@test::skip` (a decorator in `namespace test`).

## Templates

The position of the decorator decides what is decorated:

```cpp
template <class T> @hf struct H { T t; };        // after the head: runs for each specialization H<X>
@once template <class T> struct Box { T v; };    // before the head: runs once, on the template
```

Before the head, `on_instantiation(^^fn)` runs `fn` for each instantiated specialization, and
`on_substitution(^^fn)` runs it as soon as a specialization is named, before anything instantiates
it. That is what you need to specialize `std::hash` in time:

```cpp
consteval void mk_hash(info spec) {
  queue_injection(^^std, ^^{
    template <> struct hash<\(spec)> {
      std::size_t operator()(const \(spec)& b) const { return std::hash<int>{}(int(b.v)); }
    };
  });
}
consteval decorator_result hashable(info) { return on_substitution(^^mk_hash); }
@hashable template <class T> struct HBox { T v; bool operator==(const HBox&) const = default; };

std::unordered_set<HBox<int>> s;                 // works: hash<HBox<int>> exists in time
```

A decorated template may be partially specialized. What the primary template's decorators and hooks
do per specialization runs only for specializations made from the primary template, not for those
made from a partial specialization.

Members a class template's decorators add are not known at the definition: in member bodies reach them
as `this->m` or `S::m`, which are looked up at the instantiation.

In a class template, a member's decorator runs when C++ instantiates that member's declaration (a
member class: when its definition is instantiated).

## Someone else's class: `queue_meta_function`

`queue_meta_function(^^cls, ^^fn)` applies a decorator after the fact, to any entity:

```cpp
namespace third { struct F { int x; }; }
consteval decorator_result with_tag(info c) {
  return add_members(^^{ static constexpr const char* tag = \(str_lit(identifier_of(c))); });
}
consteval { queue_meta_function(^^third::F, ^^with_tag); }
static_assert(third::F::tag[0] == 'F');
```

The entity counts as complete, so only what keeps its layout is allowed: member functions, static
members, nested types, and friends. Data members, bases, virtual functions, and special members are
not (spec 15.1). The same limit applies to members added from `on_finalize`.

## Code at program start: `static { }` and `at_runtime`

A `static { ... }` block runs once. Written in a class template, it runs once for every specialization
that is instantiated, which is the simplest way to register each one:

```cpp
template <class T> struct Box {
  static { registry().push_back(std::define_static_string(display_string_of(^^Box<T>))); }
};
Box<int> b;                                      // "Box<int>" is registered at startup
```

| Where | Runs |
|---|---|
| in a class | once in the program, at dynamic initialization; may use private members |
| in a class template | once for each instantiated specialization |
| at namespace scope | once in each translation unit that contains it, in order with its variables |
| in a function | the first time control reaches it, like a static local |

A decorator or an injection may produce one too. A block may not `return`, nor stand in a local class.
`export static { }` is an error (there is nothing to export), but a block inside `export { }` is fine.

`at_runtime(tokens)` queues statements that run during dynamic initialization. Names in them are
looked up at the end of the translation unit, at namespace scope (spec 14):

```cpp
consteval decorator_result registered(info d) {
  at_runtime(^^{ registry().push_back(\(str_lit(display_string_of(d)))); });
  return keep();
}
@registered struct Widget { };
```

Each translation unit runs its own entries; an entry queued in a template specialization runs once in
the program for that specialization, as a static block does. The entries run in no particular order,
and neither do static blocks across translation units. A registry, test runner, or middleware chain
that needs an order sorts at startup, by name or by a priority key the decorator stores.

Full rules: spec chapters 7 to 15.
