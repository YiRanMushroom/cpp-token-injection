# 3. Macros

[spec]: ../../recon/spec/archive/behavior-restrictive.md
[spec-option]: ../../recon/spec/behavior.md

A macro is a consteval function that takes the call's tokens and returns tokens, which replace the
call. Unlike `#define`, it is real C++: it is scoped, can be overloaded, and can be exported from a
module.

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

None of this needs a header: `token_sequence`, `queue_injection` and `std::meta::macro` are built in.
The other `std::meta` functions come from `<meta>`.

The implementation always has the shape `seq f(seq receiver, seq args)`:

- `args` is everything between the brackets, as written: not split, not parsed, not evaluated.
  `square!(1 + 2)`, `square![1 + 2]`, and `square!{1 + 2}` are the same. The brackets are the call's,
  so `json!{ "k": v }` receives `"k": v`, without the braces.
- In an importer, the arguments have been preprocessed before the macro sees them: `ERANGE` arrives
  as `34` if the importer's headers define it.
- `receiver` is what stands before `.` or `->` in `obj.name!(...)`, and is empty otherwise.

The implementation runs exactly once for each call, where the call is read.

The result is read in place, as if written at the call, together with the tokens around it. Names
in it are looked up there, and it may be incomplete or declare things:

```cpp
consteval seq begin_decl_impl(seq, seq name) { return ^^{ int \(name) = }; }
consteval begin_decl!(...) = begin_decl_impl;
void f() {
  begin_decl!(k) 5;                              // int k = 5;
  k++;
}

consteval seq inc_impl(seq, seq a) { return ^^{ \(a) + 1 }; }
consteval inc!(int) = inc_impl;
int a = inc!(2) * 3;                             // 5: reads as 2 + 1 * 3
```

As with a C macro, write the parentheses into the tokens when the result must be one operand.

A call may be a type, a declaration, a member declaration, a template argument, or part of an expression:

```cpp
consteval seq field_impl(seq, seq name) { return ^^{ int \(name) = 0; }; }
consteval field!(...) = field_impl;
struct T { field!(m) field!(n) };
```

Arguments with commas: split them yourself (`#include <gtl/tokens>`).

```cpp
@std::meta::macro
consteval seq sum(seq, seq args) {
  gtl::list_builder out(^^{ + });
  for (seq a : gtl::split_commas(args)) out += ^^{ (\(a)) };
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

### The caller's file and line

The tokens a macro returns are at the call, so `std::source_location::current()` in them is the
call's line, and so is a `std::source_location` default argument of a function they call:

```cpp
@std::meta::macro
consteval seq here(seq, seq) { return ^^{ std::source_location::current().line() }; }
int line = here!();                              // the line of this call

void report(bool ok, std::source_location loc = std::source_location::current());
@std::meta::macro
consteval seq check(seq, seq a) { return ^^{ ::report(\(a)) }; }   // loc is the line of check!(...)
```

`__LINE__` and `__FILE__` written in the library's `^^{ }` are replaced where the literal is written,
in the library. To expand preprocessor macros at the call, use `preprocess`
([chapter 6](06-modules-and-preprocessor.md#preprocessor-macros-through-a-module)).

A default argument `access_context ctx = access_context::current()` on the implementation is
evaluated at the call: `ctx.scope()` is the function, class or namespace the macro expands in.

### Reading what follows the call

A macro may read and skip the tokens after its call (spec 2.9). `gtl::take_block()` takes the block
that follows, as a trailing lambda:

```cpp
consteval seq locked_impl(seq, seq m) {
  auto [body, found] = gtl::take_block();
  if (!found) throw std::meta::exception(u8"locked!: a block must follow", ^^locked_impl);
  return ^^{ { std::lock_guard _g(\(m)); \(body) } };
}
consteval locked!(...) = locked_impl;

void bump() { locked!(mtx) { ++counter; } }      // { std::lock_guard _g(mtx); ++counter; }
```

`m!{ a }` is a call with arguments, so a macro without arguments is called as `bench!() { ... }`. For
more, `std::meta::current_input()`, `token_at`, `skip_group` and `queue_resume_at` walk and skip the
tokens directly.

## Receivers: `obj.name!()`

```cpp
@std::meta::macro
consteval seq len(seq receiver, seq) { return ^^{ (\(receiver)).size() }; }
std::string s = "hello";
auto n = s.len!();                               // (s).size()
```

`@std::meta::macro` declares both forms, `len!(...)` and `len!(this ..., ...)`.
`@std::meta::macro(true)` declares only `obj.m!()`, and `(false)` only `m!()`. A `this ...` receiver
takes any receiver as tokens. The receiver's class is not searched: `s.len!()` finds `len!` by
ordinary lookup, or in the namespaces of the receiver's type (below).

## Overloads: typed parameters

Parameters say which calls a declaration accepts:

```cpp
consteval seq show_int(seq, seq a)    { return ^^{ print_int(\(a)) }; }
consteval seq show_double(seq, seq a) { return ^^{ print_double(\(a)) }; }
consteval show!(int)    = show_int;
consteval show!(double) = show_double;

