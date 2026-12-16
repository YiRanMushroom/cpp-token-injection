# Generative C++ (gcpp): design report

Generative C++ (gcpp) is an extension of C++26 for generating code at compile time. It is implemented in a
fork of Clang. It builds on C++26 reflection (P2996) and starts from the token-injection proposal (WG21 P3294,
now P4380). Then it goes further, with macros `name!(...)`, decorators `@d`, native compile-time code, access
to preprocessor macros from code, and `structural_interface`.

This report explains what the design is, why it is that way, which alternatives were rejected, and how it is
built in Clang. The behaviour is specified in [`recon/spec/behavior.md`](../recon/spec/behavior.md), cited
below as "spec x.y". Where this report and the spec differ, the spec is right. The reasons come from the
project's rulings history, [`recon/milestones-r1.md`](../recon/milestones-r1.md). Where no reason was
recorded, this report says so and does not invent one.

The implementation described is the verified tag `ti-t175` of the fork; section 15 lists what it does not yet
do.

---

## Contents

1. [Goals and constraints](#1-goals-and-constraints)
2. [The model in one page](#2-the-model-in-one-page)
3. [Token sequences](#3-token-sequences)
4. [Injection](#4-injection)
5. [Macros](#5-macros)
6. [Preprocessor macros from code](#6-preprocessor-macros-from-code)
7. [Decorators](#7-decorators)
8. [Modules, and the address of a consteval function](#8-modules-and-the-address-of-a-consteval-function)
9. [`structural_interface`](#9-structural_interface)
10. [Native compile-time code](#10-native-compile-time-code)
11. [How the pieces fit](#11-how-the-pieces-fit)
12. [Build and editor story](#12-build-and-editor-story)
13. [Implementation in Clang](#13-implementation-in-clang)
14. [Conformance](#14-conformance)
15. [Status and limitations](#15-status-and-limitations)
16. [Open directions](#16-open-directions)

---

## 1. Goals and constraints

**Goal.** C++26 reflection can inspect a program, but it can generate very little of one. gcpp adds
generation. Code is a value (a token sequence). Compile-time code computes such values and hands them back to
the compiler, which parses them where they are put. On top of this primitive, the extension adds the forms
that real libraries need:

- macros that are ordinary `consteval` functions from tokens to tokens;
- decorators that transform declarations;
- a way out of the constant evaluator into ordinary compiled code;
- access to what headers offer only as preprocessor macros;
- class-type template arguments for types with private members.

**Constraints that shaped the design.**

- **Minimal primitives.** The user's stated aim is to provide "minimal things" (原话："我要提供的是minimal的东西"),
  said when declining a program-wide `at_runtime`. Conveniences for authors of metaprogramming libraries go into
  the support library `gtl` (the "generative template library"), not into new language rules.
- **One precisely defined primitive per mechanism.** A macro call is defined as one consteval block that
  injects tokens (section 5.1). Decorators are defined as metafunctions applied to an entity at defined
  moments (section 7).
- **No invented restrictions.** Every restriction in the spec is a user ruling. During the project several
  restrictions turned out to be implementation behaviour that had been written down as rules; they were
  audited and revoked (`recon/refusal-audit.md`; history 2026-12-04, "Refusal audit"). Features that are not
  implemented yet are gaps, not rules.
- **Timing is the author's job, within limits.** The compiler does not forbid applying a metafunction "late".
  It forbids only what is not allowed at the moment the metafunction runs, for example changing the layout of
  a complete class. "We do not forbid disorder in time, only what the current point in time does not allow" (原话：
  "相当于我们不禁止时间错乱，只禁止当前时间点不允许的事情").
- **Standard C++ stays standard.** Every extension is off unless enabled (section 14).
- **Hosts.** Native code runs on the machine that compiles. Only Linux and Windows (UCRT) hosts are supported
  (user, 2026-12-04).

---

## 2. The model in one page

```cpp
using namespace std::meta;
using seq = token_sequence;

// 1. A token sequence is a compile-time value: tokens, not parsed, not looked up.
consteval seq getter(std::string_view name) {
  return ^^{ int \(id("get_", name))() const { return \(id(name)); } };   // \( ) interpolates
}

// 2. A consteval block runs where it stands; what it queues is put into the source there.
struct P {
  int x;
  consteval { queue_injection(getter("x")); }        // P gets  int get_x() const { return x; }
};

// 3. A macro is a consteval function over tokens; name!(...) inserts its result at the call.
@std::meta::macro
consteval seq twice(seq receiver, seq args) { return ^^{ (\(args)) * 2 }; }
int y = twice!(3) + 1;                                // reads as  int y = (3) * 2 + 1;

// 4. A decorator is a consteval function info -> decorator_result, run on the declaration.
consteval decorator_result with_id(info) { return add_members(^^{ int id = 0; }); }
@with_id struct Widget { };                           // Widget has a member id

// 5. Native compile-time code: a bodiless consteval declaration, implemented by host code.
namespace geo { @native_consteval consteval double area(shape); }   // runs geo::area of geo's native version
```

The parts and how they relate:

| Construct | Defined as | Takes effect |
|---|---|---|
| `^^{ ... }` | a value of the consteval-only type `std::meta::token_sequence` | never by itself |
| `consteval { }` + `queue_injection` | tokens put into the source at the block | when the block finishes |
| `(consteval { })` | the same, anywhere, also inside an expression or a declaration | when the parser reaches it |
| `r.m!(a)` | `(consteval { queue_injection(impl(^^{ r }, ^^{ a })); })` | at the call |
| `@d` (`info` parameter) | `d(^^entity)`, whose `decorator_result` is applied | at a fixed moment per kind of entity |
| `@d` (`seq` parameter) | `d(tokens of the declaration)` | before the declaration is parsed |
| `@native_consteval` | built-in metafunctions that translate the call | when the call is evaluated |

Names in tokens are looked up where the tokens end up (no hygiene). A reflection interpolated with `\( )`
keeps its entity. In templates, injection and macro expansion wait for the instantiation, and name lookup in
the inserted tokens follows the usual template rules.

---

## 3. Token sequences

### 3.1 The literal and the type

`^^{ ... }` is a primary expression. Its tokens are captured after preprocessing; nothing is parsed or looked
up. Braces must balance, and the literal ends at the first unmatched `}`. Round and square brackets need not
balance. `#` and `##` cannot be tokens of a sequence (spec 1.1).

```cpp
constexpr seq a = ^^{ int x = 1; };          // OK
constexpr seq b = ^^{ ) ] not C++ at all };  // OK: any tokens
#define TWO 2
constexpr seq f = ^^{ TWO };                 // == ^^{ 2 }: the preprocessor has already run
constexpr seq g = ^^{ # };                   // error
```

`token_sequence` is a consteval-only type, like `std::meta::info`. Values are independent copies. `+`
concatenates. Equality ignores whitespace, comments and locations (spec 1.2).

### 3.2 Interpolation: tokens or reflections, never values

`\(e)` inserts `e` into the literal, and `e` must be a token sequence, a single token, or a reflection (spec
1.3). A value has to be made into a reflection first:

```cpp
constexpr int n = 42;
constexpr seq v1 = ^^{ \(n) };                    // error: a value is not tokens
constexpr seq v2 = ^^{ \(reflect_constant(n)) };  // OK: one token standing for the constant 42
constexpr seq v4 = ^^{ \(str_lit("text")) };      // == ^^{ "text" }
constexpr seq v6 = ^^{ \(id("get_", "x", 1)) };   // == ^^{ get_x1 }, one identifier
```

*Decision and reason.* P4380R1 decides what `\(e)` does from the type of `e`. A value of another type becomes
a value token. The user rejected that rule because it is ambiguous once reflections are values too: "if I want
to put a reflection constant in, isn't that ambiguous?" (原话："如果我要往里面加一个反射常量，你这样不是歧义吗？",
2026-12-04). Under the gcpp rule, `\(r)` always inserts what `r` reflects, and
`\(reflect_constant(r))` inserts the reflection value.

*Decision: a reflection parses exactly as a splice.* An interpolated reflection means what `[: r :]` written
at that place means. `typename` or `template` is implied by what `r` is. There is no name lookup and no access
check, and a reflection is never the name being declared (`id(...)` is used for that). Some special cases
were removed for consistency: `[: \(r) :]` kept as is, `^^\(r)` giving `r`, and the class being defined
turning into its injected-class-name. The user's words: "parse strictly as inserted" (原话："就严格按照插回去解析").

*Packs.* `\(e...)` interpolates every element with commas between them, and `\(e...; sep)` puts `sep`
between them instead (P4380R1).

*Nested literals.* `\^(e)` belongs to the literal one level further out, and `\^^(e)` to the one two levels
out. This replaced the earlier `lift` design (history 2026-12-02, "multi-level interpolation `\^(...)` replaces
lift"). It is what a function needs when it builds the tokens of another consteval function that contains its
own literal:

```cpp
consteval seq make_maker(seq field) {
  return ^^{
    consteval seq getter(seq name) {
      return ^^{ int \(name)() { return \^(field); } };   // \(name): later;  \^(field): now
    }
  };
}
```

*Dropped spellings.* The forms `${e}`, `$name`, `\id(...)` and `\tokens(...)` are not part of the design
(user, 2026-12-04 and 2026-12-05).

### 3.3 Names in a sequence: no hygiene

A plain name in a sequence is only a token. It means whatever it means where the tokens are parsed. To pin an
entity, interpolate its reflection (spec 1.4):

```cpp
int x = 1;
constexpr seq use_x  = ^^{ x };          // looked up where injected
constexpr seq use_gx = ^^{ \(^^::x) };   // always ::x
```

The project's reading is that tokens mean nothing until they are parsed, and that a semantics-based design
would not do better in C++. The language should leave openings for libraries rather than pick one answer
(README, "What we learned").

### 3.4 Helpers and token reflections

The library has helpers: `gtl::split_commas`, `tokenize` (lexes text once), `source_text_of` (only for one stretch
of source) and `display_string_of`. There is deliberately no `std::meta::stringize` (spec 1.5).

With `-ftoken-reflections`, code can read back tokens the user wrote (spec 1.6): `default_argument_of`,
`default_initializer_of`, `body_tokens_of(function_body_of(f))` and `member_initializers_of`. The body of an
in-class member function is visible as soon as the member has been written, before the class is complete; the
user revoked an earlier restriction here that they did not recognise as theirs (history 2026-12-04).

---

## 4. Injection

### 4.1 Consteval blocks and `queue_injection`

A consteval block runs when the parser reaches it. `queue_injection(tokens)` only records tokens. When the
block finishes, the recorded tokens are put into the source at the block's position, in call order, and
parsing continues from them as if they had been written there (spec 2.1). Nothing is injected while the block
runs. The tokens need not be complete on their own, because what follows the block continues them:

```cpp
consteval { queue_injection(^^{ int fine }); };    // OK: the same as  int fine ;
```

`queue_injection(ns, tokens)` parses complete declarations in another namespace, with names looked up from
that namespace (spec 2.2). In a class body a block may inject any kind of member, with the access in effect
at the block. An access-specifier inside the tokens stays in effect afterwards; the user ruled that this is
the user's responsibility. `current_access()` and `access_specifier(kind)` let code restore the access (spec
2.3).

### 4.2 `(consteval { })`: a block anywhere

A block in round brackets may stand anywhere, also in the middle of an expression or a declaration. The whole
construct is replaced by what it queued (spec 2.6):

```cpp
int x = 1 + (consteval { queue_injection(^^{ 2 * 3 }); });   // reads as  int x = 1 + 2 * 3;
(consteval { queue_injection(^^{ unsigned }); }) long y;      // reads as  unsigned long y;
```

*Decision and reason.* This construct exists so that a macro call has a precise definition (section 5.1). The
user first ruled that a macro should be defined on its own, without reference to injection. The same day
they reversed it: "this is what I mean now, I am negating what I just said" (原话："这个就是我现在的意思，我在否定我刚刚的说法",
2026-12-04).

*Dropped.* `std::meta::immediate_injection` came from P3294R2's `__immediately_inject`. Two consecutive blocks
do the same, so it was dropped (user, 2026-12-04).

### 4.3 Templates

A block in a template runs at each instantiation, never at the definition, even when it depends on no
template parameter (spec 2.4). Names in the injected tokens are looked up as in any template: what was visible
at the definition, plus argument-dependent lookup at the point of instantiation. A block of a class template
may inject into a namespace. If a program depends on when that happens, it is ill-formed, no diagnostic
required; the user ruled this to be the user's responsibility, with no extra warning (history 2026-12-04). A
failed injection at instantiation is a hard error, not a substitution failure.

### 4.4 The bracket rule

Take any pair of brackets written in the source. The closing bracket that matches the opening one must be the
same whether the tokens introduced by blocks and macros are counted or not (spec 2.5). Introduced brackets may
pair only with each other, inside the same source brackets. So introduced tokens cannot change where a
function, class, namespace or parenthesised expression ends:

```cpp
void ok() {
  consteval { queue_injection(tokenize("{")); }   // opens a block
  int z = 0;
  consteval { queue_injection(tokenize("}")); }   // closes it
}                                                 // OK: ok() still ends here
```

*Reason.* In the user's words, tokens introduced by consteval blocks and macros "must not affect where the
original block scope ends" (原话："由consteval和宏介绍的token，不能影响原先块作用域结束的位置"). A program that breaks
the rule is ill-formed, no diagnostic required, and the compiler reports the cases it detects
(`err_ti_bracket_rule`).

### 4.5 Other rules

- Injected tokens may not contain module or import declarations; `export` is fine in a module interface.
- Nesting is limited to 256 levels. Every 256 in the spec is a default that `-fexpansion-depth=N` changes, as
  `-fconstexpr-depth` does for evaluation (user, 2026-12-05).
- What `std::source_location::current()` returns inside injected tokens is unspecified, but it gives a value.
  The user refused to report the place of injection: "this case really cannot be determined" (原话："这种情况我认为实在没办法确定").
  `source_location_of(r)` gives the location of an entity.

---

## 5. Macros

### 5.1 What a macro is

A macro declaration gives a name, a parameter list and an implementation. The implementation is a consteval
function that takes two token sequences, the receiver and the arguments, and returns one (spec 3.1):

```cpp
consteval seq twice_impl(seq receiver, seq args) { return ^^{ (\(args)) * 2 }; }
consteval twice!(...) = twice_impl;      // no return type, no body
```

The call `r.m!(a)`, receiver included, **means** `(consteval { queue_injection(impl(^^{ r }, ^^{ a })); })`.
Everything else follows from this definition:

- the result is read as if written at the call, with names looked up there;
- the result need not be complete (`begin_decl!(k) 5;` can read as `int k = 5;`);
- a `queue_injection` inside the implementation lands at the call, before the returned tokens;
- macro calls in the result expand in turn, up to 256 levels deep;
- the bracket rule applies.

An implementation may run more than once for one call.

*Rejected: whole syntactic units.* An earlier rule required an expansion to be a complete unit. It was
replaced by splicing the expansion into the token stream (history 2026-12-02, "macro expansion changed to
splicing").

*Declaration syntax.* `consteval name!(params) = impl;` and, for operators, `consteval operator+(W, W) =
add_w;`. Two earlier forms were removed: annotation-based declarations
(`[[=std::meta::macro_expr(^^impl)]]`), and calling `name!` on a `constexpr` token-sequence variable. The second
went because, in the user's words, it had "no obvious use and makes lookup more complex" (原话："没有什么明显的用处而且会导致查找更复杂").

### 5.2 `@std::meta::macro`

A consteval function `seq f(seq, seq)` is only a function. Written with `@std::meta::macro`, it also declares
`consteval f!(...) = f;` (spec 3.2). Its optional argument picks the call forms: `(true)` gives the receiver
form only, `(false)` the plain form only, and nothing gives both.

*Decision and reason.* `std::meta::macro` is itself a macro, not a metafunction, "otherwise you cannot easily
write true, false or nothing" (原话："这个应该是一个宏，否则你不容易写true false或是没有", 2026-12-05). It also works on a
static member function. A non-static member function cannot be an implementation.

### 5.3 What the implementation receives

`args` is everything between the brackets, exactly as written: not split, parsed or evaluated. `( )`, `[ ]`
and `{ }` are interchangeable. `receiver` is the expression before `.` or `->`, or empty (spec 3.3). Since the
operands arrive as tokens and nothing is evaluated first, `&&` and `||` macros can short-circuit.

### 5.4 Parameters select a declaration

The parameters say for which argument types a declaration is meant. The arguments are parsed as expressions
only to find their types; the implementation still receives the tokens as written (spec 3.4).

```cpp
consteval show!(int)    = show_int;
consteval show!(double) = show_double;
show!(1);        // show_int
show!(1.5);      // show_double

consteval log!(int level, ...) = log_impl;
log!(1, for x in xs);        // OK: after the matched part, anything
```

*Selection* works as overload resolution for functions with a trailing `...`. Positions are compared one by
one, and a position that falls into `...` is worse than any parameter. The user added one rule: when all
positions are equal, the declaration without `...` wins. A receiver is one more position, in front of the
others. `const` and references count exactly as for functions. When asked whether they should be ignored, the
user said: "of course not, the semantic difference is large" (原话："当然不应该忽略const和引用，这个语义区别很大").

*Templates.* A macro may be a template. It deduces like a function template, can have a requires-clause, and
can be explicitly specialized but not partially specialized. (A same-day ruling that macro templates "never
deduce" was reversed.)

### 5.5 Lookup

Lookup of `name!` finds macro declarations only. Variables and functions named `name` neither hide macros nor
are hidden by them. Among macros the ordinary rules hold: scopes, qualified names, and ADL through the argument
types (spec 3.5). `obj.name!()` does not look into the class of `obj`.

*No member macros with an implicit object.* A macro declared in a class is like a static member function: an
object is taken only by a `this` parameter. A macro can also be a friend, found by ADL like a friend function.
The user: "there is no concept of member macros" (原话："没有成员宏这个概念"). The earlier "friend exception" for
receiver calls was also removed (history 2026-12-04).

*Not reflectable.* A macro cannot be reflected or named by a splice; `[: r :]!(args)` was removed. The user:
"simply give this up for now" (原话："干脆先放弃这个").

### 5.6 Operator macros

`consteval operator+(W, W) = add_w;` makes `w1 + w2` a macro call, with no `!` (spec 3.6). The rules are those
of operator overloading, never for built-in types alone. Operator macros are tried before operator functions.
Every operand is a written parameter, so an operator macro is declared at namespace scope or as a friend. A
`...` parameter is allowed only for `[]` and `()`, "because elsewhere where it ends is unclear" (原话："因为在哪结束不明确").

### 5.7 Macros in templates and two-step lookup

This is the hard part of the design. A type-directed macro inside a template cannot be expanded at the
definition, and its expansion can declare names that the following code uses. gcpp therefore gives up
two-phase checking for part of the body (spec 3.7):

```cpp
template <class T>
int g(T t) {
  int before = 1;          // ordinary template code, checked now
  t.decl_from!(k);         // from here ...
  return k + before;       // ... to the closing brace waits; k will exist when it is read
}
```

The rule: in a function body, the statement with the call and everything after it up to the `}` of the
innermost block waits for instantiation. In a class body, the member-declaration with the call and everything
up to the class's `}` waits, and the class counts as having unknown members, like a class with a dependent
base. The user chose this "approach two" on 2026-12-02 ("code after a dependent macro call is deferred together
with it").

In a template's own declaration (return type, alias, variable template), a call is expanded at the definition
when that is possible. A macro works on tokens, so usually it is. If the choice of macro depends on a template
parameter, there are two cases. At an expression position, the call waits as a dependent expression. Anywhere
else, the macro is chosen at the definition, and a dependent argument is accepted only by `...`.

**Two-step lookup.** Finding the macro is split into two steps:

1. The declarations visible at the template definition are collected. Arguments that do not depend on a
   template parameter take part as usual, ADL included. A dependent argument fits any parameter. At the
   instantiation, the best of these declarations is chosen with the actual types. If one accepts the call, it
   is used. If the choice is ambiguous, that is an error.
2. Only if no declaration from step 1 accepts the call, lookup is repeated from the instantiation by the
   ordinary rules. If different points of instantiation would choose differently, the program is ill-formed,
   no diagnostic required.

```cpp
consteval show!(int) = show_int;         // before the template
template <class T> void dump(T t) { show!(t); }
struct Pt2 { int x; };
consteval show!(Pt2) = show_pt2;         // after the template
void h() { dump(1); dump(Pt2{2}); }      // step 1: show!(int);  step 2: show!(Pt2)
```

*Reason.* The user's rule: look up at the definition first, and at the instantiation by the ordinary rules
only if nothing is found there. "Nothing found" includes "found, but none accepts". The user corrected the
implementation twice on this point (history 2026-12-05). A *necessarily dependent* call, such as `T::name!(t)`
where `T` is a dependent type that is not the current instantiation, has no step 1.

Operators in templates go through four steps, stopping at the first that gives a result:

1. operator macros visible at the definition;
2. operator functions visible at the definition, and the built-in meaning;
3. operator macros found from the instantiation;
4. operator functions found from the instantiation.

*Not taken.* The paper discusses a two-tier design: purely lexical macros that are compatible with two-phase
lookup, plus type-directed macros as an extension. The spec keeps one kind of macro with the deferral above.

### 5.8 Modules and the preprocessor

A macro is exported with `export` on its declaration (before the template-head for a template). The
preprocessor runs before all of this. Tokens returned by a macro are never preprocessed again, unless code
passes them to `preprocess` (spec 3.8).

---

## 6. Preprocessor macros from code

A named module exports no preprocessor macros, but many libraries offer part of their interface only as
preprocessor macros (Qt is the motivating case). Spec 3.9 lets code take a *preprocessor context* at a point
of the program. Later, possibly in an importer, the preprocessor can expand tokens with the macros of that
context.

```cpp
namespace std::meta {
  consteval info current_preprocessor_context();
  consteval info macro_definitions_of(info context);
  consteval info translation_unit_of(info context);   // owns __COUNTER__
  consteval info evaluation_place_of(info context);   // __FILE__, __LINE__
  consteval std::vector<std::pair<std::string_view, std::string_view>> preprocessor_definitions(info);
  consteval token_sequence preprocess(info definitions, info translation_unit, info place, token_sequence);
}
```

A library module includes the header in its global module fragment, keeps the definitions in a `constexpr`
variable, and exports macros that forward to `preprocess`. Importers need none of the header's macros:

```cpp
module;
#include <legacy.h>   // #define DECLARE_HANDLE(T) struct T##_handle { T *p; const char *n = #T; };
export module legacy;
constexpr auto legacy_macros = macro_definitions_of(std::meta::current_preprocessor_context());

@std::meta::macro
export consteval seq declare_handle(seq, seq args) {
  auto user = std::meta::current_preprocessor_context();          // the importer's call
  return std::meta::preprocess(legacy_macros, translation_unit_of(user), evaluation_place_of(user),
                               std::meta::tokenize("DECLARE_HANDLE") + ^^{ (\(args)) });
}
```

`gtl::import_macro(definitions, "MACRO", "name", exported)` writes such a forwarding macro.
`examples/qt-counter/modules` uses it to wrap Qt macros (`qt::disable_copy!`, `qt::declare_metatype!`, ...).

**How the shape was reached** (history 2026-12-06):

- The first proposal let the real preprocessor expand at the point of use. The user proposed instead to take
  a context inside a module and have `preprocess` run there.
- Reusing `access_context` as the context type was advised against, and a new kind was made.
- The context was split into three parts, so that `__COUNTER__`, `__LINE__` and `__FILE__` each have a
  defined source. `preprocess` takes all three: "this way count is defined too" (原话："这样count也有定义了").
- Class types were rejected in favour of opaque handles with free functions, "so that more can be added later
  as free functions" (原话："这样之后如果加更多可以自由函数").
- Opaque handles would have meant four new built-in types (constant values, module files, mangling in two
  ABIs). The user chose instead that all of them are reflections of type `info`, like module reflections:
  "I think we can use info for all of it" (原话："我感觉可以全用info").

**The state rule.** By the C++ translation model, the preprocessor has finished by phase 7, and the user found
`preprocess` "rather strange" for that reason. It stayed on one condition: "as long as this cannot mutate
preprocessor state" (原话："只要这个不能mutate预处理state问题不大"). So `preprocess` defines and undefines nothing,
and it carries out no pragma: a `_Pragma` stays a token and acts where the result is injected. A pragma in
injected tokens that would change macros (`push_macro`, `pop_macro`, poisoning) is an error. The one exception
is `__COUNTER__`, which advances the counter of the given translation unit. The user's guidance was to "just
keep counting on that file" (原话："直接在那个文件上接着数就行了").

*Shelved.* Reflection over header units, to ask what a macro expands to, is shelved: "header units are still
poorly supported everywhere" (原话："头文件单元到现在各个部分支持的都不好，所以先搁置").

---

## 7. Decorators

### 7.1 What a decorator is

A decorator is written `@d` in front of a declaration. In its main kind, it is a consteval function with one
parameter of type `info` that returns `std::meta::decorator_result` (spec 7.1). Arguments are given by writing
an expression whose value is the decorator: a call that returns a callable, an object, a braced initializer, a
lambda, or any parenthesised expression (spec 7.2). If the name after `@` denotes overloads, the overload that
is called with the `info` is chosen, so `@qt::property` and `@qt::property("count")` can share one name.

```cpp
consteval decorator_result add_x(info c) { return add_members(^^{ int x; }); }
consteval decorator_result count(info c) {
  int n = nonstatic_data_members_of(c, access_context::unchecked()).size();
  return add_members(^^{ static constexpr int n = \(reflect_constant(n)); });
}
@add_x @count struct A { };          // A::n == 1: count sees the x that add_x added
```

*Rejected forms.* `class(metafn)` syntax was replaced by `@` (history 2026-12-02). Decorators that returned
`void` or replacement tokens were replaced by a structured result type (history 2026-12-02, "structured
decorator results"). Decorators stand before `export`.

**What can be decorated:** classes, enumerations, functions, variables, aliases, concepts, namespaces and
namespace aliases, enumerators, their members and templates, explicit specializations, and friend declarations
that declare a function or a class (spec 7.5).
Everything else is ill-formed. That includes lambdas ("decorating a lambda would be decorating a value", with
no clear benefit seen; user, 2026-12-05) and anything ambiguous such as `@d struct S { } s;`. One declaration
may have only one declarator: "I cannot think of a good reason to support several" (原话："我想不到好的理由支持多个").

### 7.2 When decorators run

| Decorated | Runs | Entity then |
|---|---|---|
| class definition | at the closing `}` | open: written members declared, no layout, bodies not parsed |
| function definition | after the declarator | body not parsed |
| variable | after the declarator | initializer not parsed |
| member | after its member-declaration | class open |
| declaration only | after the declaration | |

Decorators run as early as the entity exists, so they can add things that later-parsed parts (function
bodies) use (spec 8.2). For a class the order is (spec 8.3):

1. each member's decorators, as the member is parsed;
2. at `}`, the class's own decorators;
3. the class's work queue: `on_class_completing` and `on_derived` hooks, in rounds;
4. the class is complete;
5. `on_finalize` hooks, the class's own first.

**The queue.** All pending work of a declaration is one priority queue (spec 8.1). Macros after `@` come first,
then decorators with a token-sequence parameter, then those with an `info` parameter, then the written order.
A `then(d)` entry goes right after the entry that added it. If something adds an entry for an earlier moment,
that entry runs as soon as the current step finishes.

*Reason.* The user replaced a set of special prohibitions with this model because "the logic is more
self-consistent this way" (原话："这样逻辑比较自洽了", 2026-12-05). It also replaced the earlier rule that an `info`
decorator may not bring in a token decorator.

### 7.3 Results and direct operations

A decorator returns what is to be done, and results are joined with `.with_next` (spec 9):

| Result | Meaning |
|---|---|
| `keep()` | nothing |
| `add_members(tokens)` | members parsed at the end of the class; access from the class-key |
| `define_outside(tokens[, ns])` | declarations after the entity, in its scope (or the outermost class's namespace) |
| `on_finalize`, `on_definition` | run a function when the entity is settled or gets its definition |
| `on_class_completing`, `on_derived` | run at the class's `}`, or on every derived class |
| `on_instantiation`, `on_substitution` | templates |
| `replace(tokens)`, `discard()` | replace the declaration, or hide the entity |
| `then(d)` | `d` runs next |

The access of `add_members` follows the class-key: public in a `struct`, private in a `class`. The user ruled
this so that the last access-specifier of the body does not carry over (history 2026-12-04).

Some operations take effect at once instead of through the result (spec 10):

- `annotate`: any code with side effects may annotate any entity;
- `remove`: removes annotations, and only the entity's own decorator may call it;
- `add_base`: any code working on the open class may add a base;
- `set_body` and `set_initializer`: only the entity's own decorator may call them.

*Rule of ownership.* Only an entity's own decorators may change or remove it. Other code can only add (spec
8.4).

*`add_base` and names already parsed.* Adding a base does not re-interpret members that were already parsed.
If a name then means one thing where it was parsed and another in the complete class, the program is
ill-formed, no diagnostic required. This is the existing [class.member.lookup] rule, which adding a base is
one more way to break. To change what such a member means, replace it (user, 2026-12-05).

### 7.4 `replace` and `discard`

`replace(tokens)` throws away the written declaration and parses the tokens in its place. Unparsed parts of
the old declaration (bodies, initializers) are never parsed (spec 11). The tokens must begin with an entity of
the same name and kind. Decorators written after the replacing one, hooks, `define_outside` results and
annotations go over to the new entity. Members added before the replacement are part of the declaration as it
is now, so they appear in one place only.

*Reason.* The first rule carried added members over to the new class, and a replacement that copies the class
then declared them twice. The user: "this is unreasonable, it should appear in only one place" (原话："这个是不合理的，应该只有一个地方出现",
2026-12-06).

`replace` is allowed only by the entity's own decorator, only at the first declaration, and only before the
entity has been found by any name lookup. The general principle: if something depends on a definition that a
metafunction later changes, the program is ill-formed, no diagnostic required (spec 11.3).

`discard()` hides the entity once it is fully processed; it is still usable through its reflection. The user:
"it amounts to hiding the entity, not making it vanish" (原话："就相当于是隐藏了这个实体，而不是完全消失"). It is not
available where removing the entity would change a class layout.

### 7.5 Templates

The position relative to the template-head decides what is decorated (spec 12). Before the head, the decorator
runs once on the template; after it, it runs on each specialization when that is instantiated. `on_substitution`
runs when a specialization is first *formed* (named, or produced by substitution, SFINAE included), before
and without instantiation.

*Reason for `on_substitution`.* `std::hash<Box<int>>` may already have been instantiated from the primary
template by the time `Box<int>` is instantiated, and then it can no longer be specialized. The hook was the
user's idea; the name pairs with `std::meta::substitute` (history 2026-12-04).

```cpp
consteval void mk_hash(info spec);   // injects  template <> struct std::hash<spec> { ... };
consteval decorator_result hashable(info) { return on_substitution(^^mk_hash); }
@hashable template <class T> struct Box { T v; };
std::unordered_set<Box<int>> s;   // mk_hash(^^Box<int>) runs when Box<int> is formed
```

A specialization of a function template can get a body (`set_body`) but cannot be replaced, because overload
resolution has already used the declaration as written. Variable and alias templates have no such choice, so
their specializations may be replaced (spec 12.4; history 2026-12-05 and 2026-12-08). Partial specializations
and decorators do not mix at all. The user: "don't make it that complicated, nothing involving partial
specializations" (原话："不要搞那么复杂，不要任何涉及偏特化的东西").

### 7.6 Decorators on tokens, and macros after `@`

A decorator whose single parameter is a token sequence runs *before* the declaration is parsed, on its tokens
(spec 13.2):

```cpp
consteval decorator_result make_static(seq decl) { return replace(^^{ static inline \(decl) }); }
struct S { @make_static int counter = 0; };   // parsed as  static inline int counter = 0;
```

*Reason and rejected alternative.* The problem was implicit parsing and lookup before additions are complete.
The user first considered deferring all lookup inside a class until every addition is done, and dropped it the
same day: "this design is flawed, it makes many checks and timings unclear" (原话："这种设计是有缺陷的，这个会导致很多检查和时机变得不明确").
A metafunction on tokens gives "one more hook time" instead (原话："相当于我们多一个hook的时间来避免隐式的解析和查找").

`@m{args}` is the ordinary macro call `m!{args}` at that place, and `@m` is `m!()` (spec 13.3). Macros are
looked for first after `@`.

### 7.7 `at_runtime`, completion, linkage, `queue_meta_function`

- **`at_runtime(tokens[, allow_duplicates])`** queues statements for the dynamic initialization of the
  translation unit (spec 14). A program-wide "once" mode was declined because the aim is minimal primitives.
- **After completion** a class can still get members, but only from its own decorators' `on_finalize` and
  `on_definition` hooks, and only members that leave the layout and existing meaning alone: non-virtual
  functions, static members, nested types, friends (spec 15.1).
- **Linkage of added members** (spec 15.2): two translation units may add different things to the same class.
  So the symbol names of added members carry a hash of the added tokens (`[abi:inj<hash>]`): different content
  does not clash, and equal content merges. In a named module there is no hash, because the members belong to
  the module. This replaced an earlier internal-linkage rule (history 2026-12-02, Part 23).
- **`queue_meta_function(r, ^^fn)`** applies a metafunction afterwards to any entity, including someone else's
  (spec 15.3). Inside it the entity counts as complete, so only the "Allowed" column of 15.1 is possible. On a
  template it may attach `on_substitution`, and the hook also runs for specializations formed before the call
  ("it should be supplemented, this metafunction must run too"; 原话："应该补充，也要执行这个meta function").

---

## 8. Modules, and the address of a consteval function

**Modules** (spec 5). Everything crosses a module boundary like ordinary C++: exported macros, decorators,
token-sequence variables, and classes as completed by their decorators. `reflect_module!(a.b)` and
`current_module()` give module reflections, and in a partition the reflection is the partition's.
`add_module_export(r)` exports an entity from code, as if `export` had been written, or re-exports an imported
module. `is_exported(r)` answers by where `export` could be written; the user defined its edge cases
(namespaces throw, members are false, `export import` counts). `reflect_module!` of a header unit is later work.

**Address of a consteval function** (spec 6, per P4101R1). A `constexpr` variable may hold it. The variable is
consteval-only, like an `info` variable, and may be a template argument. The user: "this should be accepted,
there is no reason not to" (原话："这个应该接受啊，没有理由不接受").

---

## 9. `structural_interface`

This part is reflection only: it works with `-freflection`, without `-ftoken-injection`.

A class with a private member is not structural, so it cannot be a template argument. `std::meta::structural_interface<T>`
lets the type name a structural value that stands for it (spec 16):

```cpp
class Celsius {
  int tenths_;
public:
  constexpr explicit Celsius(int t) : tenths_(t) {}
  constexpr int tenths() const { return tenths_; }
};
template <>
struct std::meta::structural_interface<Celsius> {
  static constexpr int     to_structural(const Celsius &c) { return c.tenths(); }
  static constexpr Celsius from_structural(int r)          { return Celsius(r); }
};
template <Celsius C> struct Thermostat { static constexpr int t = C.tenths(); };
static_assert(Thermostat<Celsius(215)>::t == 215);   // printed  Thermostat<Celsius-int{215}>
```

The rules:

- The template is specialized on `r = to_structural(v)`. The parameter is a constant object with value
  `from_structural(r)`.
- `to_structural(from_structural(r)) == r` is checked for each argument.
- The definition of "structural" is extended: a class is structural if its members and bases are structural in
  either way, or if it has an interface whose `R` is structural. `is_structural_type` follows this definition.
- The library provides specializations for `basic_string_view` and `span<const T>` (by contents, through
  `define_static_string` / `define_static_array`), `tuple` and `access_context`.

**History and alternatives** (2026-12-07). The question started from how `access_context`, which has private
members, could be a template argument.

- Two committee papers go in the same direction: P3380R1 (`to_meta_representation` /
  `from_meta_representation`) and P4340R0 (one member `reflect_constant()`). P4340R0 was recommended to the
  user. The user preferred their own design: "I feel my design is somewhat better" (原话："我感觉我的设计更好一些").
  Unlike both papers, a trait can be written for a type one does not own.
- A separate `designating_type` member was dropped; `R` is the return type of `to_structural`.
- Making the parameter a prvalue (so that `std::string` and `std::vector` could be arguments) was offered and
  declined: "I cannot think of a clear advantage" (原话："我想不到明确的优点支持这个"). The parameter object
  exists at run time and so may not hold memory allocated at compile time.
- **Printing.** Without a `display` function, an argument prints as `Type-R{r}`. The requirement is that the
  type stays visible: printing just `int` "would confuse users" (原话："用户会感到困惑"). An optional `static
  consteval std::string display(const T&)` gives custom text; it is evaluated once, when the argument is formed.
- The chapter moved from `-ftoken-injection` to `-freflection` (user, 2026-12-07). There is no `-pedantic`
  warning, because it is off unless enabled.

---

## 10. Native compile-time code

### 10.1 What it is and why it is a separate project

Some compile-time work cannot be done in the constant evaluator, or is too slow there: reading files, running
a shader compiler, using an existing library. Native compile-time code is ordinary compiled code that the
compiler loads and calls while it compiles (spec 4). The feature has three parts:

- command-line options that say where the native code is;
- `wire<T>`, which says how values cross;
- two built-in decorators: `@native_consteval` in the program and `@native_consteval_implementation` in the
  native code.

```cpp
// program
namespace geo { @native_consteval consteval double area(shape); }
static_assert(geo::area(tri) == 6.0);

// native code (the native version of the module geo, `export native target module geo;`)
namespace geo {
  @native_consteval_implementation export double area(shape s) { /* ordinary code */ }
}
```

**Given as compiled module files and libraries.**

```
-fnative-module-file=geo.pcm   -fnative-macro-lib=./libgeo.so   -fnative-cache-path=dir
```

The compiler generates one translation unit that imports every module file given. Native functions and the
types named in calls are found there by their qualified names, so they must be exported. The generated code is
linked with the libraries and loaded the first time a native function is called. Specializations of native
templates are instantiated on demand and cached across compilations.

*Rejected alternatives.*

- An earlier design passed source files (`-fnative-source=`), and the compiler built them. It was dropped
  because sources need a defined compilation target and templates make that awkward; the user asked for "a
  bunch of pcm, not source" (原话："就是指定一堆pcm，不是source", 2026-12-05).
- `require_native_library` let source request native code. It was removed: the native code is "entirely
  passed in on the command line" (原话："这个东西应该完全是由命令行pass进去的"). A module whose functions need native
  code does not carry it along; importers pass the same options.
- The low-level `std::meta::native_call` was removed once the built-in decorators existed.

**Why versions of modules.** The native code must run on the machine that compiles, which need not be the
machine the program is compiled for. A first design (2026-12-08) made it a CMake project of its own, configured
by its own presets and built for the host. The same day the user replaced it with versions of the program's
modules (spec 4.5): `export native target module m;` declares a target version and a native version, two
unrelated modules that share a name. The user's definition is four cases: the importer decides what the import
is compiled for (the program's target or the native one), the words decide the version (`import` the target
version, `native import` the native version), and the only difference in a native version is that
`__GCPP_NATIVE__` and `is_native_module()` are defined. A target unit could first write `native import`
(原话："你target可以native import一个东西，但是大部分时候肯定是错的"); the user then limited it to native code
(原话："我认为确实可以考虑target禁止native import", 2026-12-10), and finally removed it: a native version's exports
are seen only by the compiler, `import m;` always gives the target version, compiled for the importer's machine,
and each version's units see only their own version (spec 4.5, 2026-12-10). So a unit has three compiles, not
four (spec 4.6). The one link
between the versions is that importing the target version builds the native version too and adds it to the
native libraries.

The build gives all sources to the dependency scanner, which reports every compilation the four cases need, on
demand; each compiled module file records its case, and the compiler checks it on import. The compiler never
builds modules itself, as for any Clang named modules (原话："clang模块编译不是一直需要扫描器介入吗？"). Native
binaries were deprecated: code from other compilers is wrapped in a native module (`extern "C"`) and linked
(原话："我们能不能deprecate native二进制的想法，所有这些和native相关都都需要用模块导入？").

### 10.2 `wire<T>` and `wire_data`

What crosses is always a `std::meta::wire_data`: one arithmetic value, one string, or a list of `wire_data`.
`T` crosses exactly when `wire<T>` is defined with static `to` and `from` (spec 4.2). The library defines
`wire` for arithmetic types, enumerations, `std::string`, standard containers, `pair`, `tuple`, `optional` and
`expected`. Users write it by hand, with `@wire` on a class (decomposed like a structured binding, so every
member must be public), or with `gtl::implement_wire<T>!()` for a class they cannot change.

```cpp
namespace geo {
  @wire struct point { double x, y; };
  @wire struct shape { std::string name; std::vector<point> pts; };
}
```

Some details were ruled without a recorded reason: `wire_data` is opaque, has the size and alignment of
`void*`, and is usable at run time. `as<T>()` gives the value only if `T` represents it exactly, so a `long`
that does not fit the other side's `long` is an error rather than a wrong value. Misuse throws
`std::meta::bad_wire`.

*Reason for a template.* The user ruled that crossing "should be written as a template, specialized when
needed" (原话："这个应该写成一个模板的形式，需要的话应该特化", 2026-12-05). This superseded member functions
`to_wire` / `from_wire` and the separate `@wire_implementation`. `@wire` generates both directions on whichever
side compiles it, because "there is no reliable way to tell, at compile time, which side is host and which is
device" (原话："因为没有可靠的方法确定，在编译的时候哪个是host哪个是device？").

**`translate_wire<T>`.** Some types can be written but not read back as themselves: a view would point at
nothing. For such a `T`, `wire<T>` has only `to`, and `translate_wire<T>::type` names the type the native code
receives instead. That type is used in the parameter list for matching, as the template argument, and for the
read with `wire<type>::from`. The library translates `std::string_view` to `std::string` and `std::span<T>` to
`std::vector<T>`. Results go the other way, so a type without `from` cannot be returned. The user called it "the
last piece of the puzzle" (原话："我认为这可能是最后一块拼图了").

The same mechanism, defined by the user, lets **pointer and reference parameters** cross by value. The library
defines none for pointers, since a `const char*` need not point to a string:

```cpp
template <> struct std::meta::wire<const shape&> {
  static constexpr wire_data to(const shape& s) { return wire<shape>::to(s); }
};
template <> struct std::meta::translate_wire<const shape&> { using type = shape; };

@native_consteval consteval double len(const shape& s);    // program
@native_consteval_implementation double len(shape s);      // native code
```

Pointers and references are never returned. On pointers the user said: "not being able to pass pointers is
good, because then we need not explain that the two are not really on the same machine" (原话："我认为不能pass指针是不错的，因为这样可以不用解释这两个实际不是同一个机器里面的").
References were first allowed with write-back, then removed because their behaviour was "hard to define
precisely" (原话："行为难以准确定义"). They came back only as by-value parameters through `translate_wire`.

`translate_wire` is used only where the compiler forms the call (at the instantiation, for a call in a
template), on the compiler's side. The native code does not need it. A specialization obeys the ordinary
one-definition rule: "I cannot think of a particular reason why different definitions must be allowed" (原话：
"我想不到特别的理由必须有不同的定义").

**Compile-time-only types** (`info`, token sequences) do not cross, for now.

### 10.3 The built-in decorators and matching by names

The two decorators are built in. The user provides `wire` and nothing else: "I see no reason to give users more
detailed control over native calls" (原话："我认为没有什么道理需要给用户更细节的控制对于native调用"). Each is declared
in `std::meta` as a library macro of that name plus a metafunction it expands to (`native_consteval_as`,
`native_consteval_implementation_as`, and `wire_as` for `@wire`), so that users can forward to them (user,
2026-12-05).

**Matching.** A function is known under its qualified name. A call runs the native function known under the
same name, with the same parameter and return types, compared by the names the types are known under. Either
decorator may take a qualified name, which says under which name *this* function is known and declares that
name as an alias. A name equal to the function's own qualified name declares nothing more (user, 2026-12-08).
`@wire(name)` works the same way for types.

```cpp
namespace fast {
  @native_consteval_implementation(geo::area)   // this function is known as geo::area
  double area_impl(geo::shape s);
}
```

*Reason.* "All these arguments specify the qualified name of the entity itself, not the one to match on the
other side ... the implementation is roughly an alias injected at that place" (原话："这些所有东西的参数都是可以指定自己所在的限定名，而不是匹配对方的…实现大概就是在对应地方注入一个别名").

**Templates.** All template arguments are passed, the deduced ones too. Type and template arguments are looked
up by name in the native code, and value arguments are wired. The native specialization is instantiated on
demand. A feasibility study (`recon/native-template-feasibility.md`) found that one generated translation unit
per instantiation, against a cached build, is practical.

**Limits.** Only functions at namespace scope: "I cannot think of an obvious reason to support member
functions" (原话："我想不到明显的支持类函数的原因"). There are no results remembered between calls. Errors go
through `std::expected`. An exception crosses only if its type has a `wire`; otherwise it is a compiler error
that no handler catches. Translating arbitrary native exceptions was rejected as too difficult (user,
2026-12-05).

### 10.4 Where calls run: the isolated helper process

`-fnative-calls=in-process|isolated|none` chooses how calls run:

- `in-process` loads the library into the compiler;
- `isolated` runs calls in a helper process, `clang-native-helper`;
- `none` runs no call.

The default for both `clang` and `clangd` is `isolated`.

*Recorded reasons* (the clangd analysis of 2026-12-06, from which the user chose the helper as clangd's
default). In-process, user code runs inside the tool. A crash or hang takes the tool down. On Windows the
loaded DLL stays locked, so rebuilding the native library fails while the editor is open, and a rebuilt
library is not picked up. With a helper, results are still exact, crashes and hangs are isolated (the helper is
restarted), and libraries can be reloaded. The call protocol already copied serialized `wire_data` through a C
entry point, so it could cross a pipe unchanged. The user agreed to one mechanism for both compiler and clangd,
selected by the option, with data over a pipe and no shared memory. The reason for also making `isolated` the
compiler's default is not recorded in the history.

*Naming.* The user suggested `hosted` / `segregated`. `hosted` was advised against because it already names the
C++ opposite of freestanding (`-fhosted`), and the user accepted `isolated`.

### 10.5 Planned: native code talking to the compiler

Native code currently receives only wired values. The user noted future work, not to be implemented now: "the
compiler needs to open a door that lets the native side consteval an implementation on this side ... give native
something like a compiler opaque handle, so it can call back, for example, a lambda I defined" (原话："编译器需要开一个口子，就是允许native那边去consteval一个这边的实现…给native一个类似compiler opaque句柄什么的，这样可以让这个native的反过来调用比如我里面定义的lambda",
2026-12-04).

With `translate_wire` (2026-12-05) came a second item: consteval-only types such as `info` crossing through
`translate_wire<info>` to a built-in handle that the native side can query. The current designs leave room for
such a handle. The isolated helper's message protocol (section 13.6) would be its transport. The message and
handle API itself is not designed yet.

---

## 11. How the pieces fit

**One primitive under macros.** `consteval { queue_injection(...); }` is the primitive. `(consteval { })` makes
it usable anywhere, and a macro call is defined as one such block. So macros, consteval blocks, `@m` after `@`,
and `replace(tokens)` all end the same way: tokens are put back into the token stream and parsed where they
stand, under the bracket rule.

**Decorators are metafunctions on open entities.** A decorator is a consteval function applied to an entity at
a defined moment, while the entity is still open. Its result says what to do. Hooks are more metafunctions
scheduled for later moments. `queue_meta_function` applies the same kind of function from outside. Together
these replace "metaclasses" with ordinary functions, plus one priority queue per declaration.

**Timing at a glance.**

| What | When |
|---|---|
| `^^{ }` literal | captured where written, after preprocessing |
| consteval block | when the parser reaches it; its injection right after it |
| macro call | when the parser reaches the call (in templates: at instantiation) |
| token decorator | before the declaration is parsed |
| `info` decorator | as early as the entity exists (section 7.2) |
| class hooks | at `}` (completing, derived), after completion (finalize) |
| `on_substitution` | when a specialization is first formed |
| `at_runtime` entries | names looked up at end of translation unit; run during dynamic initialization |
| native call | each time the call is evaluated |

**Templates.** Injection and macro expansion are always per instantiation. In function and class bodies, the
code after a macro call waits too. Macro lookup is two-step (section 5.7), and names in inserted tokens follow
the ordinary template rules. Decorators after a template-head run per specialization; decorators before it run
on the template.

**Modules.** A module interface runs its generation when it is compiled. Importers see the result: completed
classes, exported macros (as declarations), token-sequence variables, and kept preprocessor contexts. What
needs native code is not carried along; importers pass the native options themselves.

---

## 12. Build and editor story

**The package.** gcpp ships as `gcpp-clang-win64-ucrt.zip` and `gcpp-clang-linux-x86_64.tar.xz`. The Windows
package defaults to the mingw UCRT target with libc++, and can also compile for `x86_64-pc-windows-msvc` with
an installed Visual Studio. `<meta>` and the `gtl/` headers are compiler resource headers that work on top of
either standard library. The Windows package is cross-built in WSL with one rerunnable script. The user asked
for that over a native Visual Studio build because otherwise "on another machine nobody would know how to build
it" (原话："我担心换一个机器没人知道怎么编译出来"). See `D:\gcpp-clang-win64-ucrt\README-gcpp.md`.

**CMake package `gcpp`.** `find_package(gcpp)` provides:

- `gcpp::gcpp`, an interface target with `-std=c++26 -freflection -ftoken-injection -fdecorators`;
- `target_native_link_libraries`, `target_native_link_options`, `target_native_compile_options`,
  `target_native_compile_definitions` and `target_native_include_directories` (`PRIVATE|PUBLIC|INTERFACE`):
  usage requirements of native builds only;
- the target property `GCPP_NATIVE_TARGET`, the target of native builds (cross compilation).

```cmake
find_package(gcpp REQUIRED)
add_library(native_cfg INTERFACE)                         # configures every native build that links it
target_native_link_libraries(native_cfg INTERFACE SQLite::SQLite3)

add_executable(app src/main.cpp)
target_sources(app PRIVATE FILE_SET CXX_MODULES FILES src/sql.cppm src/sql_impl.cpp)
target_link_libraries(app PRIVATE gcpp::gcpp native_cfg)
```

Every target that uses gcpp gets a native build, the shared library `<t>.gcpp-native` (an INTERFACE library for
an INTERFACE target), with the target's sources and options. Each unit has up to four compiles (version × machine, spec 4.6); a plan
step (`clang-scan-deps -format=gcpp-plan` on the whole project's `compile_commands.json`) says which are needed,
and the others are empty compiles. The package uses only that interface, which any build system can use, and
needs a Ninja generator (user: "那就用ninja就行了", 2026-12-10). A native build links only what the `target_native_*` commands name plus the native builds of the
targets `t` links; the program's other link libraries are not native code. The user asked for explicit native
link libraries and options, so that an INTERFACE library can configure native builds (原话："这样我们可以定义一个
interface lib去配置native库的编译", 2026-12-08). A cross build needs no second toolchain: `-fnative-machine` compiles for the native
machine, and the package links the native libraries with the compiler and compiles again for that machine the
project's targets the native code links. `compile_commands.json` has only the program's compiles, so clangd
sees the target version (user: default to the target version).

The examples are `examples/starter`, `examples/starter-native` and `examples/qt-counter` (a moc-less Qt
example with a modules variant).

**clangd.** The fork's clangd parses gcpp code like the compiler. It runs native calls in the isolated helper
by default (`--native-calls=`), and passes `-fnative-helper-optional` so a missing helper degrades to a note.
It ends the helper when a build is stopped (file closed, or superseded after 2 s), and does not publish or
cache that AST. It has hover, completion and go-to support for macro calls, and preamble and module support
for preprocessor contexts. Its C++20 modules support is on by default in the fork, at the user's request
(history 2026-12-06).

---

## 13. Implementation in Clang

All paths are in the fork (`llvm-project`, branch `token-injection`, tag `ti-t175`). The upstream base
`300a2bcecfda` already has `-freflection`, the `^^` token, `AST/Reflection.h` and a reflection kind in
`APValue`. The fork adds the rest of P2996:

- splices `[: :]` (`CXXSpliceExpr`, `CXXMemberSpliceExpr`, the `ReflectionSplice` type);
- the metafunctions (`lib/AST/Meta/*`, `ByteCode/InterpBuiltinMeta.cpp`);
- the `<meta>` headers (`lib/Headers/cxx/__meta/*`);
- reflection mangling for Itanium and Microsoft.

All gcpp code is new. Under `clang/` the diff against the base is about 1400 files, +140k/−2k lines, a large
share of it tests. The largest new files:

| File | Lines |
|---|---|
| `Sema/SemaDecorator.cpp` | 2.9k |
| `Parse/ParseMacroCall.cpp` | 2.2k |
| `Parse/ParseTokenInjection.cpp` | 1.7k |
| `AST/Meta/MetaTokens.cpp` | 1.4k |
| `Parse/ParseDecorator.cpp` | 1.3k |
| `Sema/SemaSplice.cpp` | 1.2k |
| `Sema/SemaOpenEntity.cpp` | 1.1k |
| `Sema/SemaNative.cpp` | 1.1k |

In-tree notes are in `clang/docs/TokenInjection.rst`.

### 13.1 Lex

- There are no new punctuators for gcpp: `^^{` is `caretcaret` followed by `{`, and `name!(` is identifier,
  `exclaim`, `l_paren`, recognised by the parser. `@` lexes as `tok::at` when decorators are enabled (never in
  Objective-C). New annotation tokens carry already-parsed operands and splices.
- The body of `^^{ }` is the preprocessed token stream, never parsed
  (`Parse/ParseTokenSequence.cpp`, `TokenInjectionParser::ParseTokenSequenceLiteral`). Interpolators become
  slot tokens (`CXXTokenSequenceExpr::makeInterpolationSlot`).
- The value type is `clang::TokenSequence` (`AST/TokenSequence.{h,cpp}`): an immutable view of a prefix of an
  append-only buffer owned by the `ASTContext`, so `+=` is amortised linear.
  `AST/TokenSequenceLexing.h` is also the lexer behind `tokenize`.
- Re-entry into the preprocessor is in `Lex/PPTokenInjection.cpp` (`Preprocessor::EnterInjectedTokenStream`,
  `relocateInjectedTokens`). Injected tokens get injection expansion locations, so a diagnostic points into
  the literal, with a note at the block or call.
- Preprocessor contexts (spec 3.9) are in `AST/ReflectionPreprocessor.h` and `Sema/SemaPreprocessorMacros.cpp`.
  They read the preprocessor's macro directive history at the point. `preprocess` runs macro replacement
  through `Preprocessor::expandWithMacroSource`, without touching the live macro table.

### 13.2 Parse: how injection re-enters the parser

The core parser is changed only at guarded hooks into one class, `TokenInjectionParser`
(`Parse/TokenInjectionParser.h`), which the `Parser` owns. The hooks are `onStatementStart`,
`onDeclarationStart`, `onMemberDeclarationStart`, `onPrimaryExpression`, `onPostfixSuffix`, `onStatementEnd`
and `onAfterConstevalBlock`.

- **Injection.** Queued tokens are replayed through `EnterInjectedTokenStream` inside an `InjectedParseScope`
  (`Parse/ParseTokenInjection.cpp`), with one entry point per context: `parseDeclarationSeq` (namespace),
  `parseMemberSpecification` (class), `parseStatementSeq`, `parseExpression`, `parseTypeId`,
  `parseFunctionBody`, `parseInitializer`, and others. Because the tokens go back into the token stream, the
  parser continues from them, which is what lets incomplete injections such as `int fine` work.
- **Macro calls** (`Parse/ParseMacroCall.cpp`). When the parser reaches a production, the call is evaluated
  once and its expansion is spliced into the token stream (`spliceTokens`). The splice survives tentative-parse
  backtracking. Expression and operator macros parse their arguments in place, to get types for selection, and
  hand the expansion back as an annotation token. `consteval name!(...) = impl;` is rewritten by
  `rewriteMacroDeclaration`.
- **Decorators** (`Parse/ParseDecorator.cpp`). The grammar after `@` is parsed here. `DecoratedDeclaration`
  decides which entity takes the decorators and when they run, and captures the declaration's tokens for token
  decorators.
- **Templates.** Inside a templated body, a statement with a macro call starts a deferred region that runs to
  the closing `}`. It is stored as an `InjectedTokensStmt` (or `InjectedTokensExpr` at an expression position)
  and re-parsed for each instantiation (`Sema/SemaTokenInjectionHandler.cpp`).

### 13.3 Sema

- **Macros are consteval functions over tokens** (`Sema/SemaMacroCall.cpp`, `ActOnMacroCall`). The call is
  built as `impl(receiver, args)` with two `token_sequence` values. Ordinary overload resolution among the
  macro declarations chooses the declaration, with the trailing-`...` rules. Macro declarations are
  `FunctionDecl`s with a `TIMacroAttr`.
- **Two-step lookup** is in `SemaMacroCall.cpp`. In code parsed at an instantiation, an active *lookup mark*
  limits lookup to the declarations visible at the template definition (step 1). If none of them accepts the
  call, lookup is repeated without the mark (step 2).
- **Token-sequence values** are reflections: `ReflectionKind::TokenSequence` in `AST/Reflection.h`, held in
  `APValue` as a `ReflectionValue`. There is no new `APValue` kind.
- **Injection queues** (`AST/TokenInjectionSema.h`): `queueInjection`, `queueAtRuntime` (parsed at the end of
  the translation unit) and `queueMetaFunction`. They drain after a consteval block or at the end of a
  statement. Effects of an evaluation are journaled (`EffectJournal.h`) and committed only when it succeeds.
- **Open classes** (`Sema/SemaOpenEntity.{h,cpp}`). There is one `sema::OpenClass` per class being defined. It
  is the only path that adds or removes members and bases, and it owns the field list and the late-parsed
  parts, so decorators can edit a class before completion without invalidation.
- **Decorators** (`Sema/SemaDecorator.cpp`). Each decorator runs on the open entity, and its
  `decorator_result` operations are applied with the priority queue of spec 8.1. The entity keeps a
  `TIDecorators` attribute for per-specialization runs.
- **`structural_interface`** (`Sema/SemaStructuralInterface.cpp`). `isStructuralByRule` implements the
  extended definition. An argument is formed as `from_structural(to_structural(v))` and checked to round-trip.
  `r` and the `display` text are recorded in the `ASTContext` for printing.
- **Native calls** (`Sema/SemaNative.cpp`), section 13.6.

### 13.4 AST, mangling, printing

- **New nodes:** `CXXTokenSequenceExpr`, `InjectedTokensStmt`, `InjectedTokensExpr`, the splice expressions,
  `ConstevalBlockDecl` and the `ReflectionSplice` type.
- **New attributes:** `TIMacro`, `TIDecorators`, `TINative`, `TIHiding` (discard), `TIDiscarded` and others.
- **Added-member hash.** Itanium and Microsoft mangling put `[abi:inj<hash>]` into the names of members added
  after the fact (spec 15.2).
- **`structural_interface` arguments** need no special mangling code. Template arguments and template
  parameter objects hold the formed value `from_structural(r)`, and they are mangled by that value.
  `from_structural` is a function of `r` and the round trip is checked, so equal manglings mean equal `r`.
- **Printing** goes through `ASTContext::printStructuralInterfaceValue`, called from the `APValue` printer.
  It prints `display`'s text or `Type-R{r}`.

### 13.5 Serialization (modules)

- Macro declarations and decorated entities travel as ordinary declarations, with their `TIMacro` and
  `TIDecorators` attributes. A class arrives as completed in the interface unit. The serialization of the
  attributes is inferred from Attr.td generation; no dedicated record was seen.
- New records: `TOKEN_REFLECTIONS` (recorded tokens and token ranges for `-ftoken-reflections`),
  `STRUCTURAL_INTERFACE_VALUES` (`r` and display text, for printing), `DECL_CONSTEVAL_BLOCK`, and statement,
  expression and type codes for the new nodes.
- Token sequences go through `ASTRecordReader` and `ASTRecordWriter`. A kept preprocessor context is written
  as macro text, so the module file carries macro definitions only for values kept in it.

### 13.6 Native calls: building, loading, calling

1. **Build.** For the native functions and specializations needed, `Sema/SemaNative.cpp` generates a
   translation unit. It imports the `-fnative-module-file=` modules and defines
   `extern "C" __tin_native_entry` (and `__tin_native_free`). The entry calls the native function by its
   qualified name, so matching by names (spec 4.3) is ordinary name lookup and overload resolution in that
   unit. Types are spelled by the names they are known under (`SemaNative::printType`).
   `Sema/NativeBuildCache.{h,cpp}` compiles and links it with the compiler's own driver and the
   `-fnative-macro-lib=` libraries, in a content-addressed cache (`-fnative-cache-path=`, default
   `$XDG_CACHE_HOME/gtl-native`).
2. **Load and call.**
   - In process: `llvm::sys::DynamicLibrary::getPermanentLibrary`, then `__tin_native_entry`.
   - Isolated: `Sema/NativeHelper.{h,cpp}` drives `clang-native-helper` (`tools/clang-native-helper`) over its
     standard input and output. A message is a kind byte, an 8-byte little-endian length and a payload.
     Requests are `L` (load), `C` (call) and `Q` (quit); answers are `K`, `R` and `E`. If the helper dies, the
     call fails, and the next request starts a new helper that reloads every library, keeping the handles.
3. **Marshalling.** `<meta>`'s `wire.h` and `native.h` hold `wire_data` and the `wire` specializations. The
   compiler spells a parameter's native type through `std::meta::__native_translation<T>` (the
   `translate_wire` visible where the call is formed).

### 13.7 Options

All gcpp options are off by default and C++ only. Each of the language options implies `-ftoken-injection`,
which implies `-freflection`:

- `-ftoken-injection`;
- `-fdecorators` (alias `-fmetaclass`, the GCC spelling);
- `-fproc-macro` (macros);
- `-ftoken-reflections`;
- `-fsplice-ctor-dtor`;
- `-fexpansion-depth=`;
- the native options: `-fnative-module-file=`, `-fnative-macro-lib=`, `-fnative-cache-path=`,
  `-fnative-calls=`, `-fnative-compile-arg=`, `-fnative-program-arg=`, `-fnative-helper-optional`.

Two dumps help debugging: `-fdump-lang-injection` writes the expansion log, and `-fdump-lang-class-final`
writes the final definitions of classes changed by metaprogramming.

---

## 14. Conformance

The extensions are off unless enabled. `-std=c++26 -freflection` alone is C++26 reflection. The user's
reasoning: since the extensions must be switched on by hand, compliance is not affected and no warning is
needed (原话："因为我们要手动打开这些所以可以不用写这个警告", 2026-12-07). So there is no `-pedantic` diagnostic for
gcpp constructs. `structural_interface` is the one extension that is active under `-freflection` alone, and it
too gives no warning (spec 16). Token injection is rejected in Objective-C and Objective-C++.

---

## 15. Status and limitations

**Implemented and verified.** The latest released tag is `ti-t175` (native code as versions of modules,
the scanner path and the `target_native_*` commands); `recon/clang/status.md` has the test counts of each tag.
It implements the spec as it stood when the tag was made; the known exceptions are listed below.

**Known gaps and limits** (gaps, not rules):

- some `decorator_result` operations in rare positions report "not implemented yet"
  (`err_ti_decorator_action_unsupported`), for example decorators or a base clause inside the replacement
  tokens of a class template specialization;
- `reflect_module!` of a header unit;
- tokens of requires-clauses and noexcept-specifiers, and reflecting template parameters (spec 1.6);
- native: no member functions, no compile-time-only types, Linux and Windows hosts only. On Windows with the
  MSVC ABI, native code must use a DLL runtime (`/MD` or `/MDd`) shared with its library. clangd does not yet re-read a native module file rebuilt while it runs;
- at the last release a mingw CMake smoke test failed (`libc++.modules.json` shipped without
  `share/libc++/v1`).

**A second implementation.** The project began as a GCC fork, which implements an earlier state of the design
(README; GCC notes under `recon/gcc-notes`). The spec phase from 2026-12-05 targets Clang; templates in native
code are Clang only.

---

## 16. Open directions

- **Native code calling back into the compiler**: an opaque compiler handle, and `translate_wire<info>` for
  compile-time-only types (section 10.5).
- **Header-unit reflection**, to ask what a preprocessor macro expands to (shelved).
- **One compiler-builtin interface for `<meta>`**, so that one header serves both compilers (user, 2026-12-04,
  deferred).
- **Two-phase lookup**: the paper's open question of a two-tier design, with purely lexical macros as a core
  compatible with two-phase lookup and type-directed macros as an extension.
- **Decorators on lambdas, several declarators, partial specializations**: excluded now for lack of a clear
  benefit or to keep the design simple. They can be revisited without breaking existing code, since all are
  errors today.
- **Standardization**: how much of this, beyond P4380, should be proposed. The paper
  (`paper/token-injection.tex`) is the place for that discussion.
