# 3. Macros

[spec]: ../../recon/spec/behavior.md

A macro is a consteval function that takes the call's tokens and returns tokens, which replace the
call. Unlike `#define`, it is real C++: it is scoped, can be overloaded, takes part in
argument-dependent lookup, and can be exported from a module.

## Declaring one

```cpp
using namespace std::meta;
using seq = token_sequence;

consteval seq twice_impl(seq receiver, seq args) { return ^^{ (\(args)) * 2 }; }
consteval twice!(...) = twice_impl;              // the macro twice!, implemented by twice_impl

@std::meta::macro                                // the same in one step: a macro of the function's name
consteval seq square(seq, seq args) { return ^^{ ((\(args)) * (\(args))) }; }

int x = twice!(3) + 1;                           // reads as  int x = (3) * 2 + 1;
```

The implementation always has the shape `seq f(seq receiver, seq args)`:

- `args` is everything between the brackets, as written: not split, not parsed, not evaluated.
  `square!(1 + 2)`, `square![1 + 2]`, and `square!{1 + 2}` are the same. The brackets are the call's,
  so `json!{ "k": v }` receives `"k": v`, without the braces.
- In an importer, the arguments have been preprocessed before the macro sees them: `ERANGE` arrives
  as `34` if the importer's headers define it.
- `receiver` is what stands before `.` or `->` in `obj.name!(...)`, and is empty otherwise.

The result is read exactly as if written at the call, so names are looked up there, and it may be
incomplete:

```cpp
consteval seq begin_decl_impl(seq, seq name) { return ^^{ int \(name) = }; }
consteval begin_decl!(...) = begin_decl_impl;
begin_decl!(k) 5;                                // int k = 5;
```

A call may be a type, a declaration, a member declaration, a template argument, or part of an expression:

```cpp
consteval seq field_impl(seq, seq name) { return ^^{ int \(name) = 0; }; }
consteval field!(...) = field_impl;
struct T { field!(m) field!(n) };
```

Arguments with commas: split them yourself.

```cpp
@std::meta::macro
consteval seq sum(seq, seq args) {
  list_builder out(^^{ + });
  for (seq a : split_commas(args)) out += ^^{ (\(a)) };
  return out;
}
int s = sum!(1, 2, 3);                           // (1) + (2) + (3)
```

Because nothing is evaluated, a macro can decide not to evaluate an argument at all:

```cpp
@std::meta::macro
consteval seq debug_log(seq, seq a) {
  return ^^{ do { if constexpr (verbose) std::println("{}", \(a)); } while (0) };
}
debug_log!(expensive());                         // expensive() is not called when verbose is false
```

An implementation may run more than once for one call, so do not count calls (spec 3.1).

### The caller's file and line

`__LINE__` written in the library's `^^{ }` is the library's line. To get the call's, preprocess at
the place of the call, or let a `std::source_location` default argument do it:

```cpp
struct where { const char* file; int line; };
@std::meta::macro
consteval seq here(seq, seq) {
  auto place = evaluation_place_of(current_preprocessor_context());
  return ^^{ ::where{ \(preprocess(info{}, info{}, place, tokenize("__FILE__, __LINE__"))) } };
}

void report(bool ok, std::source_location loc = std::source_location::current());
@std::meta::macro
consteval seq check(seq, seq a) { return ^^{ ::report(\(a)) }; }   // loc is the line of check!(...)
```

## Receivers: `obj.name!()`

```cpp
@std::meta::macro
consteval seq len(seq receiver, seq) { return ^^{ (\(receiver)).size() }; }
std::string s = "hello";
auto n = s.len!();                               // (s).size()
```

`@std::meta::macro` declares both forms. `@std::meta::macro(true)` declares only `obj.m!()`, and
`(false)` only `m!()`. The receiver's class is not searched: `s.len!()` finds `len!` by ordinary
lookup. Write `s.lib::len!()`, or bring it in with `using lib::len;`.

## Overloads: typed parameters

Parameters say which calls a declaration accepts. The arguments are parsed only to find their types,
and the implementation still receives the tokens unchanged:

```cpp
consteval seq show_int(seq, seq a)    { return ^^{ print_int(\(a)) }; }
consteval seq show_double(seq, seq a) { return ^^{ print_double(\(a)) }; }
consteval show!(int)    = show_int;
consteval show!(double) = show_double;

show!(1);      // print_int(1)
show!(1.5);    // print_double(1.5)
```

- A trailing `...` accepts anything after the typed parameters, unparsed: `consteval log!(int level, ...) = log_impl;`.
- `this` declares the receiver form, chosen by the receiver's type: `consteval value!(this const Ann& self) = ann_value;`
  is called as `an.value!()`.
- The best declaration is chosen as in overload resolution. Exact beats `...`, and `name!(...)` (what
  `@std::meta::macro` declares) is the catch-all.
- Templates and constraints work as for function templates (spec 3.3):

```cpp
template <class T> consteval first!(std::vector<T>) = first_impl<T>;       // first!(v), T deduced
template <class T> requires std::integral<T> consteval half!(T) = half_int<T>;
template <class T> consteval half!(T) = half_any<T>;                        // half!(8) picks half_int
```

## Where macros live

Macros are found like functions (spec 3.5): by scope, by qualified name, and by argument-dependent
lookup through the argument types. A variable called `show` does not hide `show!`.

```cpp
namespace lib {
  struct Pt { int x; };
  consteval show!(Pt) = show_pt;
}
lib::Pt p{1};
show!(p);                                        // found through the type of p

struct S {
  consteval make!(int) = make_impl;              // a member: S::make!(2)
  friend consteval describe!(const S&) = describe_impl;   // found through arguments of type S
};
```

## Operator macros

An operator can be a macro. The call is the ordinary expression, without `!`:

```cpp
struct W { int v; };
consteval seq add_w(seq left, seq right) { return ^^{ W{ (\(left)).v + (\(right)).v } }; }
consteval operator+(W, W) = add_w;
W w = W{1} + W{2};                               // W{ (W{1}).v + (W{2}).v }
```

Operator macros are tried before operator functions. Declare them at namespace scope or as a friend.
`&&` and `||` macros can short-circuit, because the operands arrive as tokens (spec 3.6).

## Macros in templates

In a function body or a class body of a template, a macro call waits for instantiation, together with
everything after it up to the closing brace:

```cpp
@std::meta::macro
consteval seq decl_from(seq r, seq name) { return ^^{ int \(name) = (\(r)).v; }; }

template <class T>
int g(T t) {
  int before = 1;          // checked now
  t.decl_from!(k);         // from here ...
  return k + before;       // ... to the } waits: k exists when this is read
}
```

So in a class template, members declared after a macro call are not known until instantiation. Define
them inside the class, not out of line. Signatures and other places follow spec 3.7.

## Exporting

`export consteval show!(int) = show_int;` exports a macro from a module. With `@std::meta::macro`,
`export` goes on the function, after the decorator. See [chapter 6](06-modules-and-preprocessor.md).

Full rules: spec chapter 3.