show!(1);      // print_int(1)
show!(1.5);    // print_double(1.5)
```

- An argument at a typed position is analyzed where it is written, as a function argument would be;
  macro calls in it run first. Nothing is converted: the implementation receives the argument's
  tokens. An argument at a `...` position is not looked at.
- A trailing `...` accepts anything after the typed parameters, unparsed: `consteval log!(int level, ...) = log_impl;`.
- `this` declares the receiver form, chosen by the receiver's type: `consteval value!(this const Ann& self) = ann_value;`
  is called as `an.value!()`.
- The best declaration is chosen as in overload resolution. When the positions tie, a non-template
  beats a template, and then a declaration without `...` beats one with it.
- **No mixing.** If, at a position of a call, one declaration found has a written type and another
  has `...`, the call is an error. So a `@std::meta::macro` function, which declares `name!(...)`,
  cannot be overloaded with typed declarations of the same name.
- Templates and constraints work as for function templates:

```cpp
template <class T> consteval first!(std::vector<T>) = first_impl<T>;       // first!(v), T deduced
template <class T> requires std::integral<T> consteval half!(T) = half_int<T>;
template <class T> consteval half!(T) = half_any<T>;                        // half!(8) picks half_int
```

## Where macros live

`name!(...)` is found by ordinary lookup only: by scope, by qualified name, or through a
using-declaration. A variable or function called `show` does not hide `show!`, nor the other way
round.

```cpp
namespace lib {
  struct Pt { int x; };
  consteval show!(Pt) = show_pt;
}
lib::Pt p{1};
show!(p);                                        // error: no macro show is visible here
lib::show!(p);                                   // OK
using lib::show;                                 // brings the macro (and any function show)
show!(p);                                        // OK
```

The receiver form and operator macros also look in the namespaces of the receiver's or operands'
types, and at their friends:

```cpp
struct S {
  consteval make!(int) = make_impl;                       // a member: S::make!(2)
  friend consteval describe!(this const S&) = describe_impl;   // found as s.describe!()
};
```

For a macro meant to be called from anywhere, prefer a qualified name, the receiver form, or an
operator.

## Keywords and C-style names

A macro may be named by a keyword when the keyword followed by `!(` is never standard code: `try!`,
`if!`, `for!`, `switch!`, `class!`, `namespace!`, ... Not `return!`, `throw!`, `sizeof!`, `new!` and
the others an operand can follow.

```cpp
consteval try!(...) = try_impl;
auto v = try!(parse(s));
```

A macro declared without `!` is called by its name alone, as a C macro is:

```cpp
consteval seq tri_impl(seq, seq a) { return ^^{ 0x0004 }; }
consteval GL_TRIANGLES(...) = tri_impl;          // no !: the parameter list must be (...)

int mode = GL_TRIANGLES;                         // a call; the implementation gets no arguments
int also = GL_TRIANGLES!();                      // the ! form calls the same macro
```

- After the name, a `(...)` group is the argument, brackets included: `X`, `X()` and `X(a)` give
  `^^{}`, `^^{ ( ) }` and `^^{ ( a ) }`.
- The name may not be declared again in the same scope, as anything. There is no receiver form, and
  `#ifdef` does not see these macros.
- `gtl::import_c_macros` declares one for every macro of a C header
  ([chapter 6](06-modules-and-preprocessor.md#a-whole-c-header-gtlimport_c_macros)).

## Operator macros

An operator can be a macro. The call is the ordinary expression, without `!`:

```cpp
struct W { int v; };
consteval seq add_w(seq left, seq right) { return ^^{ W{ (\(left)).v + (\(right)).v } }; }
consteval operator+(W, W) = add_w;
W w = W{1} + W{2};                               // W{ (W{1}).v + (W{2}).v }
```

Operator macros are tried before operator functions; if none accepts the operands, the operator means
what it means without macros. The result replaces the whole operator expression as one operand, and
the implementation cannot read or skip what follows it. Declare them at namespace scope or as a friend. `&&` and `||` macros can short-circuit, because the
operands arrive as tokens. `a != b` never uses an `operator==` macro.

## Macros in templates: two modes

The compiler has two versions of the language, which differ in how templates read macro calls and
`consteval` blocks:

| | Default | `-fexperimental-macro-support` |
|---|---|---|
| A template's body and members | read once, at the definition, as in standard C++ | read again for each specialization, with the arguments known |
| A macro call in a body | expanded at the definition, once | expanded for each specialization |
| A typed macro on an argument of dependent type (`show!(t)`) | error, except `...` and lone unconstrained `auto` positions | chosen with the actual type |
| `T::name!(t)`, `fld<T>!()` | error | OK in a body or member list |
| Operator expression on dependent operands | chosen at the instantiation | the same |
| Errors in a body | at the definition | at the instantiation |

The option is never stricter: code that compiles in the default mode compiles with it too. In both
modes a template's own declaration (template head, return and parameter types, `requires`) is read at
the definition, and choosing a macro there may not need a template parameter; a dependent argument at
a `...` or lone unconstrained `auto` position is fine. Let the body compute such a type, with `auto`:

```cpp
template <class T> decltype(dbg!(T{})) h(T);           // OK: the only dbg! takes any type
template <class T> decltype(pick!(T{})) g(T);          // error: choosing pick! needs T
template <class T> auto g2(T t) { return pick!(t); }   // OK with the option: the body knows T
```

### Default mode

A call is looked up and expanded where the template is defined. Its tokens are ordinary template code:

```cpp
struct Pt { int v; };
@std::meta::macro
consteval seq decl_from(seq r, seq name) { return ^^{ int \(name) = (\(r)).v; }; }

template <class T>
int g(T t) {
  t.decl_from!(k);         // expanded here: int k = (t).v;   (t is plain tokens, this ...)
  return k;                // OK
}
int r = g(Pt{4});          // 4
```

So the call may not need the type of a template parameter:

```cpp
consteval dbg!(const auto&) = dbg_impl;
consteval sq!(int) = sq_impl;

template <class T> void f(T t) {
  dbg!(t);                 // OK: the only dbg! takes any type; t is bound as if by ...
  sq!(t);                  // error: choosing the macro needs a type that depends on a template parameter
  t.show!();               // error if show! has a typed receiver; OK with this ...
  T::name!();              // error: a macro name that depends on T
}
```

An operator expression whose operands depend on `T` waits and is chosen at the instantiation, with the
operator macros visible at the definition and those found through the operand types:

```cpp
template <class T> T sum(T a, T b) { return a + b; }
sum(W{1}, W{2});           // the operator+ macro
sum(1, 2);                 // the built-in +
```

To act on the type, the macro writes code that does: `if constexpr`, a splice, or a plain
`consteval { }` block, which runs for each instantiation ([chapter 2](02-tokens-and-injection.md#in-templates)).

### With `-fexperimental-macro-support`

A body or a class's member list is read for each specialization, and calls in it are chosen with the
actual types:

```cpp
template <class T> void dump(T t) { show!(t); }    // show!(Pt) for dump(Pt{})
template <class... Ts> void all(Ts... ts) { (show!(ts), ...); }   // each element chosen on its own
template <class T> int via() { return T::name!(); }
template <class T> struct S { fld<T>!() };
```

Write `T::name!()` with the `!`. A macro called without `!` (`T::NAME`) is found through `T` only in
a part that is read late anyway; otherwise `T::NAME` is an ordinary dependent name.

- A generic lambda with captures written out (`[]`, `[y]`) has its body read when it is called with
  known types. With a capture default (`[=]`, `[&]`), a body whose macro calls need the lambda's own
  parameter types captures every enclosing variable it names.
- A class template's written constructors are still read at the definition, for deduction (CTAD): a
  macro may not read ahead past one.
- `-frelaxed-dependent-names` also lets `typename` and `template` be left out in such parts.

### Which mode should I use

- **Default**, unless you need the option. It is the standard template model: errors at the
  definition, nothing re-read. Libraries meant for others should work in it.
- **The option** when a macro must see the template argument types: overloaded typed macros on
  dependent arguments, `T::name!`, macro templates with dependent arguments, or `consteval` blocks
  whose following code uses what they inject.

The two are different versions of the language. A module or precompiled header built in one cannot be
used by a translation unit built in the other, so set the option for the whole build
([chapter 1](01-setup.md#the-macro-mode)).

## Exporting

`export consteval show!(int) = show_int;` exports a macro from a module. With `@std::meta::macro`,
`export` goes on the function, after the decorator. `export using impl::show;` exports the macros and
the functions named `show` together. See [chapter 6](06-modules-and-preprocessor.md).

Full rules: spec chapters 3 and 3a; [the option's version][spec-option], chapter 3a.
