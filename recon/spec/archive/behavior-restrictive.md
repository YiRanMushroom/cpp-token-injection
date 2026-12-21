> **Archived 2026-12-14** as the starting point of the restrictive version. Its rules are those written "by default"
> (without `-fexperimental-macro-support`) in chapter 3a; the "with the option" text there is superseded by
> `recon/spec/behavior.md`, which describes the permissive version. Not maintained until work on the restrictive
> version starts (user, 2026-12-14: "现在的可以先归档…以前的会逐渐develop成一个更加restrictive的版本").
>
> **Work on the restrictive version started 2026-12-15** with its macro rule: in a template only an operator
> expression waits for the instantiation, and it is one expression; every other macro call is looked up and
> expanded where the template is defined, and may expand to anything (3.4a, 3a.5). User, 2026-12-15: "如果我们放弃非运算符版本的任何类型查找和限制，运算符版本结果必须是一个表达式";
> on receivers "接收者允许后面放不是表达式的，只允许在定义处查找"; then "我认为可以这样，要不然就按照这个规定restrictive版本的吧".

# Intended behavior, by example

Each block is code plus the result it must give. `// OK` = accepted (with the value where it matters),
`// error` = rejected. `seq` is `std::meta::token_sequence`; `using namespace std::meta;` is assumed.

Every limit of 256 in this document (nesting of macro expansion and injection, replacements in a row, rounds of
a class's work queue) is the default; the option `-fexpansion-depth=N` changes it, as `-fconstexpr-depth=N` does
for constant evaluation.

## 0. Translation phases: when things happen

User, 2026-12-13: "在翻译阶段可能应该专门加一个是解析(consteval{})特别是对于翻译阶段现在会有一下mutually recursive的语言应该规范一些".
This chapter says when each construct of this document runs and what it can see; the other chapters give the
details and refer here. It changes phases 4 and 7 of the standard's translation phases ([lex.phases]) by making
them one pass (0.1), rather than adding a phase for consteval blocks: a block runs in the middle of parsing, asks
the preprocessor's state and inserts tokens that are preprocessed in turn, which separate phases cannot express
(user, 2026-12-14: "我认为是合理的"). Phases 5 and 6 act on the tokens as they reach the parser, inserted ones
included: adjacent string literals are joined whether written or inserted, so `"a" bstr!()` with `bstr!()` giving
`"b"` is `"ab"`, as in C (user, 2026-12-14: "我认为可以，除非有巨大实现困难"). The other phases are as in C++. Text not
quoted from the user is decided by main (2026-12-13).

### 0.1 One pass over a stream that the program changes

Phases 4 (preprocessing) and 7 (parsing and analysis) form one pass over one stream of tokens. The preprocessor
produces tokens as the parser needs them, so code that runs while the parser is at a point sees the
preprocessor's state at that point: macros `#define`d before it, and the `__COUNTER__` of the translation unit as
it stands there (3.9). What is written after the point has not been preprocessed yet, unless code read ahead
(2.9): tokens are preprocessed once, when they are first needed, by the parser or by a read-ahead. So a
`__COUNTER__` that a read-ahead reaches takes its value then, and a directive (`#define`, `#include`, `#pragma`,
`#error`) acts when the read-ahead first reaches it, also in tokens that are then removed (user, 2026-12-14:
"可以按照你这样", review item [3.5]). In standard C++ the difference cannot be observed; here code can run in the
middle of phase 7 and ask.

The stream is the preprocessed source with injected tokens inserted into it. Five constructs run code while the
parser reads it, and each may insert tokens:

| Construct | Runs when the parser has read | Its tokens go |
|---|---|---|
| `consteval { }` (2.1) | its `}` | right after the block |
| `(consteval { })` (2.6) | its closing `)` | in place of the construct |
| macro call `name!(...)` (3.1) | the call (its closing bracket) | in place of the call |
| decorator `@d` (8.2) | the part of the declaration that 8.2 names | where its result says (chapter 9) |
| `queue_injection(scope, tokens)` (2.2) | as the block it is called in | into that scope, when the block ends |
| `on_substitution` hook (12.3) | the name of a specialization formed for the first time, possibly in the middle of a declaration | into the template's namespace (or the one given), when the hook returns |

(The hook row is a clarification by main, 2026-12-13: like the others, it inserts nothing while it runs; its declarations exist once it has returned.)

The inserted tokens are read next, as if written there, and may contain these constructs again; those run when
the parser reaches them in turn. So parsing runs constant evaluation, the evaluation produces tokens, and the
tokens are parsed: the phases call each other. A nesting deeper than 256 is an error (the limit of the preamble).

These rules hold at every point of the pass:

- **Order.** A construct sees what precedes it in the stream, written or inserted, as written code would. What it
  queues exists only after it has finished; nothing is inserted while it runs (2.1).
- **Once.** A construct runs once each time the parser reads it. Tokens that are never read (an `#if` group
  that is skipped, tokens removed by `queue_resume_at`, 2.9) run nothing. `is_well_formed` (2.7) reads the tokens
  it checks, so the constructs in them run, and what they queue is dropped.
- **Macros: an operator macro is an expression.** An operator macro (3.6) expands to exactly one expression,
  which stands as one operand, as if in parentheses, and it does not read or skip what follows it; otherwise the
  program is ill-formed. Every other macro call is read in place and may expand to anything (3.4a; user,
  2026-12-15).
- **Macros: a written type is evaluated first; each call runs once.** Whether an argument of a macro is
  analyzed before the macro runs is decided by its parameter (3.4). At a position with a written type (a
  parameter type, the `this` parameter of the receiver form, an operand of an operator macro, 3.6) the
  argument is analyzed where it is written, so the macro calls in it run there; the implementation receives
  the expanded result (tokens with no macro call left), and what goes back is that expanded result. At a `...` position the
  argument is not looked at: the implementation receives it as written, and a macro call in it first runs
  where the outer call's result puts it. Each macro call runs exactly once where it stands: it is not run
  again to analyze a typed position. In a template a call runs once, where the template is defined; only an
  operator expression with a dependent operand is chosen and expanded once per instantiation (3a.5). A call that an outer call's result holds twice (the outer macro interpolated a `...` argument twice) is
  two calls, each run where it is read, each with its own `current_input` (2.9), which sees what follows the
  call where it runs (user, 2026-12-14: "我说宏只跑一次指的是展开的时候相同位置的宏只有一次，按照规则这个tw会先展开，
  所以这个是两个宏，应该分开求值").
  ```cpp
  show!(id!(x))         // show!(int): id!(x) runs first, where written; show_int receives its expansion
  wrap!(peek!())        // wrap!(...): wrap! runs first; peek! runs in wrap!'s result, sees what wrap! put after it
  twice!(id!(1))        // twice!(...) returns \(a) * \(a): two calls of id!, each run where it is read
  ```
  User rulings 2026-12-13: "我们是否可以规定宏本身不应该有副作用，一个宏在相同位置可能被evaluate几次不是被保证的";
  "我们应该规定macro只会展开一次"; then, after the inside-out rule was dropped ("这个总体设计还是有问题。现在如果宏里面问
  外层信息又不靠谱了，而且现在这样和宏的定义又不同了"): "写类型的地方会被先求值然后原封不动地放回。普通宏也可以写类型，
  但是匹配规则有改。任何时候如果重载集合存在...和类型的选择，程序非良构。第二个我认为不会出现不过你想一下，如果用于类型
  重载进行求值的macro最终在那一步不匹配任何重载集合，程序非良构"; on the summary: "我认为可以，这样逻辑酒比较自洽合理了"
  (replaces abe0985 and c5d0197).

Phase 7 still works by declaration, as in C++: a class member's function body, default argument and default
member initializer are read when the class is complete (the complete-class context), so constructs in them run
then, after the class's other members and its decorators (8.2).

### 0.2 Templates: at the definition and at the instantiation

A template is read at its definition, in the pass of 0.1. Which blocks and macro calls in it run there, and which
run for each specialization, depends on the mode: by default, or with `-fexperimental-macro-support`. Chapter 3a
gives both. Decorators follow chapter 12 in both modes: one before the template-head runs at the definition, once,
on the template (12.1); one after the head runs on each specialization (12.1-12.4); one on a member runs when the
part it is on is instantiated (12.4, 12.5).

### 0.3 Where injected code belongs

Code inserted into the stream belongs where it is inserted: to the scope, the class, the function and the module
unit being read there. Code inserted at an instantiation belongs to the specialization, and what it declares in a
namespace (2.4, 2.2, `define_outside` 9.2) is attached to the module of the template, wherever the instantiation
happens, as a friend function defined in a class template is. A program that depends on when an instantiation
inserts declarations into a namespace is ill-formed, no diagnostic required (2.4).

### 0.3a The location of inserted tokens

Every token has a location: the file, line and column that `std::source_location` reports, and the point whose
preprocessor state `current_preprocessor_context()` gives (3.9). A token written in the source is where it is
written. A token that a construct inserts is where that construct is:

- the tokens a `consteval { }` or `(consteval { })` block queues: where the block's `consteval` is;
- the tokens a macro call is replaced by: where the call is (its name; for an operator macro, the operator);
- what a decorator or another metafunction adds, `define_outside` included: where the decorator is written (its
  `@`), or where the metafunction is called;
- what an `on_substitution` hook (12.3) inserts: where the specialization was first formed (decided by main,
  2026-12-14, from the rule for metafunctions);
- what an `on_derived` hook (9.4) inserts: at the derived class's base specifier through which the hook is reached
  (the `A` in `struct B : A`), the event that runs it, not at the base's decorator (decided by main 2026-12-15, from
  clang-fe-2's clangd fix: a decorator in a preamble header gave a location clangd could not order);
- if the construct was itself inserted, its location is the one this rule gave it. So every inserted token ends up
  at a construct written in the source.

The location does not depend on where the tokens go: a declaration injected into a namespace, or defined outside
its class, is at the construct that queued it. In a template a token is where it is written in the template, also
when the part is read at an instantiation.

`std::source_location::current()` gives this location in its line, column and file name; `function_name()` names
the function the tokens are read in, as in standard C++ (decided by main, 2026-12-14). `source_location_of(r)` for
an entity declared by inserted tokens gives the location of the tokens that declare it, by the same rule.
Diagnostics may show more, such as the line of a macro's implementation that the tokens come from.

```cpp
consteval seq where_impl(seq, seq) {
  return ^^{ std::source_location::current().line() };     // line 2: not the location of the result
}
consteval where!(...) = where_impl;

int a = where!();                                          // line 6: a == 6
consteval {                                                // line 7
  queue_injection(^^::, ^^{ void f(); });                  // line 8
}
                                                           // source_location_of(^^f).line() == 7
template <class T> int g() { return where!(); }           // line 11
int x = g<int>();                                          // line 12: x == 11
@d struct W { };                                           // line 13: what d adds, outside W too, is at line 13
```

User, 2026-12-14: "块或宏插入的 token，按照那个consteval块所在的地方来规定"; on templates read late, confirmed as "位置算在
模板里写它的地方" ("是这个意思"); "如果一个实体注入在某个命名空间，也是在对应consteval块的位置"; "如果是元函数中出现的，就在
对应元函数调用点来决定，包括define outside中，这样注入成员的source location就是那个consteval块"; "宏的读取直接和source
location完全挂钩".

### 0.4 After the pass

When the pass reaches the end of the translation unit, the work that waits for it runs: `at_runtime` lookups
(chapter 14), and the definitions of templates that are instantiated at the end (as in C++, whose point of
instantiation may be the end of the translation unit). These can run the constructs of chapter 3a again; they follow the
same rules. Then come phases 8 and 9 as in C++. Native code (chapter 4) runs inside the pass, as part of the
constant evaluation that calls it.

## 1. Token sequences

### 1.1 The literal

```cpp
constexpr seq a = ^^{ int x = 1; };        // OK: tokens only, nothing is parsed or looked up
constexpr seq b = ^^{ ) ] not C++ at all };// OK: any tokens; ( ) and [ ] need not balance
constexpr seq c = ^^{ { } };               // OK: braces must balance; the literal ends at the unmatched }
constexpr seq d = ^^{ } };                 // error: the literal ended at the first }, a stray } follows
constexpr seq e = ^^ { a };                // OK: whitespace between ^^ and {
#define TWO 2
constexpr seq f = ^^{ TWO };               // OK: == ^^{ 2 }; the preprocessor has already run
constexpr seq g = ^^{ # };                 // error: # and ## cannot be tokens of a sequence
constexpr seq h = ^^{ ^^{ x } };           // OK: the inner literal is just tokens of the outer one
static_assert(^^{ a + b }.size() == 3);    // OK: a literal is a primary-expression
```

### 1.2 The type

`std::meta::token_sequence` is a built-in type, like `std::meta::info`: it is defined as `decltype(^^{})`
and exists without any header. A literal `^^{ ... }`, a macro call and the type itself never need
`#include <meta>`; the type's own operations (`+`, `==`, `empty`, `size`, `subseq`, `[]`, and the element type
`std::meta::token`) are built in too. Free functions such as `tokenize` or `is_well_formed` still come from
`<meta>`, as for `info`. User ruling 2026-12-09: "就像是info是内建类型你不include也能表示至少是可达的，这个也应该这样，定义应该是decltype (^^{})".

Two library entities are implicitly declared in every translation unit, like the global `operator new`: both
overloads of `std::meta::queue_injection` (2.1, 2.2) and the library macro `std::meta::macro` (3.2). They
need no header; `<meta>` declares the same entities again. They remain an ordinary function and macro: they can
be named qualified and overloaded as before. Every other `std::meta` function still needs `<meta>`. So
`consteval { }`, injection, macro declarations, macro calls and `@std::meta::macro` work without any header.
User ruling 2026-12-09: "可以那么规定".

```cpp
// no #include, no import
consteval { std::meta::queue_injection(^^{ int a = 1; }); }       // OK
@std::meta::macro
consteval std::meta::token_sequence twice(std::meta::token_sequence, std::meta::token_sequence args) {
  return ^^{ (\(args)) * 2 };
}
int b = twice!(a);                                                // OK: 2
```

```cpp
// no #include, no import
consteval auto make() { return ^^{ int x = 1; }; }          // OK
using seq2 = decltype(^^{});                                 // OK: the same type as std::meta::token_sequence
static_assert(make().size() == 5);                           // OK: a member of the built-in type
```

```cpp
consteval seq g1() { return ^^{ a }; }             // OK
consteval seq g2(seq p) { return p + ^^{ z }; }    // OK: + concatenates; values, every copy independent
struct H { static constexpr seq m = ^^{ q }; };    // OK
int main() { auto t = ^^{ a }; }                   // error: consteval-only type, like std::meta::info
constexpr seq f() { return ^^{ a }; }              // OK: becomes consteval (6a)

static_assert(^^{ a  +  b } == ^^{ a + /*c*/ b }); // OK: equality ignores whitespace, comments, locations
static_assert(^^{ a => b } == ^^{ a = > b });      // OK: and jointness (1.5) (user, 2026-12-14: "干脆那个是否连接
                                                   //   不考虑了"); compare `is_joint` where it matters
static_assert(^^{ a + b } != ^^{ a + c });         // OK
static_assert(seq{}.empty() && ^^{ }.size() == 0); // OK
static_assert(^^{ a b c }.subseq(1, 1) == ^^{ b });// OK
constexpr auto t = ^^{ a }[5];                     // error: out of range throws std::meta::exception
```

### 1.3 Interpolation

`\(e)` inserts `e` into the literal. `e` must be a token sequence, a single token, or a reflection.

```cpp
consteval seq wrap(seq body) { return ^^{ { \(body) } }; }
static_assert(wrap(^^{ f(); }) == ^^{ { f(); } });           // OK: a sequence is inserted token by token

constexpr int n = 42;
constexpr seq v1 = ^^{ \(n) };                               // error: a value is not tokens
constexpr seq v2 = ^^{ \(reflect_constant(n)) };             // OK: one token standing for the constant 42
constexpr seq v3 = ^^{ \("text") };                          // error: a string is a value; use str_lit
constexpr seq v4 = ^^{ \(str_lit("text")) };                 // OK: == ^^{ "text" }
constexpr seq v5 = ^^{ \(str_lit(L"wide")) };                // OK: == ^^{ L"wide" } (also u"", U"")
constexpr seq v6 = ^^{ \(id("get_", "x", 1)) };              // OK: == ^^{ get_x1 }, one identifier
constexpr seq v7 = ^^{ \(id("1x")) };                        // error: not a valid identifier
constexpr seq v8 = ^^{ \(tokenize("a + ", 3, "ull")) };      // OK: == ^^{ a + 3ull }; text is lexed once
constexpr seq v9 = ^^{ \(a, b) };                            // error: one expression; parenthesize a comma
constexpr seq v10 = tokenize("f(", ^^n, ") + 1");             // OK: == ^^{ f(\(^^n)) + 1 }
```

A piece of `tokenize` may also be a reflection (user, 2026-12-08: "我认为可以支持这个"): it becomes one token, the
same token `\(r)` inserts. The strings around it are still lexed once, and the reflection's token stands between
their tokens; it does not join them. The same holds for `std::meta::native::tokenize` with a `native::info`
(4.4), which is how native code, having no literal, makes such a token.

An optional first argument of type `std::meta::text_origin` (also `std::meta::native::text_origin`, 4.4) says
where the text comes from, so errors in code made of these tokens point at the generator's input (user, 2026-12-15:
"native 提的 text_origin 方案可以做", from a usability study whose schema errors showed `<tokenize>:3:16`):

```cpp
struct text_origin { std::string_view file; unsigned line = 1; unsigned column = 1; };

consteval { queue_injection(tokenize(text_origin{"schema.json", 12, 5}, "struct ", name, " {\n  intt id;\n};")); }
// error: unknown type name 'intt', reported at schema.json:13:3, with a note "in tokens made by tokenize here"
```

- The text starts at `file:line:column`; after each newline in the text, positions go on at the next line, column 1
  (as a `#line` directive does). Diagnostics on these tokens, `error_at` included, use these positions, with one
  note pointing at the `tokenize` call. A reflection piece has no position of its own; it takes the position where
  it stands.
- The file need not exist. If the compiler can open it, the diagnostic shows its line and the caret, as for any
  file. Naming the file does not make it a dependency: `depends_on` (4.4) records one.
- Without the argument, positions are as before (`<tokenize>:line:column`).

A reflection becomes one token that means what `[: r :]` means at that place (no name lookup, no access check). Unlike a written splice, it needs no parentheses as a template argument: its kind is known when it is
inserted, so `A<\(reflect_constant(3))>` is `A<3>` and `A<\(^^int)>` is `A<int>` (decided by main 2026-12-15, from
the JNI usability study; P2996's parentheses rule exists only because a written splice's kind is not known yet):

```cpp
namespace ns { int v = 3; int fn(int x) { return x; } template <class T> struct Box { T t; }; }
struct S { int m; };
consteval { queue_injection(^^{
  \(^^int) a1 = 1;              // OK: typename [: ^^int :] a1 = 1;
  int a2 = \(^^ns::v);          // OK: 3
  int a3 = \(^^ns::fn)(2);      // OK: 2
  \(^^ns::Box)<int> a4{4};      // OK
  int a5 = \(^^ns)::v;          // OK
  int a6 = S{6}.\(^^S::m);      // OK
  int \(^^ns::v) = 0;           // error: a reflection is never the name being declared; use id(...)
}); }
```

Packs. If `T` is a template parameter pack, `^^T` is an expression that contains an unexpanded pack; expanding
it (`^^T...`) gives one element per element of `T`, each being `^^` applied to that element: `^^T0, ^^T1, ...`.
This is ordinary C++ pack expansion ([temp.variadic]) and works wherever a pack expansion is allowed:

```cpp
template <class... T> constexpr std::array<info, sizeof...(T)> types = { ^^T... };
static_assert(types<int, long>[0] == (^^int) && types<int, long>[1] == ^^long);   // OK (`^^int &&` alone would read as the type int&&)
template <class... T> constexpr info r = ^^T;        // error: unexpanded pack
```

The inside of `\( )` is one more place where a pack expansion may stand (P4380R1): `\(e...)` interpolates every
element, with a comma token between them; `\(e...; sep)` puts `sep` between them instead.

```cpp
template <class... T> consteval seq list() { return ^^{ f(\(^^T...)) }; }
static_assert(list<int, long>() == ^^{ f(\(^^int), \(^^long)) });      // OK: comma-separated
template <class... T> consteval seq plus() { return ^^{ \(^^T...; ^^{ + }) }; }
static_assert(plus<int, long>() == ^^{ \(^^int) + \(^^long) });        // OK: explicit separator
static_assert(list<>() == ^^{ f() });                                  // OK: empty pack inserts nothing
```

When the operand is looked up and evaluated:

```cpp
consteval seq mk(int i) { return ^^{ x \(id("_", i)) }; }   // `id` and `i` are looked up here, like any expression
static_assert(mk(3) == ^^{ x _3 });       // OK: evaluated at each call; two tokens (nothing is pasted to x)
static_assert(mk(4) == ^^{ x _4 });       // OK
consteval seq mk2(int i) { return ^^{ \(id("x_", i)) }; }
static_assert(mk2(3) == ^^{ x_3 });       // OK: one identifier is built with id

template <class T> consteval seq tt() { return ^^{ T \(^^T) }; }
static_assert(tt<int>() == ^^{ T \(^^int) });   // OK: only operands are substituted; the plain token T stays T
```

### 1.3a Nested literals: `\^( )`

A literal inside a literal is only tokens until those tokens are parsed. `\(e)` belongs to the nearest
enclosing literal. `\^(e)` belongs to the literal one level further out, `\^^(e)` two levels further out.

```cpp
// make_maker builds the tokens of ANOTHER consteval function, which contains its own literal.
consteval seq make_maker(seq field) {
  return ^^{
    consteval seq getter(seq name) {
      return ^^{ int \(name)() { return \^(field); } };
    }           //    ^^^^^^^ filled in LATER, when getter runs      ^^^^^^^^^ filled in NOW, by make_maker
  };
}
static_assert(make_maker(^^{ m_x }) ==
  ^^{ consteval seq getter(seq name) { return ^^{ int \(name)() { return m_x; } }; } });   // OK

consteval seq three(seq v) { return ^^{ ^^{ ^^{ \(a) \^(b) \^^(v) } } }; }
static_assert(three(^^{ V }) == ^^{ ^^{ ^^{ \(a) \^(b) V } } });   // OK: only this level's operand is filled in;
                                                                   //   the others stay, levels unchanged
constexpr seq bad = ^^{ \^(x) };          // error: there is no literal one level out
                                          //   (the message says how many levels are needed and how many exist)
```

Levels are counted where the tokens are finally parsed, not where they were written.

### 1.4 Names inside a sequence

```cpp
int x = 1;
constexpr seq use_x = ^^{ x };             // x is NOT looked up here: a plain name is only a token

namespace other {
  int x = 2;
  int y = (consteval { queue_injection(use_x); });      // 2: the name is looked up where the tokens are read
}

constexpr seq use_gx = ^^{ \(^^::x) };     // a reflection, not a name
namespace other {
  int z = (consteval { queue_injection(use_gx); });     // 1: a reflection keeps its entity
}
```

There is no hygiene beyond this: every plain name means whatever it means where the tokens end up.

### 1.5 Helpers

```cpp
static_assert(source_text_of(^^{ a  +  b }) == "a  +  b");    // OK: as written, for one stretch of source
constexpr auto bad = source_text_of(^^{ a } + ^^{ b });       // error (exception): an assembled sequence
static_assert(display_string_of(^^{ a + b }).size() > 0);     // OK: for people; spacing not specified
// std::meta::stringize does not exist.
```

Splitting a sequence at commas is library code, in gtl: `gtl::split_commas` (17; user, 2026-12-13: "splite comma什么的，是不是可能适合放在gtl里面"; replaces `std::meta::split_commas`).

**`is_joint(tok)`** (user, 2026-12-08: "我认为可以"): true when the token is directly followed by the next token
of its sequence, with no whitespace or comment between them. Tokens are still lexed by maximal munch, so
`^^{ a >> b }` has one `>>` token and `^^{ a > > b }` two `>` tokens, and the two sequences stay unequal;
`is_joint` is what tells tokens that form a longer operator only for a library apart: `=>` is the two tokens `=`
and `>`, joint, and `= >` the same two tokens, not joint (17.1 builds such operators on it). For tokens from source it follows the
source; for `tokenize` it follows the string; where two sequences are joined with `+`, or around a token from
interpolation, it is false. It exists in `std::meta::native` too (4.4).

```cpp
static_assert(^^{ a >> b }.size() == 3 && ^^{ a > > b }.size() == 4);
static_assert(is_joint(^^{ x>y }[0]) && !is_joint(^^{ x > y }[0]));
static_assert(!is_joint((^^{ > } + ^^{ > })[0]));
```

**Diagnostics at tokens** (written down by main, 2026-12-13, as the fork has them):

```cpp
namespace std::meta {
  consteval void error_at(token t, string_view message);              // at t, where it was written
  consteval void error_at(const token_sequence& s, string_view message); // at the first token of s
  consteval void warning_at(token t, string_view message);            // and for a sequence; -Wmeta-diagnostics
  consteval void note_at(token t, string_view message);               // and for a sequence
  consteval void error_at(info r, string_view message);               // at the declaration r (4.4)
  consteval void note_at(info r, string_view message);                // a note at r, attached to the diagnostic
                                                                      //   reported before it (4.4)
}
```

A token of a `^^{ }` literal or of a macro argument is reported where it was written; any other at the
evaluation. `error_at` makes the program ill-formed and the evaluation goes on, so several errors can be
reported; it is reported only by a constant evaluation whose diagnostics are reported.

### 1.6 Token reflections (`-ftoken-reflections`)

```cpp
int compute(int x, int y = 10) { int r = x * y; return r + 1; }
static_assert(default_argument_of(parameters_of(^^compute)[1]) == ^^{ 10 });          // OK
constexpr auto e0 = default_argument_of(parameters_of(^^compute)[0]);                 // error (exception): none
static_assert(body_tokens_of(function_body_of(^^compute)) == ^^{ { int r = x * y; return r + 1; } }); // braces included
struct D { int a = 5; D() : a(1) { } void h(); void g() = delete; };
static_assert(default_initializer_of(^^D::a) == ^^{ 5 });                             // OK
constexpr auto e1 = function_body_of(^^D::h);        // error (exception): no definition visible
constexpr auto e2 = function_body_of(^^D::g);        // error (exception): deleted

struct E {
  int f() { return 1; }
  consteval { auto b = function_body_of(^^E::f); }   // OK: visible as soon as the member has been written,
  consteval { auto c = function_body_of(^^E::g); }   //   also before the class is complete
  int g() { return 2; }                              // error on the line above: g is not declared yet, so ^^E::g names nothing
};

template <class T> T twice(T t) { return t + t; }
static_assert(body_tokens_of(function_body_of(^^twice<int>)) == ^^{ { return t + t; } });  // OK: the pattern as written
```

Constructor initializers:

```cpp
struct Base { Base(int); };
struct W : Base {
  int a; int b;
  W(int x) : Base(x), a(x + 1), b{2} { run(); }
};
constexpr info ctor = /* the reflection of W::W(int) */;
constexpr info body = function_body_of(ctor);
consteval {
  auto inits = member_initializers_of(body);    // a std::vector: one entry per initializer after the colon, in order
  // inits.size() == 3
  // inits[0] is { ^^Base, ^^{ (x) } }           Base(x)
  // inits[1] is { ^^W::a, ^^{ (x + 1) } }       a(x + 1)
  // inits[2] is { ^^W::b, ^^{ {2} } }           b{2}: the brackets are included
}
static_assert(body_tokens_of(body) == ^^{ { run(); } });                       // the braces part only
static_assert(member_initializers_of(function_body_of(^^compute)).empty());    // OK: not a constructor
```

Not available: tokens of requires-clauses and noexcept-specifiers; reflecting template parameters; members of
uninstantiated templates.

## 2. Injection

### 2.1 `consteval { }` and `queue_injection(tokens)`

A consteval block runs when the parser reaches it. `queue_injection` only records tokens. When the block has
finished, the recorded tokens are put into the source at the position of the block, in the order of the calls,
and the parser continues from them as if they had been written there.

```cpp
consteval {
  queue_injection(^^{ constexpr int first = 1; });
  queue_injection(^^{ constexpr int second = first + 1; });
}
// is the same as writing:
//   constexpr int first = 1;
//   constexpr int second = first + 1;
static_assert(second == 2);          // OK
```

Nothing is injected while the block is still running:

```cpp
consteval {
  queue_injection(^^{ constexpr int q = 1; });
  constexpr int r = q;               // error: q does not exist yet
}
```

The tokens go where the block stands, whatever kind of place that is:

```cpp
struct P {
  consteval { queue_injection(^^{ int a; }); }     // a member of P
  int b;                                           // members in order: a, b
};

int g() {
  int r = 1;
  consteval { queue_injection(^^{ r = 7; }); }     // a statement of g
  return r;                                        // returns 7
}
```

A block that is a substatement (of `if`, `else`, a loop) is, together with what it injects in place, that
substatement, as one compound statement; the injected statements are conditional like the block. Directly in a
compound statement the injected statements follow the block in it, so their names are visible after it (decided by
main, 2026-12-16):

```cpp
int evens() {
  int n = 0;
  for (int i = 0; i < 4; ++i) {
    if (i % 2) consteval { queue_injection(^^{ continue; }); }   // { continue; } is the if's substatement
    ++n;                                                         // runs for i = 0 and 2
  }
  return n;                                                      // 2
}
int h() {
  consteval { queue_injection(^^{ int k = 3; }); }
  return k;                                                      // 3: k follows the block in h's body
}
```

Because the tokens are simply put into the source, they need not be complete; what follows the block continues
them:

```cpp
consteval { queue_injection(^^{ int oops }); }     // error: `int oops` is followed by nothing: a ; is missing
consteval { queue_injection(^^{ int fine }); };    // OK: the same as `int fine ;`
```

This holds in a template too: a block there runs where it is written, and the code after it is read after it (3a.3).

Who may call it: only code that runs as part of a consteval block (the block itself, or functions it calls).
(In a decorator the call has another meaning: sections 9.1 and 9.2.)

```cpp
consteval void helper() { queue_injection(^^{ int from_helper; }); }
consteval { helper(); }                            // OK
constexpr int bad = (helper(), 0);                 // error: no consteval block is being evaluated
```

Errors:

```cpp
consteval { throw 1; }                             // error: an exception escapes the consteval block
consteval {
  try { throw 1; } catch (int) { }                 // OK: caught inside the block
  queue_injection(^^{ int still_injected; });
}
consteval { queue_injection(^^{ int x = "no"; }); }   // error, reported at the block (0.3a: where the tokens are),
                                                      //   with a note pointing at "no" inside the literal
```

An escaping `std::meta::exception` is reported at its `where()`, the location the thrower gave (by default where it
was constructed), with its `what()` as the message; when its `from()` names an entity, a note points at that
entity. The notes of the evaluation's call stack leave out frames in system headers (`<meta>`, gtl), so a failing
query shows the user's call, not the library's internal helpers (decided by main 2026-12-15, from a usability study
whose `where()` was ignored in favour of `from()`, and whose notes showed `__throw_meta_exception` and `__trait`):

```cpp
consteval void check(info m) {
  if (!is_public(m)) throw std::meta::exception(u8"must be public", m, source_location_of(m));
}
struct S { int a; private: int b; };
consteval { check(nonstatic_data_members_of(^^S, access_context::unchecked())[1]); }
// error: must be public, reported at `int b;` (its where()); `^^S::b` itself would be an access error here
```

When `where()` is inside a system header (a library's throw that kept the default), the error is at `from()` if that
is in user code, else at the user's call that reached the library; the `from()` note is left out when it is at the
same place as the error (decided by main 2026-12-15, with clang-fe-2).

An exception that escapes a macro's implementation with the default `where()` is reported at the macro call, the place of the user's mistake, with a note at the `throw`; a `where()` the thrower gave is used as given (decided by main, 2026-12-20: the default would put the error inside the implementation, which the macro's user did not write).

A consteval block inside injected tokens is an ordinary consteval block: it runs when the parser reaches it.

### 2.2 `queue_injection(namespace, tokens)`

The tokens are parsed as declarations in the given namespace instead of at the block. They must be complete
declarations, and names in them are looked up from that namespace. From a block that runs at an instantiation
(2.4) that means what was visible there at the template's definition, plus argument-dependent lookup at the
point of instantiation, as for all names in a template (3a.1).

```cpp
namespace A { }

struct Host {
  static constexpr int hm = 1;

  consteval { queue_injection(^^A, ^^{ struct Made { int v = 1; }; }); }
  A::Made made;                                    // OK: A::Made exists and is complete here

  consteval { queue_injection(^^A, ^^{ int k = hm; }); }   // error: hm is not visible from namespace A
};
```

Any namespace may be the target: the current one, an enclosing one, an unrelated one, the global namespace
(`^^::`), `std`, or a namespace alias. The first argument must be a namespace or a class:

```cpp
consteval { queue_injection(^^int, ^^{ int x; }); }          // error: int is neither a namespace nor a class
struct Done { };
consteval { queue_injection(^^Done, ^^{ void more(); }); }   // OK: Done gets a member function (15.1)
consteval { queue_injection(^^Done, ^^{ int x; }); }         // error: Done is complete; no data member (15.1)
```

A class may be the target from anywhere. 15.1 says what a complete class may still get, and where the members
land in a class that is still being defined.

Calls of both forms in one block take effect in the order of the calls.

### 2.3 A block inside a class

While a class is being defined, a block in its body may inject any kind of member.

```cpp
struct C {
  T early;                             // error: T is injected further down; a member declaration only sees
                                       //   what comes before it (the ordinary C++ rule)
  int body() { return f() + T{}; }     // OK: function bodies are parsed when the class is complete

  consteval { queue_injection(^^{ using T = int;  int f() { return 1; }  int data;  virtual void v(); }); }

  T late;                              // OK
};
```

Access is the access in effect where the block stands, as for written members:

```cpp
class K {
  consteval { queue_injection(^^{ int a; }); }                  // a is private (class default)
public:
  consteval { queue_injection(^^{ int b; }); }                  // b is public
  consteval { queue_injection(^^{ private: int c; }); }         // c is private
  int after;                                                    // after is private too: the `private:` from the
};                                                              //   injected tokens stays in effect. The user's
                                                                //   responsibility.
```

`std::meta::current_access()` tells which access is in effect where the block stands, so that injected tokens
can change it and put it back:

```cpp
class K2 {
public:
  consteval {
    auto saved = current_access();                   // access_kind::public_
    queue_injection(^^{ private: int hidden; \(access_specifier(saved)) });
  }                                                  // injected:  private: int hidden; public:
  int shown;                                         // public, as written
};

consteval { auto a = current_access(); }             // error (exception): not in a class body
```

`access_specifier(kind)` gives the tokens `public:`, `protected:` or `private:`.

Injected code is checked like written code: an injected member function may use the private members of its
class; tokens injected into a namespace from a class body may not.

### 2.4 A block inside a template

Blocks in templates are described with macro calls in chapter 3a: 3a.1 for what holds in both modes (names,
dependent bases, injecting into a namespace, specializations), 3a.3 for when a plain block runs and what the code
after it sees, 3a.4 for `(consteval { })`.

### 2.5 What injected tokens may not do

**The bracket rule** (the same for tokens from consteval blocks and from macros). Take any pair of brackets
written in the source: `( )`, `[ ]` or `{ }`. The closing bracket that matches the opening one must be the same
whether the tokens introduced between them by consteval blocks and macros are counted or left out. Otherwise
the program is ill-formed (no diagnostic required; a compiler reports the cases it detects).

Put differently: a bracket introduced by a block or a macro may only pair with another introduced bracket
inside the same source brackets. It may never pair with a bracket written in the source. So introduced tokens
cannot change where a function, class, namespace, block or parenthesised expression ends.

```cpp
void ok() {
  consteval { queue_injection(tokenize("{")); }    // opens a block
  int z = 0;
  consteval { queue_injection(tokenize("}")); }    // closes it: the two introduced braces pair with each other
}                                                  // OK: ok() still ends here, as written

void bad1() {
  consteval { queue_injection(tokenize("}")); }    // ill-formed: this } pairs with the { of bad1,
}                                                  //   so bad1 would end before the } written here

void bad2() {
  consteval { queue_injection(tokenize("{")); }    // ill-formed: the next } in the source closes the
  }                                                //   introduced {, and bad2 would end one } later
}
```

(A literal `^^{ }` cannot hold an unpaired brace; `tokenize` can produce one.)

They may not contain module or import declarations:

```cpp
consteval { queue_injection(^^{ import std; }); }      // error
consteval { queue_injection(^^{ export int api(); }); }   // OK in a module interface unit: api is exported
```

Injected declarations are ordinary declarations: the one-definition rule applies as to written code. Injection
nested more than 256 levels deep (a block in injected tokens that injects a block ...) is an error.

### 2.6 `(consteval { })`: a block anywhere

A consteval block in round brackets may stand at any place in the program, also in the middle of a declaration
or an expression. It runs when the compiler reaches it. Then the whole construct, brackets included, is
replaced by the tokens it queued, and reading goes on from the first of them.

A `(` followed directly by `consteval {` always opens the construct, also where the `(` would otherwise be the
bracket of a call, a cast or a declarator. So `f(consteval { queue_injection(^^{ 1 }); })` reads as `f 1`, an
error; to pass the result as an argument, write `f((consteval { queue_injection(^^{ 1 }); }))`, which reads as
`f(1)` (user, 2026-12-14: "按照a。因为consteval块不是表达式，放在函数里面不是合理的", review item [3.6]).

```cpp
int x = 1 + (consteval { queue_injection(^^{ 2 * 3 }); });
// the compiler reads this as:
int x = 1 + 2 * 3;

(consteval { queue_injection(^^{ unsigned }); }) long y;      // reads as:  unsigned long y;
```

The round brackets only mark the construct; they are not an expression. The bracket rule of section 2.5 applies.
A block that queues nothing is replaced by nothing.

**In a template**: 3a.4.

`std::meta::immediate_injection` is not part of the design.

**Source location.** Tokens a block inserts are where the block is: 0.3a.

### 2.7 `is_well_formed(tokens)`: would the injection still be well-formed

```cpp
namespace std::meta {
  consteval bool is_well_formed(token_sequence tokens);    // from <meta>
}
```

User ruling 2026-12-09: "能不能做到这个is well formed不用检查任何，不用指定任何东西。实例化内部错误可以和requires相同。is
well formed可以在consteval内部使用，返回false当且仅当在这个consteval结束后插入这个是否最后一个token插入后还是良构的。就是其可以是一部分，不需要指明种类。"

In short:

- It takes only the tokens: no kind of construct, no place.
- It answers whether `queue_injection(tokens)`, called at this point instead, would still leave the program
  well-formed up to and including the last of these tokens.
- The tokens may be a part of a construct, as injected tokens may be (2.1): what the source after the block would
  add is not looked at.
- It changes nothing, except the template instantiations it causes, as a `requires` expression.

**Where.** It may be called where `queue_injection(tokens)` may be called (2.1), except in a decorator or a hook (9.1, 9.2): there it is an error, and so is `try_queue_injection` (2.8): their `queue_injection` puts tokens at a
place that does not exist yet (9.2), so there is nothing to check against (user, 2026-12-14: "我认为可以直接禁止",
review item [3.7]; the user considers `is_well_formed` a subject for later discussion). Elsewhere the tokens are
checked at the place where `queue_injection(tokens)` called at this point would put them, after the
tokens this evaluation has queued so far, in the order of the calls (2.1, 2.2). The source after the block is not
part of the check.
In a block used as an expression (`(consteval { ... })`, 2.6) that place is the expression the block becomes, so
`is_well_formed(^^{ 3 + 4 })` is `true` there and `is_well_formed(^^{ int y; })` is `false`, in both modes and in
templates too (decided by main 2026-12-16, from clang-fe-2's MACRO-8 work).

**The result.** `false` if and only if the program, with the tokens put there, has an error at or before the
last of the tokens: one that no tokens after the last one could remove. Errors that what follows could still avoid
are not counted: a declaration that has no `;` yet, a class that is not closed yet, an unqualified name that is
not declared but may still become a function call found by argument-dependent lookup. An error is any rule that
needs a diagnostic: syntax, name lookup, types, constraints, redefinition, access, an exception that escapes a
constant evaluation, an error from a nested consteval block. Warnings and `[[deprecated]]` are not errors; rules
that need no diagnostic are not checked.

**Side effects.** None remain inside the compiler. The names the tokens declare do not exist afterwards; a
consteval block in the tokens runs; what it queues is read as part of the check, so the answer is `false` when those tokens are not well-formed where they would go, and then it is dropped (decided by main, 2026-12-20); a macro call in the tokens is expanded. Everything
else the check does in the compiler is undone too: `at_runtime` entries, `depends_on` records, hooks attached with
`queue_meta_function`, and `__COUNTER__`, which has its old value again. An `error_at` called during the check makes
the result `false`, and its diagnostic is not shown. What native code called during the check does outside the
compiler (a file written) cannot be undone and stays; do not rely on it (user, 2026-12-14: "可以按照你说的来",
review item [3.31]). Template instantiations and
implicit definitions that the check causes remain, as for a `requires` expression, and an error inside such an
instantiation is an error of the program, not `false`, as in a `requires` expression.

```cpp
using std::meta::is_well_formed;
consteval {
  bool a = is_well_formed(^^{ int n = 1 });              // true: a ; may follow
  bool b = is_well_formed(^^{ int n = 1; });             // true
  bool c = is_well_formed(^^{ });                        // true
  bool d = is_well_formed(^^{ 1 + 2 });                  // false: at namespace scope no declaration starts so
  bool e = is_well_formed(^^{ int n = ) });              // false
  bool f = is_well_formed(^^{ int n = "no"; });          // false: a const char * does not convert to int
  queue_injection(^^{ int m = 1; });
  bool g = is_well_formed(^^{ int m = 2; });             // false: m is already queued in this block
  bool h = is_well_formed(^^{ struct S { int v; }; });   // true, and S does not exist afterwards
}
```

The kind of construct is chosen by the tokens around the part being checked. A complete check of a value as a
constant ends with a `;`:

```cpp
consteval bool is_constant(std::meta::token_sequence value) {
  return is_well_formed(^^{ constexpr auto probe_ = ( \(value) ); });
}
consteval {
  bool x = is_constant(^^{ 0x0004 });                     // true
  bool y = is_constant(^^{ });                            // false: `( )` is no expression
  bool z = is_constant(^^{ glad_glClear });               // false: a variable read at run time
}
```

### 2.8 `try_queue_injection(items)`: queue the items that are well-formed

```cpp
namespace std::meta {
  consteval std::vector<bool> try_queue_injection(std::vector<token_sequence> items);    // from <meta>
}
```

User, 2026-12-10: "我认为可以有类似queue_injection_each这样的" and "这个依然值得做，做了看看有没有效果". The
items are taken in order. Each one is checked as `is_well_formed` (2.7) checks it, with the tokens queued so far
and the items accepted before it in this call in front of it; if it is well-formed it is queued
(`queue_injection`, 2.1) and the result has `true` for it, otherwise it is dropped and the result has `false`.
`try_queue_injection({a, b})` means the same as

```cpp
bool ra = is_well_formed(a); if (ra) queue_injection(a);
bool rb = is_well_formed(b); if (rb) queue_injection(b);
```

It is not an immediate injection (2.6): nothing enters the program before the block has finished, and then
everything queued enters in the order of the calls. It may be called where `queue_injection` may be called.
It exists for speed: one call checks a whole batch in one pass, instead of one check per item that reads again
everything queued before it.

An item that needs an earlier item that was dropped is dropped too; to retry, a library calls it again with the
dropped items, which are then checked after everything accepted so far.

### 2.9 The tokens after a block or a macro call: `current_input`

User, 2026-12-10: "我认为peek不难做，直接让编译器返回这个consteval块之后的下一个token" ... "你认为API应该怎么设计？"
— on the main session's draft: "我认为可以".

```cpp
namespace std::meta {
  consteval info current_input();                 // the place right after this block or macro call
  consteval token token_at(info place);           // the token there; at the end, an empty token (is_empty())
  consteval info next_input(info place);          // the place after that token
  consteval info skip_group(info place);          // at an opening bracket: the place after its closing one
  consteval token_sequence tokens_between(info from, info to);   // the tokens of [from, to)
  consteval void queue_resume_at(info place);     // the compiler skips [current_input(), place)
}
```

In short:

- `current_input()` is the place right after the consteval block being evaluated, or, in a macro's
  implementation, right after the macro call (the receiver, `!` and the brackets of the call included). A place
  is an `info`, usable only in constant evaluation.
- The tokens are those the compiler would read next: preprocessed (preprocessor macros expanded, `#if` done),
  and including tokens already queued for insertion by earlier constructs that are not read yet; what the running
  block itself has queued is inserted when it ends and is not among them (decided by main 2026-12-14, as the fork
  does). Macro calls (`x!(a)`) are not
  expanded: they are the tokens `x`, `!`, `(`, `a`, `)`.
- The end is the closing bracket of the brackets around the call, whether written in the source or inserted by
  an expansion, since inserted tokens are read as if written there (0.1; decided by main 2026-12-13, as the fork
  does) (at namespace scope, the end of the file): `token_at` gives an empty token there and nothing past it can be read.
- `queue_resume_at(p)` is queued like `queue_injection` (2.1): when the block's tokens are inserted, the
  tokens from `current_input()` up to `p` are removed: they are not parsed. Their preprocessing was done when they
  were read ahead and stays (0.1): a `#define` among them is in effect. `p` must not be before
  `current_input()`, and the removed tokens must have paired brackets (the bracket rule, 2.5, still holds).
  Tokens the code wants to keep it inserts itself. Called more than once, the last call counts.
- Places only go forward: what the compiler has read cannot be read again.
- In the implementation of an operator macro (3.4a), `current_input()` is at the end and `queue_resume_at` may
  only be given that place: it is one expression and does not take what follows (in both versions: decided by main 2026-12-16, from the front-end review).
- In a template, a block reads what follows it, as elsewhere (3a.3).
- In a part that is read when the class is complete (a member function body, a default argument, a default
  member initializer; 0.1), only the tokens of the part and the token that ends it (`;`, `,` or the closing `}` of
  a body) can be read; after a last default argument the end is the closing `)`, where `token_at` gives the
  empty token (decided by main 2026-12-16, from the front-end review). Reading or skipping past that is ill-formed, no diagnostic required: such a part is not
  part of the class definition's order, and the members after it were read already (user, 2026-12-14: "我认为干脆
  不能看和跳过，因为函数体不应该算类定义的一部分 ... 我认为应该是非良构无需诊断的", review item [4.5]). In
  `struct S { const char *a = peek!(); int b; };` the `;` can be read, `int` cannot; the fork reports an error.

```cpp
consteval seq peek_impl(seq, seq) {
  auto t = std::meta::token_at(std::meta::current_input());
  return t.is_empty() ? ^^{ "end" } : ^^{ "more" };
}
consteval peek!(...) = peek_impl;

struct S { const char *a = peek!(); };    // "more": the next token is `;`

// A macro that takes the block after its call:
consteval seq locked_impl(seq, seq mtx) {
  auto p = std::meta::current_input();
  if (!std::meta::token_at(p).is("{")) throw std::meta::exception("locked!: a block must follow", ^^locked_impl);
  auto end = std::meta::skip_group(p);
  seq body = std::meta::tokens_between(p, end);      // `{ ... }`, the braces included
  std::meta::queue_resume_at(end);                   // the block is not read again after the expansion
  return ^^{ { std::lock_guard _g(\(mtx)); \(body) } };
}
```

## 3. Macros

In the examples of this chapter, a call written alone as a statement (`show!(1);`) stands in a function body,
unless the example shows it at namespace or class scope.

### 3.1 What a macro is

A macro declaration gives a name, a parameter list and an implementation:

```cpp
consteval seq twice_impl(seq receiver, seq args) {
  return ^^{ (\(args)) * 2 };
}

consteval twice!(...) = twice_impl;      // no return type, no body
```

The implementation is a consteval function that takes two token sequences and returns one. The parameter list
says which calls the declaration accepts (section 3.4); `...` alone accepts every call that has no receiver.

Calling the macro with `!` makes the compiler insert the tokens the implementation returns in place of the
call. Exactly: the call `r.m!(a)`, receiver included, means

```cpp
(consteval { queue_injection(impl(^^{ r }, ^^{ a })); })
```

(section 2.6), where `impl` is the implementation of the chosen declaration. At a position with a written type
(3.4), and for the receiver, the braces hold `\(t)` instead of the tokens as written, where `t` is the token
sequence of that argument after it was analyzed where it is written, its macro calls replaced by their
expansions (0.1): with `show!(int)`, `show!(id!(x))` means
`(consteval { queue_injection(show_int(^^{ }, ^^{ \(t) })); })`, `t` being the expansion of `id!(x)`. So:

```cpp
int x = twice!(3) + 1;
// means:
int x = (consteval { queue_injection(twice_impl(^^{ }, ^^{ 3 })); }) + 1;
// which the compiler reads as:
int x = (3) * 2 + 1;
```

The inserted tokens are read exactly as if they had been written there: names are looked up at the call, and
the tokens need not be complete on their own. This holds for every macro except an operator macro, which is an
expression instead (3.4a).

```cpp
consteval seq begin_decl_impl(seq, seq name) { return ^^{ int \(name) = }; }
consteval begin_decl!(...) = begin_decl_impl;

void f() {
  begin_decl!(k) 5;        // reads as:  int k = 5;
  k++;                     // OK: k was declared by the line above
}
```

If the inserted tokens contain macro calls, those are expanded in turn (at most 256 levels deep).

An implementation that calls `queue_injection` itself adds to the same block, so those tokens are inserted at
the call too. They come before the returned ones, because the implementation runs before its result is queued:

```cpp
consteval seq two_parts_impl(seq, seq) {
  queue_injection(^^{ 1 + });
  return ^^{ 2 };
}
consteval two_parts!(...) = two_parts_impl;

int y = two_parts!();    // reads as:  int y = 1 + 2;
```

The implementation runs once each time the call is read (0.1). A call in a template is read once, where the
template is defined; an operator expression with a dependent operand runs once for each instantiation (3a.5). `is_well_formed` (2.7) reads the tokens it checks, so calls in them run too.

A call may stand anywhere; the only requirement is that the inserted tokens make sense at that place.

Two places need a word (decided by main, 2026-12-20):

- After `class` or `typename` in a template parameter list a call gives the name of a type parameter, as
  [temp.param] prefers the type parameter: `template <class nm!(T)>`.
- A call where a mem-initializer begins, in a constructor defined in its class, runs when the member is first
  read, before the class is complete, because its tokens decide where the initializer list ends and the body
  begins. The tokens are read later, with the body, as the rest of the list is, so they may name a member
  declared further down. Calls inside the body run when the body is read.

```cpp
consteval init!(...) = init_impl;        // gives  later(7)
struct S {
  constexpr S() : init!() {}             // init! runs here; `later(7)` is read with the body
  int later;
};
static_assert(S{}.later == 7);
```

```cpp
consteval seq int_type_impl(seq, seq) { return ^^{ int }; }
consteval int_type!(...) = int_type_impl;
consteval seq field_impl(seq, seq name) { return ^^{ int \(name) = 0; }; }
consteval field!(...) = field_impl;

int_type!() v1 = 0;                  // as a type
std::vector<int_type!()> v2;         // as a template argument
struct T { field!(m) };              // as a member declaration
field!(g)                            // as a declaration at namespace scope
void f() { field!(k) k = twice!(k); }   // as a statement, and inside an expression
[[= twice!(1)]] int annotated;       // inside an annotation
```

The bracket rule of section 2.5 applies. Module and import declarations cannot come from a macro.

**Keywords as macro names** (user, 2026-12-15: "这两个我都非常支持", from a usability study that wanted `try!`). A macro
may be named by a keyword when the keyword followed by `!` `(` never begins standard code: `try!`, `if!`, `for!`,
`while!`, `switch!`, `catch!`, `class!`, `struct!`, `enum!`, `namespace!`, `template!`, `using!`, ... It may
not be named by a keyword after which an operand can stand, since `kw !(x)` already means something there:
`return`, `throw`, `co_return`, `co_yield`, `co_await`, `sizeof`, `alignof`, `new`, `delete`, `do`, `else`, `case`,
`requires`, nor by `operator`, `this` or an alternative token (`and`, `not`, ...) (decided by main 2026-12-15).
Such a macro is declared and called like any other; its implementation has an ordinary name.

```cpp
consteval try!(...) = try_impl;     // OK
auto v = try!(parse(s));            // the macro
consteval return!(...) = r_impl;    // error: `return !(x)` is a return statement
```

### 3.2 `@std::meta::macro`

`std::meta::macro` is a macro of the library, used after `@` (section 13.3). Written on a consteval function
that takes two token sequences and returns one, it declares the macro of the same name that accepts every
call and is implemented by that function:

```cpp
@std::meta::macro
consteval seq twice(seq receiver, seq args) { return ^^{ (\(args)) * 2 }; }

// the same as:
consteval seq twice(seq receiver, seq args) { return ^^{ (\(args)) * 2 }; }
consteval twice!(...) = twice;
```

Without it the function is only a function:

```cpp
consteval seq plain(seq, seq) { return ^^{ 0 }; }
int a = plain!(1);                   // error: there is no macro plain
```

Its argument says which call forms the macro has. (Being a macro, it reads `true`, `false` or nothing as
tokens and expands to a different metafunction for each.)

```cpp
@std::meta::macro          consteval seq a(seq, seq);   // a!(x) and r.a!(x)
@std::meta::macro(true)    consteval seq b(seq, seq);   // r.b!(x) only
@std::meta::macro(false)   consteval seq c(seq, seq);   // c!(x) only

// what they declare:
consteval c!(...) = c;
consteval b!(this ..., ...) = b;                       // a receiver taken as plain tokens
// and for a, both
```

It may be written on a static member function; the macro then belongs to the class and is named through it.
A non-static member function cannot be an implementation.

```cpp
struct M {
  @std::meta::macro static consteval seq m(seq, seq);
};
int b = M::m!(1);                    // OK
```

### 3.3 What the implementation receives

`args` is everything between the brackets of the call, not split at commas. At `...` positions it is exactly as
written: not parsed, not evaluated. At a position with a written type (3.4) the argument was analyzed where it
is written, and the macro calls in it are replaced by their expansions (0.1). Round, square and curly brackets are interchangeable.

```cpp
twice!(1 + 2)          // args = `1 + 2`
twice![1 + 2]          // the same
twice!{1 + 2}          // the same
show!(a, b; int c)     // with show!(...): args = `a, b; int c`   (it need not be C++; brackets inside must pair up)
```

`receiver` is the expression written before `.` or `->`, analyzed where it is written like an argument at a typed position (its macro calls replaced by their expansions, 0.1); it is empty when there is none.

```cpp
@std::meta::macro
consteval seq len(seq receiver, seq) { return ^^{ (\(receiver)).size() }; }

std::string s;
auto n1 = s.len!();              // receiver = `s`
auto n2 = make().name.len!();    // receiver = `make().name`
auto n3 = -s.len!();             // receiver = `s`      (the minus is not part of it)
auto n4 = p->len!();             // receiver = `p`      (-> is only spelling: the macro decides what to do)
auto n5 = len!();                // receiver is empty; this `len` then writes `().size()`, an error
```

A macro may be a template. Template arguments are deduced from the argument types as for a function template,
or written at the call; the implementation is named with them.

```cpp
template <class T> consteval seq first_impl(seq, seq a) { return ^^{ static_cast<\(^^T)>((\(a)).front()) }; }
template <class T> consteval first!(std::vector<T>) = first_impl<T>;

std::vector<int> v;
auto f1 = first!(v);                 // OK: T = int, deduced from v
auto f2 = first<int>!(v);            // OK: written

@std::meta::macro                    // before the template-head: it works on the template (12.1)
template <class T>
consteval seq size_of_type(seq, seq) { return ^^{ sizeof(\(^^T)) }; }
// declares:  template <class T> consteval size_of_type!(...) = size_of_type<T>;

auto s1 = size_of_type<long>!();     // OK
auto s2 = size_of_type!();           // error: nothing to deduce T from
```

A requires-clause may follow the template-head. A declaration whose constraint is not satisfied is not a
candidate; among candidates the more constrained one wins, as for function templates.

```cpp
template <class T> requires std::integral<T>
consteval half!(T) = half_int<T>;
template <class T>
consteval half!(T) = half_any<T>;

auto h1 = half!(8);                  // half_int<int>: both accept, the constrained one wins
auto h2 = half!(1.5);                // half_any<double>: the constraint of the first is not satisfied
```

A macro template may be specialized explicitly, written like an explicit specialization of a function template
(the arguments may be left out where they can be deduced). It cannot be partially specialized.

```cpp
template <> consteval first<bool>!(std::vector<bool>) = first_bool;     // OK: used for first!(vb), T = bool
template <> consteval first!(std::vector<char>) = first_char;         // OK: T = char, deduced
template <class T> consteval first<T*>!(std::vector<T*>) = first_ptr<T>;   // error: a partial specialization
```

A macro declaration is reflected only through `members_of` (5.4a), and cannot be named by `^^name!` or by a splice.

### 3.3a The place of the expansion, and types not deduced yet

**The place.** A macro's implementation is a consteval function called at the expansion. A default argument
`access_context ctx = access_context::current()` is evaluated there, so `ctx.scope()` is the function (or
class, namespace) the macro is expanded in. `access_context::current()` written in the implementation's body is
the implementation itself.

```cpp
consteval token_sequence ret_impl(token_sequence, token_sequence args,
                                  access_context ctx = access_context::current()) {
  info f = ctx.scope();                        // the function the macro is expanded in
  ...
}
consteval ret!(auto... args) = ret_impl;
```

**Placeholder types** (user, 2026-12-08: "可以", on: `auto` is a type; once deduced, the deduced type is
returned). `auto` and `decltype(auto)` are types, placeholder types. `auto&`, `const auto&`, `auto&&`, `auto*`
are the usual compound types over them, and the type functions of `std::meta` take them apart as for any type.

- `is_placeholder(t)`: `t` is a placeholder type, ignoring cv (`auto`, `const auto`, `decltype(auto)`,
  `std::integral auto`); `auto&` and `auto*` are not (they are a reference and a pointer: take them apart
  first, with `remove_cvref`, `remove_pointer`).
- `is_decltype_auto(t)`: `t` is `decltype(auto)`.
- Operations that need a concrete type throw for a placeholder type: `size_of`, `alignment_of`, members, and
  the traits that ask about the type itself (trivially copyable, constructible, assignable, convertible, base
  of, aggregate, structural, ...). Type categories, cv, `is_same_type` still answer; `is_complete_type` is false.
- A class template argument deduction placeholder not deduced yet is a placeholder type too.
- A constrained placeholder (`std::integral auto`) is a placeholder type different from `auto`; its constraint
  cannot be queried: reflecting concepts and constraints is out of scope here and needs a discussion of its own
  (user, 2026-12-12).

**Not deduced yet.** Where a declared type contains a placeholder that is not deduced yet, `type_of` and
`return_type_of` give the type as declared, with the placeholder, instead of throwing. Once it is deduced (for a
function, at its first `return`), they give the deduced type. This holds for functions and variables alike.

```cpp
auto&& f1() { return ret!(x); }                  // return_type_of(f) == auto&&; type_of(f): auto&&()
decltype(auto) f2() { return ret!(x); }          // is_decltype_auto(return_type_of(f))
auto f3(bool b) { if (b) return 1L; return ret!(x); }   // long: deduced at the first return
auto f4() -> long { return ret!(x); }            // long
auto v = make!();                                // in the initializer: type_of(^^v) == auto
```

These functions exist in `std::meta::native` too (4.4).

### 3.4 Parameters: which declaration is chosen

Declarations of one name overload each other. Parameters say for which argument types a declaration is meant:

```cpp
consteval seq show_int(seq, seq a)    { return ^^{ print_int(\(a)) }; }
consteval seq show_double(seq, seq a) { return ^^{ print_double(\(a)) }; }

consteval show!(int)    = show_int;
consteval show!(double) = show_double;

show!(1);        // show_int;    reads as  print_int(1)
show!(1.5);      // show_double; reads as  print_double(1.5)
show!("text");   // error: no show! accepts a string
```

The arguments at positions with a written type are analyzed as expressions where they are written, as the arguments of a function call are: a comma inside an argument, such as one in a template argument list (`show!(std::pair<int, int>{})`), does not separate arguments (decided by main 2026-12-13, matching the implementation). The macro calls in them run there (0.1). Nothing is converted, and nothing runs at run time first; the
implementation receives the tokens of the argument, with those macro calls replaced by their expansions.

```cpp
consteval pass!(long) = show_int;
pass!(1);        // OK: int -> long is accepted for choosing; no conversion is written: the tokens `1` go back
```

A first parameter marked `this` declares the receiver form, callable only as `obj.name!(...)`:

```cpp
struct Ann { int v; };
consteval seq ann_value(seq r, seq) { return ^^{ (\(r)).v }; }
consteval value!(this const Ann& self) = ann_value;

Ann an{3};
int x1 = an.value!();    // OK: reads as (an).v
int x2 = value!(an);     // error: declared for the receiver form only
```

The last parameter may be `...`. After the parameters before it the call either ends, or continues with a
comma and then anything at all, which is not parsed.

```cpp
consteval seq log_impl(seq, seq a) { return ^^{ do_log(\(a)) }; }
consteval log!(int level, ...) = log_impl;

log!(1);                     // OK: nothing after the matched part
log!(1, "x", y);             // OK
log!(1, for x in xs);        // accepted: the rest is not looked at (what log_impl returns must still be C++)
log!("a", 2);                // error: the first argument is not an int
```

**Choosing.** A declaration with N parameters before `...` accepts a call when the first N comma-separated
arguments are expressions convertible to the parameter types, and there are exactly N arguments (no `...`) or
at least N (with `...`). Among the accepting declarations the best is found as for functions with a trailing
`...`:

- position by position, conversions are ranked as in overload resolution;
- a declaration is better than another when it is not worse in any position and better in at least one;
- when all positions are equal, the function rules decide first (a non-template is better than a template, then
  the more specialized and the more constrained); only when they leave a tie, the declaration without `...` is
  better (added to the function rules, so that a catch-all never collides with an exact declaration; user,
  2026-12-14: "普通优先"). With `m!(int, ...)` and `template <class T> m!(T)`, `m!(1)` chooses `m!(int, ...)`;
- otherwise the call is ambiguous: an error.

```cpp
consteval pick!(int, ...)  = impl_a;
consteval pick!(long, ...) = impl_b;
consteval pick!(int)       = impl_c;

pick!(1, x y z);             // impl_a: int is exact for 1; position 2 is `...` in both, not looked at
pick!(1L, x y z);            // impl_b
pick!(1);                    // impl_c: equal to impl_a in position 1, and has no `...`

consteval amb!(long, int) = impl_d;
consteval amb!(int, long) = impl_e;
amb!(1, 2);                  // error, ambiguous: impl_e is better in position 1, impl_d in position 2
```

A receiver counts as one more position, in front of the others, and is ranked the same way:

```cpp
struct Base { };  struct Derived : Base { };
consteval tag!(this const Base&)    = tag_base;
consteval tag!(this const Derived&) = tag_derived;
consteval tag!(this auto&&, ...)    = tag_any;

const Derived cd;
cd.tag!();                   // tag_derived: it and the template both bind exactly, and the non-template wins;
                             //   tag_base needs a conversion to the base
Derived d;
d.tag!();                    // tag_any: `auto&&` becomes Derived&, which binds better than const Derived&
```

`const` and references count exactly as they do for functions, so a `this auto&&` declaration takes a
non-const receiver from a `this const T&` one. To prefer the typed one, declare it for `T&` as well.

**No mixing.** If, at a position the call has, one declaration found for the call has a written type and
another has `...`, the program is ill-formed. So whether an argument is analyzed first never depends on which
declaration is chosen; a declaration that does not reach the position (it takes fewer arguments) does not count.
The check is made for each call, with the declarations that call finds, not when the declarations are written:
which declarations a call finds depends on where it is and on the receiver's and operands' types (user,
2026-12-14: "可以按照调用算，因为可能还带有不限定查找和adl查找什么的，可以统一推迟到使用时再报错").

```cpp
consteval mix!(int, ...) = impl_f;
consteval mix!(int, int) = impl_g;
mix!(1, 2);                  // error: position 2 is `...` in one declaration and int in the other
mix!(1);                     // OK: impl_f; the call has no position 2
```

**No match.** When no declaration accepts the call, the program is ill-formed, also when arguments were
analyzed already: their macro calls ran, and nothing is undone. An argument at a typed position that is not an
expression is accepted by nothing. (Operator macros differ: the operator then means what it means without
macros, 3.6.)

Two declarations of the same name with the same parameters are an error.

A `@std::meta::macro` function declares `name!(...)` (and, for the receiver form, `name!(this ..., ...)`; 3.2),
so a declaration of the same name with a written type cannot be found with it (no mixing, above):

```cpp
@std::meta::macro consteval seq dual(seq, seq) { return ^^{ 10 }; }
consteval seq dual_impl(seq, seq)              { return ^^{ 20 }; }
consteval dual!(int) = dual_impl;

int d1 = dual!(1);       // error: position 1 is `...` in dual!(...) and int in dual!(int)
```

A parameter may have a default argument, as a function's parameter may; the declaration is chosen as a function
with that default argument would be (decided by main, 2026-12-20):

```cpp
consteval d!(int a, int b = 2) = d_impl;
int x = d!(1);               // chooses it; `args` is `1` as written: the default only takes part in choosing
```

A macro declaration may be deleted, as a function may (user, 2026-12-20: "我认为两个都可以有"). A deleted declaration
takes part in choosing like any other; a call that chooses it is ill-formed. This holds for operator macros
too: a deleted one that is chosen is an error, and the operator functions and the built-in meaning are not tried.

```cpp
consteval pick!(long) = pick_impl;
consteval pick!(int)  = delete;
auto a = pick!(1L);          // OK
auto b = pick!(1);           // error: the chosen declaration of 'pick!' is deleted
```

Analyzing an argument for a typed position is like reading an unevaluated operand: it finds the type and uses
nothing. So in a lambda with a capture-default, a local variable is captured when the tokens that replace the
call name it, not because an argument named it (decided by main, 2026-12-20):

```cpp
void f(int p) {
  auto a = [=] { return ignore!(p); };   // ignore!(int) expands to 0: p is not captured
  auto b = [=] { return twice!(p); };    // twice!(int) expands to (p) * 2: p is captured
}
```

### 3.4a An operator macro is an expression

The tokens an operator macro (3.6) returns must be exactly one expression, which stands as one operand, as if in
parentheses; otherwise the program is ill-formed. Its implementation cannot read or skip what follows the
expression: `current_input()` is at the end, and `queue_resume_at` may be given only that place (2.9). This is what
lets an operator expression in a template wait for the instantiation while the code after it is read (3a.5).

Every other macro call (a call with `!`, with or without written types, a receiver call, a macro template, a name
without `!`, 3.10) keeps the rule of 3.1: its tokens are read in place with the tokens around it, and may be
declarations, part of an expression or anything else; it may read what follows (2.9). Its written types choose
among the declarations found, as 3.4 says; in a template, a written type may not meet an argument whose type
depends on a template parameter (3a.5). (User, 2026-12-15, quoted at the top; this replaces the rule of 2026-12-14
under which every macro with a written type was an expression.)

```cpp
consteval seq inc_impl(seq, seq a)  { return ^^{ \(a) + 1 }; }
consteval inc!(int) = inc_impl;
int a = inc!(2) * 3;                                     // 5: read in place as  2 + 1 * 3

struct W { int v; };
consteval seq add_w(seq l, seq r) { return ^^{ W{ (\(l)).v + (\(r)).v } }; }
consteval operator+(W, W) = add_w;
int b = (W{1} + W{2}).v * 3;                             // 9: W{3}, one operand

consteval seq half_impl(seq l, seq) { return ^^{ (\(l)).v + }; }
consteval operator-(W, W) = half_impl;
int c = (W{1} - W{2}) 3;                                 // error: `(W{1}).v +` is not an expression
```

A receiver may be declared `this ...` (user, 2026-12-14: "this ...是可以的"): it accepts any receiver and does not rank
it, and the implementation receives the receiver's tokens. The receiver itself is always an expression, read before
the `.` or `->` (3.3), so its type is known and is used for argument-dependent lookup (3.5) whatever the candidates
take. `this auto&&` and `this const S&` are written types: they accept and rank receivers by type (decided by
main, 2026-12-14: the receiver is read before the call, so it cannot be left unread).
Not ranking the receiver works as for a static member function's object argument in standard overload
resolution: the receiver is left out of the comparison for that candidate, the other arguments are compared as
usual, and the usual tie-breakers follow. So with equally good arguments a declaration with a written receiver type
is chosen over `this ...`, whose receiver counts as a template parameter (`q.sel!(1)` with `sel!(this const Pt&,
int)` and `sel!(this ..., int)` picks the first), and a better argument wins whatever the receivers are
(`q.sel!(1L)` with `sel!(this const Pt&, long)` and `sel!(this ..., int)` picks the first, not ambiguous) (decided
by main 2026-12-14, as the fork does).
In a template, a receiver whose type depends on a template parameter is the exception: it is plain
tokens, and the declarations found must take `this ...` (3a.5).

### 3.5 How the macro is found

Lookup of `name!` finds macro declarations only. A variable or function called `name` is not a candidate: it
neither hides a macro nor is hidden by one. Among macro declarations the ordinary rules hold: an inner scope
hides outer ones and a qualified name looks in the named scope.

Argument-dependent lookup applies only to the receiver form and to operator macros (3.6). For `r.name!(...)`
it adds the macros declared in the namespaces of the receiver's type and as friends of its class; only a
candidate with a `this` parameter can take the receiver, which is analyzed as at a typed position. Since the
receiver is read before the call (3.3), the candidates are complete, those found through it included, before any
other argument is looked at; so a position that only a candidate found through the receiver has a type for is
analyzed like any typed position (decided by main 2026-12-14, review item [3.3]). For an
operator expression it adds those of the operand types. A call `name!(...)` is found by ordinary lookup alone,
unqualified or qualified: if that finds no macro, the call is an error, whatever its arguments are (user,
2026-12-14: "应该是只有接受者和运算符的宏有adl查找", then "我认为可以先规定成这样"). This is subject to change. The
user considers the design of macro lookup and of macro calls in expressions not settled ("我实际上觉得宏这块lookup和
表达式设计依然存在问题，但是考虑到大部分宏根本不会遇到类似的问题，我认为可以这样"), and recommends calling a macro by its
qualified name, in the receiver form, or as an operator.

```cpp
namespace lib {
  struct Pt { int x; };
  consteval seq show_pt(seq, seq a) { return ^^{ print_int((\(a)).x) }; }
  consteval show!(Pt) = show_pt;

  @std::meta::macro consteval seq len(seq r, seq) { return ^^{ (\(r)).size() }; }
}

lib::Pt p{1};
show!(p);                    // error: no macro show is visible here (no argument-dependent lookup for name!(...))
lib::show!(p);               // OK: qualified name
using lib::show;
int show = 0;                // does not get in the way
show!(p);                    // OK

std::string s;
auto a = s.len!();           // error: no macro len is visible here
auto b = s.lib::len!();      // OK: qualified name
using lib::len;
auto c = s.len!();           // OK now
```

The type of the receiver takes part in choosing only through a `this` parameter. `obj.name!()` does not look
into the class of `obj`.

A macro declaration may be a member of a class; it is then named through the class. It may also be a friend
of a class; it is then found through a receiver or an operand of that class, as a friend function is found
through its arguments.

There is no macro with an implicit object. A macro declared in a class is like a static member function: its
parameters are exactly the ones written, and an object is taken only by a `this` parameter. A macro declaration
has no `const` or `&` after its parameter list.

```cpp
struct S {
  consteval make!(int) = make_impl;                // a member:  S::make!(1)
  friend consteval describe!(this const S&) = describe_impl;
};
S s;
auto a = S::make!(1);        // OK
auto b = s.describe!();      // OK: found through the type of the receiver s
```

### 3.6 Operator macros

A macro declaration may name an operator instead. The call is the ordinary operator expression, without `!`.

```cpp
struct W { int v; };
consteval seq add_w(seq left, seq right) { return ^^{ W{ (\(left)).v + (\(right)).v } }; }
consteval operator+(W, W) = add_w;

W w1{1}, w2{2};
W w3 = w1 + w2;          // left = `w1`, right = `w2`;  reads as  W{ (w1).v + (w2).v }
int i = 1 + 2;           // never a macro
```

The rules are those of operator overloading: the same operators, the same operand requirements, never for
built-in types alone. Operator macros are tried before operator functions: if a macro accepts the operands it
is used; otherwise the expression means what it means without macros. An operator macro is used only for its
own operator: `a != b` is never rewritten to use an `operator==` macro, nor `a > b` an `operator<` macro.

Every operand is a written parameter, the left one included; there is no member form with an implicit left
operand. An operator macro is found as section 3.5 says: by the scopes around the expression and through the
types of the operands, so a friend of an operand's class is found. The expression does not look into the class
of an operand. An operator macro is therefore declared at namespace scope or as a friend; in a class without
`friend` it is an error.

```cpp
struct V {
  int v;
  friend consteval operator-(const V&, const V&) = sub_v;   // found for  a - b
  consteval operator*(V) = mul_v;                           // error: an operator macro in a class must be a friend
};
```

The tokens an operator macro returns stand for the operator expression they replace, as one operand: they must
be one expression, and the operators around it apply to the whole of it, in a template and outside one. With
`operator++(W, int)` returning `\(r).v + 1`, `a++ * 2` is `(a.v + 1) * 2` (decided by main, 2026-12-12: the
grammar has already said where the operands end, and a template must not give another value than ordinary
code).

The operands are analyzed where they are written, so their macro calls run there (0.1), and the implementation
receives the expanded result, which is what goes back. Nothing runs at run time first, so `&&` and `||` macros
can short-circuit. When no operator macro accepts, the operands were analyzed exactly as the ordinary operator
analyzes them, so the expression means what it means without macros.
Operators in the inserted tokens can select operator macros again. In a fold expression each step selects
separately.

Available for unary and binary operators, compound assignment, `[]`, postfix `++`/`--`, the comma and `()`;
not for `->` and `->*`.

What the two parameters of the implementation receive: for a binary operator the left and the right operand;
for `[]` and `()` the object and what stands between the brackets; for a unary operator, prefix or postfix,
the operand and nothing.

`...` is allowed only for `[]` and `()`, where a closing bracket says where the operands end:

```cpp
consteval operator[](W, ...) = index_w;
W w4 = w1[from 1 to 3];      // left = `w1`, right = `from 1 to 3`
```

### 3.7 Macros in templates

Macro calls in templates are described with blocks in chapter 3a: 3a.1 for lookup and operators in both modes,
3a.5 for when a call runs.

### 3.8 Modules and the preprocessor

A macro is exported by writing `export` on its declaration; for a template, before the template-head.

```cpp
export consteval show!(int) = show_int;
export template <class T> consteval first!(std::vector<T>) = first_impl<T>;

@std::meta::macro                    // a decorator stands before `export`
export consteval seq twice(seq, seq args) { return ^^{ (\(args)) * 2 }; }
// the macro twice!(...) is exported too: std::meta::macro asks is_exported (chapter 5)
```

An importer can call an exported macro after the import; a macro that is not exported cannot be called by
importers.

A using-declaration names a macro by its name, without `!`, and brings in everything of that name: the macro
declarations and the functions, all overloads, in one; for an operator, `using N::operator+;` brings the operator
macros together with the operator functions. `export using` exports them the same way, and a macro declaration
can also be exported where it is, by writing `export` on it (or with `add_module_export`, 5.3) (user, 2026-12-13:
"宏导出就是在对应地方加上export，export using加上宏的名称，不需要!导出整个重载集合（包括函数），运算符也是这样，和函数一块导出").

```cpp
export module api;
import impl;                          // impl declares  int show(int);  consteval show!(int) = show_int;
export using impl::show;              // exports the function show and the macro show!, every overload
export using impl::operator+;         // the operator+ functions and operator+ macros of impl
```

The preprocessor runs ahead of the parser, in the same pass (0.1). A macro call may come out of a `#define`; tokens returned by a macro
are never preprocessed again, unless code passes them to `preprocess` (3.9).

### 3.9 Preprocessor macros from code

Code can ask which preprocessor macros are defined at a place and have the preprocessor expand tokens with
them, at that place or later somewhere else. This is how a library gives importers what a header offers only
as preprocessor macros.

A *preprocessor context* is taken at a point of the program. It has three parts: the macro definitions at
that point, the translation unit (which owns `__COUNTER__`) and the place (file and line). The context and each
part are reflections, values of type `info`, like the reflection of a module (5.2); there is no new type.

```cpp
namespace std::meta {
  consteval info current_preprocessor_context();          // the context of this point
  consteval info macro_definitions_of(info context);      // the preprocessor macros defined at the point
  consteval info translation_unit_of(info context);       // the translation unit of the point: its __COUNTER__
  consteval info evaluation_place_of(info context);       // the file and line of the point

  consteval std::vector<std::pair<std::string_view, std::string_view>>
    preprocessor_definitions(info definitions);
  consteval token_sequence preprocess(info definitions, info translation_unit, info place, token_sequence);
}
```

In short:

- The context and its three parts are `info` values that never change once taken.
- `preprocess` needs all three parts; it changes no preprocessor state except advancing `__COUNTER__`.
- `__LINE__` and `__FILE__` come from the place, `__COUNTER__` from the translation unit.
- `preprocess` carries out no pragma; `_Pragma` stays a token and acts where the result is injected.
- Tokens made by code are preprocessed only by `preprocess` (3.8).
- `info{}` means "none" everywhere; a reflection of the wrong kind is an error (exception).

Each function accepts the kind of reflection its parameter names, or the null reflection `info{}`, which
stands for "none": no context, no macros, no translation unit, no place. The three parts of `info{}` are
`info{}`. Any other reflection is an error (exception).

```cpp
constexpr auto bad1 = std::meta::macro_definitions_of(^^int);                    // error (exception): not a context
constexpr auto bad2 = std::meta::preprocessor_definitions(
                        std::meta::current_preprocessor_context());             // error (exception): a context,
                                                                                 // not its macro definitions
```

**`current_preprocessor_context()`** is the context at the location (0.3a) of the construct whose evaluation calls
it: for the initializer of a `constexpr` variable, that initializer; in the implementation of a macro, the macro
call being expanded; for a decorator, where it is written; for a block, where the block is. In a template that is
where the construct is written in the template, also when it runs at an instantiation (user, 2026-12-14: "宏的读取直接
和source location完全挂钩"). Without `-fexperimental-macro-support`, an operator expression with a dependent operand (3a.1), which runs at an instantiation, takes the context at the point of instantiation instead. To be sure of the
point, take the context in a `constexpr` variable right after the `#include`s.

The parts are values that never change. They keep their meaning wherever they are used afterwards: later in
the file, after an `#undef`, and in importers of a module that kept them.

**`macro_definitions_of(c)`**: everything `#define`d and not `#undef`ined before the point, in the file itself, in
included files, on the command line, predefined by the implementation, and imported with header units. Macros
of imported named modules are not among them (a named module exports no preprocessor macros).

```cpp
#define SQUARE(x) ((x) * (x))
#define NAME_OF(x) #x
#define FIELD(x) m_##x
constexpr auto here = std::meta::current_preprocessor_context();
constexpr auto defs = macro_definitions_of(here);
#undef SQUARE
```

**`preprocessor_definitions(d)`** gives one pair for each macro of `d`: first the name, with the parameter
list as written for a function-like macro (`"SQUARE(x)"`, `"LOG(fmt, ...)"`, `"EMPTY()"`) and without one for
an object-like macro (`"TWO"`); second the replacement list, its tokens separated by single spaces
(`"( ( x ) * ( x ) )"`), empty when the macro is defined as nothing. The pairs are in the order of the definitions in effect, as they stand in the translation unit: predefined macros and those of the command line first, then each macro where its `#define` is read (a header unit's macros where it is imported). The order is the same in every compile (decided by main, 2026-12-20).
Macros whose value the implementation computes (`__LINE__`, `__FILE__`, `__COUNTER__`, `__DATE__`, `__TIME__`
and the like) are not listed. The strings stay valid for the whole compilation.

```cpp
consteval bool defines(std::meta::info d, std::string_view name) {
  for (auto [n, v] : preprocessor_definitions(d))
    if (n == name || n.starts_with(std::string(name) + "(")) return true;
  return false;
}
static_assert(defines(defs, "SQUARE"));              // OK: taken before the #undef
static_assert(!defines(macro_definitions_of(std::meta::current_preprocessor_context()), "SQUARE"));
static_assert(preprocessor_definitions(std::meta::info{}).empty());
```

**`preprocess(d, tu, place, tokens)`** returns the tokens after macro replacement with the macros of `d`,
done by the preprocessor exactly as for tokens written in a source file: arguments, `#`, `##`, `__VA_ARGS__`,
`__VA_OPT__`, nested macros and rescanning. Tokens that name no macro of `d` stay as they are. Only macro replacement happens; there are no directives (a sequence holds no `#` token, 1.1; the `#` and `##`
of a definition work as usual). A call of a function-like macro that is
not closed in the tokens is an error (exception).

This is the one place where tokens made by code are preprocessed (3.8): only by calling `preprocess`.

```cpp
using std::meta::tokenize;
constexpr auto tu = translation_unit_of(here);
constexpr auto pl = evaluation_place_of(here);
constexpr auto a = preprocess(defs, tu, pl, tokenize("SQUARE(n + 1)"));    // == ^^{ ((n + 1) * (n + 1)) }
constexpr auto b = preprocess(defs, tu, pl, tokenize("NAME_OF(Widget)"));  // == ^^{ "Widget" }
constexpr auto c = preprocess(defs, tu, pl, tokenize("FIELD(count)"));     // == ^^{ m_count }
constexpr auto d = preprocess(defs, tu, pl, tokenize("OTHER(1)"));         // == ^^{ OTHER(1) }: not a macro of defs
constexpr auto e = preprocess(defs, tu, pl, tokenize("SQUARE(1"));         // error (exception): not closed
constexpr auto f = preprocess({}, tu, pl, tokenize("SQUARE(2)"));          // == ^^{ SQUARE(2) }: no macros
```

The three computed macros take their value from the other two arguments:

- `__LINE__` and `__FILE__` are the line and file of `place`. With `info{}` as the place they are not replaced.
- `__COUNTER__` is the next value of the counter of the translation unit `tu`, which advances: the value
  differs from every other `__COUNTER__` of that translation unit, in its source or in another call of
  `preprocess`. For the translation unit being compiled it is the counter the source itself uses, and
  `__COUNTER__` written after the point of the evaluation continues after it. For a translation unit context
  that came from a module, counting goes on from where it stood when the context was taken. With `info{}` as
  the translation unit `__COUNTER__` is not replaced.

Apart from that counter, nothing here changes the state of the preprocessor: `preprocess` defines and
undefines nothing, neither in `d` nor in the file being compiled.

A macro that forwards to `preprocess` takes the macros from where the library saw the header, and the
translation unit and the place from its own call. The result is what the preprocessor macro would give
written at that call:

```cpp
#define STR(x) STR_(x)
#define STR_(x) #x
#define WHERE __FILE__ ":" STR(__LINE__)
#define UNIQUE(p) UNIQUE_(p, __COUNTER__)
#define UNIQUE_(p, n) UNIQUE__(p, n)
#define UNIQUE__(p, n) p##n
constexpr auto lib = std::meta::current_preprocessor_context();          // say line 7 of lib.h

@std::meta::macro
consteval seq where(seq, seq) {
  auto user = std::meta::current_preprocessor_context();                 // the call of where!
  return preprocess(macro_definitions_of(lib), translation_unit_of(user), evaluation_place_of(user), tokenize("WHERE"));
}
@std::meta::macro
consteval seq unique(seq, seq p) {
  auto user = std::meta::current_preprocessor_context();
  return preprocess(macro_definitions_of(lib), translation_unit_of(user), evaluation_place_of(user),
                    tokenize("UNIQUE") + ^^{ (\(p)) });
}

const char *w = where!();            // "main.cpp" ":" "20" when written on line 20 of main.cpp
int UNIQUE(v);                       // v0, say
int unique!(v);                      // v1: the same counter
int UNIQUE(v);                       // v2
constexpr auto x = preprocess(macro_definitions_of(lib), translation_unit_of(lib), evaluation_place_of(lib), tokenize("WHERE"));
                                     // "lib.h" ":" "7": the place of lib
```

A macro name written in a `^^{ }` literal is replaced where the literal is written, before any interpolation
has a value (1.1); `tokenize("NAME")` gives the name itself, to be replaced by `preprocess`:

```cpp
@std::meta::macro
consteval seq name_of(seq, seq x) {
  // return ^^{ NAME_OF(\(x)) };                                   // would be the string "\(x)"
  auto user = std::meta::current_preprocessor_context();
  return preprocess(defs, translation_unit_of(user), evaluation_place_of(user),
                    tokenize("NAME_OF") + ^^{ (\(x)) });           // the string of the argument
}
static_assert(std::string_view(name_of!(Widget)) == "Widget");     // OK
```

Argument tokens that come from a macro call (3.3) or from an importer were preprocessed where they were
written. So `#` gives the spelling after that replacement, where the preprocessor in a source file would give
the spelling before it.

`preprocess` carries out no pragma. A `_Pragma` that comes out of the replacement stays in the returned
tokens as it is and acts where the tokens are injected, as a `#pragma` written there would. In injected
tokens, from `preprocess` or not, a pragma that changes the preprocessor's macros (`push_macro`, `pop_macro`,
poisoning a name) is an error.

```cpp
#define QUIET(x) _Pragma("clang diagnostic push") x _Pragma("clang diagnostic pop")
#define SAVE _Pragma("push_macro(\"N\")")
constexpr auto pp2 = std::meta::current_preprocessor_context();
constexpr auto q = preprocess(macro_definitions_of(pp2), translation_unit_of(pp2), evaluation_place_of(pp2),
                              tokenize("QUIET(int v;)"));        // OK: `push`, `int v;`, `pop`, still as tokens
consteval { queue_injection(q); }                                // OK: the pragmas act here, around `int v;`
constexpr auto r = preprocess(macro_definitions_of(pp2), translation_unit_of(pp2), evaluation_place_of(pp2), tokenize("SAVE"));
                                                                 // OK so far: the pragma is only a token
consteval { queue_injection(r); }                                // error: it would change macros
```

**`gtl::import_macro`** writes such a forwarding macro. It returns the tokens of the declaration of a macro
`name!(...)`, whose arguments are not looked at (3.4), to be injected:

```cpp
namespace gtl {
  consteval std::meta::token_sequence import_macro(std::meta::info definitions, std::string_view macro,
                                                   std::string_view name, import_options options = {});
}
```

A call `name!(args)` gives `preprocess(definitions, translation_unit_of(c), evaluation_place_of(c), m)`, where
`c` is the context of the call and `m` is `tokenize(macro)` followed by `(args)` for a function-like macro, or by
the argument tokens as they are for an object-like macro. With `options.exported` the declaration is exported
(`import_options` is `import_c_macros`' options, 17.4; `import_macro` reads only `exported`) (decided by main 2026-12-20). A
`macro` that is not among `definitions` is an error (exception) in `import_macro`.

```cpp
consteval {
  queue_injection(gtl::import_macro(macro_definitions_of(lib), "WHERE", "where2"));
  queue_injection(gtl::import_macro(macro_definitions_of(lib), "UNIQUE", "unique2"));
}
consteval { queue_injection(gtl::import_macro(macro_definitions_of(lib), "NO_SUCH", "x")); }   // error (exception)
const char *w2 = where2!();          // as where!() above
int unique2!(v);                     // as unique!(v) above
```

Across modules: a library module includes a header in its global module fragment, keeps the macro definitions,
and exports macros (3.8) that forward to `preprocess`. Importers need none of the header's preprocessor macros.
The module file carries macro definitions only for a value kept in it, as `legacy_macros` below.

```cpp
module;
#include <legacy.h>                  // #define DECLARE_HANDLE(T) struct T##_handle { T *p; const char *n = #T; };
export module legacy;
constexpr auto legacy_macros = macro_definitions_of(std::meta::current_preprocessor_context());

@std::meta::macro
export consteval seq declare_handle(seq, seq args) {
  auto user = std::meta::current_preprocessor_context();          // the importer's call
  return std::meta::preprocess(legacy_macros, translation_unit_of(user), evaluation_place_of(user),
                               std::meta::tokenize("DECLARE_HANDLE") + ^^{ (\(args)) });
}

// the same macro under another name, written with the helper:
consteval { queue_injection(gtl::import_macro(legacy_macros, "DECLARE_HANDLE", "declare_handle2", {.exported = true})); }

// an importer:
import legacy;
struct Window;
declare_handle!(Window)              // struct Window_handle { Window *p; const char *n = "Window"; };
struct Door;
declare_handle2!(Door)               // struct Door_handle { Door *p; const char *n = "Door"; };
```

### 3.10 Macros called without `!`

User ruling 2026-12-10 (proposed by the user, details agreed): "我希望我的宏可以和C的一样，就是没有！，这样我可以直接抄C的代码"
— "参数只能是...，不能和其他任何宏重载，否则报错；不能采用接受者形式调用；写的时候不需要!，如果后面不是调用就相当于pass什么都没有进去"
— "我认为可以，然后X!的写法也可以，在模板中一定是在定义处检查，找不到实体直接报错".

A macro declared without `!` after its name is called by writing its name alone, as a C preprocessor macro is:

```cpp
consteval GL_TRIANGLES(...) = triangles_impl;     // no !: the parameter list must be (...)
consteval glClear(...) = clear_impl;

int mode = GL_TRIANGLES;                           // a call; the implementation gets no arguments
glClear(GL_COLOR_BUFFER_BIT);                      // a call; the implementation gets `( GL_COLOR_BUFFER_BIT )`
int also = GL_TRIANGLES!();                        // OK: the ! form calls the same macro
```

In short:

- The declaration is `consteval name(...) = impl;`. Any other parameter list is an error.
- The name may not be declared again in the same scope as anything else: another macro (with or without `!`),
  a function, a variable, a type. That is an error (user, 2026-12-14: "不应该允许，依然是对于这种明显的可以报错，按照
  adl查找的不算"). A function of the same name in another namespace does not count, even when argument-dependent
  lookup would find it: an identifier that ordinary lookup finds to be such a macro is a call of the macro, and no
  argument-dependent lookup is done for it.
- An identifier that ordinary name lookup finds to be such a macro is a call of it, wherever it stands, also
  where a name is being declared, except right after `.` or `->` (there is no receiver form), in a
  using-declaration (`using gl::GL_TRIANGLES;`, `export using ::X;`), as the name a macro declaration declares
  (`consteval X(...) = impl;` in another namespace declares a new macro X there, as `#define X` names X without
  expanding it; decided by main 2026-12-17), and right after `^^` (decided by main
  2026-12-14, as the fork does). There `^^X` is ill-formed, with the error "a macro is reflected only through
  members_of" (decided by main 2026-12-16, from the front-end review; before, `^^X` named the macro). Qualified names work (`gl::GL_TRIANGLES`).
- What the implementation receives as arguments: if the next token is `(`, that bracketed group, the brackets
  included; otherwise nothing. So `X`, `X()` and `X(a)` give `^^{}`, `^^{ ( ) }` and `^^{ ( a ) }`, and an
  implementation can tell an object-like use from a call. The receiver it gets is always `^^{}`.
- The tokens it returns are read as for a call with `!` (3.1). In them, the macro's own name is not a call
  again (as in C, a macro is not replaced inside its own replacement); other macros are. The name in tokens that
  another construct produces later (an outer macro that puts it back in its result) is a call again (decided by
  main 2026-12-14).
- "Wherever it stands" means wherever tokens are read. Tokens at a `...` position of another macro's call are
  not read (0.1): `outer!(GL_TRIANGLES)` hands `outer` the token `GL_TRIANGLES`, and the call happens when
  `outer`'s result is read. At a typed position the argument is analyzed, so the call happens there (decided by
  main 2026-12-14, from the user's rule that a `...` position is not looked at).
- The `!` form `X!(a)` calls the same macro, with `( a )`, the brackets included, as its arguments.
- In a template the identifier is looked up at the definition, as every name is decided there when it could
  be a macro: found as such a macro, it is a call there; otherwise it is not a macro. A dependent name that
  finds such a macro only at the instantiation (argument-dependent lookup, `T::X`) is an error.
- The preprocessor does not know these macros: `#if`, `#ifdef` and `defined` do not see them.

`gtl::import_c_macros` (17.4) uses this form for every macro whose name is free (17.4): the
implementation forwards to `preprocess`, giving the C macro's result at each use. A qualified name of another macro
imported by the same call (`c::CM_ONE` in `c::CM_ADD(2, c::CM_ONE)`) is passed to `preprocess` as its plain name, so
it expands as in C (decided by main 2026-12-16, from the feature probe: it gave `c::1`).

## 3a. Templates: blocks and macros in the two modes

This chapter says when the blocks of chapter 2 and the macro calls of chapter 3 run when they are written in a
template, and how the code around them is read. There are two sets of rules, and a compiler option chooses one:

- **By default** a template is read once, where it is defined, as in standard C++. One construct runs at each
  instantiation instead: an operator expression with an operand that depends on a template parameter (3a.2).
  What it inserts then is read on its own, because the code after it has already been read. Every block and
  every other macro call runs once, where the template is defined (3a.3, 3a.5).
- **With `-fexperimental-macro-support`** only the template's own declaration is read where it is defined. What
  is inside it (a function body, a class's members) is read again for each specialization, when standard C++
  instantiates that part, with the template arguments known. Blocks and macro calls there run as in code that
  is not a template.

Everything outside this chapter holds in both modes. Where this chapter does not name a mode, a rule holds in
both.

User, 2026-12-14, on having two modes: "可以考虑应该支持两种不同的规则，spec不要改动，现在相当于我们是分叉了，之前的保留，
编译器加一个选项和这个相关"; on the name: "这个选项可以叫做experimental macro support因为这个和我们很多功能都相关"; on
what may be read late: "一个实体本生的生命不能推迟，但是其内部的内容可以推迟直到需要使用，例子就是像那个模板的requires，函数
的参数，这些不能推迟，其他都可以", with "生命" corrected to "声明"; on the cost: "前三个我都同意，我认为这个是取舍了".

### 3a.1 What is the same in both modes

**Names** in a template are looked up as standard C++ looks up names in a template, whether they are written
there or come from a block or a macro:

- a name that does not depend on a template parameter finds what was visible where the template is defined;
- an unqualified call with an argument whose type depends on a template parameter also finds functions by
  argument-dependent lookup at the point of instantiation;
- an unqualified name does not find a member of a base that depends on a template parameter; `this->` or a
  qualified name does. A base added by `add_base` in a template's block is such a base when the argument of
  `add_base` depends on a template parameter, as a written base is.

```cpp
int pick_fn(long) { return 1; }
template <class T> struct B { int base_v = 1; };

template <class T>
struct D : B<T> {
  consteval { queue_injection(^^{ int f() { return pick_fn(1); } }); }    // pick_fn(long): visible here
  consteval { queue_injection(^^{ int g() { return base_v; } }); }        // error when g is used:
                                                                           //   base_v is in a dependent base
  consteval { queue_injection(^^{ int h() { return this->base_v; } }); }  // OK
};
int pick_fn(int) { return 2; }      // declared after D: D<X>::f still calls pick_fn(long)
```

User, 2026-12-14, on dependent bases: "我说我认为这个是语言缺陷，但是这个应该依然是和标准一致（这个时候找不到基类的）"
(this replaces the ruling of 2026-12-12 under which they were found).

**Macro names** are found the same way: where the template is defined. At the instantiation an operator
expression also finds macros through the types of its operands (3.5); no other macro call is looked up there
(3a.5). A call `name!(...)` finds only what was visible at the definition, so

```cpp
template <class T> void h(T t) { later!(t); }    // error: no macro later is visible here
consteval later!(int) = later_impl;              // too late for h
```

**An operator macro** (3.4a) is one expression, standing as one operand, and its implementation does not read
what follows it.

**Operators.** An operator expression with an operand whose type depends on a template parameter is chosen at
the instantiation, with the actual types, as 3.6 chooses: first the operator macros, those visible at the
definition and those found through the operand types at the point of instantiation (friends included),
considered together; if none accepts the operands, the operator functions and the built-in meaning, found as
standard C++ finds them (the definition plus argument-dependent lookup, one overload set). So a template gives
what the same expression gives outside it. An operator expression whose operands do not depend on a template
parameter is chosen at the definition, with what is visible there. (User, 2026-12-13: "按照现在规则吧。就是在二步
查找的时候优先找宏对吗"; decided by main the same day: the earlier four steps stopped at operator functions
found at the definition, which changed the meaning of templates that use no macros.)

```cpp
struct W { int v; };
consteval operator+(W, W) = add_w;       // before the template

template <class T>
T sum(T a, T b) { return a + b; }

sum(W{1}, W{2});     // the macro
sum(1, 2);           // the macro does not accept int: the built-in +

struct B2 { };
int operator+(B2, B2) { return 1; }
template <class T> int add(T a, T b) { return a + b; }
struct D2 : B2 { friend int operator+(D2, D2) { return 2; } };
int r = add(D2{}, D2{});   // 2, as in standard C++: both operator+ are candidates, the friend is better
```

**Into a namespace.** A block of a class template may inject into a namespace (2.2). That happens when the
specialization is instantiated, and what it declares belongs to the module of the template (0.3). A program
whose meaning depends on when that is, is ill-formed, no diagnostic required:

```cpp
template <class T>
struct Reg {
  consteval { queue_injection(^^::, ^^{ void reg(\(^^T)); }); }
};
Reg<int>* p;                   // nothing: Reg<int> is not instantiated
Reg<int> r;                    // ::reg(int) is declared now
```

**Specializations.** The blocks of a partial specialization run for the specializations made from it. An
explicit specialization is an ordinary class or function: its blocks and macro calls run where it is written, as
in code that is not a template. An injection that fails at an instantiation is a hard error, not a substitution
failure.

**Injected member functions** of a class template are instantiated when they are used, as written members are.

**Decorators** run when chapter 12 says.

### 3a.2 Which parts are read when

**By default** the whole template is read where it is defined, as in standard C++. One construct is kept and
run at each instantiation: an operator expression whose operand depends on a template parameter (3a.5).
Everything else runs at the definition, once: `consteval { }` blocks with or without brackets (3a.3, 3a.4) and
every macro call.
What they insert there is ordinary template code, as if written there.

What an operator expression inserts at an instantiation is read on its own, at its place in the specialization, since
the code after it was read at the definition. Macro calls in it are chosen with the actual types; for the
template parameters that are still open there (those of a member template), 3a.5 applies again.

**With `-fexperimental-macro-support`** the template's own declaration is read where the template is defined:
what is needed to choose the template, to deduce its arguments or to form a specialization. What is inside the
template is read when standard C++ instantiates that part, once for each specialization:

| Read where the template is defined | Read when C++ instantiates it |
|---|---|
| the template head, default template arguments included | a function's body |
| a function template's return type, parameter types and `requires` clause | a function's default arguments and `noexcept` |
| a class template's constructor declarations | a class's base clause and its other members |
| a variable template's declared type | a variable template's initializer |
| an alias template's definition | a member function's body, a default member initializer |
| a partial specialization's template arguments | a member defined outside its class |
| a concept's definition, a deduction guide | |

The constructor declarations are read at the definition because the implicit deduction guides are made from
them (decided by main, 2026-12-14, from the user's rule that what is needed before an instantiation is read at
the definition). "When C++ instantiates it" follows the user's "直到需要使用": a class's members are read when the
class is instantiated, and a member function's body when that function is (decided by main, 2026-12-14).

A part read at the instantiation is read as template code with the arguments known: packs, `if constexpr`,
`template for`, deduction and the lookup of 3a.1 behave as in standard C++. A member defined outside its class
is matched with its declaration when the class is instantiated; if the class has no such member, that is an
error then.

Only some parts are observably read late. A part with no `name!` call, no name of a macro called without `!`
(3.10), no block and no decorator, that writes every `typename` and `template` standard C++ asks for (3a.6), may
be read at the definition, because that gives the same result. An operator expression does not make a part late:
an operator macro is chosen with the operator (3a.1).

Errors in a part read at the instantiation are reported at the instantiation. Inside such a part, a template that
is never instantiated is not checked (no diagnostic required).

A generic lambda's body is read where the lambda is, since what it captures must be known where its closure
object is made; in a template that is during the reading of the enclosing part. An operator expression whose
operand type is not known there (it depends on the lambda's own `auto` parameters, or it is an element of a pack
being expanded) waits as one operand and is chosen when the type is known (3a.5); every other macro call in the
body is expanded where it is read. (Decided by main, 2026-12-14; operators only since 2026-12-15.)

### 3a.3 A plain `consteval { }` block

**By default** a plain block in a template runs where the compiler reaches it, at the definition, once, and not at
each instantiation. With or without the brackets a block runs on the spot, and the rules of 3a.4 hold for both.
So the code after the block sees what it injected, and an injected member can be defined outside the class. The
block cannot depend on a template parameter; the error is that of 3a.4. A template parameter written in a token
literal is only a token, and is fine.

```cpp
template <class T> int f() {
  consteval { queue_injection(^^{ T s = 1; }); }     // runs once, where f is defined
  return s;                                          // OK
}

template <class T>
struct Box {
  consteval { queue_injection(^^{ T value; }); }     // OK: T is only a token here
  consteval {
    for (auto m : nonstatic_data_members_of(^^T, access_context::current())) { }
    // error: '^^T' is not a constant expression;  note: 'T' is a template parameter
  }
};
```

Work that needs the template arguments is put off by the user. The block takes the scope it runs in and attaches
a function to the template that runs for each specialization: `on_instantiation` or `on_substitution` (chapter 12),
attached with `queue_meta_function` (15.3).

```cpp
consteval decorator_result work(info spec) {                 // runs for each Sized<X>, X known
  info t = template_arguments_of(spec)[0];
  if (size_of(t) > 4) return add_members(^^{ static constexpr int big = 1; });
  return add_members(^^{ static constexpr int big = 0; });
}
consteval decorator_result per_specialization(info) { return on_instantiation(^^work); }

template <class T>
struct Sized {
  consteval { queue_meta_function(access_context::current().scope(), ^^per_specialization); }
  T v;
};
static_assert(Sized<double>::big == 1);
static_assert(Sized<char>::big == 0);
```

Members a class template's decorators or a base's hooks add come at the instantiation (decided by main 2026-12-15, from a
usability study): a class template whose own decorators (written after the head, or `on_instantiation` from one written
before it) or whose bases' `on_derived` hooks may add members counts as having members that are not known yet, as a
class with a dependent base does. `this->m` and `S::m` in its member bodies are looked up at the instantiation and
find the added member, also when a non-dependent base has a member of that name; an unqualified `m` follows the
standard dependent-base lookup (3a.1). Hooks attached after the template's definition (a `queue_meta_function` that
adds an `on_derived` hook late, 15.3) do not change how that template is read (decided by main 2026-12-16, from the front-end review).

```cpp
consteval decorator_result addq(info) { return add_members(^^{ static const char* q() { return "added"; } }); }
struct Base { static const char* q() { return "base"; } };
template <class T> @addq struct T1 : Base {
  const char* f() { return this->q(); }   // "added": looked up in T1<int>, after addq ran
  const char* g() { return q(); }         // "base": unqualified, found at the definition
};
```

**With the option** the block runs while the part is read for the specialization, as in code that is not a
template. The code after it sees what it injected, an injected member can be defined outside the class, and
`current_input()` sees what follows, as 2.9 says.

```cpp
template <class T>
struct S {
  consteval { queue_injection(^^{ T k = 1; void g(); }); }
  int f()  { return k; }         // OK in both
  int f2() { return this->k; }   // OK in both
  int h();                       // OK in both: declared at the definition
};
template <class T> int  S<T>::h() { return this->k; }   // OK in both
template <class T> void S<T>::g() { }                   // OK in both

template <class T>
struct P {
  consteval {
    if (std::meta::token_at(std::meta::current_input()).is_empty())
      queue_injection(^^{ static constexpr int seen = 1; });
    else
      queue_injection(^^{ static constexpr int seen = 2; });
  }
  int x;
};
// P<int>::seen is 2 in both: the block sees `int`
```

### 3a.4 A `(consteval { })` block

**By default** the bracketed block runs where the compiler reaches it, so at the definition, once, and not at each
instantiation. The tokens that replace it are ordinary template code, as if written there by hand: the code after
the block sees what was injected, names are looked up as in any template, and a member declared after the block
can be defined outside the class. Nothing waits.

The template parameters are not known where the block runs. If the block contains an expression that depends on
a template parameter, whether or not an evaluation takes the path it is on, that expression is not a constant
expression and the program is ill-formed. Whether code depends on a template parameter is a property of how it is
written, as everywhere in C++, not of which path an evaluation takes (decided by main 2026-12-12; user confirmed
2026-12-14: "我认为可以是b"). The error is a hard error (it cannot be caught), given at that expression; it names the
expression and the reason, that it is a template parameter, and nothing more (user, 2026-12-12: "可以是硬错误，但是要
明确是什么原因不行"; "能不能提出来哪个不是常量表达式？因为这个是模板参数"). A template parameter written in a token literal
is only a token, and is fine. A block the tokens inject runs on the spot too, when those tokens are read, so it
cannot depend on the parameter either. Work that needs the parameter is put off as 3a.3 shows.

**With the option** a bracketed block in a part read at the instantiation runs there, once for each
specialization, with the template parameters known. In a part read at the definition (a parameter type, say) it
runs there, as by default.

```cpp
template <class T>
struct S {
  (consteval { queue_injection(^^{ T value; int count = 0; }); })     // OK in both
  int get() { return count; }                                         // OK in both: count is declared above
  int twice();

  (consteval { if (size_of(^^T) > 4) queue_injection(^^{ int big; }); })
  // by default: error: '^^T' is not a constant expression;  note: 'T' is a template parameter
  // with the option: OK; S<double> has a member big, S<char> has not

  (consteval { queue_injection(^^{                                    // by default: the same error, the injected
     consteval { if (size_of(^^T) > 4) queue_injection(^^{ int big2; });       // block runs where its tokens are read
                 else                  queue_injection(^^{ int small2; }); }   // with the option: OK
  }); })
};
template <class T> int S<T>::twice() { return 2 * count; }             // OK in both
```

### 3a.5 Macro calls

#### By default

In a template only an operator expression can wait for the instantiation. Every other macro call is looked up
and expanded where the template is defined (user, 2026-12-15, quoted at the top of this file).

**Operator expressions.** An operator expression in a template with an operand whose type depends on a template
parameter is a dependent expression, as in standard C++. Its macro is chosen at the instantiation as 3a.1 says:
the operator macros visible at the definition and those found through the operand types at the point of
instantiation, friends included; if none accepts, the operator functions and the built-in meaning. It expands to
one expression (3.4a), so the code after it is read at the definition without waiting, and a template gives what
the same expression gives outside one. Names in the expansion are looked up as in any template (3a.1): what was
visible at the definition, plus argument-dependent lookup; a macro writes qualified names or interpolates
reflections for anything else.

```cpp
template <class T> int twice(T a) { return (a + a).v * 2; }   // chosen when T is known

namespace geo {
  struct P { int v; };
  consteval operator+(P, P) = add_p;     // after the template; add_p gives  geo::P{ (l).v + (r).v }
}
int r = twice(geo::P{3});                // 12: geo's macro, found through P at the instantiation
```

- **Captures.** In a lambda with a capture-default, what is captured is decided where the lambda is, by the
  standard rules: a variable named in an operand is captured. A local variable that only the expansion names is
  not captured, and its use is an error that names the variable and the operator macro (decided by main
  2026-12-15).

  ```cpp
  void f(int p, int q) {
    auto g = [=](auto x) { return x + p; };   // p is an operand: captured
    g(W{1});                                  // OK
    auto h = [=](auto x) { return x * p; };   // suppose the operator* macro returns  (\(l)).v * q
    h(W{1});                                  // error: 'q' is not captured; operator* named it
  }
  ```
- **Substitution.** In an immediate context (a requires-expression, a constraint, `decltype` in a signature), when
  no operator macro accepts the operands the operator functions and the built-in meaning are tried as usual. When
  the expansion is not a valid expression there, that is a substitution failure, as an invalid operator expression
  is. An exception thrown by the implementation is an error (decided by main 2026-12-15).
- A waiting operator expression in a function's signature is part of the mangled name as written, the same in
  every translation unit.

**Every other macro call** (`name!(...)`, a qualified call, a receiver call, a macro template, a name without
`!`) is looked up and expanded where the template is defined, once. There is no second lookup for it (user,
2026-12-12: "函数中我认为干脆就放弃macro的二步查找，定义处必须可见"). The tokens that replace it are ordinary template
code: they may declare anything, the code after the call sees what they declared, and a member declared by them
can be defined outside the class.

```cpp
struct Pt { int v; };
@std::meta::macro
consteval seq decl_from(seq r, seq name) { return ^^{ int \(name) = (\(r)).v; }; }   // decl_from!(this ..., ...)

template <class T>
int g(T t) {
  t.decl_from!(k);         // expanded here:  int k = (t).v;   (ordinary template code)
  return k;                // OK: k is declared
}
int r2 = g(Pt{4});         // 4

template <class T> struct S {
  static typ!(T) x;        // expanded here (typ! and field! take raw tokens)
  field!(count)            // int count = 0;
  int f();
};
template <class T> int S<T>::f() { return 1; }     // OK: f is known

template <class T> void bad() { later!(1); }      // error here: no macro `later` is visible
```

**A call must not need a type that depends on a template parameter.**

- An argument whose type depends on a template parameter may stand only at a `...` position of the declarations
  found, or at a position whose type is an unconstrained placeholder (`auto`, `auto&`, `const auto&`, `auto&&`)
  when only one declaration found reaches that position and takes the call's number of arguments: that position
  accepts any type, so nothing about the argument's type decides the call, and it is bound as if it were `...`
  (user, 2026-12-15: "如果是模板里面T可以直接绑定..."; "应该是任何类型的参数在只有一个声明时按 ... 绑定"; "任意类型不能绑定到int上").
  The argument count may narrow the declarations, since it is known without types (decided by main 2026-12-15).
  The declaration is chosen, and its implementation receives the argument's analyzed tokens, as at any typed
  position; it cannot ask their type (2.6), and the expansion is checked as template code at the instantiation.
  At any other written type (`int`, `const S&`, a constrained `std::integral auto`) the call is ill-formed: whether
  the argument fits is not known yet. It is ill-formed too when more than one declaration reaches the position.
  Mixing `...` and a written type at one position among the declarations found stays ill-formed (3.4).

  ```cpp
  consteval dbg!(const auto&) = dbg_impl;
  template <class T> void f(T t) { dbg!(t); }   // OK: the only dbg! declaration takes any type; t bound as if by `...`
  consteval sq!(int) = sq_impl;
  template <class T> void g(T t) { sq!(t); }    // error: whether t fits int is not known yet
  consteval two!(auto) = two_a;
  consteval two!(auto, auto) = two_b;
  template <class T> int h(T t) { return two!(t) + two!(t, t); }  // OK: one argument picks two_a, two pick two_b
  consteval show!(const auto&) = show_any;
  consteval show!(const auto&, int) = show_n;
  template <class T> void k(T t) { show!(t, 1); }   // OK: only show_n takes two arguments
  ```
- The receiver: only a declaration with `this ...` binds a dependent receiver (a sole `this auto&&` does not bind
  like `...`). A receiver whose type depends on a template parameter is plain tokens, and adds
  nothing to the lookup: the declarations found must take `this ...`, and one with a written `this` type makes the
  call ill-formed (user, 2026-12-15: "接收者允许后面放不是表达式的，只允许在定义处查找"). A receiver whose type is known is analyzed, and its type's
  namespaces and friends are searched, as in code that is not a template (3.5).
- A macro template whose template arguments depend on a template parameter (`name<T>!(t)`, `fld<T>!()`) cannot
  run at the definition: ill-formed.
- A macro that depends on a template parameter cannot run at the definition, the same as a dependent macro
  template above (user, 2026-12-15: "严格模式报错的原因应该是m!这个是依赖T的"). A macro declared in a class template
  with an implementation that is a member of it (`consteval m!(...) = m_impl;`, `m_impl` a static member of
  `Box<T>`) is such a macro: its implementation is `Box<T>::m_impl`, which exists only in a specialization. The
  call is ill-formed, and the error says that `m!` depends on `T` through its implementation. A macro declared
  there whose implementation does not depend on `T` (one at namespace scope) is not dependent and works. With
  the option the call is read in each specialization and uses that specialization's `m_impl`.
- If a macro that runs at the definition evaluates something that depends on a template parameter (it
  interpolates the value of an argument that names one, for example), that is the error of 3a.4.

```cpp
consteval show!(this int) = show_int;
consteval dump!(this ..., ...) = dump_impl;
consteval pick!(int) = pick_int;
consteval raw!(...) = raw_impl;

template <class T>
void d(T t, int i) {
  i.show!();               // OK: i's type is known
  t.dump!(k);              // OK: expanded here, t is plain tokens
  raw!(t + 1);             // OK: plain tokens
  t.show!();               // error: show!(this int) needs t's type, which depends on T
  pick!(t);                // error: pick!(int) needs t's type
  pick<T>!();              // error: a macro template with a dependent argument
}

consteval typ!(...) = typ_impl;                    // takes raw tokens; gives, say, std::vector<T>
template <class T> typ!(T) f(T);                   // OK: reads as  template <class T> std::vector<T> f(T);
template <class T> using A = typ!(T);              // OK
```

A macro that wants to depend on `T` writes code that does: `if constexpr` or a splice (user, 2026-12-12: "A大多数时候是可以的，然后立即求值的其实我是可以通过定义一个...的去手动推迟…虽然看着十分
别扭但是功能是对的").

**A macro name that depends on a template parameter** cannot be found where the template is defined, so the call
is ill-formed, in every position (user, 2026-12-12: "现在函数内部不能用强制依赖的宏了"). That is a qualified macro
name whose left side denotes a dependent type that is not the current instantiation.

```cpp
template <class T>
struct Box : Base<T> {
  consteval m!(...) = m_impl;          // a member macro; m_impl is at namespace scope (decided by main 2026-12-16, from the front-end review)

  void f(T t) {
    T::name!(t);               // error: T is a dependent type
    decltype(t)::name!(t);     // error
    Base<T>::name!(t);         // error: a dependent base, not the current instantiation

    Box::m!(t);                // OK: Box is the current instantiation; m is found now
    name!(t);                  // OK if name!'s first position is `...`: found and expanded now
  }
};
```

#### With the option

Macro calls in a template are as `recon/spec/behavior.md` 3a.5 says; the text here under which a typed call whose
argument type is not known waited as one operand is removed (decided by main 2026-12-16, from the front-end review). In a part read at the definition, a call
whose choice needs a type that depends on a template parameter is ill-formed, in both modes (decided by main
2026-12-15, from clang-fe's question). A macro name that depends on a template parameter is allowed in a part read
late (3a.8, decision 4).

```cpp
consteval show!(int) = show_int;
consteval show!(Pt)  = show_pt;
template <class T> void dump(T t) { show!(t); }    // with the option: show!(Pt) for dump(Pt{})
                                                   // by default: error, show! needs t's type

consteval seq fld_impl(seq, seq) { return ^^{ int extra = 3; }; }
template <class U> consteval fld!(...) = fld_impl;
template <class T> struct S { fld<T>!() };
// by default: error: fld<T>! cannot run at the definition, its template arguments depend on T
// with the option: OK; S<int> has a member extra

template <class T> void p(pick!(T) x);             // error in both: deducing T needs the parameter type
```

### 3a.6 `typename` and `template`

With the option and `-frelaxed-dependent-names` (behavior.md 3a.6), `typename` and `template` may be left out
before a dependent name in a part read at the instantiation, since what the name is is known there (user, 2026-12-14: "我认为可以允许省略"). A part that leaves one
out is read at the instantiation even when it holds no block or macro. By default they are needed, as in standard
C++.

```cpp
template <class T> void f(T t) {
  T::type x;           // with both options: OK, means typename T::type x;   by default: error
  t.get<0>();          // with both options: OK, means t.template get<0>();  by default: error
}
```

### 3a.7 The differences at a glance

| | By default | With `-fexperimental-macro-support` |
|---|---|---|
| Inside of a template | read once, at the definition | read for each specialization, when C++ instantiates it (3a.2) |
| A plain block in a template | runs at the definition, once; cannot depend on a template parameter (3a.3) | runs for each specialization |
| Code after a plain block | sees what it injects | sees what it injects |
| Injected member defined outside the class | OK | OK, matched at the instantiation |
| `current_input()` in a plain block | sees what follows (2.9) | sees what follows (2.9) |
| `(consteval { })` using `T` | error (3a.4) | OK in a part read late; runs once per specialization |
| `(consteval { })` and macro calls that run in a part read late | run once, at the definition | run once for each specialization |
| Macro template with dependent arguments (`fld<T>!()`, `name<T>!(t)`) | error (3a.5) | OK in a part read late |
| Macro call whose written type meets a dependent argument or receiver | error; only operator expressions wait (3a.5) | chosen when the part is read |
| Dependent operator expression in a function's declaration | allowed where an expression stands (3a.5) | the same (3a.8, 1) |
| Macro name that depends on `T` (`T::name!(t)`) | ill-formed (3a.5) | allowed in a part read late (3a.8, 4) |
| `typename` / `template` before a dependent name | required | may be left out in a part read late (3a.6) |
| Errors in a part with a block or macro | reported at the definition, where it is read | reported at the instantiation; never-instantiated templates unchecked there |
| Names, dependent bases, operator macros | 3a.1 | 3a.1 |

### 3a.8 Decisions on the option (user, 2026-12-14)

1. **A macro call in a template's declaration whose choice needs a dependent type** follows the default rules (3a.5): a call whose choice
   needs a type that depends on a template parameter is ill-formed, as 3a.5 says, also where an expression stands,
   as in `template <class T> decltype(pick!(T{})) g(T);` (before: allowed and chosen when `T` is known; decided by main 2026-12-16, from the front-end review).
   A call that choosing the template or deducing its arguments needs (`void p(pick!(T) x);`) is an error, as by
   default. User: "我认为可以，因为本身这个不应该算是需要的一部分，这块定义和措辞可能需要修改，可以记录一下". To do: reword
   3a.2's "read at the definition" so that it names what choosing and deducing use, not whole declarations.
2. **Constructs in a part read late run once for each specialization.** A `(consteval { })` block or macro call
   there that defines something in a namespace defines it again for the next specialization, which is an error, as
   it would be in code that is not a template. User: "我认为可以".
3. **The preprocessor context** (3.9) of a construct that runs in a part read late is that of the place where the
   construct is written in the template definition, not the point of instantiation. It should agree with
   `std::source_location`; both are defined in 0.3a. User: "我认为应该是
   定义处，这个应该和source location一致，我认为对于source location需要有更明确的定义，现在是不准确的".
4. **A macro name that depends on a template parameter** (`T::name!(t)`) is allowed in a part read late: it is
   looked up when the part is read, with `T` known. User: "允许".
5. **A decorator on a friend declaration** that names an entity not depending on the template's parameters runs
   once, when the member list is first read (the first instantiation). User: "接受".
6. **The two modes do not mix.** A module or precompiled header built with `-fexperimental-macro-support` cannot be
   used by a translation unit built without it, nor the other way round: that is an error. User: "绝对不行，这两个应该
   被认为是完全不同的版本".

## 4. Native compile-time code

Compile-time code normally runs in the compiler's constant evaluator. Native compile-time code is ordinary
compiled code, which the compiler loads and calls while it compiles. It runs on the machine that compiles
(Linux and Windows hosts).

Constant evaluation in this fork is the ByteCode evaluator (user, 2026-12-03: "如果确定sema没问题就全走sema，没有理由用经典的"). Native calls and the evaluator primitives (17.6) exist only there; with `-fno-experimental-new-constant-interpreter` they are not available, and that is not a gap (decided by
main, following the user's choice of the evaluator).

Native code is compiled for the compiler's machine (user: "只可能以编译器所在机器和选项编译"). Which options it is compiled with is the build system's business (user, 2026-12-14: "这个不应该是给构建系统的实现问题吗？比如在cmake中要配置native采用什么选项"): the default is the program's options as far as they fit the compiler's machine (4.5: all of them for the same target; for another, all but the options that choose the target machine, its system, its toolchain and its runtime), and `-Xnative` and the build system's settings change them. The program's C runtime choice does not reach it: on Windows the build system (4.6) compiles native code with the dynamic runtime whatever the program uses (`-fms-runtime-lib=static` included). Code that mixes the debug and the release runtime in one native link is refused, as MSVC's own linker refuses it (decided by main, 2026-12-13).

The whole feature is these parts:

- where the native code comes from: native versions of modules, compiled by the build system (4.1);
- `wire<T>`, which says how a value of type `T` is copied across (4.2);
- two built-in decorators: `@native_consteval` on a declaration in the program, and
  `@native_consteval_implementation` on the function in the native code (4.3).
- asking the compiler from native code (4.4);
- modules of the program that are native code too, built like the program's other modules: `native` and `target`
  modules (4.5).

### 4.1 Where the native code comes from

Native code is always the native version of modules (4.5), of the program or of libraries it uses; there are
no separately built native binaries. The build system compiles those versions and gives them to the compiler,
with options it writes itself (not by hand):

```
-fnative-module-file=geo.pcm           a compiled module file of a native version (may be given several times)
-fnative-macro-lib=./libgeo.so         a native library built from those versions (may be given several times)
-fnative-cache-path=dir                where generated code is kept; how is up to the implementation
-fnative-calls=in-process|isolated|none
                                       where native calls run: in the compiler (the compiler's default) or in a
                                       helper process, so that a crash or hang of native code does not take the
                                       caller down (clangd's default); none runs no native call
-fnative-calls-override=default|permissive
                                       what a module's own request may change (below): default lets it only move
                                       its calls from in-process to isolated; permissive lets it also ask for
                                       in-process when the global setting is isolated
```

What the compiler does with them:

1. It generates a translation unit for each native module whose functions are called; the unit imports that
   module (with its partitions) and nothing else. The native code is what is visible there. So a native
   function, and every type named in a call, is found in that translation unit by its qualified name under the
   ordinary rules; in particular it has to be exported from its module or reachable from it.
2. The code generated from that translation unit is linked with the native libraries, and loaded. This happens
   at most once in a compilation, the first time a native function is called.
3. A specialization of a template is instantiated in that translation unit the first time it is needed (4.3).
   What is generated for it is kept in the cache directory and used again by later compilations.

An error while generating code from the module files is an error of the translation unit being compiled.

**A module's own policy.** A native module may ask where its calls run, in its interface:

```cpp
export native target module jreflect;
using enum std::meta::native::execution_policy;           // in_process, isolated
std::meta::native::request_execution_policy!(isolated);   // this module's calls run in the helper process
```

The macro is a consteval block around the function of the same name, which may be called directly:
`consteval { std::meta::native::request_execution_policy(std::meta::native::execution_policy::isolated); }`.
`execution_policy` is an `enum class` with the values `in_process` and `isolated`; the macro takes the same
value as the function. The request is kept with the module's interface, so the compiler
knows it before the module's first call; it holds for all of the module's functions, which share one loaded
library and its state, partitions included. Asking twice in one module (in any of its units) with different
values is an error; the same request twice is not. A request outside a module interface unit (a plain
translation unit, a module implementation unit) is an error: there is nothing to keep it with. In a module without
native code the request has no effect, and the compiler warns (`-Wnative-policy-unused`; decided by main 2026-12-16).

| global `-fnative-calls=` | module asks `isolated` | module asks `in_process` |
|---|---|---|
| `in-process` (default) | isolated | in-process |
| `isolated` (clangd) | isolated | isolated; in-process with `-fnative-calls-override=permissive` |
| `none` | not run | not run |

A request that the setting does not grant leaves the module on the global setting, with a warning naming the
module and the option that would grant it (`-Wnative-policy-not-granted`, which clangd turns off). Calls
of a module without a request follow the global setting. All isolated calls of a compilation share one helper
process (decided by main 2026-12-15, from the user's design: in-process by default, a module may only tighten
it unless the build allows more).

A native call starts in the compiler's working directory, in both modes. Changes the call makes to the
process's working directory, or to the dispositions of the signals the compiler relies on (`SIGCHLD`, `SIGPIPE`,
`SIGINT`, `SIGTERM`, `SIGHUP`, `SIGQUIT`; on Windows the C runtime's `SIGINT`, `SIGTERM` and `SIGBREAK`), do not
outlast the call: the compiler puts them back when it returns, so native code may `chdir` or ignore `SIGCHLD`
without breaking the compiler's own outputs or its later native builds. The other dispositions (fault signals,
timers, user signals) are the native code's, as in a program: a runtime such as a JVM may keep its handlers,
chaining to the compiler's for faults it does not handle. Other process-wide state (environment, locale,
floating-point mode, threads the call starts) is the native code's own business too (decided by main
2026-12-15, from clang-native-2's sweep).

**Linking and loading.** A native library is linked with what its modules' native versions need: the libraries
named in its native options (`-Xnative -lsqlite3`, `target_native_link_libraries`) and the native versions of modules
of other libraries it imports. Shared libraries it depends on are found when the compiler loads it: the build
system passes their locations (as run paths where the system has them; on Windows the compiler adds their
directories to the places it loads libraries from). A library that cannot be loaded is an error naming it and
the library that needs it.

Code built by another compiler, or available only as a binary, is used from a native module like any library:
the module declares its functions (for example `extern "C"`) and links it.

### 4.2 `wire<T>`: which types can cross

Values are copied between the compiler and the native code. What goes over is always a `wire_data`: one
arithmetic value, one string, or a list of `wire_data`. Whether a type `T` can cross is decided by one template:

```cpp
template <class T> struct wire;          // not defined: T cannot cross

template <> struct wire<geo::point> {
  static constexpr wire_data  to(const geo::point& p);      // T -> wire_data
  static constexpr geo::point from(const wire_data& d);     // wire_data -> T
};
```

**The rule.** `T` crosses exactly when `wire<T>` is defined and has these two static member functions (a type
with only `to` can be sent in one direction, see `translate_wire` below). `T` is
a type without top-level `const` or `volatile`, and without reference except as said next. A reference type or a
pointer type crosses only as an argument, through `translate_wire` (below): the value is sent, and it is never read
back as a reference or a pointer.
`wire` and `wire_data` are in `std::meta`.

**What the library defines.** `wire<T>` for:

- the arithmetic types (`bool`, the character types, the integer types, the floating-point types);
- the enumeration types, sent as the value of the underlying type;
- `std::string`;
- the standard containers, `std::pair`, `std::tuple`, `std::optional`, when their element types cross;
- `std::expected<T, E>` when `T` and `E` cross.

A view (`std::string_view`, `std::span` and the like) holds a pointer and cannot be read back on the other
side. It can be sent as an argument through `translate_wire` (below), and never returned.

For every other type the user defines it: by hand, with `@wire` on the class, or with `implement_wire<T>!()`
for a class that cannot be changed.

**Types that exist only at compile time** cross only through their native counterparts: `std::meta::info` as
`std::meta::native::info` and token sequences as `std::meta::native::token_sequence` (4.4), each valid only
during the native call. Classes that hold them do not cross: the code around the call wires such a class or maps
it itself (user, 2026-12-12: "这个我不认为是问题，需要外层把这个wire好，或是处理好映射").

**`std::meta::wire_data`.** An opaque type. Unlike `info` it is an ordinary type: the native code uses it at run
time. Its size and alignment are those of `void*`.

```cpp
namespace std::meta {
  class wire_data {                                        // sizeof(wire_data) == sizeof(void*)
  public:
    constexpr wire_data(arithmetic auto v);                // one arithmetic value
    constexpr wire_data(std::string_view s);               // one string
    static constexpr wire_data list(std::span<const wire_data>);   // a list

    template <class T> constexpr T as() const;             // T arithmetic or std::string
    constexpr std::size_t size() const;                    // length of the list
    constexpr wire_data operator[](std::size_t) const;     // an element of the list
    constexpr bool is_number() const;                      // what it holds: one arithmetic value,
    constexpr bool is_string() const;                      //   one string,
    constexpr bool is_list() const;                        //   or a list (decided by main 2026-12-20)
  };
}
```

- Copying a `wire_data` copies all of it.
- `as<T>()` for an arithmetic `T` gives the value if `T` can represent it exactly, whatever arithmetic type it
  was made from. This matters when the two machines differ: a `long` that does not fit the other side's `long`
  is an error, not a wrong value.
- A wrong use throws `std::meta::bad_wire`: `as<T>()` on a list, on a string for an arithmetic `T`, on a value
  `T` cannot represent; `size()` or `[]` on something that is not a list; an index out of range.
- How it is built (user ruling, 2026-12-11: "我认为应该按照这个做"): a `wire_data` is one block of raw memory
  (17.6) holding its encoded bytes. Each scalar is one raw store; `list` copies its elements' bytes with one raw
  copy; no `std::string` is built. The native call is given the block's address and length: in process the
  native side reads the block in place, isolated the compiler copies it to the helper. The interface above does
  not change.
- A `wire_data` holds allocated memory, so it lives only inside one evaluation:

```cpp
constexpr wire_data d = wire<int>::to(1);   // error: the allocation outlives the evaluation
```

**A specialization written by hand:**

```cpp
template <> struct wire<geo::point> {
  static constexpr wire_data to(const geo::point& p) {
    return wire_data::list({ wire<double>::to(p.x), wire<double>::to(p.y) });
  }
  static constexpr geo::point from(const wire_data& d) {
    return { wire<double>::from(d[0]), wire<double>::from(d[1]) };
  }
};
```

**`@wire`** is a decorator on a class that writes this specialization, after the class. It takes the class apart
like a structured binding, so every member has to be public: with elements `e0 ... en` of
types `E0 ... En`,

- `to` gives the list `{ wire<E0>::to(e0), ..., wire<En>::to(en) }`;
- `from` gives `T{ wire<E0>::from(d[0]), ..., wire<En>::from(d[n]) }`.

```cpp
namespace geo {
  @wire struct point { double x, y; };          // defines wire<point>: two doubles

  @wire struct shape {                          // defines wire<shape>: a string and a list of points
    std::string name;
    std::vector<point> pts;
  };

  @wire struct handle { void* p; };             // error: wire<void*> is not defined (element p)

  @wire template <class T> struct tagged { T value; int tag; };
  // nothing yet; wire<tagged<int>> is defined when tagged<int> is first formed (on_substitution, 12.3)
}
```

`@wire` on a class for which `wire` is also specialized by hand is an ordinary redefinition error.

**`gtl::implement_wire<T>!()`** is a library macro for a class that cannot be changed (a third-party class). It
writes the same specialization, at namespace scope. `@wire` on a class is `implement_wire` for that class,
placed after it.

```cpp
gtl::implement_wire<third::vec3>!();      // at namespace scope: defines wire<third::vec3>
gtl::implement_wire<third::secret>!();    // error: member `key` is not public; write wire<third::secret> by hand
```

**Names.** The two sides are matched by name: a type on one side corresponds to the type with the same
qualified name on the other. Usually that is the same class, because both sides import or include it. `@wire`
and `implement_wire` may be given a qualified name; it says under which name *this* class is known, and
declares that name as an alias of the class. Without it, the class is known under its own name.

```cpp
namespace app {
  @wire(geo::point) struct pt { double x, y; };     // also declares:  namespace geo { using point = app::pt; }
}
gtl::implement_wire<third::vec3>!(geo::vec3);       // the same for a class that cannot be changed
```

On a class template the name declares an alias template with the same template parameters, once, at the
decorated declaration. Each specialization is then known under that name with its arguments.

```cpp
@wire(geo::tagged) template <class T> struct tagged { T value; int tag; };
// also declares:  namespace geo { template <class T> using tagged = ::tagged<T>; }
// tagged<int> is known as geo::tagged<int>
```

**`translate_wire<T>`: a type that is read as another type.** Some types can be written to a `wire_data` but
not read back as themselves in the native code: a view would point at nothing, and a consteval-only type does
not exist there. For such a type, `wire<T>` has only `to`, and `translate_wire<T>` names the type the native
code gets instead.

```cpp
namespace std::meta {
  template <class T> struct translate_wire;             // not defined: T is not translated

  template <> struct wire<std::string_view> {           // only `to`: written as a string is written
    static constexpr wire_data to(std::string_view s) { return wire_data(s); }
  };
  template <> struct translate_wire<std::string_view> { using type = std::string; };
}
```

When a `T` is to be sent to the native code and cannot be read there (`wire<T>` has no `from`), the compiler
looks for `translate_wire<T>::type`. If it is found, the native code has `type` wherever the call has `T`:

- a parameter of type `T` is a parameter of type `type` in the native function, and functions are matched (4.3)
  with the name of `type` in that place;
- a template type argument `T` is passed as `type`;
- the value is written with `wire<T>::to` and read with `wire<type>::from`. That the two agree is the
  responsibility of whoever writes `wire<T>::to`.

If it is not found, `T` cannot cross. A result goes the other way and is read with `wire<T>::from`, so a type
without `from` cannot be a return type.

```cpp
// compiler side
@native_consteval consteval int count(std::string_view s);
@native_consteval template <class T> consteval int text_size(T t);

// native side
@native_consteval_implementation int count(std::string s) { return int(s.size()); }
@native_consteval_implementation template <class T> int text_size(T t) { return int(t.size()); }

static_assert(count("abc") == 3);
static_assert(text_size(std::string_view("ab")) == 2);     // the native code instantiates text_size<std::string>
@native_consteval consteval std::string_view name();       // error: std::string_view cannot be returned
```

The library defines this for `std::string_view` (read as `std::string`) and `std::span<T>` (read as
`std::vector<T>`).

A pointer type is sent the same way, when the user defines it; the library defines none, since a `const char*`
need not point to a string:

```cpp
template <> struct std::meta::wire<const char*> {
  static constexpr wire_data to(const char* s) { return wire_data(std::string_view(s)); }
};
template <> struct std::meta::translate_wire<const char*> { using type = std::string; };

@native_consteval consteval int count(const char* s);                 // compiler side
@native_consteval_implementation int count(std::string s) { return int(s.size()); }   // native side
static_assert(count("abcd") == 4);
@native_consteval consteval const char* name();                       // error: a pointer cannot be returned
```

A reference type is sent the same way, so that a parameter can be written `const T&` and passed by value. The
library defines none:

```cpp
template <> struct std::meta::wire<const shape&> {
  static constexpr wire_data to(const shape& s) { return wire<shape>::to(s); }
};
template <> struct std::meta::translate_wire<const shape&> { using type = shape; };

@native_consteval consteval double len(const shape& s);               // compiler side
@native_consteval_implementation double len(shape s) { /* ordinary code */ }   // native side
```

Which `translate_wire<T>` is used is decided where the compiler forms the native call: for a call in a
template, at the instantiation. `translate_wire` is used only there, on the compiler's side; the native code
does not need it. A specialization of `translate_wire` is an ordinary class template specialization: one
definition in the program, as for any other.

**How `@wire` is declared.** What is written after `@` is a library macro `std::meta::wire` (13.3). It exists
next to the class template `wire<T>`: macros and other names do not hide each other (3.5). A macro, because
its argument is a name that may not be declared yet, not an expression. It expands to a use of a metafunction,
which is declared as well and can be used directly, for example to write one's own decorator:

```cpp
namespace std::meta {
  consteval decorator_result wire_as(info cls, std::string_view name);     // the metafunction
  consteval wire!(...) = /* @wire -> the class's own name;  @wire(geo::point) -> "geo::point" */;
}

consteval decorator_result my_wire(info c) { return std::meta::wire_as(c, "geo::point"); }   // forwarding
```

### 4.3 `@native_consteval`: a consteval function that runs natively

In the program, the function is declared without a body. Calling it at compile time runs the function of the
same name in the native code.

```cpp
namespace geo {
  @native_consteval consteval double area(shape);
}

static_assert(geo::area(tri) == 6.0);       // runs the native geo::area
```

A native call runs only in a constant evaluation that C++ requires: a consteval block, an immediate
invocation, the initializer of a `constexpr` or `constinit` variable, a template argument, a `static_assert`,
and the like. Put in the standard's terms: a native call runs only in an evaluation whose failure to be a constant expression makes the program ill-formed. A native function is consteval, so its call is such an evaluation wherever it is written, the initializer of a `const` variable that is not `constexpr` included (below). An evaluation the compiler only tries, to learn whether something happens to be a constant (folding), does not
run it. A native function is consteval, and a `constexpr` function that calls one becomes consteval (6a), so a
call of native code is always part of an immediate invocation or of another required evaluation, and runs there,
also in the initializer of a `const` variable that is not `constexpr`: with
`@native_consteval int count(std::string_view s);`, `const int n = count("abc");` runs `count` (user, 2026-12-14:
"可以这样", review item [1.3]). So in
`consteval { for (auto [n, v] : cfg::load(path)) ... }` the native code runs once, when the block runs (0.1;
decided by main, 2026-12-13).

In the native code:

```cpp
export namespace geo {
  @native_consteval_implementation double area(shape s) { /* ordinary code */ }
}
```

Both decorators are declared in `std::meta` in the same way as `@wire`: a macro for what is written after `@`,
and a metafunction it expands to, which can be used directly.

```cpp
namespace std::meta {
  consteval decorator_result native_consteval_as(info f, std::string_view name);
  consteval decorator_result native_consteval_implementation_as(info f, std::string_view name);
  consteval native_consteval!(...) = /* ... */;
  consteval native_consteval_implementation!(...) = /* ... */;
}
```

The two metafunctions are implemented by the compiler. Together they do the whole translation. The user provides
`wire<T>` for the types and nothing else; how a call crosses is not open to the user.

**What each decorator requires.**

- `@native_consteval`: a consteval function or function template at namespace scope, declared without a body. Every parameter
  type and the return type cross; `void` as return type is fine. The decorator defines the function; a later
  definition is a redefinition.
- `@native_consteval_implementation`: an ordinary function or function template at namespace scope, with the same
  requirement on its types. It may be a declaration whose definition is in another unit of the same native
  version (an implementation unit), as an ordinary function may be (decided by main 2026-12-18, with 4.5's
  declaration without a body). The function stays what it is and can be called as usual; the decorator only
  makes it available to calls from the compiler.

```cpp
@native_consteval consteval void* p(int*);                          // error: a pointer is returned, and int* has
                                                                    //   no translate_wire
@native_consteval consteval double bad(shape) { return 0; }         // error: it has a body
```

Values are copied. A parameter of reference or pointer type is an error unless its type has a `translate_wire`
(4.2); then its value is sent. A reference or a pointer as return type is an error.

```cpp
@native_consteval consteval double len(const shape&);               // error, unless shape's wire has a translate_wire (4.2)
@native_consteval consteval int& first(std::vector<int>);           // error: returns a reference
@native_consteval consteval std::vector<int> filled();              // OK
```

Only functions and function templates at namespace scope, for now. Member functions are not supported, static
ones included. This is shelved, not refused for good: `this`, a non-const pointer above all, needs rules of its
own first (user, 2026-12-12: "之后可以支持…现在先搁置…指针特别是非const指针具体如何支持是问题。需要特殊规则").

```cpp
struct shape {
  @native_consteval consteval double area(this shape self);          // error: a member function
};
@native_consteval consteval double area(shape);                      // write it like this
```

**What a call does.** For `geo::area(tri)`:

1. In the compiler, every argument is turned into a `wire_data` with `wire<P>::to`.
2. The native function is looked for (see *Matching* below). Native code is loaded if it is not yet.
3. In the native code, every argument is rebuilt with `wire<P>::from`, the function runs, and its result is
   turned into a `wire_data` with `wire<R>::to`.
4. In the compiler, the result is rebuilt with `wire<R>::from` and is the value of the call.

Every evaluation of a call runs the native function again; results are not remembered.

In a template, a call that depends on no template parameter and is evaluated when the template is defined is
evaluated only there: every instantiation uses that value, whether the call is in a function body, a static
member's initializer, a `static_assert` or a variable template. An enumerator's value is not evaluated at the
definition; its call runs at the first instantiation, and later instantiations use that value. A function
body is the exception that follows from C++26's escalation (P2564): in a function template or lambda that is
`constexpr`, the check whether the call is a constant on its own is a tried evaluation, which runs no native
call (above); so the call counts as not a constant, the function becomes `consteval`, and each call of the
function runs its body, native call included. By 6a the same holds for every `constexpr` function, one that is
not a template or lambda included. In a function that is not `constexpr`, the call must be a constant where it
is written and runs once:

```cpp
template <class T> int g() { return ct::next(); }             // not constexpr: one call, at the definition
template <class T> constexpr int f() { return ct::next(); }   // escalates to consteval
int x1 = g<int>(), x2 = g<int>(), x3 = g<long>();   // 1 1 1
constexpr int y1 = f<int>(), y2 = f<int>();         // 2 3: each evaluation of f runs its body
constexpr int k() { return ct::next(); }            // not a template: escalates too (6a)
constexpr int z1 = k(), z2 = k();                   // 4 5
```

A call in a part that is read
only at instantiation (any part in the permissive version, 3a) is evaluated with each instantiation, like any
call there; a default member initializer is evaluated for each object (decided by main 2026-12-15, from
clang-native-2's sweep, which found 1, 2 or 3 calls depending on the place). A default template argument and a
requires-clause are substituted for each specialization, so a call in one runs for each (decided by main 2026-12-16,
from the feature probe):

```cpp
template <class T> struct S { static constexpr int id = ct::next(); };   // ct::next is native, counts calls
int a = S<int>::id, b = S<long>::id;   // one call, at the definition: a == b
                                       // (with -fexperimental-macro-support: one per specialization, a != b; 3a.2)
```

**Matching.** A function is known under its own qualified name. A call runs the native function that is known
under the same name and has the same parameter types and return type, the types being compared by the names
they are known under (4.2).

Either decorator may be given a qualified name. It says under which name *this* function is known, not which
function on the other side to look for, and it declares that name as another name for the function. A name that is the
function's own qualified name is the same as no name: nothing more is declared.
A leading `::` changes nothing: `::geo::area` and `geo::area` are the same name.
The native function is found by ordinary name lookup in the native code, so a name reached through an inline
namespace, a using-declaration or a namespace alias counts: `namespace geo { using impl::area; }` makes `impl::area`
known as `geo::area` too.

```cpp
namespace geo {
  @native_consteval_implementation(geo::area)       // the same as @native_consteval_implementation:
  double area(shape s) { /* ordinary code */ }      //   geo::area is not declared a second time
}
```

```cpp
namespace fast {
  @native_consteval_implementation(geo::area)       // this function is known as geo::area;
  double area_impl(geo::shape s) { /* ... */ }      //   geo::area(s) is a call of it
}
namespace app {
  @native_consteval(geo::area)                      // this one too: calling app::a runs fast::area_impl
  consteval double a(geo::shape);
}
```

**Templates.** The template arguments are passed along, all of them, the deduced ones too. A type argument is
looked up by its name in the native code and filled in, and so is an argument that is a template
(`count<std::vector>`); a value argument is sent like a function argument, so its type must cross. No pointer or reference crosses as it is. A type argument that is a pointer or reference type is replaced by its
`translate_wire` type, as a function argument of that type is (4.2): `text_size("abcd")` with `T = const char*`
calls the native `text_size<std::string>`; without a `translate_wire` it is an error. A non-type template argument
of pointer or reference type cannot be sent (user, 2026-12-14: "这种情况应该要translate wire一下，不应该允许这个",
review item [3.16]): across, a pointer or reference arrives as its `translate_wire` type (4.2), which the native template's parameter of the same pointer or reference type cannot take; such a call is an error (decided by main, 2026-12-13). The native template is the one known under the same name with the same template
parameters and parameter types. Its specialization is instantiated when it is first needed (4.1).

```cpp
@native_consteval template <class T, int N> consteval double norm(vec<T> v, int k);     // the program
@native_consteval_implementation template <class T, int N> double norm(vec<T> v, int k) { ... }   // native

static_assert(norm<double, 3>(v, 2) == 5.0);
// the native norm<double, 3> is instantiated: `double` is looked up there, 3 is sent over; then (v, 2) is sent

@native_consteval template <class... Args> consteval std::string const_fmt(std::string fmt, Args... args);
static_assert(const_fmt("{} {}", 1, 2.5) == "1 2.5");      // the native const_fmt<int, double>
```

**Errors at a call.** Each is an error at the call that is being evaluated:

| situation | error |
|---|---|
| no native code was given on the command line | says so, names the function |
| the native code has no function known under the name | says so |
| it has the name, but not with these parameter types and return type | lists the ones it has |
| a type argument of a template has no type of that name in the native code | names the type |
| instantiating the native specialization fails | the errors of that instantiation |
| `std::meta::bad_wire` leaves `to` or `from` on either side | names the type whose `wire` threw |

**Failing on purpose.** A native function that can fail returns `std::expected`. An exception that leaves a
native function crosses only if its type does; then it is thrown at the call, as the type known under the same
name. Otherwise the call is an error of the compiler, which no handler can catch.

```cpp
@native_consteval consteval std::expected<double, std::string> parse(std::string);   // the usual way

@wire struct bad_input { std::string what; };
// native:  throw bad_input{"..."};          -> thrown at the call as bad_input, can be caught there
// native:  throw std::runtime_error("..."); -> error: an exception that cannot cross left the native function
```

### 4.4 Asking the compiler from native code: `std::meta::native`

During a native call, native code can ask the compiler about the program, using the same names as
`std::meta`. The names are in `namespace std::meta::native`, from `<meta>`.

In short:

- `std::meta::native::info` is a handle to a reflection, valid only during the native call in which it was
  obtained; using it later throws `native::exception`. It is comparable and hashable, and `wire<info>` exists,
  so a native function may take reflections: the program passes `^^T`, the native side gets the handle.
- Only the compiler makes the handles (`native::info`, `native::token`, `native::token_sequence`,
  `native::access_context`): their constructors from the compiler's raw values are not accessible to the
  program. `info{}`, `token{}` and `token_sequence{}` are the null reflection, the null token and the empty
  sequence (decided by main 2026-12-20).
- Every read-only function of `std::meta` exists in `native` under the same name and with the same meaning,
  taking and returning `native::info`; `std::vector<info>` for ranges, `std::string` for text, a `native::`
  `access_context` (`current()`, `unchecked()`, `.scope()`) for access. `current()` is the place of the call.
- `extract<T>(r)` works for a `T` that crosses; `substitute` works as in `std::meta`.
- Three functions are new, and exist in both `std::meta` and `std::meta::native`: `lookup`, `depends_on`,
  `error_in_file`. `error_at` taking a reflection is added as well.
- What the compiler shows is what a consteval call at the same place sees: declarations above the call.
- Nothing that changes the program (`queue_injection`, `define_aggregate`, annotations, ...) exists in `native`:
  native code returns what it wants generated, and the consteval caller injects it.
- Reflection is performance-critical (user, 2026-12-11: "这些反射什么的都要把性能优化好"): queries from either side
  are expected to cost about what the compiler's own lookup costs.
- The compiler answers a query directly, with the same compiler code that implements the `std::meta`
  function: it never builds a call and hands it to the constant evaluator (user, 2026-12-11: "就完全不应该有隐式
  返回常量求值器的操作"; then "native answer那个操作时需要的，但是不是现在而且绝对不应该隐式做"): evaluating on the
  compiler side from native code may come later as an explicit operation, never as a hidden step of a query.
  `extract<T>`, `reflect_constant` and `gtl::literal_value` are about structural types, not about `wire` (user,
  2026-12-11: "我认为可能不该混淆两个，extract喝structural type有关，而wire和native调用相关"). A reflection holds a
  value of a structural type (chapter 16), and the compiler reads and builds that value directly, by what the
  language says about the type: scalars, enumerations, arrays, and classes all of whose members and bases are
  public, member by member in order (so `std::pair` and `std::array` need no code of their own); `info` and
  token sequences as their native counterparts. The compiler knows no library type by name. For a type that is
  structural through its `structural_interface`, the value held is `R`: `extract<T>` gets `R` from the compiler
  and calls `from_structural` in the native code; `reflect_constant` and `gtl::literal_value` call
  `to_structural` in the native code and give the compiler `R`. The compiler evaluates only what forming a
  template argument evaluates (user, 2026-12-11: "我认为都应该允许，因为反射和extract本质上都是变成模板"):
  `reflect_constant` makes the argument object from `R` with `from_structural`, once per distinct `R`, and checks
  `to_structural(from_structural(R)) == R` (chapter 16); `extract<T>` of a variable whose value has no `R` yet
  evaluates `to_structural` on that value once, as forming `X<var>` would. Nothing else is evaluated.
  `wire<T>` is only for the arguments and the result of a native call (4.2). The compiler never reads a standard library's private members. `substitute` instantiates, as in `std::meta`, without evaluating anything on the
  way back.
- A native call may happen inside a native call (the compiler evaluates code that calls another native
  function while answering); this works.
- `native::exception` (derived from `std::exception`, with `what()` and `where()`) leaving a native function is
  thrown at the call as a `std::meta::exception` with that message, at `where()`.

**Token sequences in native code** (user, 2026-12-08: "我认为可以，你先按照这个方向"; "大概就是meta在native侧的对应").
`std::meta::native::token_sequence` and `std::meta::native::token` are the native counterparts of chapter 1's
types, the way `native::info` is the counterpart of `info`:

- They are valid only during the native call in which they were obtained, like `native::info`; using one later
  throws `native::exception`.
- Every read-only operation of `std::meta::token_sequence` and `std::meta::token` exists with the same name and
  meaning (size, indexing, `subseq`, equality, iteration, a token's kind, spelling and value,
  `source_text_of`, `display_string_of`), and so do the functions that build sequences without changing the
  program: `+`, `tokenize`, `id`, `str_lit`, `symbol_of`, and the rest of 1.3 and 1.5.
- A token that holds an entity or a value (from interpolation or `tokenize`) gives that entity as a
  `native::info`.
- `wire<token_sequence>` exists in both directions: the program passes `^^{ ... }`, and the native function
  receives a `native::token_sequence`; a native function returns a `native::token_sequence`, and the program
  receives a `std::meta::token_sequence` that it can inject. The tokens keep their source locations, so
  `error_at` on a token works on the native side and reports at that token.
- As for the rest of `native`, nothing changes the program: native code returns tokens, and the consteval caller
  injects them.

```cpp
// native version
@std::meta::native_consteval_implementation
std::meta::native::token_sequence getters(std::meta::native::token_sequence fields) {
  using namespace std::meta::native;
  token_sequence out;
  for (auto f : gtl::split_commas(fields))
    out = out + tokenize("auto get_" + source_text_of(f) + "() const { return ") + f + tokenize("; }");
  return out;
}

// program
@std::meta::native_consteval consteval std::meta::token_sequence getters(std::meta::token_sequence);
struct P { int x, y; consteval { queue_injection(getters(^^{ x, y })); } };   // P::get_x(), P::get_y()
```

```cpp
// native/gen.cppm
@std::meta::native_consteval_implementation
std::string fields_csv(std::string type_name) {
  using namespace std::meta::native;
  auto here = access_context::current();
  info t = lookup(here.scope(), type_name);           // what the name means at the call
  if (t == info{}) throw exception("no type " + type_name, here.scope());
  std::string out;
  for (info m : nonstatic_data_members_of(t, here))
    out += identifier_of(m) + ",";
  return out;
}

// src/main.cpp
struct Row { int id; std::string name; };
@std::meta::native_consteval consteval std::string fields_csv(std::string);
static_assert(fields_csv("Row") == "id,name,");      // OK
constexpr auto e = fields_csv("Nope");               // error: no type Nope (at the call)
```

```cpp
// native: a reflection as a parameter
@std::meta::native_consteval_implementation
std::string return_of(std::meta::native::info f) { return display_string_of(return_type_of(f)); }

// program
@std::meta::native_consteval consteval std::string return_of(std::meta::info);
double area(int);
static_assert(return_of(^^area) == "double");        // OK
```

**`lookup(scope, name)`** looks `name` up at `scope` by ordinary unqualified lookup, as if written there; a
qualified name (`"std::vector"`) is looked up as written. The result is `info{}` when nothing is found; an
ambiguous or overloaded result throws (`lookup` gives one entity). `lookup(scope, tokens)` in `std::meta`
(text in `native`) takes a type-id or an id-expression, `std::vector<int>` included. Tokens or text that are
neither give `info{}`, like a name that is not found: `Nope<int>` reads as neither when `Nope` is not declared,
so the two cases cannot be told apart (decided by main, 2026-12-12).

```cpp
namespace app { struct Config {}; consteval { static_assert(std::meta::lookup(^^app, "Config") == ^^Config); } }
static_assert(std::meta::lookup(^^::, "Nope") == std::meta::info{});
static_assert(std::meta::lookup(^^::, ^^{ std::vector<int> }) == ^^std::vector<int>);
```

**`depends_on(path)`** records that this compilation read the file: it is written to the dependency output
(`-MD`), so the build system recompiles when the file changes, and clangd checks again. A relative path is
relative to the directory of the source file of the call. It returns that path, made absolute, so native code opens the same file it
records: `std::ifstream in(depends_on("../schema/shop.schema"));` (decided by main 2026-12-15, from a usability study
whose native code opened files relative to the compiler's working directory).

**`error_in_file(path, line, column, message)`** reports an error located in that file (for a file read at
compile time); **`error_at(r, message)`** reports at the declaration `r`. Both are like `error_at` on tokens:
the program is ill-formed, evaluation goes on. **`note_at(r, message)`** adds a note at the declaration `r` to the
diagnostic reported just before it, for example the expected signature after a mismatch; an evaluation whose
diagnostics are not reported drops it (decided by main 2026-12-18).

```cpp
consteval {
  auto m = schema::load("schema.db");
  for (auto& e : m.errors)
    std::meta::error_in_file(e.file, e.line, e.column, e.text);   // schema.db:7:10: error: unknown type 'strng'
}
```

### 4.5 Native modules: `native` and `target` modules

A module of the program can be native code too, with no project of its own: it says so in its module
declaration. Its native version and its target version are two unrelated modules that share a name; the one
link is that when the program uses the target version of `m`, the native version of `m` is built too and added
to the native libraries.

In short:

- A module declaration says which versions the module has: `target` (the program's; the default when nothing
  is written), `native` (code for the compiler), or both (`native target`, in either order).
User, 2026-12-10: "我们区分版本和编译目标两个问题 ... 对于native版本 export只对编译器可见，用户完全不可见，只可能以编译器所在
机器和选项编译；对于target版本 export只对用户可见，按照import所在的模块进行选项和编译"; on @native_consteval: "这个实际上依然是target的
声明，只不过编译器转而调用native版本"; "对于同一个module，target module只能看到自己target的东西，native只能看见自己native的东西".

- Versions and compile targets are two questions. The version says who sees what a unit exports; the compile
  target says for which machine, with which options, it is compiled.
- The native version: what it exports is seen only by the compiler, never by users; it is compiled only for
  the native machine with the native options.
- The target version: what it exports is seen by users; it is compiled for the importer: for the program's
  machine with the program's options when a target unit imports it, for the native machine with the native
  options when native code imports it.
- So `import m;` is the only import and always gives the target version of `m`, in target units and in native
  code alike. There is no `native import`. A module without a target version cannot be imported.
- The two versions of a module are separate modules that share a name: a target unit of `m` sees `m`'s target
  declarations, a native unit of `m` sees `m`'s native declarations, and neither sees the other's.
- The program reaches native code only through `@native_consteval` (4.3): the call is to the target version's
  declaration, and the compiler runs the native version's implementation instead.
- When the program imports the target version of a module that also has a native version, the native version
  is built too and added to the native libraries; the target version's `@native_consteval` declarations (4.3)
  are found there.
- In a module with both versions, `__GCPP_NATIVE__` (a predefined macro) and `std::meta::is_native_module()` (a
  consteval function) tell which version is being compiled.
- `@gtl::native_eval` on a function in a module with both versions writes both declarations: in the native
  version the function as written (callable from the compiler), in the target version a consteval function
  of the same name whose calls run it natively.
- Native builds take the program's options; `-fnative-target` and `-Xnative` change them, which covers cross
  compilation.

**Module declarations.** `native` and `target` are contextual keywords before `module`, in a module
declaration of any kind: interface, implementation unit, partition. Each unit says which versions it is part
of; units of one module may differ (a target-only implementation unit of a module with both versions).

```cpp
export module app_util;                 // target only (the default)
export target module app_util2;         // the same, written out
export native module sql;               // native only: never compiled for the program
export native target module db;         // both versions
export target native module db2;        // the same
native module db;                       // an implementation unit of db, native version only
module db;                              // an implementation unit of db, target version only
native target module db:types;          // an implementation partition in both versions
```

A global module fragment is introduced with the same words as the unit's declaration (`native module;`,
`native target module;`), so the build that skips the unit knows it from the first line. A unit of a version the module does not have is an error (a `native` unit of a target-only module). A unit is
compiled only for the versions it names; in the other build it is empty: not preprocessed, an empty object and,
for an interface unit, the module file of an empty compile (4.6); its scan provides the unit's name and requires
nothing. So all units are listed with the sources as usual.

**Building.** How a build system compiles the versions, which of them are needed, and in what order, is section 4.6.

**Importing.** `import m;` needs a target version of `m`; a module without one is an error that says so. In
native code, `import x;` gives the target version of `x` compiled for the native machine, for example to use
macros it wraps or types both sides share; modules of other libraries likewise. A function of another module
that is `@native_consteval` there is consteval to native code too: it can be called only in constant evaluation,
and the compiler runs its native implementation then (4.6: the native library of `x` is built before the native
code that calls it).

```cpp
export native module gen;
import macros;              // the target version: macros wrapped there
import sql;                 // the target version of sql, compiled for the native machine
import extlib;              // the target version of a library's module, compiled for the native target
```

`export import m;` re-exports the target version of `m`, in either version of a module.

```cpp
// src/sql.cppm: both versions; each exports what its side needs
export native target module sql;
import std.all;
@std::meta::wire export struct column { std::string name; std::string type; };
#ifdef __GCPP_NATIVE__
std::vector<column> read_columns(std::string path, std::string table);   // in sql_impl.cpp
@std::meta::native_consteval_implementation
export std::vector<column> columns_of(std::string path, std::string table) { return read_columns(path, table); }
#else
@std::meta::native_consteval export consteval std::vector<column> columns_of(std::string, std::string);
#endif

// src/sql_impl.cpp: sqlite exists only on the machine that compiles
native module;
#include <sqlite3.h>
native module sql;
std::vector<column> read_columns(std::string path, std::string table) { /* sqlite3_open ... */ }

// src/main.cpp: the program
import sql;                 // the target version; the build also builds sql's native version
consteval {
  for (auto& c : columns_of("app.db", "users"))   // runs natively (4.3)
    queue_injection(^^{ /* a member per column */ });
}
native import sql;          // error: there is no native import
```

The two versions of a module are different modules: their entities are distinct entities, the module
initializer and entities with module linkage included. No unit sees both, since only target versions are
imported and each version's own units see only their own version.

**`__GCPP_NATIVE__` and `is_native_module()`.** In a module with both versions, the same source is compiled
twice. The macro is defined in the native build, for the preprocessor (`#include` of host-only headers);
`is_native_module()` is true there, for compile-time code (what to generate).

```cpp
export native target module reg;
consteval {
  if (!std::meta::is_native_module())
    queue_injection(^^{ /* run-time registration, only in the program */ });
}
```

**`@gtl::native_eval`** (from `<gtl/native>`) is a library decorator that writes the declarations a function
needs in both versions, so the program can call it at compile time and it runs natively. It is written with
`is_native_module()` and 4.3, and allows what `@native_consteval_implementation` allows (namespace-scope
functions and function templates whose parameter and return types cross). On a function of a module with both
versions:

- in the native version, the function is as written, with its implementation, and is marked
  `@native_consteval_implementation`; it is always exported, since the compiler uses it (user, 2026-12-08:
  "如果是native就一定导出");
- in the target version, the function is a consteval function of the same name and type, declared
  (`std::meta::native::info` and `std::meta::native::token_sequence` in its signature are `std::meta::info` and
  `std::meta::token_sequence` there; decided by main 2026-12-16, from the feature probe),
  `@native_consteval`: its calls run the native version's function. It is exported unless
  `@gtl::native_eval({.export_from_target = false})` says otherwise, for a helper only the module's own code
  calls.

**A declaration without a body.** `@gtl::native_eval` may also mark a declaration without a body in an interface
unit of a module with both versions. The definition is then written in a native implementation unit of that
module (`native module m;`), without the decorator. The declarations are the same as for a function written with
its body: in the target version the consteval `@native_consteval` function, in the native version the ordinary
function, marked `@native_consteval_implementation` and exported, defined by the implementation unit. So code
that only the native version needs, such as a host-only header, goes in implementation units, and the interface
needs no `#ifdef __GCPP_NATIVE__` (user, 2026-12-18: "这个是gtl::native_eval的问题，这个应该改一下native_eval实现").

```cpp
// src/jreflect.cppm: what both versions share
export native target module jreflect;
#include <gtl/native>
export namespace jr {
@std::meta::wire struct jar_info { /* ... */ };
@gtl::native_eval jar_info read_jar(std::string path);        // no body here
}

// src/jreflect_native.cpp: the native version only
native module;
#include <jni.h>
native module jreflect;
namespace jr {
jar_info read_jar(std::string path) { /* JNI */ }             // the definition
}
```

`export` need not be written on the function: `@gtl::native_eval` decides it (user: "最终是我这个不用写export，
不指定不在target导出就默认导出，如果写不导出再不导出").

```cpp
@gtl::native_eval({.export_from_target = false})
std::string c_fmt_impl(std::string fmt, auto... args);          // exported natively, not from the target version
export template <class... Args>
constexpr std::string c_fmt(const char* fmt, const Args&... args);  // the public API; calls c_fmt_impl
```

So it writes what the sql example writes by hand. The function's body is in the native version, so it sees the
native version's declarations. Whoever imports the module gets the target version, so the consteval function;
the module's own native units see the ordinary one.

```cpp
// src/text.cppm
export native target module text;
import std.all;
import gtl.native;
@gtl::native_eval std::string read_upper(std::string path) {   // written once; exported by default
  std::ifstream in(path); std::string s(std::istreambuf_iterator<char>(in), {});
  for (char& c : s) c = std::toupper(c);
  return s;
}

// src/main.cpp: the program
import text;
constexpr auto banner = std::define_static_string(read_upper("banner.txt"));   // runs natively
int main() { return read_upper("x").size(); }   // error: read_upper is consteval in the target version

// src/gen.cppm: native code of another module
export native module gen;
import text;                                     // the target version
std::string g() { return read_upper("x"); }     // error: read_upper is consteval here too
constexpr auto t = std::define_static_string(read_upper("t.txt"));   // OK: runs natively, whether text is in
                                                // gen's CMake target or in another one it links (decided by main
                                                // 2026-12-16: the plan step builds native versions in import order)

// a native unit of text itself
native module text;
std::string h() { return read_upper("x"); }     // OK: the ordinary function of text's native version
```

**`@gtl::native_only` and `@gtl::target_only`** (from `<gtl/native>`) are library decorators that keep a
declaration in one version only (user, 2026-12-08: "在gtl里面可以考虑加上@native_only和@target_only如果不是对应的会直接把
不对的给discard掉"). Where `is_native_module()` is true, `@gtl::target_only` declarations are dropped; where it is
false, `@gtl::native_only` declarations are dropped. They are token decorators (13.2): a dropped declaration
is as if it were not written, and no part of it is parsed, its declarator included, so it may use what exists
only in the other version (user, 2026-12-14: "应该完全不解析，因为可能解析会非良构").
The kept declaration is unchanged. They apply in every module and outside modules (a unit that is not a native
module has `is_native_module()` false).

```cpp
export native target module cppsyn;
import std.all;
import gtl.native;
export namespace cppsyn {
@gtl::target_only consteval token_stream from(std::meta::token_sequence s) { ... }   // the program's version only
@gtl::native_only token_stream from_text(std::string_view text) { ... }    // the native version only
}
```

**Cross compilation.** A version is compiled for its importer's target, and the native version built into the
native libraries for the native target. Headers that exist only on the machine that compiles belong under
`__GCPP_NATIVE__` or in native implementation units.

**Options of the native build.**

```
-fnative-target=<triple>   the target of native builds; default: the program's target if it runs on the
                           machine that compiles, else that machine's default target
-Xnative <arg>             one more argument for native builds (compiling and linking); may be repeated
```

With the same target, a native build takes all of the program's options except the C runtime library choice: on Windows a static runtime (`-fms-runtime-lib=static`, `static_dbg`) becomes the dynamic one of the same kind (`dll`, `dll_dbg`), because native code always uses the compiler machine's runtime (4, decided by main, 2026-12-13). With another target it takes all of
them except the options that choose the target machine, its system, its toolchain and its runtime: `--target`,
`--sysroot`, `--gcc-toolchain`, `-m...` (such as `-march=`), `-fuse-ld=`, `-static...`, `-rtlib=`, `-unwindlib=`,
`-stdlib=` and `-fms-runtime-lib=`. Everything else is kept: optimization and debug options (`-O...`, `-g`), the
rest of code generation (LTO, sanitizers, profiles), and the language and preprocessor options (decided by main
2026-12-14: one rule for this section and the plan step of 4.6).
`-Xnative` arguments come last, so they can add or override anything, libraries to link included. Libraries
the program links are not options: native code links only what is declared for native builds (`-Xnative`, or
in CMake the `target_native_*` commands below). The scanner reports native compilations with these options.

```
clang++ --target=aarch64-linux-gnu --sysroot=/sdk/arm64 ... main.cpp              # native code: for this machine
clang++ ... -Xnative -lsqlite3 -Xnative -L/opt/sqlite/lib main.cpp                # native code links sqlite
clang++ --target=x86_64-pc-windows-msvc -fnative-target=x86_64-w64-mingw32 ...   # program MSVC, native MinGW
```

A library can provide the native and the target version of a module as well, under the same rules; importing
across libraries works as within one. A library's modules are compiled with that library's own options: its
native versions with its own native options, its target versions with its options as usual (with what the
build system merges from the libraries it links).

In CMake, the target property `GCPP_NATIVE_TARGET` (initialized from the variable of the same name, so a
toolchain file can set it) gives `-fnative-target`. Modules of every version are listed as ordinary module
sources of the program's targets. What native builds need beyond the target's own options is declared with
commands shaped like CMake's own, with `PRIVATE`, `PUBLIC` and `INTERFACE`:

```
target_native_link_libraries(t ...)        target_native_link_options(t ...)
target_native_compile_options(t ...)       target_native_compile_definitions(t ...)
target_native_include_directories(t ...)
```

They apply to the native build of `t` only, and their `PUBLIC` and `INTERFACE` parts propagate through
`target_link_libraries` like any usage requirement. An `INTERFACE` library can therefore configure the native
builds of everything that links it. The native build links what these commands name and the native versions of
the modules of libraries `t` links; the target's other link libraries are not linked into native code.

An item may be an imported target, as a package's config file gives a library. Its usage requirements reach the
native compiles, and CMake's own properties say what to link and where to find it at load time, per
configuration: a `SHARED IMPORTED` target is linked with its `IMPORTED_IMPLIB` on Windows (`IMPORTED_LOCATION`
elsewhere), and the directory of its `IMPORTED_LOCATION` (the `.dll` or `.so`) is where the compiler finds the
library when it loads the native library. A plain path to a `.dll` is such a runtime location too: it is not
linked. `-L<dir>` and a path to an import library or a `.so` work as before (decided by main 2026-12-15, from the
JNI usability study, whose `jvm.dll` is not next to `jvm.lib`; text by clang-native-2):

```cmake
add_library(jvm SHARED IMPORTED)                    # the DLL is in bin/server, its import library in lib
set_target_properties(jvm PROPERTIES
  IMPORTED_LOCATION "${JAVA_HOME}/bin/server/jvm.dll"
  IMPORTED_IMPLIB   "${JAVA_HOME}/lib/jvm.lib"
  INTERFACE_INCLUDE_DIRECTORIES "${JAVA_HOME}/include;${JAVA_HOME}/include/win32")
target_native_link_libraries(native_cfg INTERFACE jvm)

find_package(JNI REQUIRED)                          # FindJNI's JNI::JVM names only jvm.lib: name the DLL beside it
target_native_link_libraries(native_cfg INTERFACE JNI::JVM "${JAVA_HOME}/bin/server/jvm.dll")
```

```cmake
add_library(native_cfg INTERFACE)                                  # configures native builds
target_native_compile_definitions(native_cfg INTERFACE SQLITE_THREADSAFE=1)
target_native_link_libraries(native_cfg INTERFACE SQLite::SQLite3)

add_executable(app src/main.cpp)
target_sources(app PRIVATE FILE_SET CXX_MODULES FILES src/sql.cppm src/sql_impl.cpp src/text.cppm)
target_link_libraries(app PRIVATE gcpp::gcpp native_cfg)
```

| situation | error |
|---|---|
| `import m;` of a module without a target version | says `m` has only a native version |
| `native import` | says there is no native import; native versions are seen only by the compiler |
| a unit of a version its module does not have | says so |

### 4.6 Building: the interface for build systems

User, 2026-12-10: "这个应该规范一下，我认为cmake也应该采用这种通用的接口。总之就是要思路明确，设计的好一些"; "可以依赖一个模块扫描器去处理
这些"; "可以只支持clang和附属工具链 ... 但是对于具体实现行为需要合理可以记录复现"; "这个native这个构建工具的问题，能不能交给模块扫描器去做？";
"你不应该把生成的东西耦合在编译器当中，编译器只应该输出通用格式". Design by clang-native, reviewed by the main session.

A gcpp program is built with Clang's ordinary compile, scan and link commands, plus one documented step, the
**plan step**. It works out which compiles native code needs and writes them, with every native library's link
and what each target's compiles load, as one build-system-neutral file, `plan.json`. The compiler and its tools
write nothing else: turning `plan.json` into a build tool's format is the build system integration's job. The
gcpp CMake package does it with a converter (below) that writes a Ninja file; another build system reads
`plan.json` itself. Every step gives its command line, inputs, outputs and file formats, so it can be rerun by
hand and gives the same files.

In short:

- Every compile is one version of one unit, compiled for one machine. Two flags say which:
  `-fmodule-version=native` (default: the target version) and `-fnative-machine` (default: the program's target).
  The rest of the command line is the unit's own. A compile produces one object and at most one module file.
- `-fnative-machine` makes the driver compile for the native target with the native options (4.5): it applies
  `-fnative-target`, drops the options that choose the target, its system, its toolchain and its runtime (4.5), adds `-fPIC` where the system has it, and puts
  the `-Xnative` arguments last. A cross build needs no second toolchain and no sub-build.
- Logical names carry the version and the machine: `m`, `m@native`, `m@for-native`.
- The plan step reads the program's compilation database and a description of its targets (`targets.json`), and
  writes `plan.json`: every compile and whether it is needed, the complete command of every needed compile for
  the native machine, every native library's link, and each target's load arguments.
- A build system then (1) runs the plan step; (2) runs the actions of `plan.json` (the native side); (3) runs the
  program's ordinary compiles, each with its target's load arguments, after step 2.

**The three compiles of a unit.**

| flags | what it is | logical name | needed |
|---|---|---|---|
| none | target version, for the program | `m` | always (any unit) |
| `-fmodule-version=native -fnative-machine` | native version, for the native machine | `m@native` | when the unit has a native version |
| `-fnative-machine` | target version, for the native machine | `m@for-native` | when a needed compile for the native machine requires `m@for-native`, or when its target gets a native copy (below) |

The names follow one scheme. After `@` comes the version when it is not the target version (`native`), then
`for-<machine>` when the machine is not the version's own, joined by `-`. The target version's own machine is
the program's; the native version's own machine is the native machine. `@` cannot occur in a module name, so
these never clash with real modules.

Names in a scan follow the importer:

- in a compile for the program, `import m;` requires `m`;
- in a compile for the native machine, `import m;` requires `m@for-native`.

`m@native` is never required by a scan: only the compiler uses it, through the native module directory.

A partition `m:p` is named the same way (`m:p@native`). Implementation units provide nothing, as usual; they are
needed with their module's version. A non-module unit is needed in its first compile, and in its third only as
part of a native copy (below). Modules of the standard library (`std`, `std.compat`) keep their names.

All three are full compiles: an object and, for interface units and partitions, a module file. The first
compile's object goes into the program, as usual; the second and third compiles' into the native library of the
unit's target.

**The plan step.**

```
clang-scan-deps -format=gcpp-plan -compilation-database=<compile_commands.json>
                -gcpp-targets=<targets.json> -gcpp-dir=<dir>
```

**Inputs:**

- A compilation database in Clang's format. Its entries are the program's ordinary compiles, the first compile
  of each unit, with the options of the unit's own target. Entries carrying `-fmodule-version` or
  `-fnative-machine` are ignored.
- `targets.json`, written by the build system (format below). It says which units belong to which target, how
  targets link, and what native code needs besides the units.

Each unit is scanned in each version it declares, and scans are cached under `<dir>/scan-cache`. The step
follows requirements from the roots: the second compile of every unit with a native version and the third
compiles of the native copies (in a cross build and in one whose native machine is the program's alike). A
required name that no unit provides is external: an imported module (below), or an error naming the name and
the compile that requires it.

**Outputs**, both in `<dir>` and both written only when their content changed:

- `plan.json` (format below);
- `plan.d`: every file the step read (the database, `targets.json`, and the sources and headers of its scans), in
  Make format, with `<dir>/plan.json` as the target.

The plan step creates `<dir>/native`, `<dir>/native-modules` and `<dir>/imported`, and deletes the files in
`<dir>/native-modules` that no needed compile provides. It writes no other file.

**`targets.json`.**

```json
{
  "version": 1,
  "targets": [
    {
      "name": "app",
      "kind": "executable",
      "sources": [
        { "file": "/src/main.cpp", "object": "/b/CMakeFiles/app.dir/main.cpp.o" },
        { "file": "/src/cfg.cppm", "object": "/b/CMakeFiles/app.dir/cfg.cppm.o" }
      ],
      "links": ["geo", "native_cfg"],
      "link": [],
      "file": "/b/app",
      "native-compile-options": ["-DGEO_UNIT=1"],
      "native-link": ["/opt/sqlite/lib/libsqlite3.so", { "target": "mathc" }],
      "native-link-options": [],
      "imported-modules": [
        { "name": "gtl.syntax", "source": "/pkg/share/gtl/gtl.syntax.cppm" }
      ]
    }
  ]
}
```

The format, exactly:

- `version` is 1. `targets` lists every target of the project that has units, or that native code reaches
  through `links` or `native-link`, in any order. Target names are unique.
- Keys appear in this order: `name`, `kind`, `sources`, `links`, `link`, `file`, `native-compile-options`,
  `native-link`, `native-link-options`, `imported-modules`. All are present; empty lists are `[]`, and `file` is
  `null` when there is none.
- `kind` is one of:
  - `"executable"`;
  - `"shared"` (a shared library or loadable module);
  - `"static"`;
  - `"object"` (objects linked into whatever links the target);
  - `"interface"` (no units and no file: it carries `links`, `link` and native requirements for the targets
    that link it).

  `kind` decides how a native copy is made and whether `file` can be linked.
- `sources` are the target's units:
  - `object` is the object path of the first compile, absolute;
  - `file` is absolute, in the form of `plan.json`'s `file`. It may be left out: then the unit's file is the `file`
    of the database entry whose object is `object`, and no such entry is an error naming the object. A build system
    that knows only a target's objects when it writes `targets.json` (CMake, below) leaves it out (decided by main
    2026-12-14: no guessing of object names).

  The database entry of a unit is the one with that object (its `output`, or its `-o` made absolute against its
  `directory`), and that file when `file` is given. So a database with one entry per configuration still selects
  one. A unit belongs to one target.
- `links`: the names of the project targets this target links, in link order, directly (not their own links).
- `link`: the target's other link items (files, `-l` and other flags), in link order, absolute where they are
  paths. Only native copies use them.
- `file`: the target's linkable output (an import library on Windows), absolute; `null` for `executable`,
  `object` and `interface`.
- `native-compile-options`: options added to every native-machine compile of the target's units, after the
  version flags. They include the native requirements of what the target links (the build system has resolved
  them, as it resolves usage requirements).
- `native-link`: items of the target's native library's link, in link order. A string is a file (absolute) or a
  flag. `{ "target": "<name>" }` is a project target in `targets.json`. Like `native-compile-options`, they
  include the requirements of what the target links.
  For native code for Windows, a string that names a `.dll` is a runtime location: it is not linked, and its
  directory is one of the `-fnative-library-dir=` of the load arguments.
  A target item must be a library (static, object or shared); an executable cannot be linked, so naming one is
  an error of the plan step that names both targets (decided by main 2026-12-14).
- `native-link-options`: options of the native library's link.
- `imported-modules`: modules of imported libraries that the target's units may import (`name`; `source`,
  absolute). `std` and `std.compat` are listed here when the target uses them.

**`plan.json`.**

```json
{
  "version": 1,
  "dir": "/b/gcpp",
  "cross": false,
  "compiles": [
    {
      "file": "/src/util.cppm",
      "module-version": "target",
      "machine": "program",
      "needed": true,
      "provides": "util",
      "requires": [],
      "command": ["clang++", "-std=c++26", "-freflection", "-ftoken-injection", "-fdecorators",
                  "-c", "/src/util.cppm", "-o", "/b/util.o"]
    },
    {
      "file": "/src/util.cppm",
      "module-version": "native",
      "machine": "native",
      "needed": false
    },
    {
      "file": "/src/util.cppm",
      "module-version": "target",
      "machine": "native",
      "needed": true,
      "provides": "util@for-native",
      "requires": [],
      "command": ["clang++", "-fnative-machine", "-std=c++26", "-freflection", "-ftoken-injection",
                  "-fdecorators", "-c", "/src/util.cppm", "-o", "/b/util.fn.o",
                  "-fmodule-output=/b/util.fn.pcm", "-MD", "-MF", "/b/util.fn.o.d"],
      "inputs": ["/src/util.cppm"],
      "order": [],
      "outputs": ["/b/util.fn.o", "/b/util.fn.pcm"],
      "depfile": "/b/util.fn.o.d"
    }
  ],
  "imported": [],
  "links": [
    {
      "target": "app",
      "kind": "native",
      "inputs": ["/b/util.fn.o", "/b/cfg.n.o"],
      "outputs": ["/b/gcpp/native/libapp.native.so"],
      "command": ["clang++", "-fnative-machine", "-shared", "/b/util.fn.o", "/b/cfg.n.o",
                  "-Wl,-rpath,/b/gcpp/native", "-o", "/b/gcpp/native/libapp.native.so"]
    }
  ],
  "targets": [
    {
      "name": "app",
      "load": ["-fnative-macro-lib=/b/gcpp/native/libapp.native.so",
               "-fnative-module-dir=/b/gcpp/native-modules"]
    }
  ],
  "runtime-path": []
}
```

This is the plan of the example at the end of this section, as the fork writes it, with the six entries of
`cfg.cppm` and `main.cpp` left out of `compiles` and long arrays wrapped to fit the page.

The format, exactly. Paths are absolute, with `.` and `..` components removed and `/` as the separator. Arrays
of strings are written on one line, not wrapped; each object key is on its own line. Two-space indentation
and a final newline. The same inputs give the same bytes.

- Top-level keys, in this order:
  - `version` is 1;
  - `dir` is `<dir>`;
  - `cross` is `true` when the native machine differs from the program's (Cross builds, below);
  - then `compiles`, `imported`, `links`, `targets`, `runtime-path`, always present, possibly `[]`.
- **`compiles`** has three entries per unit of `targets.json`, in the order of `targets`, then of `sources`. For
  each unit, in this order: target/program, native/native, target/native. Every unit has all three entries.
  Keys, in this order (absent ones are skipped):
  - `file`: the unit, as in `targets.json`;
  - `module-version`: `"target"` or `"native"`; `machine`: `"program"` or `"native"`; `needed`: a bool. An
    entry that is not needed has only these four keys.
  - `provides`: the logical name the compile provides; present only for interface units and partitions.
  - `requires`: the logical names the compile requires, in source order without duplicates.
  - `command`: the argument list.
    - The first compile's command is the database entry's own. The build system runs it as an ordinary compile
      (step 3), adding its target's `load` arguments; `plan.json` does not describe it further.
    - For a second or third compile, the command is complete: the entry's arguments, the version flags after
      the compiler, the target's `native-compile-options`, then the arguments below, in this order.
      - The object path given with `-o` becomes `<stem>.<suffix><ext>`, `<ext>` the object's own extension
        (`.o`, `.obj`): suffix `n` for the second compile, `fn` for the third.
      - For an interface unit or partition, `-fmodule-output=<stem>.<suffix>.pcm`.
      - For a second compile of an interface unit or partition, `-fnative-module-dir=<dir>/native-modules`.
      - `-fmodule-file=<name>=<module file>` for each required name, in `requires` order. The module file is
        the output of the compile or `imported` entry that provides the name.
      - The load arguments of the targets in the target's `links` (Native compiles that load, below).
      - `-MD -MF <object>.d`.
  - `inputs`, `order`, `outputs`, `depfile`: present on needed second and third compiles only.
    - `inputs`: the source, then the module files of `requires`.
    - `order`: the native libraries the command may load. They are built before it, but only the ones it
      actually loaded (in its `depfile`) rerun it when they change.
    - `outputs`: the object, then the module file if there is one.
    - `depfile`: `<object>.d`, the Make-format dependency file the command writes. It lists the files the
      compile read, and the native libraries it loaded.
- **`imported`**: one entry per imported module (from `imported-modules`) that a needed compile requires, for the
  native machine, in the order of first requirement. Keys, in this order:
  - `name`: the logical name, `<name>@for-native`;
  - `source`;
  - `requires`, `command`, `inputs`, `outputs`, `depfile`, as for a compile.

  The command is that of the first compile that requires it, with `source` in place of the unit,
  `--precompile` in place of `-c`, and `-o <dir>/imported/<name>@for-native.pcm`; the requires of the module
  itself are followed the same way.
- **`links`**: one entry per native library and per native copy, in the order of `targets`. A target's copy
  comes before its native library. Keys, in this order:
  - `target`: the target's name;
  - `kind`:
    - `"native"`: the target's native library;
    - `"copy-static"` / `"copy-shared"`: its native copy (below);
  - `inputs`: the files the command reads (objects, libraries and copies it links, files from `native-link`);
  - `outputs`: the file it writes;
  - `command`: the complete argument list.
- **`targets`**: one entry per target of `targets.json`, in the same order. Keys: `name`, then `load`. `load`
  is the list of load arguments (below), `[]` when no native library is in reach.
- **`runtime-path`**: the directories of the native machine's C++ runtime libraries, as the driver finds them
  with the native options (`-print-file-name=` of the runtime's shared library, for example `libstdc++.so.6`),
  `[]` when they are the ones the compiler itself runs with. Native code is compiled against that runtime but runs
  inside the compiler process, so every compile that loads native libraries (a non-empty `load`, and the
  native-machine compiles of step 2 in Order) runs with these directories first in the loader's search path:
  `LD_LIBRARY_PATH` on Linux, `DYLD_LIBRARY_PATH` on macOS. The commands in `plan.json` do not set it; whoever
  runs them does. On Windows it is always `[]`: the native machine's C++ runtime is the one in the compiler's
  directory or the system's, where the DLLs a native library needs are looked for (load arguments, below).

**The native library of a target.** A target has a native library when it has at least one needed second or
third compile. Its file is `<dir>/native/lib<name>.native.so` (`.dylib` on macOS, `<name>.native.dll` on
Windows), linked with:

```
clang++ <program target flags> -fnative-machine -shared <its second and third compiles' objects>
        <native-link, resolved> <the native libraries of its links> <native-link-options>
        [-Wl,-rpath,<dir>/native] -o <file>
```

- `<program target flags>` are the target and sysroot options of the target's first compiles, so the driver
  applies the same native target.
- `-Wl,-rpath` is added on systems that have run paths, for `<dir>/native` and for the directory of each shared
  library the link names.
- On Windows the link adds `-Wl,-export-all-symbols` for both ABIs (with any `dllexport` in its objects, and the
  generated entries have one, MinGW's linker exports only those) and
  `-Wl,--out-implib,<file without .dll>.lib` for mingw; the import library sits next to the DLL, and whatever
  links the native library links that import library.
- "The native libraries of its links" are those of the targets in `links`. For a linked target without one, the
  libraries of its own `links` are used instead, and so on.
- `{ "target": r }` in `native-link` resolves to `r`'s native copy when `r` has one, else to `r`'s `file`. Which
  targets have a copy is said under "Native copies" below.

**Native compiles that load.** A compile for the native machine loads the native libraries of the targets in its
target's `links` (their load arguments, in its command), so native code can call another module's
`@native_consteval` functions in constant evaluation. They are in its `order`, so they are built before it; a
relinked library reruns only the compiles whose `depfile` shows they loaded it.

**Cross builds.** The native machine differs from the program's when a compile's triple changes with
`-fnative-machine` (the driver's `-print-effective-triple`, with and without it); the plan step checks, and says
so in `cross`.

**Native copies.** A project target gets a native copy, built in the native step:

- in a cross build: every project target named in some `native-link`, and every project target it reaches
  through `links`;
- in a build whose native machine is the program's: a target named in some `native-link` whose own build waits
  for the native step, that is, its compiles or those of a target it reaches through `links` carry load arguments
  (its `load` list, directly or in its load file); with it, the targets it reaches through `links`. Otherwise its
  `file` is linked as it is.

A target of kind `interface` has no units and gets no copy; the targets it reaches through `links` are reached
through it and get theirs as above.

Example: `app` is native-linked with `util`, a static library whose code calls `@native_consteval` functions of
`dbcore`. `util`'s compiles wait for `dbcore`'s native library, which is built in the native step; so `util` gets
a native copy, made from its third compiles in the same step after `dbcore`'s library. When a native library that
those compiles load has a link that reaches the copy again, there is a cycle. The plan step reports any cycle among
the native step's compiles and links, this one included, and names each step and its target ("the native library of 'lib' needs / the native copy of 'util' needs / the compile of
u.cppm for the native machine (target 'util')"). An executable in `native-link` is an error of the plan step,
naming both targets (decided by main 2026-12-14, review items B16, B21).

A native copy is made of:

- the third compiles of all its units (for a non-module unit too);
- for kind `static` or `object` (`copy-static`): archived into `<dir>/native/lib<name>.native-copy.a`
  (`<name>.native-copy.lib` for MSVC), with the driver's static-library link (`clang++ <flags> -fnative-machine
  --emit-static-lib ...`), which runs the archiver beside the compiler (`llvm-ar`);
- for kind `shared` (`copy-shared`): linked into `<dir>/native/lib<name>.native-copy.so` (`.dylib` on macOS,
  `<name>.native-copy.dll` with its import library `<name>.native-copy.lib` on Windows), with the link step
  above, its `link` items and its `links`' copies. The names keep a target's copy apart from its native library.

Every command for the native machine, a copy's included, gets the build's `-fnative-target=` (the
`GCPP_NATIVE_TARGET` of the CMake package, or the first compiles' own when they give one).

Whatever links a static copy links the copies of its `links` and its `link` items after it. Imported libraries in
native link requirements must already be built for the native machine.

**Load arguments of a target.** A target's `load` list is:

- `-fnative-macro-lib=<file>` for each native library of the target and of what it reaches through `links`, the
  target's own first, then in breadth-first order of `links`;
- then `-fnative-module-dir=<dir>/native-modules`;
- on Windows, `-fnative-library-dir=<dir>/native`, then one `-fnative-library-dir=` for the directory of each
  shared library a native link names (4.1: the build passes their locations): the directories of the `.dll` files
  `native-link` names (an imported shared library's `IMPORTED_LOCATION`, which the CMake package names beside its
  import library), of the other files it names (a DLL beside its import library) and of each `-L` it names. On Windows the
  DLLs a native library needs are looked for in the compiler's directory, the system's and the
  `-fnative-library-dir=` directories, not on `PATH`; the compiler does not change `PATH`.

A build system can add the list to every compile of every target without knowing beforehand which ones load
native code: it is empty for a target with no native library in reach.

**Native module files.** A compile that calls native code needs the module files of the native versions whose
functions it calls (4.1), its own target's and its dependencies'. They are passed in one of two ways:

```
-fnative-module-file=<file>   one module file of a native version; may be repeated
-fnative-module-dir=<dir>     on a native-version compile of an interface unit or partition: also write its
                              module file to <dir>/<logical name>.pcm. On a compile that loads native
                              libraries: use every module file in <dir>.
```

The plan uses `<dir>/native-modules` for the whole build, so a target's compiles see the native module files of
every native library, its dependencies' included; only those of the libraries it loads are called. A compile
that calls native code lists the native libraries it loaded in its dependency file (`-MD`), so a change in native
code reruns it.

**Modules of imported targets.** An imported library's module, such as gcpp::gtl's `gtl.syntax` or an installed
library's `CXX_MODULES`, is not in the database. The program's compiles get it from the build system as usual.
For native code, `plan.json` has an `imported` entry that precompiles it for the native machine when a needed
compile requires it. These compiles produce module files only, so the native library gets no objects from them.
A module that native code imports this way must define what native code uses inline: in its global module
fragment (a module that wraps a header, as the gtl modules do), or as inline functions, templates or consteval
functions. Code that needs an object comes from the library's own native library, if it ships one (4.5:
libraries may provide native versions).

**Order.**

1. The plan step runs when a file in `plan.d` changed, or it has not run. The build system must compare
   timestamps after the step (Ninja `restat = 1`, which CMake sets on custom commands): the step leaves an
   unchanged `plan.json` as it is.
2. The actions of `plan.json` (the needed second and third compiles, `imported` and `links`) run after step 1,
   each after the actions whose `outputs` are among its `inputs` or `order`, and the `links` after every project target
   whose `file` they use. An action reruns when its command changed, or a file among its `inputs` or in its
   `depfile` is newer than its outputs.
3. The program's compiles of every target that uses gcpp run after step 2, each with its target's `load`
   arguments.

Within step 2, a target's native-machine compiles therefore run after the native libraries of the targets in its
`links`, which they load.

**The CMake converter.** The gcpp CMake package ships `gcppNinja.cmake`, a script run with `cmake -P` (CMake 3.25
or newer; it reads `plan.json` with `string(JSON)` and writes with `file(GENERATE)`):

```
cmake -DGCPP_PLAN=<dir>/plan.json -P <package dir>/gcppNinja.cmake
```

At configure time the package also writes empty load response files for targets CMake synthesizes itself (the
`import std` targets of CMake 4.5), which are scanned before the plan step runs.

It writes, each only when its content changed (written to a temporary file, then copied with
`file(COPY_FILE ... ONLY_IF_DIFFERENT)`):

- `<dir>/native.ninja`: `ninja_required_version = 1.10`, `builddir = <dir>/native-build`, and:
  - one rule `gcpp_cc` with `command = $cmd`, `depfile = $depfile`, `deps = gcc`, and one rule `gcpp_link` with
    `command = $cmd`;
  - one edge per needed second or third compile and per `imported` entry:
    `build <outputs>: gcpp_cc <inputs> || <order>`,
    with `cmd` and `depfile` from the entry;
  - one edge per `links` entry: `build <outputs>: gcpp_link <inputs>`, with `cmd`;
  - `build all: phony <every links output>` and `default all`;
  - when `runtime-path` is not empty, every command is run through `cmake -E env` with the loader variable set
    (`runtime-path` first, then the variable's old value).

  Arguments are quoted so that the program gets them back: for POSIX `sh`, or by `CommandLineToArgvW`'s rules on
  Windows (Ninja starts commands without a shell there). A link's arguments are in a response file (Ninja's
  `rspfile`), quoted as the driver reads response files on the host. Paths are escaped for Ninja (`$ `,
  `$:`, `$$`). Edges come in `plan.json` order.
- `<dir>/load/<name>.rsp` for each entry of `targets`: its `load` arguments, one per line, quoted as in a
  response file. Response files of targets that are no longer listed are deleted.
- The program's compiles are configured before any plan exists, so the package finds `runtime-path` at configure
  time with the same driver query and, when it is not empty, puts the `cmake -E env` prefix in
  `CXX_COMPILER_LAUNCHER` of every target that uses gcpp.

Ninja's own rules then give step 2's rerun condition. The converter does nothing that `plan.json` does not say.

**Example without a build system.** Linux, one target, three files:

```cpp
// util.cppm: target only; native code imports it too
export module util;
export int twice(int x) { return 2 * x; }

// cfg.cppm: both versions
native target module;
#include <gtl/native>
export native target module cfg;
import util;                          // in the native version: util compiled for the native machine
@gtl::native_eval int answer() { return twice(21); }

// main.cpp
import cfg;
static_assert(answer() == 42);        // runs natively
int main() {}
```

```sh
F="-std=c++26 -freflection -ftoken-injection -fdecorators"

# compile_commands.json: the three ordinary compiles, directory /b.
#   clang++ $F -c /src/util.cppm -o /b/util.o
#   clang++ $F -c /src/cfg.cppm  -o /b/cfg.o
#   clang++ $F -c /src/main.cpp  -o /b/main.o
# targets.json: one target "app", kind executable, the three sources with those objects.
clang-scan-deps -format=gcpp-plan -compilation-database=compile_commands.json \
                -gcpp-targets=targets.json -gcpp-dir=/b/gcpp
# Needed: cfg@native (second); util@for-native (third, because cfg's native version imports util).
# Run plan.json's actions in order (or convert it: cmake -DGCPP_PLAN=/b/gcpp/plan.json -P gcppNinja.cmake,
# then ninja -f /b/gcpp/native.ninja):
clang++ -fnative-machine $F -c /src/util.cppm -o /b/util.fn.o -fmodule-output=/b/util.fn.pcm \
        -MD -MF /b/util.fn.o.d
clang++ -fmodule-version=native -fnative-machine $F -c /src/cfg.cppm -o /b/cfg.n.o \
        -fmodule-output=/b/cfg.n.pcm -fnative-module-dir=/b/gcpp/native-modules \
        -fmodule-file=util@for-native=/b/util.fn.pcm -MD -MF /b/cfg.n.o.d
clang++ -fnative-machine -shared /b/util.fn.o /b/cfg.n.o -Wl,-rpath,/b/gcpp/native \
        -o /b/gcpp/native/libapp.native.so

# The program, after the native side, with app's load arguments.
L="-fnative-macro-lib=/b/gcpp/native/libapp.native.so -fnative-module-dir=/b/gcpp/native-modules"
clang++ $F -c util.cppm -fmodule-output=util.pcm -o util.o $L
clang++ $F -c cfg.cppm -fmodule-output=cfg.pcm -fmodule-file=util=util.pcm -o cfg.o $L
clang++ $F -c main.cpp -fmodule-file=cfg=cfg.pcm -o main.o $L
clang++ $F util.o cfg.o main.o -o app
```

Module files are passed under their logical names (`-fmodule-file=util@for-native=...`); a compile for the
native machine maps `import util;` to that name. A cross build adds `--target=aarch64-linux-gnu --sysroot=/sdk`
to `F` and changes nothing else: the `-fnative-machine` commands drop both and compile for this machine, and units
nobody imports from native code are never compiled for it.

**CMake.** The package uses only the above.

- At the end of the configuration, `file(GENERATE)` writes `<build>/gcpp/targets.json`, with one file per
  configuration in Ninja Multi-Config (`<build>/gcpp/<config>/`). Its `sources` list each target's objects
  (`$<TARGET_OBJECTS:t>`) without `file`. It resolves `target_native_*` the way CMake
  resolves usage requirements (`PRIVATE`, `PUBLIC`, `INTERFACE`, through `links`), and imported targets to their
  files.
- One custom command runs the plan step on `<build>/compile_commands.json` and `targets.json`, then the
  converter, with `DEPFILE <dir>/plan.d`. Its output is `plan.json`; `native.ninja` and the response files are
  byproducts.
- One custom command, run on every build, runs `${CMAKE_MAKE_PROGRAM} -f <dir>/native.ninja`, with
  `-j${GCPP_NATIVE_JOBS}` when that variable is set. Otherwise the nested Ninja uses its own default. It depends
  on the plan command and on the targets whose files native links use.
- Each target that uses gcpp gets `@<dir>/load/<name>.rsp` in its compile options and is ordered after the
  native step. Each of its C++ sources gets them as options of its own, so a unity build (`UNITY_BUILD`) does not
  combine them: CMake leaves a source with options of its own out of its unity sources.
- The package makes no targets of its own for native code: the `.gcpp-native` targets of earlier versions are
  gone. `GCPP_NATIVE_TARGET` sets `-fnative-target`. The one target the package does add is the compiler
  stamp `<build>/gcpp/compiler`, which makes every gcpp compile depend on the installed compiler's version so
  that installing a new package rebuilds the project (decided by main 2026-12-14).
- The package ships a toolchain file, `<package>/lib/cmake/gcpp/gcpp-toolchain.cmake`, so the whole setup of a
  project is `cmake -G Ninja -S <src> -B <build> -DCMAKE_TOOLCHAIN_FILE=<package>/lib/cmake/gcpp/gcpp-toolchain.cmake`
  (main 2026-12-15, from a usability study: the package is found only after `project()` chose the compiler, so
  without it every user wrote their own). It sets `CMAKE_C_COMPILER`, `CMAKE_CXX_COMPILER` and clang-scan-deps to
  the package's `bin/`, found from the file's own location, and puts the package on `CMAKE_PREFIX_PATH`. It
  chooses no target: the MSVC ABI or a cross build adds `-DCMAKE_CXX_COMPILER_TARGET=...` as usual. Which C++
  standard library the compiler uses is the compiler's own setting (on Linux the system's libstdc++, or a Clang
  config file next to the driver), not the toolchain file's.
- The macro mode is chosen for the whole build, since every BMI must be built in the same mode: the cache variable
  `GCPP_EXPERIMENTAL_MACRO_SUPPORT` (`OFF` by default), set before `find_package(gcpp)` or on the command line
  (`-DGCPP_EXPERIMENTAL_MACRO_SUPPORT=ON`), adds `-fexperimental-macro-support` to `gcpp::gcpp`'s interface options,
  so every gcpp target, `gcpp::std_all` and the native versions get it. Setting the option per target is not
  supported (decided by main 2026-12-16, from the feature probe: per-target options left `std.all` restrictive).
- `import std;` through CMake (`CXX_MODULE_STD`) works with the toolchain file on every CMake that supports it;
  CMake 4.5 or later is recommended. Before 4.5, CMake compiles the `std` module once, with its own flags only,
  so a gcpp target could not import it (the language options are part of a module's compatibility, and
  libstdc++'s `std` includes `<meta>`). So with CMake older than 4.5 the toolchain file adds
  `-std=c++26 -freflection -ftoken-injection -fdecorators` to `CMAKE_CXX_FLAGS` at the end of `project()`, after
  CMake's compiler checks (as `CMAKE_PROJECT_INCLUDE`; a project's own one is still included), and sets
  `CMAKE_CXX_EXTENSIONS` to `OFF` and `CMAKE_CXX_STANDARD` to 26: every target of the build is compiled in gcpp's
  language mode. (Put in the flags before the checks, the options broke CMake's feature detection for the MSVC
  target, which compiles with `-std=c++14` and others; clang-native-2, 2026-12-16.) A
  project that uses only `find_package(gcpp)` on such a CMake sets those three itself; a `-DCMAKE_CXX_FLAGS` on the command
  line replaces the `_INIT` value and must name the options too (decided by main 2026-12-16, from the Vulkan
  study's `import std` failure on CMake 3.31). CMake finds the standard library's module manifest by asking the
  compiler without the project's flags, so a library that only those flags find (`--gcc-toolchain=`,
  `--sysroot=`) has none; the toolchain file then asks with them (`CMAKE_CXX_FLAGS`, the target, the sysroot) and
  sets `CMAKE_CXX_STDLIB_MODULES_JSON` (decided by main 2026-12-20).
- The supported driver is `clang++`, for every target, the MSVC ABI included (`--target=x86_64-pc-windows-msvc`,
  `-fms-runtime-lib=`). The `clang-cl` driver is not supported, for the program's compiles or the native step,
  and will not be (user, 2026-12-14: "clang-cl永远不会支持", review item [5.2]).
- Errors in native code appear in the output of the native step as ordinary `file:line` diagnostics. Native
  compiles are not in `compile_commands.json`, so clangd sees the program's compiles only.

**Generators.** User, 2026-12-10: "那就用ninja就行了". A gcpp project is built with a Ninja generator (Ninja or
Ninja Multi-Config). CMake builds C++ modules with Clang only there: its Makefile generators write
`compile_commands.json` but do not build modules, and its Visual Studio generators build modules only with MSVC.
Configuring with another generator is an error from the package that says so. Another build system reads
`plan.json` and needs no `ninja` binary.

## 5. Modules

### 5.1 What importers see

Everything in this document crosses a module boundary like ordinary C++: what is exported can be used by an
importer, after the import.

`import std;` is the standard library's own module and has only what that library exports. What this document
adds to `std::meta` comes from `#include <meta>` or from `import std.all;` (5.5). The gtl headers are modules
of their own (chapter 17).

```cpp
// lib.cppm
export module lib;

consteval decorator_result with_id(info c) { return add_members(^^{ int id = 0; }); }
@with_id export struct Widget { };          // Widget is completed here, with the member id

export constexpr seq greeting = ^^{ "hello" };
export consteval show!(int) = show_int;     // a macro (section 3.8)
export consteval decorator_result traced(info f);

// user.cpp
Widget early;                               // error: lib is not imported yet
import lib;
Widget w;  int i = w.id;                    // OK: importers see the completed class: added members, bases,
                                            //   annotations
const char* g = (consteval { queue_injection(greeting); });   // OK: an exported token sequence
void use() { show!(1); }                    // OK: an exported macro
@traced void f();                           // OK: an exported decorator
```

### 5.2 Reflecting a module

```cpp
import a.b;
constexpr auto r = reflect_module!(a.b);     // OK: the reflection of module a.b
constexpr auto q = reflect_module!(x.y);     // error: x.y is not imported by this translation unit

constexpr auto here = current_module();      // the module this translation unit belongs to;
                                             //   the null reflection outside a module unit
```

A module reflection can be compared, asked for its name, and given to `add_module_export` (5.3). The name is
what `display_string_of` gives; `identifier_of` throws, since a module name is not an identifier.

```cpp
static_assert(display_string_of(r) == "a.b");
```

A partition is a unit of its own: in it, `current_module()` reflects the partition, and the name is the
partition's.

```cpp
export module a:p;
static_assert(display_string_of(current_module()) == "a:p");
```

 `reflect_module!` of a header unit is out of scope: what a header's macros are is asked of the preprocessor (3.9) (user, 2026-12-12).

### 5.3 Exporting from code

`add_module_export(r)` exports an entity of the current module interface, as if it had been declared with
`export`.

```cpp
// lib.cppm
export module lib;
int internal_fn();
consteval { add_module_export(^^internal_fn); }     // internal_fn is exported from here on
consteval { add_module_export(^^internal_fn); }     // OK: nothing more happens
static_assert(is_exported(^^internal_fn));

namespace { int d(); }
struct S { void f(); };
consteval { add_module_export(^^d); }               // error (exception): `export` could not be written on it
consteval { add_module_export(^^S::f); }            // error (exception): the same
consteval { add_module_export(^^std::vector); }     // error (exception): not an entity of this module

// plain.cpp   (not a module)
int f();
consteval { add_module_export(^^f); }               // error (exception): not a module interface unit
```

"As if declared with `export`" covers everything `export` does: from that point the entity is visible to
importers and has the linkage of an exported declaration. What this translation unit did with the entity
before that point stays as it was.

Given the reflection of a namespace of this module unit, it exports the namespace and every declaration in it
that `export` could be written on, nested namespaces included, as if they had been declared inside
`export namespace`; the others (an unnamed namespace, members of classes) are left as they are, with no error
(decided by main 2026-12-15; before, a namespace was accepted and nothing was exported):

```cpp
export module gen;
namespace g { int a(); namespace in { struct T { }; } }
consteval { add_module_export(^^g); }      // g, g::a, g::in and g::in::T are exported
```

Given the reflection of an imported module, it exports the module, as `export import` does:

```cpp
export module lib;
import a.b;
consteval { add_module_export(reflect_module!(a.b)); }     // as if:  export import a.b;
```

### 5.4 `is_exported`

`std::meta::is_exported(r)` says whether the entity `r` reflects is exported.

```cpp
export module m;
export import other;                 // other exports  int from_other();

export int a();
export { int b(); }
int c();
namespace { int d(); }
export struct S { void f(); };
namespace ns { }

static_assert( is_exported(^^a));
static_assert( is_exported(^^b));            // inside export { }
static_assert(!is_exported(^^c));            // could have been exported, is not
static_assert(!is_exported(^^d));            // export cannot be written here: false
static_assert( is_exported(^^S));
static_assert(!is_exported(^^S::f));         // a member cannot be written with export: false
static_assert( is_exported(^^from_other));   // comes through `export import`
constexpr bool e1 = is_exported(^^ns);       // error (exception): a namespace or namespace alias
constexpr bool e2 = is_exported(^^{ a });    // error: a token sequence, not an info (no matching function)
```

In a translation unit that is not part of a named module it is false for everything declared there.

### 5.4a Using-declarations in `members_of`

A member function whose return type is still an undeduced placeholder (`auto f() { ... }` in a class template
specialization whose `f` has not been used yet) is not listed by `members_of`, as in P2996 (it is not
members-of-representable); it is listed once its type is deduced. A generator that adds members it wants other
generators to see writes their return types (decided by main, 2026-12-15, from clang-fe's analysis of a
usability-study report):

```cpp
template <class T> struct W { T y; constexpr auto g() const { return 1; } };
members_of(^^W<long>, ctx)            // { y }: g's return type is not deduced yet
int k = W<long>{}.g();
members_of(^^W<long>, ctx)            // { y, g }
```

`members_of` of a namespace also gives its using-declarations, one reflection each, in declaration order with
the other members; `is_using_declaration(r)` tells them apart (user, 2026-12-12: "我认为可以给members of让其也返回这个，
然后可以用is_using_declaration来判断，目前只能获取display string和可以声明export，其他暂时不支持…但是我认为有这个反射是
需要的").

Such a reflection supports these for now: `display_string_of`, which gives the using-declaration as
written in its qualified form; `identifier_of` (and `has_identifier`), the name it introduces, which can always
be written (user, 2026-12-12: "identifier其实应该可以有，因为using了肯定是能写出来的"); and `add_module_export` (5.3),
which exports the name, as `export using` would. A name that is not an identifier (`using impl::operator+;`)
has no identifier, as for any operator.
`is_using_declaration` answers `true` for it and `is_exported` gives the real answer (after `add_module_export`,
`true`); the other `is_...` predicates (`is_namespace`, `is_function`, `has_internal_linkage`, ...) answer `false`
for it (user, 2026-12-14: "对的", review item [4.8]), as for a module reflection, so code that walks `members_of` and asks them of every member keeps working (decided by
main, 2026-12-13); for the same reason `annotations_of` gives an empty list (decided by main, 2026-12-15, from a
usability study whose member walker had to filter them out first). A `using enum E;` is a using-declaration here too: `is_using_declaration` is true,
`display_string_of` gives `using enum E`, it has no identifier, and `add_module_export` exports the enumerators
it brings in (decided by main 2026-12-16, from the feature probe). Every other operation throws: what a using-declaration names may be an overload set, and asking about that is
later work.

```cpp
export module m;
namespace impl { int f(int); int f(long); struct T { }; }
namespace api { using impl::f; using impl::T; int g(); }

consteval {
  for (auto r : members_of(^^api, std::meta::access_context::current()))
    if (is_using_declaration(r)) add_module_export(r);       // export using impl::f; export using impl::T;
}
static_assert(display_string_of(members_of(^^api, std::meta::access_context::current())[0]) == "using impl::f");
static_assert(identifier_of(members_of(^^api, std::meta::access_context::current())[0]) == "f");
constexpr auto e = type_of(members_of(^^api, std::meta::access_context::current())[1]);   // error (exception)
```

Macro declarations (chapter 3) are given the same way (decided by main, 2026-12-13, as for using-declarations
above): `members_of` of a namespace or a class also gives its macro declarations, one reflection per
declaration (each overload of `show!` is one), and `is_macro(r)` tells them apart. Such a reflection supports
`identifier_of` and `has_identifier` (`"show"`; an operator macro has none), `display_string_of` (the declaration
as written: `"consteval show!(int) = show_int"`), `is_exported`, and `add_module_export`. The other `is_...`
predicates answer `false` and `annotations_of` gives an empty list, as above; every other operation throws for now.

**Future work** (user, 2026-12-13: "应该再加上一个future work是来标准化macro的反射，特别是如果有多个宏重载决议不同，
怎么插入回去等等。现在可以先这样"): a full reflection of macros: the overload set of a macro name and how a choice
among its declarations is reflected, and how a reflected macro is put back into code (spliced, called, or
injected). Until then a macro reflection is only what the paragraph above says.

### 5.5 `import std.all;`

`std.all` is an extension module of this implementation: the whole standard library and everything this
document adds, in one import (user, 2026-12-12: "我认为我们干脆有个拓展叫做std.prelude就是采用我们生成的，包括c的那些
函数像是memset什么的，就是所有header然后按照这个规则来export"). The name is `std.all` (user: "我认为可以用all"; the first idea was
`std.prelude`).

It is generated in the user's build, not listed in advance (user: "我认为考虑兼容性应该动态生成"), so it always
matches the standard library, its version and the options in use. Its source includes every standard header, the C ones too, and `<meta>`; a
consteval block then walks the namespaces and exports what it finds:

- every declaration of the global namespace and of `std` whose name is not a reserved identifier (`_` and an
  upper-case letter first, or `__` anywhere; in the global namespace also any name starting with `_`): types,
  functions, templates, variables, operators and literal operators. So `std::vector`,
  `std::meta::queue_injection` and `::memset` are all there. `_Exit` is exported although it looks reserved: the
  standard names it;
- a name that a namespace has through a using-declaration is exported as a name of that namespace too
  (`std::strlen`, `std::int32_t`, `std::execution::par`);
- a nested namespace with an unreserved name is walked the same way, as that namespace;
- an inline namespace is entered whatever its name, and its members are exported as members of the namespace
  around it (`std::__cxx11::basic_string` is exported as `std::basic_string`);
- the using-directive the standard puts in `std::chrono` is there, so `using namespace std::chrono;` gives the
  literals (`5s`);
- the macros of chapter 3 that `<meta>` declares (`reflect_module!`, `@std::meta::wire` and the others) are
  declarations and are exported with the rest.

```cpp
import std.all;
@std::meta::wire struct point { double x, y; };          // an addition of this document (4.2)
std::vector<point> v;
using namespace std::chrono_literals;                    // a nested namespace: auto t = 5s;
void clear(point& p) { memset(&p, 0, sizeof p); }        // a C function in the global namespace
```

Preprocessor macros are not exported (user, 2026-12-12: "那宏就不export了"): `assert`, `errno`, `NULL` and the like still
come from their headers (or from `gtl::import_c_macros`, 17.4).

`import std;` and `import std.all;` can be used in the same program and in the same translation unit: both
export the same entities.

Both modules export a name with a using-declaration in the entity's own namespace (`namespace std { using
std::vector; }`). Such a using-declaration is transparent to `^^`: `^^std::vector` reflects the template after
`import std;` or `import std.all;`, as it does after `#include <vector>`. A using-declaration that brings a
name into another namespace is not: `^^std::strlen` is an error, as in C++26 (decided by main, 2026-12-12). Like the gtl modules (chapter 17), `std.all` is shipped as a module source
(`share/gcpp/std.all.cppm`) and compiled in the user's build with the user's options; with CMake,
`target_link_libraries(app PRIVATE gcpp::std_all)` (decided by main, 2026-12-12).

## 6. Address of a consteval function in a constexpr variable

Standard C++ does not let the address of a consteval function be stored anywhere. Here a `constexpr` variable
may hold it. Such a variable exists only at compile time, like a variable of type `std::meta::info`.

```cpp
consteval int plus1(int x) { return x + 1; }
struct O { consteval int f() const { return 7; } };

constexpr auto b  = plus1;           // OK: a pointer to plus1
constexpr auto pm = &O::f;           // OK: a pointer to member function
auto bad = plus1;                    // error: only a constexpr variable may hold it
```

Calling through it is the same as calling the function: the call must be a constant expression.

```cpp
static_assert(b(1) == 2);            // OK
static_assert((O{}.*pm)() == 7);     // OK
int m = b(1);                        // OK: 2, exactly as `int m = plus1(1);`
int k(int i) { return b(i); }        // error: i is not a constant, as for plus1(i)
```

It may be a template argument: that is a constant-evaluated context.

```cpp
template <auto F>
int call() { return F(1); }

int v = call<b>();                   // OK: 2;  F(1) is plus1(1)
```

It cannot reach run time in any way:

```cpp
auto r = b;                          // error: a run-time copy
void take(int (*)(int));
void g() {
  take(b);                           // error: passed to a run-time function
  auto p = &b;                       // error: its address
}
```

## 6a. A constexpr function becomes consteval when it must

(User, 2026-12-08: "我认为应该relax语言定义，就是依然允许声明为constexpr可以自动升级".) Standard C++ (P2564) turns only
some functions into immediate functions when their body needs it: lambdas, defaulted special members, and
function template specializations. Here every `constexpr` function does: a `constexpr` function whose body
contains a call to a consteval function that is not a constant expression, or uses a consteval-only value (a
`std::meta::info`, a token sequence) where it is not a constant, is an immediate function, as if declared
`consteval`. Member functions of non-template classes and constructors included. Functions the compiler
declares (a lambda's conversion to a function pointer, its static invoker) are not covered, so converting a
consteval lambda to a run-time function pointer stays an error; defaulted members escalate as in P2564.
Whether a function escalated is part of what a module exports: importers see it as consteval.
A virtual function does not escalate: a consteval function may not override, or be overridden by, one that is
not, so a consteval call in a virtual function's body that is not a constant expression is the usual error
(decided by main 2026-12-16, from the feature probe, where it crashed code generation). The rule holds in every
mode, with or without `-freflection` (user, 2026-12-16: "这个我认为可以在任何情况生效").

```cpp
using seq = std::meta::token_sequence;
constexpr seq twice(seq s) { return s + s; }        // OK: becomes consteval (before: error, s is not a constant)
constexpr std::size_t count(seq s) { return s.size(); }   // OK: consteval
constexpr int sq(int x) { return x * x; }           // unchanged: an ordinary constexpr function
static_assert(count(twice(^^{ a })) == 2);           // OK
int f(int i) { return sq(i); }                       // OK
```

What follows is the standard's rule for immediate functions: calling one outside an immediate context must be a
constant expression, and its address cannot reach run time (chapter 6). A function that escalates once its
definition is seen, after a use that needed it to be an ordinary function (its address taken at run time, a
call that is not a constant expression), makes the program ill-formed, diagnosed at the definition.

This is what code shared by the two versions of a module (4.5) needs: written once as `constexpr`, the function
is consteval in the target version, where its types are consteval-only, and ordinary in the native version,
where they are `std::meta::native` types.

## 7. Decorators: syntax

### 7.1 What a decorator is

A decorator is written with `@` in front of a declaration. It is a consteval function with exactly one
parameter that returns `std::meta::decorator_result`. The parameter is an `info`: the reflection of the
decorated entity.

```cpp
consteval decorator_result same(info target) { return keep(); }

@same int a();                 // same(^^a) runs when a has been declared
```

(A parameter of type token sequence makes the decorator run before the declaration is parsed, and a macro may
follow `@` too: chapter 13. Chapters 7 to 12 are about the `info` kind.)

A name after `@` whose overloads include both kinds (an `info` parameter and a token sequence parameter) is
an error:

```cpp
consteval decorator_result both(info);
consteval decorator_result both(token_sequence);
@both int g();                 // error: both kinds of decorator
```

A function that does not return `decorator_result` is not a decorator:

```cpp
consteval void v(info) { }
@v int k();                    // error: a decorator must return decorator_result
```

### 7.2 Giving arguments

A decorator has no further parameters. Arguments are given by writing an expression whose value is the
decorator: an object with a suitable `operator()`.

```cpp
struct Maker {
  int k;
  consteval decorator_result operator()(info target) const;
};
consteval Maker make(int k) { return Maker{k}; }
constexpr Maker five{5};

@make(4) int d();              // make(4) is evaluated; its result is the decorator
@five int e();                 // an object
@Maker{ .k = 6 } int f();      // a braced initializer; the constructed object is the decorator
@(make(2 + 4)) int g();        // any expression, in parentheses
```

Any object that can be called with the `info` will do, a lambda included. When the name after `@` denotes
several overloaded functions, the one that is called with the `info` is chosen by overload resolution, so a
decorator and a function that makes decorators may share a name:

```cpp
namespace qt {
  consteval decorator_result property(info m);                  // @qt::property
  consteval auto property(std::string_view name) {              // @qt::property("count")
    return [=](info m) consteval -> decorator_result { /* ... */ return keep(); };
  }
}
struct C {
  @qt::property          int m_value;     // property(^^C::m_value)
  @qt::property("count") int m_n;         // property("count") is evaluated; the lambda is the decorator
};
```

### 7.3 What may be written after `@`

A name, a qualified name, a name with template arguments, a call, a braced initializer; any other expression
needs parentheses.

```cpp
template <int N> consteval decorator_result plus(info target);

@same int a();
@ns::same int b();             // qualified
@plus<3> int c();              // template arguments
@(cond ? same : other) int h();   // another expression: parentheses
```

Several decorators and attributes may be mixed in any order. Decorators stand before `export`.

```cpp
@same @same int h();
[[nodiscard]] @same int i();
@same [[nodiscard]] int j();

@same export int m1();         // OK
export @same int m2();         // error
```

`export` (and `extern "C"` without braces) is not part of the decorated declaration: it stays where it was
written, and what replaces the declaration is parsed inside it. A decorator does not see it, and a replacement
does not write it:

```cpp
consteval decorator_result rep(info) { return replace(^^{ int g(); }); }
@rep export int g() { return 1; }        // g is exported
consteval decorator_result make_inline(seq d) { return replace(^^{ inline \(d) }); }
@make_inline export int c = 0;           // make_inline receives  int c = 0;  c is exported
```

Declarations put after the entity (`define_outside`) are not inside it: they are exported only if written with
`export`, or if the decorated declaration is inside `export { }`.

One declaration, one declarator:

```cpp
@same int x, y;                // error
```

### 7.4 Templates

The position relative to the template-head decides what is decorated.

```cpp
template <class T> @same T tf(T);    // after the template-head: runs for each specialization (chapter 12)
@same template <class T> T tg(T);    // before the template-head: runs once, on the template itself
```

### 7.5 What can be decorated

Classes (definitions and declarations), enumerations, functions, variables, aliases (`using A = T;`, also at
block scope), concepts, namespaces and namespace aliases, enumerators; members of all these kinds; templates of
them; explicit specializations.

```cpp
enum class Color { red, @label("light green") green, blue };   // label(^^Color::green) runs
```

A structured binding declaration (`@d auto [a, b] = f();`) is decorated as the variable that holds the
initializer: the decorator receives the reflection of that unnamed variable. (This may change.)

A variable declared in a for-init, in the init-statement of an `if` or `switch`, in a condition (`if (@d auto x = f())`) or in a range-for (`for (@d auto& e : v)`) may be decorated too. There a token decorator (13.2) receives the declaration up to the token that ends it in that place (`;`, `)` or `:`), without that token; `replace` tokens are parsed as a declaration of that place, with no terminating `;`; replacing tokens that hold more than one declaration are ill-formed there (user, 2026-12-13: "如果多出声明我认为可以直接非良构"); nothing special is reported: the tokens are parsed as that place's declaration, and what follows it is an ordinary syntax error there (user: "本来这里就不能多出什么东西，就按照正常解析的错误报就行了").

A block-scope function declaration (`void h() { @d void g(int); }`) or block-scope extern variable declaration
(`@d extern int v;`) may be decorated. The decorator receives the function or variable the declaration names, the
one `^^g` gives after a declaration at namespace scope (`^^` itself cannot be applied there, P2996); what it
injects goes at the block, as for a local variable (decided by main 2026-12-17).

A function parameter may be decorated, a lambda's and a constructor's too. The decorator receives the reflection
of the parameter, the one `parameters_of` gives for it (user, 2026-12-20: "第二个可以是传入一个parameter的反射"). It runs when the function's declarator is complete, because the parameter's reflection needs the function to exist; the parameters' decorators run in the order of the parameters, all before the decorators of the function, and the default arguments are read after them, as a variable's decorator runs before the initializer (8.2). It may use what applies to a parameter: the queries, `annotate` (10.1), and
`set_initializer` for the default argument (10.5). `replace` and `discard` are not available, as for a non-static
data member: they would change the function's type. In a template it runs when the function's own decorators do
(chapter 12) (these details decided by main, 2026-12-20). A token decorator (13.2) or a macro (13.3) on a parameter rewrites the tokens of that one parameter-declaration, from after the decorator up to the `,` or `)` that ends it (found by pairing brackets), default argument included, before it is parsed (user, 2026-12-20, on main's proposal: "可以"). The result may be no parameter, one, or several: `replace(tokens)` gives the tokens read in its place, commas included; `discard()` removes the parameter with the comma that goes with it; `keep()` leaves it; `then` is as in 13.2. A macro's result stands in front of the parameter-declaration, as in front of a declaration (13.3).

```cpp
consteval decorator_result with_tag(seq p) {         // p is `int x`
  return replace(^^{ \(p), tag_t = {} });
}
int f(double d, @with_tag int x);                    // reads as:  int f(double d, int x, tag_t = {});
consteval decorator_result drop(seq) { return discard(); }
int g(int a, @drop int unused);                      // reads as:  int g(int a);
```

In a template the rewrite is done after instantiation, for each specialization, when the function's other decorators run for it (chapter 12): the decorator receives the parameter-declaration's tokens for that specialization, and what it returns is that specialization's parameters (user, 2026-12-20: "这个应该是在实例化之后再执行").

```cpp
template <class T> struct S { void g(@with_tag T v); };
S<int> s;                                            // with_tag runs now, for S<int>::g
```

A definition of the function outside its class writes the decorated parameter with the same tokens as the declaration in the class, the decorator included; it is rewritten there in the same way. Anything else is ill-formed (user, 2026-12-20: "要求必须和定义处tokenwise一致"; before that, the same day: "必须匹配变换过的，或者是类外的也要有这个装饰器").

```cpp
struct C { void g(@with_tag int v); };               // void g(int v, tag_t = {});
void C::g(@with_tag int v) { }                       // OK: the same tokens
// void C::g(int v, tag_t) { }                       // error: not the tokens of the declaration
// void C::g(int v) { }                              // error
template <class T> void S<T>::g(@with_tag T v) { }   // OK: rewritten for each S<T>, as the declaration is
```

A token decorator or a macro on a parameter of a function template itself is ill-formed, a member template's and a generic lambda's too: deduction and overload resolution use the template's parameters before any specialization exists, so a rewrite afterwards could not take part in them (user, 2026-12-20: "或者干脆就禁止这种东西。具体要看函数隐式实例化规则是什么", then "可以这样规定"; this replaces "实例化过后再替换，然后把这个函数加入这次判定的重载集合" of the same day). A non-template member of a class template is allowed, as above: its declaration is made with the class's specialization, with no deduction. A decorator that receives the parameter's reflection does not change the function's type and is allowed in every template.

```cpp
template <class T> void h(@with_tag T v);            // error: h is a function template
auto l = [](@with_tag auto v) {};                    // error: a generic lambda
template <class T> struct S2 {
  void g(@with_tag T v);                             // OK: rewritten for each S2<T>
  template <class U> void m(@with_tag U u);          // error: a member template
};
``` A parameter in a function type that declares no function (`void (*cb)(@d int)`) has no such reflection; decorating it is an error for now (a gap, not a ruling).

```cpp
consteval decorator_result dflt(info p) {      // p reflects the parameter x of h
  set_initializer(p, ^^{ = 5 });
  return keep();
}
int h(@dflt int x);                            // h() is h(5)
```

A friend declaration that declares a function or a class may be decorated. The decorator receives the entity
the friend declaration declares: the namespace-scope function, or the class. On a function it runs when a
member function's decorator would; `@d friend class X;` is `@d class X;` at that place.

```cpp
struct HF {
  int v;
  @same friend constexpr int twice(HF h) { return 2 * h.v; }   // receives ^^twice
  @same friend int other(HF);                                  // receives ^^other
  @same friend class X;                                        // as  @same class X;
  @same friend Y;                                              // error: declares nothing, it names a type
};
```

In a class template a decorated friend that depends on the template's parameters is treated as a decorated
member is (chapter 12): the friend comes into being with each specialization of the class, and the decorator
runs for each. A friend that does not depend on them is one entity, and its decorator runs once (12.4).

```cpp
template <class T> struct H { @same friend int get(H) { return 0; } };
H<int> a;  H<char> b;        // same runs twice: for get(H<int>) and for get(H<char>)
```

Everything else is ill-formed. In particular a decorator stands on a declaration, never on an expression, and
never where it would not be clear what is decorated:

```cpp
auto l = @same [] { return 1; };     // error: a lambda is an expression
@same struct { } a;                  // error: the class or the variable?
@same struct S2 { } s2;              // error: the same
@same typedef struct { } TS;         // error: the same
@same using M::f;                    // error: a using-declaration
@same using namespace N;             // error: a using-directive
@same template struct X<int>;        // error: an explicit instantiation
@same static_assert(true);           // error
```

## 8. Decorators: when they run

### 8.1 Several decorators

`@a @b @c D`: `a`, `b`, `c` run in that order. Each works on the real entity, so each sees what the ones
before it did.

```cpp
consteval decorator_result add_x(info c) { return add_members(^^{ int x; }); }
consteval decorator_result count(info c) {
  int n = nonstatic_data_members_of(c, access_context::unchecked()).size();
  return add_members(^^{ static constexpr int n = \(reflect_constant(n)); });
}

@add_x @count struct A { };          // A::n == 1: count sees the x that add_x added
@count @add_x struct B { };          // B::n == 0: count ran first
```

A decorator that fails is a hard error; the ones after it do not run.

**The queue.** All the decorators of one declaration wait in one queue, and the one that is first in this
order always runs next:

1. macros after `@` (they are expanded);
2. decorators with a token sequence parameter (13.2);
3. decorators with an `info` parameter;

and within one kind, the order in which they are written. A decorator brought in by `then(d)` takes the place
right after the one that brought it in. The queue is looked at again after every step, so when a decorator
brings in one of an earlier kind, that one runs before everything that was still waiting:

```cpp
@a @b struct S { };          // a, b take `info`;  a returns then(^^t), and t takes a token sequence
// order:  a,  t (of an earlier kind than b, so it goes first),  b
```

The same holds for everything a decorator can set going (the hooks of chapter 9, the steps of 8.3): each
belongs to a moment, and the compiler works through the queue moment by moment. When something adds an entry
for a moment that has already passed, that entry runs as soon as the step that added it has finished, before
anything that was still waiting. Nothing is refused for coming late; an entry is an error only if what it does
is forbidden at the time it runs (for instance changing the layout of a complete class, chapter 15).
So the same metafunction may be applied at different moments; allowing for that is the job of whoever writes
it.

### 8.2 At which moment

The decorators of a declaration run as early as the entity exists, before the parts that are parsed later:

| Decorated | Its decorators run | State of the entity then |
|---|---|---|
| class definition | at the closing `}` | open: all written members are declared; no layout yet; member function bodies and default member initializers not parsed |
| function definition | after the declarator, before the body | body not parsed |
| variable | after the declarator, before the initializer | initializer not parsed; an `auto` type not deduced |
| member | after its own member-declaration | the class is open |
| declaration only (`@d struct S;`, `@d int f();`, alias, concept) | after the declaration | |

For a class this means a decorator sees the written members, may add more, and the function bodies are parsed
only afterwards, so they can use what was added:

```cpp
@count struct P {
  int x, y;
  int get() { return n; }            // OK: the body is parsed after the decorators; P::n == 2
};

consteval decorator_result too_early(info c) {
  auto s = size_of(c);               // error (exception): the class is not complete yet
  return keep();
}
```

### 8.3 The order for a class

For a class `C`:

1. each member's decorators, as the member is parsed;
2. at `}`: `C`'s own decorators, in order;
3. the work queue (`on_class_completing`, `on_derived`: chapter 9);
4. `C` is complete;
5. `C`'s `on_finalize`, then its members' `on_finalize`.

### 8.4 Who may change what

Only an entity's own decorators may change or remove it; a function that a base class's `on_derived` runs on it
counts as one of them (9.4). Other code that works on a class (the decorators of its members, hooks, consteval
blocks in it) can only add to it. A member's decorator adds to its class with
`queue_injection(parent_of(m), tokens)`; the tokens go right after the member, as if written there (user,
2026-12-14: "可以直接在这个成员后面", review item [3.10]): so the order of data members, and with it the layout and
the order of initialization, is that order. The access in effect there applies, unless the tokens write their own
access specifier, which applies to the injected tokens only, not to the members written after them (decided by
main 2026-12-14):

```cpp
consteval decorator_result acc(info m) {
  queue_injection(parent_of(m), ^^{ int get() const { return \(id(identifier_of(m))); } });
  return keep();
}
struct G { @acc int v = 4; };        // G::get() is added
```

## 9. Decorator results

What a decorator returns says what is to be done to the entity.

| Result | Meaning |
|---|---|
| `keep()` | nothing |
| `add_members(tokens)` | add members to the class (9.1) |
| `define_outside(tokens)`, `define_outside(tokens, ^^ns)` | declare something after the entity (9.2) |
| `on_finalize(^^fn)` | run `fn` when the entity is settled (9.3) |
| `on_definition(^^fn)` | run `fn` when the entity gets its definition (9.3) |
| `on_class_completing(^^fn)` | run `fn` at the `}` of the class, before it is complete (9.4) |
| `on_derived(^^fn)` | run `fn` for every class derived from this one (9.4) |
| `on_instantiation(^^fn)`, `on_substitution(^^fn)` | templates (chapter 12) |
| `replace(tokens)`, `discard()` | chapter 11 |
| `then(d)` | `d` runs next, as if `@(d)` had been written after this decorator; `d` is a reflection of anything that may follow `@` (chapter 13): a function, or a constant object such as `reflect_constant(obj)` or a lambda (decided by main 2026-12-16) |

Several results are joined with `.with_next`; they are applied in the order written:

```cpp
return add_members(^^{ int v = 7; }).with_next(define_outside(^^{ int helper(); }));
```

A function run by a result (`fn` above) takes the `info` of the entity and returns `decorator_result` or `void`.
A function run by `on_finalize` or `on_definition` works on a settled entity: it may return `keep`,
`define_outside`, further hooks, and `add_members` within the limits of chapter 15; not `replace` or `discard`.

### 9.1 `add_members`

The tokens are parsed as members at the end of the class. Any kind of member; decorators written on them run.

```cpp
consteval decorator_result am(info) {
  return add_members(^^{ using T = int;  int f() { return 1; }  int data;  virtual void v(); });
}

@am struct S {
  T early;                           // error: T does not exist yet when this line is parsed
  int body() { return f() + T{}; }   // OK: bodies are parsed after the class is complete
};
```

The access of added members follows the class-key, not what the class body ended with: public in a `struct`,
private in a `class`. Access-specifiers inside the tokens apply as written.

```cpp
@am struct A { private: int hidden; };     // f, data, v are public
@am class  K { public:  int shown;  };     // f, data, v are private

consteval decorator_result am2(info) { return add_members(^^{ public: int p; private: int q; }); }
@am2 class K2 { };                         // p is public, q is private
```

Each `add_members` starts again from the access of the class-key.

Only the definition of a class can take members:

```cpp
@am int notclass();                  // error: not a class
@am struct Fwd;                      // error: not a definition
```

In a decorator, `queue_injection(cls, tokens)` for the decorated class means `add_members(tokens)`.

### 9.2 `define_outside`

The tokens are parsed as declarations after the entity, in the scope the entity was declared in.

```cpp
namespace n {
  consteval decorator_result fac(info c) {
    return define_outside(^^{ \(c) \(id("make_", identifier_of(c)))(); });
  }

  @fac struct W { };                 // right after W:  W make_W();   in namespace n
}

void f() {
  @n::fac struct L { };              // right after L:  L make_L();   in this block
}
```

For a member of a class (a nested class, a data member, a member function), "after" would be inside the
class. The declarations go to the namespace of the outermost class instead, after that class is complete
(decided by main, 2026-12-13, for members that are not classes too: `struct G { @fac int v; };` declares at
namespace scope, after `G`):

```cpp
namespace n {
  struct Outer {
    @fac struct In { };
  };                                 // here:  Outer::In make_In();   in namespace n, not in Outer
}
```

A second argument names the namespace:

```cpp
consteval decorator_result into(info) { return define_outside(^^{ int g; }, ^^other); }   // other::g
```

For a definition, `define_outside` takes effect after the entity's `on_finalize`. For a declaration that is not a
definition (`@fac struct L2;`, `@fac int f();`) it does not wait for a definition: it takes effect right after
the declaration, before `on_finalize`, which still waits (9.3). If the tokens need the definition (the members of
`L2`), they fail there and the program is ill-formed, as when they are written there by hand (user, 2026-12-14:
"这个不用等，如果因为没有定义失败这个是非良构的", review item [3.8]; replaces waiting until the definition or the end of
the translation unit). In a decorator, `queue_injection(tokens)`
means `define_outside(tokens)` and `queue_injection(ns, tokens)` means `define_outside(tokens, ns)`.
These take effect in the order they happen: what the decorator queues while it runs, in call order, then
what it returns, in the order written. So `queue_injection(^^{ int a1; }); return define_outside(^^{ int a2 = a1; });`
declares `a1` before `a2` (decided by main, 2026-12-12).

In these tokens the class of an out-of-class definition may be given by its reflection:

```cpp
consteval decorator_result outf(info c) { return define_outside(^^{ int \(c)::f() { return 5; } }); }
@outf struct D { int f(); };         // with c = ^^D:  int D::f() { return 5; }
```

### 9.3 `on_finalize`, `on_definition`

`on_finalize(^^fn)`: `fn` runs when nothing more will change about the entity.

```cpp
consteval void fin(info c) { /* c is settled: for a class, size_of(c) works */ }
consteval decorator_result d(info) { return on_finalize(^^fin); }

@d struct A { };                 // fin runs right after A is complete

@d struct B;                     // nothing yet: B has no definition
struct B { };                    // fin runs here

@d int v = 1;                    // fin runs after the initializer

struct M {
  @d int f() { return 1; }       // fin runs after M is complete and its function bodies are parsed
};
```

All `on_finalize` run in the order in which they were attached; a class's own run before its members'.

`on_definition(^^fn)`: `fn` runs when the entity gets its definition, which may be later than the decorated
declaration.

```cpp
consteval void def(info f) { /* function_body_of(f) works here (with -ftoken-reflections, 1.6) */ }
consteval decorator_result od(info) { return on_definition(^^def); }

@od int h();                     // nothing yet
int h() { return 1; }            // def runs after this definition
```

### 9.4 `on_class_completing`, `on_derived`

`on_class_completing(^^fn)`, returned by the decorator of a member: `fn` runs on the class, at its `}`, while
the class is still open. It sees all members and may add more.

```cpp
consteval void check(info cls) { /* cls is open */ }
consteval decorator_result m(info) { return on_class_completing(^^check); }

struct S {
  @m int a;
  @m int b;
};                               // at this }: check(^^S) twice, in member order; then S is completed
```

`on_derived(^^fn)`, returned by the decorator of a class: `fn` runs as a decorator on every class derived
from it. It counts as a decorator of that class, so it may change or replace it within 11.3, as the class's own
decorators may; that is allowed, though not recommended (user, 2026-12-14: "我认为没有具体理由不允许，只是可以不建议那么
做，我认为没有必要编译器层面禁止", review item [3.12]). A hook that replaces the derived class does not run again on the
replacement, as a decorator does not run on its own replacement (11.2) (decided by main, 2026-12-20).

```cpp
consteval decorator_result reg(info derived) {
  return add_members(^^{ static constexpr bool registered = true; });
}
consteval decorator_result root(info) { return on_derived(^^reg); }

@root struct Base { };                     // reg does not run on Base itself
struct D1 : Base { };                      // reg(^^D1) at the } of D1
struct D2 : D1 { };                        // reg(^^D2): indirectly derived counts
struct M2 : D1, Base { };                  // once, although Base is reached twice
template <class T> struct DT : D1 { };     // once for each specialization
```

Both go through the work queue of the class, which runs in rounds: a hook attached during one round runs in
the next. More than 256 rounds is an error.

## 10. Operations called directly

These are functions a decorator calls in its body. They take effect at once, not through the returned result.

### 10.1 `annotate`

Adds an annotation, as if `[[= value]]` had been written on the entity.

```cpp
consteval decorator_result tag(info e) {
  annotate(e, reflect_constant(7));          // as if [[=7]] were written on e
  return keep();
}
@tag int a();
```

It is not limited to decorators or to the decorated entity: any code that may have side effects can annotate
any entity.

```cpp
struct SomeOtherClass { };
consteval { annotate(^^SomeOtherClass, reflect_constant(1)); }   // OK
```

An annotation equal to one already there (same type and value) is not added a second time.

### 10.2 `remove`

Removes an annotation. Only a decorator of the annotated entity may do this.

```cpp
consteval decorator_result untag(info e) {
  remove(annotations_of(e)[0]);              // OK: e is the decorated entity
  return keep();
}

struct Other { };
consteval { remove(annotations_of(^^Other)[0]); }    // error: not a decorator of Other
```

It removes annotations only. Members are not removed this way:

```cpp
consteval decorator_result rm(info c) {
  remove(members_of(c, access_context::unchecked())[0]);   // error: not an annotation;
  return keep();                                           //   to take things away use replace or discard
}
```

### 10.3 `add_base`

Adds a base class, while the class is still open.

```cpp
struct Base { };

consteval decorator_result base(info c) {
  add_base(c, ^^Base);                       // as if `: public Base` had been written: ^^Base means
                                             //   define_base(^^Base), whose access is public unless given
  return keep();
}
@base struct D { };

consteval decorator_result vbase(info c) {
  add_base(c, define_base(^^Base, {.is_virtual = true}));   // define_base gives the details of the base
  return keep();
}

struct Done { };
consteval { add_base(^^Done, ^^Base); }      // error: Done is complete
```

`define_base` and its options, like `data_member_spec` (written down by main, 2026-12-13, as the fork has them):

```cpp
namespace std::meta {
  struct base_options { access_kind access = access_kind::public_; bool is_virtual = false; };
  consteval info define_base(info type, base_options options = {});   // a base description; add_base takes it
}
```

Any code that works on the class while it is open may add a base, not only the class's own decorators:

```cpp
consteval decorator_result needs_base(info member) {
  add_base(parent_of(member), ^^Base);       // OK: called by the decorator of a member
  return keep();
}
struct E { @needs_base int x; };             // E derives from Base
```

Adding a base does not change members that have already been parsed. What their declarations meant when they
were parsed is what they mean:

```cpp
using T = int;
struct Named { using T = long; };
consteval decorator_result named(info c) { add_base(c, ^^Named); return keep(); }

@named struct F {
  T x;                           // int: parsed before Named became a base, and it stays int
  int size() { return sizeof(T); }   // sizeof(long): bodies are parsed after the class is complete,
};                                   //   when Named::T is found
```

A class like `F`, in which a name means one thing where it was parsed and another in the completed class, is
ill-formed, no diagnostic required. This is the rule C++ already has for names used in a class
([class.member.lookup]); adding a base is one more way to break it.

A member that should mean something else has to be replaced (chapter 11).

### 10.4 `set_body`

Gives a function its body. Only the function's own decorator may do this, and only before a body has been
parsed.

```cpp
consteval decorator_result sb(info f) {
  set_body(f, ^^{ { return 42; } });
  return keep();
}

@sb int f1() { return 1; }       // f1() == 42: the written body is never parsed
@sb int f2();                    // f2 is defined now
int f2() { return 0; }           // error: redefinition (a note says the body was given by set_body)
struct S { @sb int m(); };       // OK: member functions too

consteval { set_body(^^f1, ^^{ { return 0; } }); }   // error: not f1's decorator
```

The body refers to a parameter by its name, or by its reflection put into the tokens with `\( )`. The second
works for a parameter that has no name:

```cpp
consteval decorator_result fwd(info f) {
  info p = parameters_of(f)[0];
  set_body(f, ^^{ { return \(p) + 1; } });
  return keep();
}
@fwd int inc(int);               // inc(2) == 3: the body uses the unnamed parameter
```

### 10.5 `set_initializer`

Gives a variable its initializer, or a parameter its default argument. A written one is replaced. As with `set_body`, only a decorator of that declaration may do this (for a parameter, its own decorator or a decorator of its function), and only while its decorators run (8.2); a static data member declared in its class without `inline` gets its initializer through the decorator of its definition outside the class, and a parameter of a function-template specialization cannot be given one (its default arguments are its template's). Both follow standard C++: an in-class declaration of a non-inline static data member is not its definition, and an explicit specialization may not have default arguments ([temp.expl.spec]) (decided by main, 2026-12-13; reason added 2026-12-14, review item [4.13]).

```cpp
consteval decorator_result si(info v) {
  set_initializer(v, ^^{ = 42 });
  return keep();
}

@si int g1 = 1;                  // 42
@si int g2;                      // 42
struct T {
  @si static inline int s;       // 42
  @si int nsdm = 0;              // the default member initializer is 42
};

consteval decorator_result da(info f) {
  set_initializer(parameters_of(f)[0], ^^{ = 5 });
  return keep();
}
@da int h(int x);                // h() is h(5)
```

### 10.6 Queries

- `is_open(r)`: would a change to `r` be accepted now;
- `has_definition(r)`;
- `is_inline(r)`.

## 11. replace and discard

### 11.1 `replace(tokens)`: what happens

The written declaration is thrown away as a whole, and the tokens are parsed in its place: at the same
position, in the same scope. Parts of the old declaration that had not been parsed yet (function bodies,
initializers) are never parsed.

```cpp
consteval decorator_result empty(info c) {
  return replace(^^{ struct \(id(identifier_of(c))) { }; });
}

@empty struct N {
  int ignored;
  void f() { this is never parsed }
};
// N is:  struct N { };
```

The tokens must begin with a declaration of an entity of the same name and the same kind. Further declarations
may follow it; they land where `define_outside` would put them (9.2).

```cpp
consteval decorator_result r1(info) { return replace(^^{ struct Other { }; }); }
@r1 struct X { };        // error: the tokens do not declare a class X

consteval decorator_result r2(info) { return replace(^^{ struct Y { }; int extra; }); }
@r2 struct Y { };        // OK: Y is replaced; `int extra;` is declared after it
```

### 11.2 What goes over to the new entity

`@a @b @c D`, where `b` returns `replace(D2)`, behaves exactly as if the user had written `@c D2`, with
everything `a` attached now attached to `D2`:

- decorators written after the replacing one (`c`) run on the new entity;
- hooks attached before the replacement (`on_finalize`, `on_definition`, `on_class_completing`, `on_derived`)
  and `define_outside` results apply to the new entity;
- annotations of the old entity are annotations of the new one (an annotation written again in the tokens is
  not doubled).

Members and bases that decorators before the replacement added (`add_members`, `add_base`) are part of the
declaration as it is now. They are in one place only: the replacing decorator sees them in the class, a token
decorator sees them in the tokens it receives (13.2), and the replacement replaces them with the rest. The new
class has exactly what the replacing tokens say; nothing is added to it again.

```cpp
consteval decorator_result am(info)  { return add_members(^^{ int extra {}; }); }
consteval decorator_result rep(info) { return replace(^^{ struct Q1 { }; }); }
// constify: replaces the class by a copy of it in which every data member is const
@am @constify struct A { int v; };   // A { const int v; const int extra; }: constify copied extra
@am @rep      struct Q1 { };         // Q1 { }: rep did not write extra, so it is gone
```

Decorators written in the replacing tokens on the new declaration join the queue of 8.1 with the ones still
waiting: the order of kinds holds (a token decorator runs first, before it is parsed), and within a kind the
waiting ones run before the new ones: `@c @x D2` if the tokens are `@x D2` and both take `info` (decided by main,
2026-12-13).

What does not go over: anything that came from the members of the old class. Their decorators' work is
dropped with them. Members of the new class that are written with decorators run those decorators. What the old
class's consteval blocks already declared in a namespace (`queue_injection(ns, ...)`, 2.2) was read into the
stream when each block ended (0.1) and stays; a member's `define_outside`, which waits for the class to be
complete, is dropped with the member (decided by main, 2026-12-13):
`@empty struct N { consteval { queue_injection(^^::, ^^{ int from_n = 1; }); } };` leaves `::from_n` declared.

```cpp
consteval decorator_result note(info c) { annotate(c, reflect_constant(1)); return on_finalize(^^log_it); }

@note @empty @count struct D { int a, b; };
// note:   D gets the annotation 1 and a finalize hook
// empty:  D is replaced by  struct D { };   the annotation and the hook go over
// count:  runs on the new D and sees no data members
// at the end log_it runs once, on the new D
```

### 11.3 Who may replace, and when

Only an entity's own decorator, by returning `replace`. No other code can replace an entity.

Only at the first declaration of the entity:

```cpp
struct Fwd;
@empty struct Fwd { };               // error: Fwd has been declared before
```

Not after the entity has been found by name lookup anywhere (written name, `^^name`, splice, unevaluated
operand, or a lookup during constant evaluation). Lookups inside the declaration itself, and reflections
obtained without lookup (the `info` a decorator receives, `members_of`), do not count. The general rule behind
this: if something in the program depends on a definition that a metafunction later changes, so that it would
mean something else when looked at again, the program is ill-formed, no diagnostic required.

In a template, a decorated local declaration is replaced in each instantiation (12.4). A lookup of it in the template's definition found the template's declaration, not the one of the instantiation, so it does not count: in the instantiation every use after it, dependent or not, means the replacing declaration (`using A = int;` replaced by `using A = long;` makes `sizeof(A)` 8 there) (decided by main, 2026-12-13).

In one result, `replace` cannot be joined with `add_members`, `discard` or a second `replace`; with
`define_outside` and the `on_...` hooks it can, and they apply to the new entity.

```cpp
consteval decorator_result r3(info) {
  return replace(^^{ struct Z { }; }).with_next(add_members(^^{ int v; }));
}
@r3 struct Z { };                    // error: write the member into the replacing tokens instead
```

### 11.4 What the replacing tokens may contain

They are parsed like tokens written at that place. In particular a member may change from static to
non-static or back, and an access-specifier in the tokens stays in effect for the members after it, exactly as
for injected tokens (2.3); that is the user's responsibility.

```cpp
struct M {
  @rs static int f();                // rs replaces it with  `int f();` : f is a non-static member now
};

struct A {
  @rpriv int m;                      // rpriv replaces m with  `private: int m;`
  int after;                         // private too: the `private:` stays in effect
};
```

Decorators written in the replacing tokens are handled as usual, those with a token sequence parameter too:
they run on the replacing declaration before it is parsed.

```cpp
consteval decorator_result late2(info c) {
  return replace(^^{ @strip_final struct Z final { }; });      // OK: strip_final gets `struct Z final { };`
}
```

A replacement that is replaced again, more than 256 times in a row, is an error.

Replacing in templates: chapter 12.

### 11.5 `discard()`

The entity is processed completely first (all its decorators, hooks, completion, `on_finalize`). Then it is
hidden: name lookup no longer finds it. It does not cease to exist.

```cpp
consteval decorator_result alias_old(info c) {
  return define_outside(^^{ using Old = \(c); }).with_next(discard());
}

@alias_old struct B { int v; };
struct B : Old { };                  // OK: the name B is free again; Old still names the first class
```

A discarded entity stays usable through its reflection (as in `Old` above); `members_of` no longer lists it.
It and a later entity that takes its name are two entities, so their linkage names differ (16e), in the same way
in every translation unit: `int f(Old);` and `int f(B);` above are two functions of one program (decided by main,
2026-12-20). The discarded entity's name carries a tag made from the tokens of its declaration (`[abi:dis...]`,
as an added member's `[abi:inj...]`, 15.2). The same holds for a declaration that `replace` took away and that a
reflection taken before still reaches.

Like `replace`: only as the result of the entity's own decorator, only at the first declaration, and not
after the entity has been found by lookup.

It is not available where taking the entity away would change the class or leave a hole:

```cpp
struct C { @dis int data; };         // error: a non-static data member (also: virtual functions,
                                     //   anonymous unions)
@dis namespace ns { }                // error: a namespace (also: specializations)
```

`@dis @rep X`: `dis` returns `discard()` and `rep` then replaces `X`: the discard applies to the replacement.

## 12. Decorators and templates

### 12.1 Before or after the template-head

```cpp
@d template <class T> struct Box { T v; };    // before: d runs once, on the template
template <class T> @d struct Box2 { T v; };   // after:  d runs on every specialization
```

**Before the head**, the decorator receives the reflection of the template. Its results work on the template:

- `add_members(tokens)` adds template code to the class template;
- `define_outside(tokens)` takes effect once, after the template;
- `replace(tokens)` replaces the whole template declaration;
- `on_instantiation(^^fn)` and `on_substitution(^^fn)` attach a function that runs for each specialization
  (12.2, 12.3). Both work on every kind of template; `on_instantiation` runs where and when a decorator after
  the head runs for that kind (12.2, 12.4) (decided by main 2026-12-14).

**After the head**, the decorator runs for each specialization, when it is instantiated; it receives the
reflection of that specialization. Its arguments may use the template parameters:

```cpp
template <class T> @tag<sizeof(T)> struct Box3 { };
```

### 12.2 Running for each specialization of a class template

A decorator after the head, and a function attached with `on_instantiation`, are the same thing: they run when
a specialization is instantiated, while it is open (its members are made, it is not complete). Everything
works as for an ordinary class: `add_members`, `add_base`, `annotate`, `define_outside`, `replace`, hooks.

```cpp
consteval decorator_result hf(info c) {
  return add_members(^^{ friend std::size_t hash(const \(c)&) { return 0; } });
}
template <class T> @hf struct H { };

H<int> h;                            // hf(^^H<int>) ran when H<int> was instantiated
```

Nothing happens for a specialization that is not instantiated:

```cpp
consteval decorator_result out(info c) { return define_outside(^^{ void reg(\(c)*); }); }
template <class T> @out struct R { };

R<int>* p;                           // nothing: R<int> is not instantiated
R<int> r;                            // ::reg(R<int>*) is declared now
```

A program that depends on when that is, is ill-formed, no diagnostic required.

A query that needs the finished class instantiates it first, so what the decorators add is seen:
`annotations_of(^^H<int>)` instantiates `H<int>`.

`replace` for a specialization replaces that specialization only. The replacing declaration begins with
`std::meta::decl_of(r)`, which gives the tokens that begin a declaration of the same kind as `r`, up to and
including its name, the name as an entity token for `r` (so for `V<int>` there is no `template <>` and no argument
list to write). The rest follows as usual (user, 2026-12-14: "就是直接\(class_decl_of(original)) : base... {}", then
"干脆来一个decl_of(info)可以直接返回相同类型的decl，可以直接插入，比如using或是变量声明", review item [3.13]):

| `r` is | `decl_of(r)` gives | for example |
|---|---|---|
| a class | its class-key and name: `struct V<int>` | `\(decl_of(c)) : Base { long v; };` |
| an alias | `using` and its name | `\(decl_of(a)) = long;` |
| a variable | its specifiers, type and name: `constexpr int var<int>` | `\(decl_of(v)) = 7;` |
| a function | its specifiers, return type, name and parameters; for a member function also its cv- and ref-qualifiers (`const`, `&&`) and `noexcept`; for a constructor, not its member initializers, which are written after it | `\(decl_of(f)) { return 2; }`, `\(decl_of(ctor)) : v(1) { }` |
| a friend function | the same, beginning with `friend` | `\(decl_of(f)) { return 2; }` keeps it a friend |
| an enumeration | its enum-key, name and underlying type if written: `enum class E : int` | `\(decl_of(e)) { a, b };` |
| a non-static data member | its specifiers (`mutable`), type and name; a bit-field's width | `\(decl_of(m)) = 3;` |
| a namespace, a namespace alias | `namespace` and its name | `\(decl_of(n)) { int x; }` |
| a template (concepts included) | its template head, then the row of what it declares | `\(decl_of(t)) { ... };` |

```cpp
namespace std::meta { consteval token_sequence decl_of(info r); }

consteval decorator_result rep(info c) {     // c is ^^V<int>
  return replace(^^{ \(decl_of(c)) : Base { long v; }; });           // OK
}
// `template <> struct \(c) { ... };` and `struct V { ... };` (the template's name) are errors: write decl_of
```

To change what `decl_of` would give (a variable's type), write the declaration yourself with the name interpolated:
`long \(v) = 7;` (12.4). A specialization has no identifier of its own (`has_identifier(^^V<int>)` is false, as in
P2996), which is why its name is not spelled out. `decl_of` works for every declaration `replace` can replace,
templates or not, and keeps what the declaration wrote that is not its body: default arguments and attributes (`[[nodiscard]]`) too (decided by main 2026-12-16, from the feature probe: without them a replace silently dropped a default argument, and one without `friend` made a member); it is in `<meta>` because the class-key and the specifiers as declared are compiler knowledge
(the table's contents decided by main 2026-12-14; user: "可以，就这样规定，如果是成员函数，cvref限定会包括，ctor的
初始化器需要手动写"). A token decorator brought in with `then` while a specialization is decorated receives that specialization's
declaration, beginning as `decl_of` writes it, then the rest as the template has it. So the first tokens already
begin a valid replacement (decided by main 2026-12-14, question from SPEC-REPLACE-SPEC-FORMS):

```cpp
consteval decorator_result swap_body(seq d) {   // d = `struct \(^^X<int>) { T v; };`
  return replace(^^{ \(d.subseq(0, 2)) { long w; }; });   // struct X<int> { long w; };
}
consteval decorator_result th(info) { return then(^^swap_body); }
template <class T> @th struct X { T v; };
X<int> x;                            // x.w
```

The name is an entity token and there is no template-head. A name such as `T` in the tokens is read as in the
class's own tokens, so here it is `int`.

The class the template itself gives for these arguments must be
valid first:

```cpp
template <class T> @rep struct V { T v; };
V<int> ok;                           // replaced
V<void> bad;                         // error: `void v;` is invalid before rep gets to run
```

Names in tokens parsed at an instantiation are looked up as in any template: what was visible at the template
definition, plus argument-dependent lookup, as 3a.1 says; an unqualified name does not find a member of a dependent
base. To use something that is visible only where the decorator is
written, put its reflection into the tokens with `\( )`.

### 12.3 `on_substitution`: when a specialization is first formed

`on_substitution(^^fn)`: `fn` runs when a specialization is formed for the first time, that is, named or
produced by substitution, before it is instantiated and without instantiating it. It is available for every
kind of template: class, function, variable and alias templates. `fn` only injects declarations, by `queue_injection`; it returns nothing (`consteval void`), and an `fn` that returns a `decorator_result` is an error, because a result such as `add_members` or `replace` acts on a definition and the specialization has none yet when `fn` runs (decided by main, 2026-12-13; reason added 2026-12-14, review item [4.13]).

```cpp
consteval void mk_hash(info spec) {
  // injects:  template <> struct std::hash<spec> { ... };
}
consteval decorator_result hashable(info) { return on_substitution(^^mk_hash); }

@hashable template <class T> struct Box { T v; };

Box<long>* p;                        // mk_hash(^^Box<long>) runs here; Box<long> is not instantiated
std::unordered_set<Box<int>> s;      // mk_hash(^^Box<int>) runs when Box<int> is formed,
                                     //   before std::hash<Box<int>> is looked at
```

This is what `on_instantiation` cannot do: by the time `Box<int>` is instantiated, `std::hash<Box<int>>` may
already have been instantiated from the primary template, and then it can no longer be specialized.

A second use, one a partial specialization cannot cover: a function template has no partial specializations, so a
library that is extended by explicit specializations of a function template needs one per specialization
(example added by main, 2026-12-13; the user keeps the hash example: "hash这个例子是可以的，你如果想再找一个例子可以加"):

```cpp
namespace lib { template <class T> const char* type_name(); }   // extended by explicit specialization only

consteval void mk_name(info spec) {
  // injects:  template <> const char* lib::type_name<spec>() { return "<display_string_of(spec)>"; }
}
consteval decorator_result named(info) { return on_substitution(^^mk_name); }

@named template <class T> struct Box { T v; };
const char* n = lib::type_name<Box<long>>();   // "Box<long>": the specialization was injected when Box<long> was formed
```

What `fn` injects goes to the namespace of the template, unless a namespace is given (as `std` here), and takes
effect at once, also in the middle of the declaration that formed the specialization
(as in the `std::unordered_set<Box<int>>` line above). While the arguments still contain a template parameter
(`Box<T>` inside another template) nothing runs; `fn` runs when the arguments are known.

A specialization formed only to try something counts as well:

```cpp
template <class T> auto h(T t) -> decltype(std::hash<Box<T>>{}(Box<T>{t}));
void h(...);
auto x = h(1L);                      // the first h is chosen: the hook ran while the candidate was examined
```

In `fn`, these do not instantiate the specialization: `^^Box<long>`, `template_of`, `template_arguments_of`,
`substitute`, `display_string_of`. These do: `is_complete_type`, `annotations_of`, `members_of`, `bases_of`,
`size_of`.

### 12.4 Other templates and members of templates

```cpp
template <class T> @d T fn(T);       // d runs on each specialization of fn when it is first used
```

For a function template, overload resolution and deduction use the declaration as written; the decorator runs
afterwards, once for each specialization in a translation unit: when the specialization is first named after
it was chosen, also in an unevaluated operand such as `decltype` (decided by main, 2026-12-13). That is before
the specialization's body is instantiated, so the decorator may give it a body with `set_body` (10.4: "before a
body has been parsed" means, for a specialization, before its body is instantiated), which it then has instead
of the template's; it may not replace the specialization; the function template can be replaced only by a decorator before the head.

For a variable template the decorator runs when a specialization is first formed, before anything sees its
type. Nothing has been chosen from the declaration as written, so the specialization may be replaced, as a
specialization of a class template may. The replacing tokens declare a variable of the same name (11.4).

```cpp
consteval decorator_result rv(info v) { return replace(^^{ long \(v) = 7; }); }
template <class T> @rv T var = T();

decltype(var<int>) a = 0;            // long: rv ran when var<int> was formed
int x = var<int>;                    // 7
```

An alias template is treated as a variable template: the decorator runs when `A<X>` is first formed, and may
replace it with an alias of the same name, which is then what `A<X>` names.

```cpp
consteval decorator_result rep(info a) { return replace(^^{ using \(a) = long; }); }
template <class T> @rep using A = T;

A<int> x = 0;                        // long: rep ran when A<int> was formed
static_assert(std::is_same_v<A<char>, long>);
```

Members, nested classes and local classes are decorated for each specialization they belong to:

```cpp
template <class T> struct E {
  @d int m();                        // d runs on E<X>::m, for each E<X>
  @d struct In { };                  // d runs on E<X>::In, for each E<X>
};
template <class T> void g() {
  @d struct L { };                   // d runs on the local class of each g<X>
}
```

A member's decorator runs when C++ instantiates the part it works on (user, 2026-12-11: "我认为按需运行吧，我想不太到某个
写法必须在一个类上然后一定会往外注入会改变layout的东西。维持刚刚的决定"; this replaces a ruling of the same day that
instantiated decorated member classes eagerly). C++ requires that member classes, scoped member enumerations, member
function bodies and static data member definitions are not instantiated unless needed, and this stays so:

- data members, member functions and static data members are decorated on their declaration, which is instantiated
  with `E<X>`, so their decorators run then; a body or an initializer still waits for its use, and a decorator that
  asks for the value of a static data member instantiates that definition first (as a query does, 12.2);
- a member class, and a member enumeration with a decorated enumerator, run their decorators when their own
  definition is instantiated: once for each `E<X>`, at the first use that needs it, or never.

Nothing else is special: what such a decorator does takes effect where the definition is instantiated, as for
any specialization (12.2). A decorator changes only its own entity (11.3), so running it later changes nothing
else.

A friend declaration in a class template that names a class or function not depending on the template's
parameters declares one entity, not one per specialization. Its decorator runs once, where the template is
defined; when that is the entity's first declaration it may replace it (11.3). Specializations do not run it
again. A decorator whose arguments depend on the template's parameters (`@tag<T> friend struct FC;`) cannot run
before them: it runs for each specialization, on the same entity, and 11.3 decides whether it may replace.
(Decided by main, 2026-12-11, to avoid a refusal 11.3 does not make.)

### 12.5 Specializations written by the user

An explicit specialization is an entity of its own. It runs only the decorators written on it, none of the
template's.

```cpp
template <> @d struct Box2<char> { };        // only d, as on an ordinary class
template <> int E<char>::m();                // an explicit specialization of a member: the same
```

The ordinary rule on order holds: an explicit specialization must come before the first use that would have
instantiated it implicitly; after such a use it is an error (as without decorators). Instantiating the
enclosing class is not such a use for a member template's specialization that was not used yet.

Instantiating a class runs the decorators of its members then (12.4), since they may change the class. An
explicit specialization of a member written after that is still allowed where C++ allows it, and runs only its
own decorators: the template's decorators do not run on it, and what they already did to the class stays. A member
template follows 12.1: a decorator before its head works on the template, and the template is a declaration of
the class, so the decorator runs once for each `E<X>`, on `E<X>::MT`, when `E<X>` is instantiated, for function,
class and variable templates alike; a decorator after its head runs on each specialization of `E<X>::MT`, as 12.4
says for templates (decided by main, 2026-12-13, from the user's "这个函数模板是一个声明，其不需要等到第一次调用就应该执行";
this replaces the 2026-12-08 text that ran a member template's decorators per specialization; user confirmed
2026-12-14: "应该是a").

```cpp
consteval decorator_result boom(info) { throw 1; }
template <class T> struct E {
  @boom static int s;
  @boom template <class U> struct MT { };
};
E<char> e;                                         // error: boom runs on E<char>::s here
template <class T> struct F { @boom template <class U> struct MT { }; };
F<char> f;                                         // error: boom runs on the template F<char>::MT here
template <class T> struct G { template <class U> @boom struct MT { }; };   // after the head
G<char> g;                                         // OK: no specialization of MT formed yet
template <> template <class U> struct G<char>::MT { };   // OK: boom never runs for G<char>::MT
```

Partial specializations and decorators may be combined (user, 2026-12-14: "改成也可以偏特化"; replaces the ban of
2026-12-05, "不要任何涉及偏特化的东西"):

- A template with decorators, on itself or on its members, may be partially specialized.
- What the primary template's decorators and hooks do for each specialization (a decorator after the
  template-head, `on_substitution`, `on_instantiation`, and hooks attached with `queue_meta_function`, 15.3) runs
  only for specializations made from the primary template, not for those made from a partial specialization
  (user: "第二种可以").
- A partial specialization may be decorated. A decorator on it that takes an `info` receives a null reflection
  (`std::meta::info{}`) for now; one that takes tokens (13.2) receives its tokens as usual. What such a decorator
  should receive is future work (user: "暂时是空的，我还不知道这块怎么实现，所以先这样").
- A decorator expression on a partial specialization that depends on the partial specialization's own template
  parameters is ill-formed, with an error naming the parameter, as in 2.6. A partial specialization's decorators
  run once, at its declaration (decided by main 2026-12-16, from the front-end review).
- When a template has an `on_substitution` hook (12.3), a specialization may be formed, and a partial
  specialization declared after that may be one that would have been chosen for it. The program is then
  ill-formed, no diagnostic required, as standard C++ treats a partial specialization declared after its use
  (decided by main 2026-12-16, from the front-end review).

```cpp
template <class T> @d struct P { };
template <class T> struct P<T*> { };         // OK
P<int>  a;                                   // d runs on P<int>
P<int*> b;                                   // d does not run: P<int*> is made from P<T*>

template <class T> struct Q { };
template <class T> @e struct Q<T*> { };      // OK: e receives std::meta::info{} for now
```

## 13. What may follow `@`

Three things, told apart by what the name is. A macro of that name is looked for first; only if there is none
is the name taken as an ordinary expression.

```cpp
consteval decorator_result after(info target);     // a metafunction on the parsed declaration
consteval decorator_result before(seq decl);       // a metafunction on the tokens, before parsing
@std::meta::macro consteval seq m(seq, seq args);  // a macro
```

### 13.1 A metafunction with an `info` parameter

Runs after the declaration has been parsed; chapters 8 to 12.

### 13.2 A metafunction with a token sequence parameter

Runs before the declaration is parsed. Its one parameter receives the tokens of the declaration as written.
Nothing is parsed or looked up on its behalf.

The tokens are those of the declaration itself, up to its `;` or to the `}` that ends a function body, found
by pairing brackets. The other decorators and the attributes written on the declaration are not among them.

```cpp
consteval decorator_result make_static(seq decl) {
  // decl is `int counter = 0;` : tokens, not yet a declaration
  return replace(^^{ static inline \(decl) });
}

struct S {
  @make_static int counter = 0;      // the compiler parses:  static inline int counter = 0;
};
```

What the results mean at this time:

- `keep()`: the tokens are parsed as they are.
- `replace(tokens)`: these tokens are parsed instead. Decorators in them are handled as usual.
- `discard()`: nothing is parsed.
- `then(^^f)`: `f` runs next. If its parameter is a token sequence it runs at once, on the tokens as they are
  now; if it is an `info`, it runs after the declaration has been parsed, like a written decorator.
- every other result (`add_members`, `define_outside`, the `on_...` hooks) is applied to the entity once the
  declaration has been parsed.

```cpp
consteval decorator_result strip_final(seq decl);      // works on tokens
consteval decorator_result add_id(info c) { return add_members(^^{ int id = 0; }); }

consteval decorator_result entity(seq decl) {
  return then(^^strip_final)         // now, still before parsing
        .with_next(then(^^add_id));  // later, on the parsed class
}
@entity struct Player final { };
```

On a template such a decorator runs once, when the template declaration is read; there are no specializations
yet. Written before the template-head it receives the tokens with the head, written after it without:

```cpp
@before template <class T> struct X { };     // decl = `template <class T> struct X { };`
template <class T> @before struct Y { };     // decl = `struct Y { };`
```

An `info` decorator it brings in with `then` runs as a decorator written at the same place would (12.1): before
the head, once, on the template; after the head, on each specialization. So `template <class T> @entity struct
Y { };` runs `add_id` on each `Y<X>` (decided by main, 2026-12-13).

The other direction works too: a decorator with an `info` parameter may bring in one that takes the tokens.
By the queue of 8.1 that one runs next. The declaration has been parsed by then, so it receives the tokens of
the declaration as it is now: what was written, with what decorators before it have added (members and
bases) or replaced. This
does not depend on how the declaration was written; a declaration without any decorator has its tokens too
(15.3). What it returns acts on the entity that exists:

- `keep()`: nothing changes;
- `replace(tokens)` and `discard()` are those of chapter 11, with the conditions of chapter 11. They are allowed
  exactly when an `info` decorator at that point could do the same; nothing else is forbidden.
- the other results apply to the entity as for any decorator.

```cpp
consteval decorator_result late(info c) {
  return then(^^strip_final);        // OK: strip_final runs next, on the tokens of the declaration;
}                                    //   its replace(...) replaces the entity as in chapter 11
@late struct Player final { };

consteval decorator_result am(info) { return add_members(^^{ static constexpr int added = 1; }); }
consteval decorator_result see(seq d);          // d = `struct Q2 { static constexpr int added = 1; };`
consteval decorator_result late2(info) { return then(^^see); }
@am @late2 struct Q2 { };
```

When one declaration has several decorators, those that take the tokens all run first, each receiving the
tokens the previous one left; then the declaration is parsed; then the others run (8.1).

### 13.3 A macro

An ordinary macro (chapter 3), nothing else: `@m{args}` is the macro call `m!{args}` written at that place,
and the `!` may be left out after `@`. `@m` with no brackets is `m!()`, the call with no arguments. The tokens
it returns stand in front of the declaration.

```cpp
@std::meta::macro
consteval seq value_is(seq, seq args) { return ^^{ @(make(\(args))) }; }

@value_is{3} int a();        // reads as:  @(make(3)) int a();
@value_is!{3} int b();       // the same
```

Macros are expanded first, so whatever they return is in place before any metafunction runs.

## 14. at_runtime

`at_runtime(tokens)` queues statements that run when the program starts, during the dynamic initialization of
the translation unit that queued them.

```cpp
std::vector<std::string>& registry();

consteval decorator_result reg(info d) {
  at_runtime(^^{ registry().push_back(\(str_lit(display_string_of(d)))); });
  return keep();
}

@reg struct Widget { };              // at program start:  registry().push_back("Widget");
```

It may be called wherever compile-time code may have side effects: in a decorator, a consteval block, a macro.

```cpp
consteval { at_runtime(^^{ registry().push_back("block"); }); }   // OK
constexpr int bad = (at_runtime(^^{ }), 0);                        // error: no side effects allowed here
```

Each call queues one entry. The second parameter, `allow_duplicates`, is true by default; with `false`, a
sequence equal to one already queued is not queued again:

```cpp
int n1 = 0, n2 = 0;
consteval { at_runtime(^^{ ++n2; });        at_runtime(^^{ ++n2; }); }          // n2 == 2
consteval { at_runtime(^^{ ++n1; }, false); at_runtime(^^{ ++n1; }, false); }   // n1 == 1
```

**Names** in the tokens are looked up at the end of the translation unit, in the namespace of the declaration
the call belongs to (the decorated declaration, or the one containing the block). Not where the decorator was
written, and not inside a function:

```cpp
namespace lib {
  void hook();
  consteval decorator_result r(info) { at_runtime(^^{ hook(); }); return keep(); }
}
namespace app {
  void hook();
  @lib::r struct X { };              // calls app::hook
}

void f() {
  int local = 0;
  static int counter = 0;
  consteval { at_runtime(^^{ ++local; }); }             // error: local is not visible from namespace scope
  consteval { at_runtime(^^{ ++\(^^counter); }); }      // OK: a reflection needs no lookup
}
```

**Templates**: once for each specialization that runs the call.

```cpp
template <class T> @reg struct Box { };
Box<int> a;  Box<long> b;  Box<int> c;       // two entries: Box<int> and Box<long>

template <class T> void g() { consteval { at_runtime(^^{ ++n1; }); } }
void h() { g<char>(); }                      // one entry, also when g<char> is instantiated at the end
                                             //   of the translation unit
```

- There is no order between entries, nor between them and other initializers.
- Each translation unit runs its own entries, except entries queued in a template specialization: those run once
  in the program for each specialization, like a `static { }` block in a class template (16d), whichever
  translation units form it (decided by main 2026-12-16, from the feature probe: a registry got one entry per
  translation unit that formed `Box<short>`).
- An exception that leaves an entry calls `std::terminate`.
- Entries queued by members of a class that is then replaced are dropped with it.

## 15. After the class is complete; added members and linkage

### 15.1 Adding after completion

A complete class can still get members, from anywhere `queue_injection(scope, tokens)` may be called: its own
decorators' `on_finalize` and `on_definition` functions, a metafunction queued with `queue_meta_function` (15.3), and
equally a consteval block or a decorator elsewhere in the program (user, 2026-12-17: "非虚成员函数，静态成员本来就是可以在
任何地方注入的"). What may be added is limited by the table below, not by who adds it. A class that is only declared has
no definition to add to (an error).

Code outside a class that runs while the class is still being defined may add to it too (user, 2026-12-17: "我认为应该允许"),
and anything may be added there, as written at that place: data members, bases, virtual functions and constructors
too, since the class is still open (user: "类还没有close为什么不能"). The place is fixed, so that the layout is the same
everywhere: right after the member being read when the code runs; when no member is being read, at the point reached
(user, 2026-12-17: "应该是注入位置在目前定义成员之后最近的位置，如果现在不在解析成员就是现在的位置。否则ABI可能有问题"). The
table below is for a class that is complete. A class is complete from its closing `}`, where its layout is fixed;
the parts read after it (member function bodies, default arguments, default member initializers) are read with
the class complete, so an injection that arrives while they are read is an addition to a complete class (decided by
main 2026-12-17, as C++ treats these parts as a complete-class context).

```cpp
struct F;
template <class T> constexpr int touch() {
  consteval { queue_injection(^^F, ^^{ void more(); }); }
  return 1;
}
struct F {
  static constexpr int k = touch<int>();   // the block runs while k is read; more() goes right after k, before x
  int x;
};
```

```cpp
consteval void late(info c) {
  queue_injection(c, ^^{
    static int s2;
    int g() { return 1; }
    friend bool operator==(const \(c)&, const \(c)&) { return true; }
  });
}
consteval decorator_result d(info) { return on_finalize(^^late); }

@d struct F { int x; };              // OK: F gets s2, g and operator==

consteval { queue_injection(^^F, ^^{ void more(); }); }   // OK: from anywhere
consteval { queue_injection(^^F, ^^{ int y; }); }         // error: a non-static data member (table below)
```

Only what leaves the layout and the existing meaning of the class alone:

| Allowed | Not allowed |
|---|---|
| non-virtual member functions and member templates | non-static data members |
| static member functions and static data members | base classes |
| nested types, aliases, enumerators | virtual functions and overriders |
| friends | constructors, destructors, assignment operators |

A name the class already has may be added again, for instance as another overload. Code that looked into the
class earlier is not looked at again; what it found stays what it found, and that is the user's responsibility.

### 15.2 Linkage of added members

Added non-virtual member functions, member templates, hidden friends, static data members and nested types
have external linkage. Two translation units may add different things to the same class, so the symbol names
of added members carry a hash of the added tokens (`[abi:inj...]`): different content does not clash, equal
content merges. This holds too when a translation unit outside a named module adds to a class of that module:
the member belongs to the translation unit that added it, not to the module, so two importers that add equal
content merge and different content does not clash (decided by main, 2026-12-20). The one exception is a specialization of the module's class template that is being defined in the importer: what its blocks, decorators and hooks declare while it is instantiated belongs to the module (next paragraph). A hook of the module that adds to an already complete class from an importer counts as the importer's addition: it carries the hash, and equal content merges.

In a named module there is no hash. What code run at an instantiation or by a hook declares belongs to the module
of the class or template it was run for, wherever that happens, as a friend function defined in a class template
does (0.3): two importers that make the same declaration (`std::hash<Box<long>>` from a hook of `Box`, in modules
`b` and `c`) make one entity, and different ones with the same name clash. Code that should belong to the global
module instead is written inside `extern "C++" { ... }` in the tokens, as standard C++ allows in a module (user,
2026-12-14: "可以按照这样", review item [3.15]).

Non-static data members, bases, virtual functions and special members are part of the class definition
itself: they must be the same in every translation unit, as for any class.

### 15.3 Applying a metafunction later: `queue_meta_function`

`queue_meta_function(r, ^^fn)` applies the metafunction `fn` to the entity `r` after the fact, from anywhere:
the entity need not have been declared with `@fn`, and may be somebody else's. Like `queue_injection`, it takes
effect when the consteval block ends: then `fn(r)` runs and its result is applied.

```cpp
namespace third { struct F { int x; }; }                 // complete; not ours to change

consteval decorator_result with_tag(info c) {
  return add_members(^^{ static constexpr const char* tag = \(str_lit(identifier_of(c))); });
}

consteval { queue_meta_function(^^third::F, ^^with_tag); }
static_assert(third::F::tag[0] == 'F');                  // OK: applied when the block ended
```

`fn` is a metafunction with one `info` parameter that returns `decorator_result` (13.1). It may be applied to
any entity that can be decorated, and several may be applied to the same entity, each adding to what is there.

Inside `fn`, and for everything its result does, the entity counts as complete. So only what leaves the layout
and the existing meaning alone is possible, the "Allowed" column of 15.1; `replace` and `discard` are errors.
A hook for a moment that has passed, such as `on_class_completing`, runs at once (8.1), under the same limit.
A token decorator brought in with `then` receives the tokens of the declaration as it is now (13.2):

```cpp
consteval decorator_result see(seq d);                   // d = `struct F { int x; };`
consteval decorator_result th(info) { return then(^^see); }
consteval { queue_meta_function(^^third::F, ^^th); }
```

```cpp
consteval decorator_result grow(info) { return add_members(^^{ int extra; }); }
consteval { queue_meta_function(^^third::F, ^^grow); }   // error: a non-static data member (15.1)
```

This holds also when the class is in fact still open: the function is applied, and the limit is the same.

```cpp
struct O {
  consteval { queue_meta_function(^^O, ^^with_tag); }    // OK: O::tag
  consteval { queue_meta_function(^^O, ^^grow); }        // error, as above, although O is open
};
```

On a template, `fn` may attach `on_substitution` and `on_instantiation` (chapter 12). The attached function runs
for each specialization as usual, under the same limit: it may not change the layout of the specialization.

```cpp
namespace third { template <class T> struct Box { T v; }; }

consteval void mk_hash(info spec) { /* injects:  template <> struct std::hash<spec> { ... }; */ }
consteval decorator_result hashable(info) { return on_substitution(^^mk_hash); }

consteval { queue_meta_function(^^third::Box, ^^hashable); }
std::unordered_set<third::Box<int>> s;                   // OK: mk_hash(^^third::Box<int>) ran
```

`add_members` on a class template adds template code, as a decorator before the head does (12.1), within the
"Allowed" column of 15.1. Specializations instantiated before the call get the members as well.

```cpp
consteval decorator_result st(info) { return add_members(^^{ static constexpr int s = 1; }); }
template <class T> struct T2 { };
T2<int> t2;                                              // instantiated before
consteval { queue_meta_function(^^T2, ^^st); }
static_assert(T2<long>::s == 1 && T2<int>::s == 1);
```

The limit belongs to `queue_meta_function`. A function that a template's own decorators attach with
`on_instantiation`, at whatever moment, works on an open specialization as usual (12.2).

Specializations that were formed before the call are not left out: when the block ends, the attached function
runs once for each of them, and from then on for new ones as usual.

```cpp
third::Box<long> early;                                  // formed before anything was attached
consteval { queue_meta_function(^^third::Box, ^^hashable); }     // mk_hash(^^third::Box<long>) runs here
```

## 16. Template arguments of types that are not structural: `structural_interface`

This chapter is part of reflection: it is in effect with `-freflection`, without `-ftoken-injection`. It is
an extension; no warning is given for using it.

A value can be a template argument only if its type is structural: roughly, all members public and of
structural types. A class with a private member is not. `std::meta::structural_interface` lets such a type
say which structural value stands for it.

```cpp
namespace std::meta {
  template <class T> struct structural_interface;        // not defined; specialized per type
}
```

In short:

- A type is structural by the standard rule (members counted by this chapter's definition) or by its
  `structural_interface`, whose `to_structural` returns a structural type `R`.
- The template is specialized on `r = to_structural(v)`; the parameter is a constant object of type `const T`
  with value `from_structural(r)`.
- `to_structural(from_structural(r))` must equal `r`; checked.
- The parameter object exists at run time, so it may not hold memory allocated at compile time: no
  `std::string`, no `std::vector`.
- The library provides `basic_string_view`, `span<const T>` (by contents), `tuple` and `access_context`.
- How an argument is printed: by the optional `display` of the specialization, else `Celsius-int{215}`.

A specialization for `T` has two static functions. `to_structural` takes a `T` and returns a value of some
structural type `R`; `from_structural` takes an `R` and returns a `T`. `R` is simply the return type of
`to_structural`; it is not named anywhere else. A specialization without both functions, or whose
`from_structural` cannot be called with an `R` or does not return a `T`, is an error where the type is first
used as a template argument.

```cpp
class Celsius {
  int tenths_;                                           // private: Celsius is not structural
public:
  constexpr explicit Celsius(int t) : tenths_(t) {}
  constexpr int tenths() const { return tenths_; }
};

template <>
struct std::meta::structural_interface<Celsius> {
  static constexpr int     to_structural(const Celsius &c) { return c.tenths(); }
  static constexpr Celsius from_structural(int r)          { return Celsius(r); }
};

template <Celsius C> struct Thermostat {
  static constexpr int t = C.tenths();
};

static_assert(Thermostat<Celsius(215)>::t == 215);       // OK
static_assert(std::is_same_v<Thermostat<Celsius(215)>, Thermostat<Celsius(200 + 15)>>);
```

**What is structural now.** A type is structural if

- it is structural by the standard rule, where the members and bases the rule looks at may be structural in
  either of these two ways; or
- `structural_interface` is defined for it and the return type of its `to_structural` is structural.

`std::meta::is_structural_type` answers by this definition.

```cpp
static_assert(is_structural_type(^^Celsius));             // by its interface
struct Reading { Celsius low, high; int room; };          // public members of structural types
static_assert(is_structural_type(^^Reading));             // by the standard rule; no interface needed

template <Reading R> struct Report { static constexpr int span = R.high.tenths() - R.low.tenths(); };
static_assert(Report<Reading{Celsius(180), Celsius(215), 3}>::span == 35);   // OK
```

**When the interface is used.** For a value `v` of a type `T` that is structural only by its interface:
as a template argument, or as a member or base of one, like `low` and `high` above. Then:

- `r = structural_interface<T>::to_structural(v)` is computed. It is what the template is specialized on: two
  arguments are the same argument exactly when their `r` are, by the ordinary rule for values of type `R`.
- Inside the template, the parameter names an object of type `const T` whose value is
  `structural_interface<T>::from_structural(r)`. There is one such object for each `r`, as for any template
  parameter of class type.

Both calls are constant expressions. A type that is structural by the standard rule never uses an interface
of its own. `R` may itself be structural by its interface; the same is then done with `r`.

The same holds wherever a value is made into a template argument, such as `std::meta::reflect_constant(v)`
and a deduced `template <auto V>`.

```cpp
template <auto V> struct Holder { static constexpr int t = V.tenths(); };
static_assert(Holder<Celsius(5)>::t == 5);                // OK
static_assert(extract<Celsius>(std::meta::reflect_constant(Celsius(7))).tenths() == 7);
```

**How it is printed.** Where the compiler prints such an argument (diagnostics, `display_string_of`, the
name of a specialization in `__PRETTY_FUNCTION__`), it uses the specialization's optional third static
function, `display`, which takes the parameter object and returns the text:

```cpp
template <>
struct std::meta::structural_interface<Celsius> {
  static constexpr int     to_structural(const Celsius &c) { return c.tenths(); }
  static constexpr Celsius from_structural(int r)          { return Celsius(r); }
  static consteval std::string display(const Celsius &c) {
    std::string s;                                             // std::to_string is not constexpr
    for (int n = c.tenths() / 10; n; n /= 10) s.insert(s.begin(), char('0' + n % 10));
    return (s.empty() ? "0" : s) + "." + char('0' + c.tenths() % 10) + "C";
  }
};
// Thermostat<Celsius(215)> is printed Thermostat<21.5C>
```

It is evaluated once, when the argument is first formed; an exception from it is an error there. A type
named as written in the source keeps the argument as written: `display_string_of(^^Thermostat<Celsius(215)>)`
is `Thermostat<Celsius(215)>`, as `X<1 + 1>` stays `X<1 + 1>` for an `int` parameter; the printed form above
is used where the compiler shows the argument itself (the specialization in a diagnostic, `__PRETTY_FUNCTION__`,
`display_string_of` of the value).

Without `display`, the argument is printed as what is stored, so that the type is always visible
(`Thermostat<215>` would read as if the parameter were an `int`): the type, a `-`, the type `R` and the value `r`
as a value of `R` is printed. Members print the same way, nested.

```cpp
Thermostat<Celsius(215)>                         // printed: Thermostat<Celsius-int{215}>
Report<Reading{Celsius(180), Celsius(215), 3}>   // printed: Report<Reading{Celsius-int{180}, Celsius-int{215}, 3}>
```

The library types have a `display` that prints the contents: `Name<"abc">`, `Sum<{1, 2, 3}>` (see below).

**Several values, one argument.** `to_structural` decides what "the same" means. The object inside the
template comes from `r`, not from the argument as written:

```cpp
class Frac {
  int n_, d_;
public:
  constexpr Frac(int n, int d) : n_(n), d_(d) {}
  constexpr int num() const { return n_; }
  constexpr int den() const { return d_; }
};
struct FracRep { int n, d; };

template <>
struct std::meta::structural_interface<Frac> {
  static constexpr FracRep to_structural(const Frac &f) {
    int g = std::gcd(f.num(), f.den());
    return {f.num() / g, f.den() / g};                    // lowest terms
  }
  static constexpr Frac from_structural(FracRep r) { return Frac(r.n, r.d); }
};

template <Frac F> struct Scale { static constexpr int num = F.num(); };

static_assert(std::is_same_v<Scale<Frac(2, 4)>, Scale<Frac(1, 2)>>);
static_assert(Scale<Frac(2, 4)>::num == 1);               // F is Frac(1, 2)
```

**The two functions must agree.** `to_structural(from_structural(r))` must be the same as `r`. It is checked
for each argument:

```cpp
class Odd {
  int v_;
public:
  constexpr Odd(int v) : v_(v) {}
  constexpr int v() const { return v_; }
};
template <>
struct std::meta::structural_interface<Odd> {
  static constexpr int to_structural(const Odd &o) { return o.v(); }
  static constexpr Odd from_structural(int r)      { return Odd(r + 1); }
};
template <Odd O> struct X {};
X<Odd(1)> x;      // error: to_structural(from_structural(1)) is 2, not 1
```

**The object is a constant object.** The result of `from_structural` becomes an object that exists at run
time, so the usual rule for such an object applies: it cannot hold memory allocated at compile time. This is
why `std::string` and `std::vector` cannot be given an interface that works:

```cpp
template <>
struct std::meta::structural_interface<std::string> {
  static constexpr std::string_view to_structural(const std::string &s) { return s; }
  static constexpr std::string      from_structural(std::string_view r) { return std::string(r); }
};
template <std::string S> struct G {};
G<"hi"> g;        // error: a std::string that holds memory allocated at compile time cannot be a constant object
```

**What the library provides.** Specializations for `std::basic_string_view`, for `std::span<const T>` (any
extent, `T` structural), for `std::tuple` (all element types structural) and for
`std::meta::access_context`. The first two go by contents: `to_structural`
puts the contents into static storage with `define_static_string` / `define_static_array`, where equal
contents are the same object, and `from_structural` gives a view of that storage.

```cpp
template <std::string_view S> struct Name {
  static constexpr std::size_t len = S.size();
};

static_assert(Name<"abc">::len == 3);                      // OK: a string literal may be the argument
static_assert(Name<std::string("abc")>::len == 3);         // OK: converted to string_view, contents copied
                                                           // in the same evaluation; the temporary may then go
static_assert(std::is_same_v<Name<"abc">, Name<std::string_view("abcd", 3)>>);   // same contents

constexpr int a3[] = {1, 2, 3};
template <std::span<const int> S> struct Sum { static constexpr int v = S[0] + S[1] + S[2]; };
static_assert(Sum<a3>::v == 6);                            // OK
```

A tuple goes by its elements:

```cpp
template <std::tuple<int, std::string_view> T> struct Field {};
using namespace std::literals;
static_assert(std::is_same_v<Field<std::tuple(1, "x"sv)>, Field<std::tuple(1, std::string_view("xy", 1))>>);
```

Inside `Name<"abc">`, `S.data()` points to the static copy, not to the literal. `std::span<T>` with a
non-const `T` has no specialization: it is not a view of a value.

## 16a. Block expressions and values of `if` and `switch`

User, 2026-12-10, on `({ ... })`: "我认为应该允许，并且可以允许像是if或是switch最后的一个，也可以这样，不过加个规定，必须不带分号
才可以，就是我可以写一个if，两个分支后面都没有分号，那这个if就是有返回值的。如果这个恰好是块的最后一个语句，块的值就是这个。"

In effect with `-ftoken-injection`; an extension, no warning is given for using it.

In short:

- `({ ... })` is a block expression. It may be written wherever an expression may, at namespace scope and in
  constant evaluation too.
- An expression written last in a block **without** `;` is a tail expression: it is the block's value. A block
  expression's value is its block's value; a block without one has type `void`.
- An `if` with an `else` whose branches are blocks that each have a value (or, for `else if`, an `if` with a value)
  has a value: the value of the branch taken. A `switch` with a `default` in which a case group ends with a tail
  expression has a value. Reaching a tail expression ends the `switch` with that value; a group without one falls
  through to the next group, as usual. `break` out of such a `switch` is an error (user, 2026-12-10: "对于switch
  如果采用这种带有表达式写法里面就不能break，遇到这个末尾表达式就返回，否则一直fallthrough"); the last group
  must end with a tail expression, or with `return`, `continue` or `throw`.
- A `switch` with a value on an enumeration needs no `default` when its labels cover every enumerator (user,
  2026-12-10: "如果是enum所有都全了可以不提供这个，但是实际全部不匹配是未定义行为"). If the value at run time matches
  no label, the behavior is undefined; in constant evaluation that makes the expression not a constant.
- No `never` type is introduced (user, 2026-12-12: "不做丢弃"). `return`, `break`, `continue`
  and `throw` give no value and take the type of the other branches. This holds for a branch or a case group that
  ends with one of them, written as an expression or as a statement with `;`, in an `if` and a `switch` alike
  (user, 2026-12-14: "可以按照a 同时像是switch什么的直接跳出也可以"): `({ if (c > 9) { c } else { return -1; } })` is
  `int`.
- `if constexpr` has the value of the branch it keeps; the branch it discards takes no part in
  the type. When the kept branch is missing (`if constexpr (false) { X }` without `else`), there is no value: the
  `if` has type `void`, the same in a template and outside one (user, 2026-12-11: "if constexpr应该按照这个规则";
  the quote does not say which rule, so the consequences in this item are decided by main). So `else` is not required, and `operator return void` (16c) is not used for it.
- Such an `if` or `switch` written last in a block, without `;`, is that block's tail, so it gives the block its
  value. Nested blocks, `if` and `switch` work the same way at any depth.
- The type is that of the conditional operator between the values (`c ? a : b`). The value is a prvalue, made
  before the block's variables are destroyed.
- `return`, `break`, `continue` and `goto` inside a block expression act on the enclosing function or statement,
  as in any block. A block expression outside a function cannot contain `return`.
- The previous GNU form, a last expression statement with `;` giving the value, keeps its meaning.
- `return`, `return e`, `break` and `continue` are also expressions of type `void`, like a `throw` expression
  (user, 2026-12-10: "让return的表达式的值是void和throw一样。这个是让一些statement和表达式类似"). They may be
  written where a `throw` expression may: an operand of `?:` (the other operand gives the type), or a tail. A
  branch whose value is such an expression counts like a `throw` operand of `?:`: the other branches give the
  type. `auto a = return 1;` is an error, as `auto a = throw 1;` is (a `void` initializer).

```cpp
constexpr int a = ({ int x = 2; x * 21 });                      // OK: 42, at namespace scope
int f(int c) {
  int v = ({
    if (c > 0) { c * 2 } else if (c < 0) { -c } else { 0 }       // the if is the tail: the block's value
  });
  double d = ({
    switch (c) {
      case 1: 1.5
      case 2: { int t = c * c; t }                                // int and double: the type is double
      case 3: log(c);                                             // no tail: falls through to case 4
      case 4: 4.0
      default: 0
    }
  });
  int r = ({ if (c > 9) { c } else { return -1 } });             // OK: the else branch returns from f
  int q = c ? c : return 0;                                       // OK: like `c ? c : throw 0`
  int w = ({ if (c) { 1 } });                                    // error: an if with a value needs else
  int u = ({ if (c) { 1; } else { 2; } });                       // error: the if has no value (`;` written), void
  return v;
}
```

A `match!` macro can therefore translate to a block expression with an `if` chain; arms that write
`return` return from the function that contains the `match!`.

| Case | Message |
|---|---|
| a tail expression in a block that is not a block expression's, or not the tail of one | says `;` is missing (as today) |
| an `if` with a value and no `else`, or a `switch` with a value and no `default` (unless it covers every enumerator of an enumeration) | says which is missing; for an enumeration, names the enumerators not covered |
| `break` out of a `switch` with a value | says a `switch` with a value cannot be left with `break` |
| the last group of a `switch` with a value has no tail expression and does not jump | says the group gives no value |
| `return` in a block expression outside a function | says there is no function to return from |

## 16c. `operator return void`: the value when there is none

User, 2026-12-10: "我认为可以加一个东西可能叫做operator return void里面做的事是如果没有return或是return void的时候按照这个
函数调用结果来，可以constexpr。同样可以用于if和switch。"

Spelled `operator return void`: the two keywords `return` and `void` after `operator` (user, 2026-12-10, first
"应该是operator return void()不准备支持其他类型", then, to avoid any clash with a type named `return_void`, the split
form: "我认为可以"). Like `operator co_await`, it can never be read as a conversion function, so no lookup is
involved. No other `operator return ...` exists. Its mangled name stays `return_void` (Itanium `v011return_void`).

In effect with `-ftoken-injection`; an extension, no warning is given for using it.

In short:

- A class `T` may declare `static T operator return void();`: no parameters, returning `T`, `constexpr` or
  `consteval` allowed. It is found by lookup in `T` (a base's does not count unless it returns `T`). Its access
  is checked where it is used, as for any call: in a function, an `if` or a `switch` that cannot access it, the
  use is an error (user, 2026-12-10: "这个是否考虑用到的之后再报错 ... 这个也应该做访问权限检验").
- It may be defaulted or deleted (user: "这个可以default或delete。default就是调用默认构造，delete就是触发会报错"):
  - `= default`: its result is `T()`; `T` must be default-constructible where it is used. A defaulted one is
    `constexpr` when `T()` can be used in a constant expression, as defaulted special members are in standard
    C++ (decided by main, 2026-12-12);
  - `= delete`: every use is an error. In a function returning `T`, a path that may reach the end of the body
    is then an error (user, 2026-12-14: "我认为应该报错"; write `std::unreachable();` where the compiler cannot see
    that the end is not reached), not the usual warning (which treats the end as unreachable), and so is `return;`; an `if`
    without `else` and a `switch` without `default` of type `T` are errors as before.
- Reflection knows it like the other operators (as `operator co_await` was added):
  `std::meta::operators::op_return_void`, `operator_of` gives it for the function, and `symbol_of` gives
  `"return void"`.
- In a function whose return type is `T` (cv-qualifiers ignored; not a reference), reaching the end of the body,
  or a `return;`, returns the result of `T::operator return void()` instead of being undefined or an error.
- With a deduced return type, `return;` does not take part in the deduction when another `return` gives a type
  with the operator; with no other `return`, the type is `void` as usual.
- In 16a: an `if` with a value may leave out `else`, and a `switch` with a value may leave out `default`, when the
  value's type has the operator; the missing branch, or a `switch` whose value matches no label (an enumeration
  included), gives the operator's result.
- In constant evaluation the call is evaluated like any other: a `constexpr` operator keeps the function usable in
  constant expressions.
- Coroutines (user, 2026-12-10: "如果函数是协程，写co return或者fallthrough了就按照co return这个值来写"; "要不然也允许协程
  return value和void 都有，如果没有return void再按照拟这种方式来"): a promise may have both `return_value` and
  `return_void`. `co_return e;` calls `return_value`, `co_return;` and flowing off the end call `return_void`, so
  the promise decides first (it knows its value type even when `return_value` is a template). When the promise
  has `return_value` and no `return_void`, `co_return;` and flowing off the end mean
  `co_return V::operator return void();`. `V` is the parameter type of
  `return_value` (references and cv-qualifiers removed) when `return_value` is one function that is not a
  template; otherwise, or when `V` has no operator, the rules of the standard stay: `co_return;` is an error and
  flowing off the end is undefined. A promise with `return_void` is unchanged.

```cpp
struct Status {
  int code;
  static constexpr Status operator return void() { return {-1}; }
};
constexpr Status f(bool b) { if (b) return {1}; }        // OK: f(false) is Status{-1}
constexpr Status g() { return; }                          // OK: Status{-1}
static_assert(f(false).code == -1 && g().code == -1);
Status h(int c) {
  Status s = ({ if (c > 0) { Status{c} } });              // OK: no else, Status{-1} when c <= 0
  return ({ switch (c) { case 1: Status{1} case 2: Status{2} } });   // OK: no default
}
int k() { }                                               // as before: int has no operator
struct Bad { static int operator return void(); };       // error: must return Bad
struct Zero { int v = 0; static Zero operator return void() = default; };
Zero z1(bool b) { if (b) return {1}; }                    // OK: falls off as Zero()
struct Must { static Must operator return void() = delete; };
Must m1(bool b) { if (b) return {}; }                     // error: the end may be reached
class Priv { static Priv operator return void(); friend Priv p1(); };
Priv p1() { return; }                                     // OK: a friend has access
Priv p2() { return; }                                     // error: operator return void is private
```

| Case | Message |
|---|---|
| `operator return void` not static, with parameters, or not returning its class | says what is wrong |
| a use of an inaccessible or deleted `operator return void` | as for a call of an inaccessible or deleted function; for a deleted one, points at the path that reaches the end |
| `return;` in a function whose return type has no operator | as today |

## 16d. `static { ... }`: a block that runs once

User, 2026-12-11: "是否考虑加一种新的syntax就是static {}里面放compound statement，如果在类里面就是保证执行一次，如果在全局空
间，所有能看到这个的翻译单元都会执行，保证就和动态初始化是同一个时间段，具体先后是实现定义的。如果这个在函数内部，第一次走到那里
的时候会执行一次，就和static变量一样，reentry是非法的。"; then "写进 spec". The completions below (templates, exceptions,
threads) follow the rule each case corresponds to.

```cpp
struct Plugin {
  static { registry().add("Plugin"); }        // runs once in the program, at dynamic initialization
};
static { std::puts("this translation unit starts"); }   // runs once in each translation unit that contains it
void f() {
  static { std::puts("first call of f"); }   // runs the first time control reaches it
}
template <class T> struct Box {
  static { registry().add(std::define_static_string(display_string_of(^^Box<T>))); }   // once per Box<X>
};
Box<int> b;                                   // Box<int> is registered at startup
```

`static` followed by a compound statement is a declaration that may appear at namespace scope, as a member, and
as a statement in a function body. There is no `inline static { }`: for work done once in the program from a header,
use an inline variable's initializer (user, 2026-12-14: "我认为还是不支持了吧，其实这种情况一定是可以采用变量的方式的"). It declares no name. `static {` is ill-formed in C++ in all three places, so no
existing program changes meaning.

**In a class.** The block runs once in the program, at the time of dynamic initialization, like the initializer of
an inline static data member, and is ordered with the other dynamic initializations as such an initializer is
(not ordered across translation units). It is in the class's scope: it may use private members. Its body is a
complete-class context, like a member function body: it may use members declared after it (decided by main,
2026-12-11: a block of statements reads like a function body, and refusing later members is no rule of the user's).
A block in a local class is an error for now, as a static data member of a local class is in standard C++ (user,
2026-12-11: "我认为暂时就不支持那个了……暂时和标准一样，不想费工夫在这上面"). The same holds for an unnamed class,
which in standard C++ cannot have a static data member either (decided by main 2026-12-14 from that ruling).
A `return`, `break`, `continue`, `goto` or `co_await`/`co_yield`/`co_return` in a block that would leave the
block or act on the enclosing function is ill-formed, as in a static variable's initializer; a block is not a
function body of its own (decided by main 2026-12-14).

**In a class template.** Each specialization of the class has its own block, and the block is instantiated when
the specialization is instantiated, not on use (unlike a static data member, whose definition waits for its use).
So every instantiated specialization runs its block once in the program. A specialization that is never
instantiated runs nothing. This is the reason the block exists, and why it does not wait for use as a static data
member does (user, 2026-12-11, on why per-specialization work was impossible before: "实际上这个会导致在之前如果我想让一个
模板每个实例都自动在一个registry里面注册一下都做不到"; decided by main 2026-12-14, review item [4.9]).

**At namespace scope.** The block runs once in each translation unit that contains it, at the time of dynamic
initialization, like the initializer of a variable with internal linkage: in one translation unit, in the order
written, together with the variables (`int a = f(); static { use(a); }` sees `a` initialized); across translation
units the order is implementation-defined (user, 2026-12-14: "按照书写顺序"). A block in a module unit runs once, in the translation unit of
that module unit; a translation unit that imports the module does not run it (user, 2026-12-14: "应该在模块所属的
translation unit只做一次", review item [4.10]).

**Export.** A block declares no name, so `export static { ... }` is ill-formed ("a static block cannot be
exported"). Inside `export { ... }` a block is allowed and runs as it would outside, as a `static_assert` there
may (decided by main 2026-12-16, from the feature probe).

**In a function.** The block runs the first time control passes through it, like the initialization of a
static local variable, and not again. If two threads reach it at once, one runs it and the other waits until
it has finished. Reaching the block again while it is running (recursion) is undefined behavior (user, 2026-12-14: "未定义行为"), as for a
static local variable.

**Exceptions.** An exception leaving a block in a class or at namespace scope calls `std::terminate`, as for
dynamic initialization. An exception leaving a block in a function propagates, and the block counts as not run:
it runs again the next time control reaches it.

A `static` block may also come from injected tokens or a decorator; it is then where those tokens are put.

## 16e. Reflection queries the fork adds

Queries in `std::meta`, for generators that walk declarations (user, 2026-12-15: "行，就用你提出的名字和方案",
from usability studies: a binding generator bound macro implementation functions as Python functions, and a
fast-cast library had no identity of a type that is the same in every translation unit).

- `is_constexpr(r)`: `r` is a function, or a variable, declared `constexpr` (or `consteval` for a function). It
  says how the entity is declared; whether a given call is a constant expression depends on its arguments and is not
  asked.
- `is_immediate_function(r)`: `r` is a function that can only be called at compile time: declared `consteval`, or a
  `constexpr` function that became immediate because it must (chapter 6a). A generator that produces run-time
  code skips these For a function template specialization whose body is not instantiated yet, asking
  instantiates it, since escalation depends on the body.
- `linkage_name_of(r)` and `has_linkage_name(r)`: the name the entity has for the linker (its mangled name under the
  target's ABI), the same in every translation unit and different for different entities. For a function or variable
  it is its symbol (a constructor or destructor: the complete-object one; `extern "C"`: the plain name); a class or
  enumeration has no symbol, so it is the mangled name of the type, as its `type_info` names it (decided by main
  2026-12-15, from clang-native-2's implementation). Only an entity with linkage
  has one: an entity that is local to its translation unit (in an unnamed namespace, or a specialization with such
  an argument) has none, and `linkage_name_of` throws for it. A local class of an inline function has one.
- `declared_type_of(r)` and `declared_return_type_of(r)`: the type as written in the declaration, keeping a type
  alias: for a variable, a data member or a function parameter, its declared type; for a function, its declared
  return type. When the written type is a type alias (`typedef` or `using`), the result represents that alias, and
  `dealias` strips it; otherwise it equals `type_of(r)` (or `return_type_of(r)`). Only the outermost written name is
  kept (`const VkFlags` gives `const unsigned`, since the alias is not the whole type), and `type_of` is unchanged:
  it gives the type, as P2996 says (user, 2026-12-15: "采用declared_type_of这个是可以的", from a usability study whose
  Vulkan generator could not tell `VkBufferUsageFlags` from `unsigned` and scanned the header's lines instead).

```cpp
namespace geo { struct Pet { }; consteval int sq(int x) { return x * x; } constexpr int dbl(int x) { return 2 * x; } }
namespace { struct X { }; }
inline auto f() { struct L { }; return L{}; }

static_assert(is_immediate_function(^^geo::sq) && is_constexpr(^^geo::sq));
static_assert(!is_immediate_function(^^geo::dbl) && is_constexpr(^^geo::dbl));
static_assert(linkage_name_of(^^geo::Pet) == "N3geo3PetE");   // Itanium ABI; another ABI gives its own spelling
static_assert(has_linkage_name(^^decltype(f())) && !has_linkage_name(^^X));   // L has one, X has none
typedef unsigned VkFlags; typedef VkFlags VkBufferUsageFlags;
struct Info { VkBufferUsageFlags usage; int n; };
VkBufferUsageFlags get(VkFlags all);
static_assert(declared_type_of(^^Info::usage) == ^^VkBufferUsageFlags);
static_assert(type_of(^^Info::usage) == ^^unsigned);
static_assert(dealias(declared_type_of(^^Info::usage)) == ^^unsigned);
static_assert(declared_type_of(^^Info::n) == ^^int);
static_assert(declared_return_type_of(^^get) == ^^VkBufferUsageFlags);
static_assert(declared_type_of(parameters_of(^^get)[0]) == ^^VkFlags);
```

## 17. gtl helpers for library authors

The helpers below are ordinary consteval library code in the gtl headers. They add no language rule; each
one could be written by a user with the features of chapters 1-16 and the public queries listed below. They are here because every library that
parses tokens or walks members wrote them again. So a gtl header uses only public names: where a helper needs
something the compiler knows (a token's spelling, the name a type is known under in native code), that query
is a public part of `<meta>` and is specified with it; gtl does not call `std::meta::__` helpers or compiler
builtins (decided by main 2026-12-14 after the native review; a builtin used only to make a public operation
faster is allowed). The public queries this needs, in `std::meta` (decided by main 2026-12-14):

- `consteval std::string_view spelling_of(token tok)`: the characters of a token: for a token from source, as
  written (a literal with its prefix and quotes: the spelling of `u8"a\n"` is `u8"a\n"`); for a token of
  `tokenize`, its characters in the string. A token that holds an entity or a value (interpolation, 1.3) has a
  spelling for people only, as `display_string_of`. It exists in `std::meta::native` too (4.4), returning
  `std::string`. `gtl::spelling_of` is this function.
- `consteval std::string_view native_name_of(info type)`: the name under which the type is known in native code
  (4.2): its own fully qualified name, beginning with `::`, or the one `wire_as` (or `@wire`, `implement_wire`) gave it. A type that does
  not cross is an error (`std::meta::exception`).
- `[[noreturn]] consteval void library_error(std::string_view what)`: throws `std::meta::exception` whose
  `from()` is the function the program called (the first call on the evaluation's stack made from outside
  system headers) and whose `where()` is that call's location; this is what `<meta>`'s own checks do.
- `consteval std::size_t hash_of(info r)`: equal reflections give equal values; the value is otherwise
  unspecified. (A hash of `display_string_of` is not one: two unnamed classes spell the same.)
- `consteval info literal_of(token tok)`: the value of a literal token, as `reflect_constant` gives it (`^^{ 0x10 }[0]`
  gives the reflection of the `int` 16, `3.5` of the `double` 3.5, correctly rounded); for a string literal, as
  `reflect_constant_string` gives it, with its character type. A token that is not a literal is an error
  (`std::meta::exception`). It exists in `std::meta::native` too (4.4), so native code gets the same value,
  correctly rounded and independent of the locale. The compiler already knows these values, so gtl does not parse spellings;
  `gtl::literal_value<T>` converts the result (decided by main 2026-12-14, native item N13).
- `std::meta::token` is default-constructible: a default token is the empty token (`is_empty()` true, `is(...)`
  false), the one `token_at` gives at the end of the input (2.9) and `gtl::token_cursor::peek()` gives past the
  end (17.1) (decided by main 2026-12-14, native item N13).

In short:

- `<gtl/tokens>`: `gtl::token_cursor`, `gtl::take_block`, `gtl::find_top_level`, `gtl::split_top_level`, `gtl::split_commas`, `gtl::list_builder` (joins sequences with a delimiter, skipping empty ones: `gtl::list_builder ps(^^{ , }); ps += p;` for each piece, then `\(seq(ps))` or any use as a `token_sequence`, to which it converts; it was in `<meta>` without a spec entry and is library code, so it moves here, decided by main 2026-12-13 under the rule that library code does not go into the compiler's `<meta>`), `gtl::spelling_of`,
  `gtl::literal_value<T>`.
- `<gtl/reflect>`: `gtl::fields_of`, `gtl::is_specialization_of`, `gtl::annotation_of<Tag>`, `gtl::decl_name`.
  Members a library injects for its own use are not marked: the convention is access. A library injects its
  internals as private (with what friendship it needs), and a library that walks members (a binder, a
  serializer) handles the public ones and skips without an error a member it cannot handle. There is neither a
  compiler query for who injected a member nor a gtl marker (user, 2026-12-15: "我认为不应该查找这个。实际情况中可以加上一些定制和convention";
  "我认为不需要库提供这个，要做的就是public的都导出"):

  ```cpp
  for (info m : members_of(cls, ctx)) {
    if (!is_public(m)) continue;                 // dyn's and json's internals are private
    if (!bindable(m)) continue;                  // unsupported: skipped, no error
    bind(m);
  }
  ```
- `<gtl/text>`: `gtl::to_string` (a floating value as the same characters as `std::to_chars` without a format),
  `gtl::cat`; all constexpr (`std::to_string` and `std::format` are not).
- `<gtl/macros>`: `gtl::import_c_macros`, which declares C preprocessor macros as macros called without `!` (17.4).
- `<gtl/syntax>`: `gtl::conditional_compile!`, `gtl::IF!`, `gtl::declared!`; compile-time branches that replace `#if`.

**Modules** (user, 2026-12-10: "我认为可以"). Each header is also a named module of the same name with `.`:
`import gtl.tokens;`, `gtl.reflect`, `gtl.text`, `gtl.macros`, `gtl.syntax`, `gtl.native` (4.5), and `import gtl;`
for all of them.
A module exports exactly what its header declares, macros included (they are declarations, 3.1). As for
`import std;`, the package ships the module sources (`share/gtl/*.cppm`), not compiled modules; they are
compiled in the user's build with the user's options. With CMake: `find_package(gcpp)` and
`target_link_libraries(app PRIVATE gcpp::gtl)` make `import gtl...;` work in `app` (CMake 3.28 or later, a Ninja
generator, 4.6).

```cpp
import gtl.syntax;
using gtl::IF;
IF!(sizeof(void*) == 8) { using word = unsigned long long; } ELSE! { using word = unsigned; }
```

### 17.1 `<gtl/tokens>`

Every helper here works on both `std::meta` and `std::meta::native` token types (4.4), with the same meaning:
Native code gets a token's spelling as written with `std::meta::native::spelling_of` (17 intro).

Brackets are `()`, `[]`, `{}`. "Top level" means at bracket depth 0 of the sequence given. A spelling to look
for may be several tokens (`"=>"` is `=` then `>`); it matches those tokens in a row, and the result is the
index of the first.

```cpp
#include <gtl/tokens>
using namespace std::meta;

constexpr token_sequence t = ^^{ f(a, b), [c, d], e => g };
static_assert(gtl::split_top_level(t, ",").size() == 3);        // f(a, b) | [c, d] | e => g
static_assert(gtl::split_commas(^^{ a, f(b, c), {d, e} }).size() == 3);           // ( ) [ ] { } protect commas
static_assert(gtl::split_commas(^^{ A<b, c> }).size() == 2);                       // < > are not brackets
static_assert(gtl::split_commas(^^{ A<b, c> }, {.angle_brackets = true}).size() == 1);
static_assert(gtl::split_commas(^^{ }).size() == 0 && gtl::split_commas(^^{ a,,b }).size() == 3);
static_assert(gtl::find_top_level(t, "=>") == 14);              // index of the token; t.size() when absent
static_assert(gtl::find_top_level(^^{ (a => b) }, "=>") == 6);  // inside brackets: not found (size 6)
```

**Compound punctuators.** gtl matches punctuators by their characters, not by how they were lexed, so `>>`,
`>=`, `>>=` and `::` are handled as library authors need: a spelling to look for may match the first part of a
compound punctuator (`">"` matches the first `>` of `>>`), and it may match several punctuator tokens that are
joint (`is_joint`) in a row (`">>"` matches `>` `>` written together, not `> >`). `gtl::token_cursor` does the
same when it accepts or expects a punctuator: accepting `">"` at a `>>` consumes half of it and leaves `>`
current, the way the parser closes `V<V<int>>`. Matching stays at top level by `()`, `[]`, `{}` only: `<` and
`>` are never brackets here, because only the parser of the code knows which `<` opens a template argument list.
An alternative token spelled with letters (`and`, `bitand`, ...) is matched by its spelling as a whole word, not
as the characters of its primary token: `"&&"` does not find `and`, though the two are equal as tokens (user,
2026-12-08: "我认为暂时不需要，这种情况可以手动处理").

```cpp
static_assert(gtl::find_top_level(^^{ x >> y }, ">") == 1);      // the first half of >>
static_assert(gtl::find_top_level(^^{ x >>= y }, ">>") == 1);
static_assert(gtl::find_top_level(^^{ x > > y }, ">>") == 4);    // not joint: not found (size 4)
static_assert(gtl::find_top_level(^^{ a => b }, "=>") == 1);     // = and > are two tokens, joint
static_assert(gtl::find_top_level(^^{ a = > b }, "=>") == 4);    // not joint: not found (size 4)
```

Since lexing is maximal munch, joint punctuator tokens that are not one token are the operators C++ does not
have: `=>`, `:=`, `..`, `|>`, `<-`. `is_joint` is what lets a macro's own syntax use them without accepting
`= >`.

`gtl::spelling_of(tok)` is the spelling of one token as written, also for a token that came from an argument,
from interpolation or from `tokenize`; it never throws for a single token. `display_string_of` stays for people.

```cpp
static_assert(gtl::spelling_of(^^{ 3.5 }[0]) == "3.5");
static_assert(gtl::spelling_of(^^{ 0x10 }[0]) == "0x10");
static_assert(gtl::spelling_of(^^{ "a\n" }[0]) == R"("a\n")");          // as written: backslash and n
```

`gtl::literal_value<T>(tok)` is the value of a literal token: `T` integral, floating, `bool`, `char` or
`std::string` (a string literal, unescaped). A token that is not such a literal, or a value that does not fit
`T`, is an error (exception).

```cpp
static_assert(gtl::literal_value<int>(^^{ 0x10 }[0]) == 16);
static_assert(gtl::literal_value<double>(^^{ 3.5 }[0]) == 3.5);
static_assert(gtl::literal_value<std::string>(^^{ "a\n" }[0]) == "a\n");
constexpr int e1 = gtl::literal_value<int>(^^{ x }[0]);             // error (exception): not a literal
constexpr char e2 = gtl::literal_value<char>(^^{ 300 }[0]);         // error (exception): does not fit
```

`gtl::token_cursor` walks a sequence for a hand-written parser. `error_here` reports at the current token
(as `error_at`) and evaluation goes on, so the parser can still return placeholder tokens.

```cpp
template <class Seq = token_sequence>   // also std::meta::native::token_sequence in native code; a member is
struct token_cursor {                   // declared gtl::token_cursor<> (usability study, decided by main 2026-12-15)
  consteval explicit token_cursor(Seq s);
  consteval bool at_end() const;
  consteval token peek(size_t ahead = 0) const;      // past the end: an empty token_sequence's end, is() false
  consteval token next();
  consteval bool is(std::string_view spelling, size_t ahead = 0) const;
  consteval bool accept(std::string_view spelling);  // next() if is(spelling)
  consteval bool expect(std::string_view spelling, std::string_view msg);   // accept, else error_here(msg)
  consteval token_sequence until_top_level(std::string_view spelling);     // up to it, not taking it
  consteval void error_here(std::string_view msg) const;
};
```

```cpp
consteval token_sequence pair_impl(token_sequence, token_sequence args) {   // pair!(k => v)
  gtl::token_cursor c(args);
  auto k = c.until_top_level("=>");
  if (!c.expect("=>", "pair!: expected '=>'")) return ^^{ 0 };
  auto v = c.until_top_level(",");
  return ^^{ std::pair(\(k), \(v)) };
}
```

`gtl::take_block()` takes the block written right after the current macro call or consteval block (2.9), as
Kotlin's trailing lambda. User, 2026-12-10: a block after the call is done in the library, not the language
("我认为可以", on dropping it from the language).

```cpp
struct taken_block { token_sequence body; bool found; };   // body: the tokens inside the braces
consteval taken_block take_block();     // a `{` next: its contents, and queue_resume_at after its `}`;
                                        // otherwise {{}, false}, nothing skipped

consteval seq locked_impl(seq, seq mtx) {
  auto [body, found] = gtl::take_block();
  if (!found) throw std::meta::exception("locked!: a block must follow", ^^locked_impl);
  return ^^{ { std::lock_guard _g(\(mtx)); \(body) } };
}
consteval locked!(...) = locked_impl;

void f() { locked!(mtx) { ++counter; } }   // reads as:  { std::lock_guard _g(mtx); ++counter; }
```

`m!{ a }` stays a call with arguments (3.3), so a macro without arguments is called as `bench!() { ... }`.

### 17.2 `<gtl/reflect>`

```cpp
#include <gtl/reflect>
struct P { int x; private: double y; static int s; };
static_assert(gtl::fields_of(^^P).size() == 2);   // non-static data members, any access, declaration order
```

`gtl::fields_of(cls)` returns a `std::span<const info>` of static storage, so it can drive `template for`
directly: `template for (constexpr info m : gtl::fields_of(^^T))`.

```cpp
static_assert(gtl::is_specialization_of(^^std::optional<int>, ^^std::optional));
static_assert(gtl::is_specialization_of(^^const std::vector<int>&, ^^std::vector));   // aliases, cv, references removed
static_assert(!gtl::is_specialization_of(^^int, ^^std::optional));
```

`gtl::annotation_of<Tag>(r)` is the last annotation of type `Tag` on `r`, as `std::optional<Tag>`.

```cpp
struct rename_as { std::string_view name; };
struct U { [[=rename_as{"full_name"}]] int name; int age; };
static_assert(gtl::annotation_of<rename_as>(gtl::fields_of(^^U)[0])->name == "full_name");
static_assert(!gtl::annotation_of<rename_as>(gtl::fields_of(^^U)[1]));
```

`gtl::decl_name(r)` is the name to write in tokens that redeclare `r` (`replace`, `define_outside`): the
identifier, or for a specialization of a class or variable template the template's identifier.

```cpp
template <class T> struct Box {};
static_assert(gtl::decl_name(^^Box<int>) == "Box");
static_assert(gtl::decl_name(^^P) == "P");
```

### 17.3 `<gtl/text>`

```cpp
#include <gtl/text>
static_assert(gtl::to_string(-42) == "-42");
static_assert(gtl::to_string(2.5) == "2.5");                 // as std::to_chars: shortest form that reads back
static_assert(gtl::to_string(0x1p60) == "1152921504606846976"); // a whole number in fixed form: exact digits
static_assert(gtl::cat("line ", 7, ": ", std::string_view("bad")) == "line 7: bad");
```

`gtl::cat` takes strings, string views, character pointers, characters and arithmetic values, and returns a
`std::string`.

### 17.4 `<gtl/macros>`: C preprocessor macros as C++ entities

User, 2026-12-09: "在gtl里面写一个可以专门做类似的工作，尝试采用多种方法去定义这些东西，然后去测试测试？我感觉最可能出问题的就是
glad或者像glew类似的东西了。目标大概就是把能导出的就按照变量或是函数导出，实在不知道怎么回事的就按照我们macro的方式。可以考虑让用户pass一个
predicate和什么name transform什么的。"

```cpp
namespace gtl {
  struct imported_macro {
    std::string macro;          // the preprocessor macro's name
    std::string name;           // the name declared for it
  };
  struct import_options {
    bool exported = false;
    std::meta::info scope = std::meta::access_context::current().scope();
  };
  template <class Select = select_all, class Rename = keep_name>
  consteval std::vector<imported_macro> import_c_macros(std::meta::info definitions, Select select = {},
                                                        Rename rename = {}, import_options options = {});
}
```

`options.scope` is where the declarations go; by default the scope where the options are made, which for
`import_c_macros(defs)` or `import_c_macros(defs, s, r, {.exported = true})` is the scope the call is evaluated
in (the consteval block's namespace). It is used to see which names are taken there and, with `exported`, for
the exported and qualified names. It is an option, not a parameter of its own, so that it is not passed by
mistake (decided by main 2026-12-20).

In short:

- For each macro of `definitions` (3.9) that `select(name, replacement)` accepts, it declares a macro called
  without `!` (3.10) named `rename(name)`, which forwards to the preprocessor. So every imported name is used as
  in C, constants, function-like macros, `do { } while (0)` macros, `#` and `##` included.
- It queues the declarations itself (`queue_injection`, 2.1), so it is called from a consteval block, and they go
  where that block stands; to put them in a namespace, write the block in it. With `exported` each one is
  exported.
- Nothing is checked with `is_well_formed`: a macro's meaning is decided where it is used, as in C.
- It returns what it declared, one entry per selected macro, in the order `definitions` gives them (3.9).

User, 2026-12-14: "我认为应该全部preprocess，我不认为这个展开会慢多少 ... classify可以去掉". This replaces two earlier
designs: classifying each macro as a variable, type alias or function (`classify`), and turning a macro whose
value is one literal into a `constexpr` constant (the old default). Earlier, 2026-12-10, on macros without `!`:
"这样我可以直接抄C的代码".

**What a declaration does.** Each macro `M`, object-like or function-like, becomes `consteval N(...) = impl;`
with an implementation that returns `preprocess(definitions, translation_unit_of(c), evaluation_place_of(c), m)`,
`c` the context of the use and `m` the tokens `M` followed by the arguments it got (3.10: the brackets included,
or nothing). So with glad, `#define GL_TRIANGLES 0x0004` makes `GL_TRIANGLES` read as `0x0004` (usable in
constant expressions, as in C), `#define glClear glad_glClear` makes `glClear(mask)` read as
`glad_glClear(mask)`, and `MAX(a, b)` reads as its C expansion.

`select` is called as `select(std::string_view name, std::string_view replacement)` and returns `bool`; `name` is
without the parameter list. `rename` is called as `rename(std::string_view name)` and returns something a
`std::string` can be made from. The defaults accept every macro and keep the name.

A name that is already declared at that place cannot be a macro without `!`, which may not share its name with
anything (3.10). Then the macro is declared in the `name!` form instead (`gtl::import_macro`, 3.9). A name that is
already the same imported macro (the same macro of the same `definitions`, imported before) is skipped, so
importing twice is harmless, when the two calls are in different consteval blocks: two calls in one block do not
see each other's declarations, which are only queued, and an overlap between them is a redeclaration error
(decided by main 2026-12-14); a name that is already a different macro without `!` cannot take the `name!` form
either, and is an error naming both (decided by main 2026-12-14).

Measured (Linux x86_64, Release with assertions, user CPU, quiet machine, two alternating runs each; glad 2 `gl.h`,
8754 macros, all `GL*`, `gl*` and `APIENTRY*` imported and exported): the module's translation unit 15.9-16.3 s
with every macro forwarding, 12.2-12.3 s with the old constant form; a translation unit using it 0.02-0.03 s either
way. So the constant form saved about a quarter of the module's time. (A first measurement under load, 34 s either
way, was wrong.) After two fixes in the library (strings copied less, one shared implementation template instead
of a function per macro), the module's translation unit takes 8.2-8.7 s (load about 2), faster than the old
constant form.

With `exported`, the names a macro's result uses must be visible to the importer too: glad's
`#define glClear glad_glClear` expands, at the use, to `glad_glClear`, declared in the global module fragment.
So for every identifier in the preprocessed replacement of an imported macro that names an entity declared at
namespace scope at that place and not exported, `import_c_macros` also queues `export using ::name;` (once per
name), where the block stands. If that is in a namespace `N`, the using-declaration declares `N::name`, so the
macro's result names it as `::N::name`: in a macro's result, an identifier that is one of these names and that the macro's own preprocessed
replacement uses (not after `::`, `.` or `->`) is written qualified; identifiers that come from the arguments of a
use stay as written. So `glClear(mask)` from a module that imported glad in `namespace gl` reads as `::gl::glad_glClear(mask)`.

`<gtl/macros>` and `gtl.macros` also make `std::meta::macro_definitions_of` and
`std::meta::current_preprocessor_context` (3.9) available, so `import std.all; import gtl.macros;` is enough.
Macros the implementation computes (`__LINE__` and the like) are not in `definitions` (3.9) and so never
imported.

```cpp
module;
#include <GL/gl.h>
#include <gtl/macros>
export module gl;

constexpr auto gl_macros = std::meta::macro_definitions_of(std::meta::current_preprocessor_context());
namespace gl {
  consteval {
    gtl::import_c_macros(gl_macros,
                         [](std::string_view n, std::string_view) { return n.starts_with("GL_"); },
                         [](std::string_view n) { return std::string(n.substr(3)); },     // GL_TRIANGLES -> TRIANGLES
                         {.exported = true});
  }
}

// an importer:
import gl;
static_assert(gl::TRIANGLES == 0x0004);    // OK: reads as 0x0004
```

### 17.5 `<gtl/syntax>`: compile-time branches, as `#if`

User, 2026-12-10: "改成专门一个宏的写法，类似conditional_compile! { } 在这里面可以直接if (...) else (...)类似的".

```cpp
gtl::conditional_compile!{
  if (GL_VERSION >= 46) {
    void draw_modern();
  } else if (gtl::declared!(glGenBuffersARB)) {
    void draw_vbo();
  } else {
    void draw_legacy();
  }
}
// with GL_VERSION == 46 reads as:  void draw_modern();
```

In short:

- The arguments are one chain `if (c) { ... }`, then any number of `else if (c) { ... }`, then optionally
  `else { ... }`. Anything else is an error.
- The conditions are constant expressions converted to `bool`, evaluated at the call, in order, until one is
  true. The tokens inside that block are inserted at the call, without the braces, so its declarations belong
  to the enclosing namespace, class or block. With no true condition and no `else`, nothing is inserted.
- The other blocks are never parsed: they only need paired brackets.
- Only the chain itself is decided at compile time. An `if` inside a block is ordinary code; a nested
  `gtl::conditional_compile!` in the chosen block is expanded when that block is read.
- It works wherever a macro call may stand (3.1).

`gtl::declared!(name)`, a qualified or unqualified name, is a `bool` constant: true when name lookup at the call
finds a declaration (the replacement for `#ifdef` / `defined`).

`gtl::IF!` writes the same chain without the enclosing call. User, 2026-12-10: "就叫做
IF! ELIF! ELSE!，采取的方法我认为可以是第一个if把后面的这些弄明白解析到哪里，之后直接转译成那一堆if ... 注入".

```cpp
using gtl::IF;                        // or gtl::IF!(...) in full

IF!(GL_VERSION >= 46) {
  void draw_modern();
} ELIF!(gtl::declared!(glGenBuffersARB)) {
  void draw_vbo();
} ELSE! {
  void draw_legacy();
}
```

In short:

- `IF!(c)` reads the tokens after its call (2.9): its block, then each `ELIF!(c) { ... }` and an optional last
  `ELSE! { ... }` (also written `ELSE!() { ... }`) that follow right after. It skips them all
  (`queue_resume_at`) and expands to what `gtl::conditional_compile!` gives for the same chain.
- clang-format lays the chain out as an `if` statement when the style has `IfMacros: [IF, ELIF, ELSE]`; the
  examples' `.clang-format` files have it (decided by main 2026-12-14).
- `ELIF` and `ELSE` are not macros, only words `IF!` reads (user: "其他那几个根本就不是宏"); so only `IF` needs a
  using-declaration. The chain is handled by one expansion, and a nested `IF!` in a block is expanded when that
  block is read.
- A block must follow each of them, else it is an error naming the macro.
- `ELIF!` or `ELSE!` anywhere else is an ordinary error: there is no such macro.

### 17.6 `std::meta::raw`, `<gtl/string>`, `<gtl/vector>`: unchecked memory for constant evaluation

User, 2026-12-11: "我认为可以定义一些操作是不检查或是非常快的，然后我们在库实现中提供通过这些操作的东西 ... 能不能弄一个内存分配
但是返回一个整数代表真实地址，再用内建的一些东西把一些操作逃逸到native层面绕过检查，用户需要保证安全"; "我不在意安全问题，
那个字节码可以就用真实地址，包括声明周期我也不在乎"; on replacing the built-in `gtl::string` with it: "可以替换".
Measured before the ruling (Linux, dev build, angelscript bindings, 40 classes, consteval block): `std::string` +
`std::vector` 34.2 M steps; the containers below 9.7 M.

Where the primitives live (user, 2026-12-11, "可以，就这样"): in `<meta>`, namespace `std::meta::raw`, because
`wire_data` (4.2) is built on them and `<meta>` does not depend on gtl. There is no `<gtl/raw>`; gtl's
containers use `std::meta::raw`.

**`std::meta::raw` (in `<meta>`): the primitives.** The only part the compiler provides. They work on memory outside the evaluator's
object model: an address is a 64-bit integer, nothing is checked, and the evaluator does not track it.

```cpp
namespace std::meta::raw {
  using address = std::uint64_t;          // holds an address of the machine the compiler runs on, any target
  consteval address alloc(std::size_t bytes);                 // contents unspecified
  consteval void free(address);
  template <class T> consteval T load(address);               // T: a raw-storable type (below)
  template <class T> consteval void store(address, T);
  consteval void copy(address dst, address src, std::size_t bytes);      // may overlap
  consteval void set(address dst, unsigned char value, std::size_t bytes);
  consteval int compare(address a, address b, std::size_t bytes);
  consteval std::size_t find(address a, std::size_t bytes, unsigned char value);   // bytes when not found
  consteval std::size_t rfind(address a, std::size_t bytes, unsigned char value);  // the last one; bytes when not found
  consteval std::size_t search(address a, std::size_t an, address b, std::size_t bn, std::size_t pos = 0);
                                                  // first [b, b+bn) in [a+pos, a+an); size_t(-1) when not found
  consteval void copy_from(address dst, std::string_view text);          // characters of the evaluator into raw
  consteval int compare(address a, std::string_view text);               // first text.size() bytes
  consteval std::string_view view(address a, std::size_t bytes);         // a new string literal with these bytes
  consteval std::size_t gather(address dst, std::size_t capacity, std::meta::info r, /* which list */ ...);
  consteval std::size_t gather_annotations(address dst, std::size_t capacity, std::meta::info r, std::meta::info type);
                                                  // gather's annotations of r whose type is type
  template <class T> consteval void store_range(address dst, const T* first, std::size_t n);   // T raw-storable
  template <class T> consteval void load_range(T* first, address src, std::size_t n);
  template <class T> consteval void relocate(T* dst, T* src);                  // the evaluator's memory, below
  template <class T> consteval void relocate_range(T* dst, T* src, std::size_t n);
}
```

- A wrong address (freed, out of range, kept after its evaluation) reads or overwrites the compiler's own memory:
  a wrong result or a crash, with no diagnostic. Whoever calls the primitives guarantees their use; nothing is
  checked, on purpose.
- Memory from `alloc` must be freed before the outermost evaluation that allocated it ends, as for `new` in
  constant evaluation (user, 2026-12-11: "要不要规定常量求值结束后没有释放内存是错误行为"; "可以"). When that evaluation
  succeeds with such memory still allocated, that is an error; a note points at each `alloc` call concerned (the
  first few). So a `gtl::string` kept in a `constexpr` variable or a template argument is diagnosed instead of
  leaving a dangling address. When the evaluation fails for another reason, nothing more is reported (destructors
  may not have run). In both cases the compiler releases the memory.
- A type is *raw-storable* when it is an integer, character, `bool`, enumeration or floating-point type,
  `std::meta::info`, `std::meta::raw::address`, an array of a raw-storable type, or a trivially copyable class that is
  not a union and whose bases and non-static data members are all raw-storable. Pointers, references and
  pointers to members are not: the evaluator's pointers are not addresses. `load` and `store` use the type's
  size and layout in the program (`sizeof(T)`, members at their offsets, as for the target), so offsets computed
  with `sizeof` and `offsetof` are right; padding is unspecified. A stored `std::meta::info` is the same value when loaded.
- `view` gives the evaluator a string that no longer depends on the raw memory; `tokenize`, `id`, `str_lit` and
  everything that takes a `string_view` use it.
- `gather` writes the list a `std::meta` function would return (`members_of`, `bases_of`, ...; the last arguments
  say which and pass its arguments) straight into raw memory and returns the count; with too little capacity it
  writes nothing and returns the count needed.
- `free` of an address that this evaluation did not allocate, or already freed, is an error.
- An evaluation the compiler starts inside another one (the implementation of a macro, a decorator, a nested
  constant expression) is an evaluation of its own: memory it allocates is freed before it ends, and a
  `gtl::string` or `gtl::vector` cannot be returned out of it; return a `std::string_view`, a token sequence or
  a `std::vector` instead.
- `store_range` and `load_range` copy `n` raw-storable elements between the evaluator's memory and raw memory in
  one call.
- `relocate` and `relocate_range` work on the evaluator's memory (user, 2026-12-11: "可以考虑再加一个relocate和
  relocate range大概就是bit copy然后改为追踪另一块地方，然后我们容器都是采用最快的这些方式"). The `n` objects at
  `src` move to `dst` bit for bit, with no move constructor and no destructor run. Afterwards `dst` holds them,
  `src` holds no object, and every pointer and reference stored inside the `n` objects that points into them
  (such as a short string's pointer to its own buffer) points to the same place at `dst`. Pointers stored
  elsewhere, such as the container's own pointer to its storage, still point to the storage at `src`, which
  holds no object and is freed as usual with `std::allocator<T>::deallocate` (decided by main 2026-12-16, from
  the feature probe: moving the container's own pointer left the old storage impossible to free). So any `T` relocates
  this way, also one C++ does not call trivially relocatable. `dst` must be storage for `n` objects of `T`
  (from `std::allocator<T>`) holding no object, and `src` must be elements of such storage too: an object from
  `new` or a local ends its life only by `delete` or its scope, which would destroy it a second time (decided by
  main 2026-12-14). The ranges may overlap, as with `memmove` (decided by main
  2026-12-14 after the native review: gtl's containers rely on it); nothing is checked.
- The primitives exist in the ByteCode evaluator only.
- The exact list of primitives is the implementation's; this is the set the containers below need.

**`<gtl/string>`, `<gtl/vector>`: library code on the primitives.** Not built in.

- `gtl::string` has `std::string`'s interface for use in constant evaluation (construction from string views,
  characters and `std::string`, `size`, `empty`, `operator[]`, `+`, `+=`, `append`, `push_back`, `substr`,
  `find`/`rfind`/`starts_with`/`ends_with`/`contains` (each also taking a `gtl::string`, compared without
  making a view; decided by main 2026-12-20), `replace`, `insert`, `erase`, `clear`, `reserve`,
  comparison) and converts to `std::string_view` and `std::string`. It checks its own indices as `std::string`
  does (`at` throws; `operator[]` out of range is the caller's error). Like every string it is a value in token
  sequences (1.3): `\(s)` is an error, and `tokenize(s)`, `id(s)` and `str_lit(s)` take it.
  `gtl::identifier_of(r)` returns a `gtl::string`; `gtl::cat` with a `gtl::string` argument returns one.
- `gtl::vector<T>` is a vector on raw memory when `T` is raw-storable. For every other `T` it is a vector on
  the evaluator's memory that moves its elements with `relocate_range` when it grows, inserts or erases, never
  element by element. gtl's containers always use the fastest of these primitives that applies. It has `std::vector`'s interface for use in constant evaluation and converts to and from
  `std::vector<T>`. For a raw-storable `T` the elements are in raw memory, which the evaluator's references
  cannot point into: element access and iteration give values; `v[i] = x` assigns (through a proxy), but there is
  no reference to an element (`v[i].m = x`, `auto& e = v[i]`, `for (auto& e : v)` and `data()` do not work). For
  any other `T` it is a vector on the evaluator's memory, with references as `std::vector` has them.
- `gtl::string`'s iterators are `const char*` into its characters as they were when `begin()` was called; a
  change to the string does not show through them.
- `gtl::members_of`, `gtl::bases_of`, `gtl::static_data_members_of`, `gtl::nonstatic_data_members_of`,
  `gtl::enumerators_of`, `gtl::parameters_of`, `gtl::template_arguments_of`, `gtl::annotations_of` take the
  arguments of the `std::meta` functions of the same name and return `gtl::vector<std::meta::info>`, filled
  through `gather`.
- `gtl::sort(v, less)` and `gtl::sort(first, last, less)` (in `<gtl/vector>`; `less` defaults to `<`) sort a
  `gtl::vector` or a range of objects, stably (equal elements keep their order). They exist because a
  comparator that uses `gtl::string` or `gtl::vector` is an immediate function (their operations are
  consteval), and a standard library's sort that is not constexpr all the way down cannot call one (libc++'s
  `std::sort` cannot; decided by main 2026-12-20).
- Both exist only during constant evaluation. Memory they hold must be freed before the evaluation ends
  (above), so one that holds memory cannot be the value of a `constexpr` variable; an empty one, which holds
  none, can. Neither is a structural type (their members are private, as `std::vector`'s are), so neither is a
  template argument (decided by main 2026-12-14). Convert to `std::string_view`, `std::define_static_string` or
  `std::define_static_array` to keep a result.
- `<gtl/map>` (`gtl::map<K, V, Compare>`, sorted) and `<gtl/hash_map>` (`gtl::hash_map<K, V, Hash>`, in insertion
  order, with `gtl::hash`, `gtl::hash_code`, `gtl::hash_combine`) are public headers on the same primitives,
  usable in consteval code. `gtl::hash_map`'s iterators are forward iterators; its `erase` is O(1) amortized and
  invalidates every iterator except the one it returns, since it may compact the entries (decided by main
  2026-12-14). Both have heterogeneous lookup as `std::map` and `std::unordered_map` have it: with a transparent
  `Compare` (`std::less<>`) or `Hash` (one with `is_transparent`), `find`, `contains`, `count`, `equal_range`,
  `at`, `erase` (and for `gtl::map` `lower_bound`, `upper_bound`) take any value that compares with a key.
  `gtl::hash<K>` is transparent for a key hashed as its text (`std::string`, `std::string_view`,
  `gtl::string`), so `gtl::hash_map<std::string, V>::find("x")` makes no `std::string`. `try_emplace`,
  `insert_or_assign` and `operator[]` take the key as `const K&` and `K&&`, as `std::map`'s do (decided by main
  2026-12-20). `<gtl/wire>` (4.2) and `<gtl/preprocessor>` (3.9) are public headers too. Each has a module of the
  same name (`gtl.map`, ...). (Decided by main 2026-12-14.)
- Other containers (maps keyed by strings or reflections, builders) are library code on the same primitives;
  none needs the compiler.

A built-in is added only where a measurement shows a significant gain and a library cannot provide it.

## 18. Editor support (clangd)

In short:
- Code completion inside a token sequence literal `^^{ ... }` works in two layers.
- Without a recorded injection, names are completed in the scope where the literal is written.
- When an earlier full parse recorded where the token sequence was injected, names are completed as if the
  cursor stood at that injection point; with several injection points, the first one.
- Inside `\( ... )` the expression is completed as an ordinary expression in the scope where it is written.
- Declarations made by `replace` (chapter 11) and by injection are offered like written ones; the written
  declaration that `replace` threw away, and a discarded declaration, are not offered.

User ruling 2026-12-09: "可以，就按照这样实现" (to the two-layer design: like a header, which is analyzed
through a file that includes it, a token sequence is completed through a place that injects it).

### 18.1 Completion in a token sequence

```cpp
namespace app { int port = 8080; }

consteval token_sequence make(info scope) {
  return ^^{ int copy = app::po/*cursor*/; };     // definition scope: offers app::port
}

struct S {
  int width;
  consteval { queue_injection(^^{ int area() { return wid/*cursor*/; } }); }
};
// The block injects into S, recorded by the last full parse: completion at the cursor offers width,
// as if the cursor stood inside S. Before any full parse recorded the injection, only names of the
// scope where the literal is written are offered.
```

The tokens between `\(` and `)` are an expression of the scope where the literal is written: completion there
is ordinary expression completion (`\(ma` offers a variable `max_users` of that scope).

### 18.2 Hover shows what a macro call, a block or a decorator produced

Hovering over a macro call's name shows the macro's declaration and, below it, what this call expanded to, as for
a preprocessor macro in clangd ("Expands to:"). Hovering over `consteval` of a block or over a decorator's `@name`
shows what it injected, added or replaced. The text is the final tokens, nested calls expanded, laid out by the
package's clang-format with the project's `.clang-format`.

```cpp
consteval square!(...) = square_impl;            // square!(x) becomes ((x) * (x))
int nine = square!(1 + 2);
// hover on square:   macro square!
//                    consteval square!(...) = square_impl
//                    Expands to:  ((1 + 2) * (1 + 2))

@with_id struct widget { std::string_view name = "w"; };
// hover on @with_id: decorator with_id
//                    Adds to widget:  int id = 42;
```

- A call read for several specializations (the permissive version) shows the first one and says which one
  ("In Box<int>"), as other hovers do (chapter 18).
- A call whose expansion failed shows the first error instead of an expansion.

User ruling 2026-12-16: "hover over一个宏能不能展现出替换结果，就像c宏一样".

### 18.3 The generated view

Code produced by blocks, macros, decorators and `replace` can be read as C++ source: the compiler writes a
generated view, and clangd's go-to-definition can jump into it. The view is for reading (by people and by
agents); it is not compiled, and it need not compile.

User ruling 2026-12-16: "可以，按这三层写进 spec 并开单。……能不能看看有没有办法至少让格式和高亮基本正确在vscode里面看"
(to the three layers below).

**The option.** `-fprint-generated=<file>` writes the view of the translation unit to `<file>`:

- every class that injection, a decorator or `replace` changed, whole, written members included, so that it reads as
  the class; every namespace-scope declaration that was injected or replaced; every function whose body had a
  block or a macro call, with the body expanded;
- each generated declaration is preceded by a comment naming what produced it and where:
  `// generated by @with_id (src/main.cpp:29)`; `// from square! (src/main.cpp:35)`. When a macro expanded to the
  block that produced it, the comment names the whole chain, innermost first:
  `// generated by lib::bind (src/main.cpp:36), from register_jar! (src/main.cpp:44)` (user, 2026-12-17);
- types are the actual types: a specialization prints `double value{};`, not `T value{};`; blocks, macro
  declarations and the decorator syntax are not printed again;
- a reflection is printed as `^^` and its qualified name; an entity that has no name to write (a local entity, an
  unnamed one) is printed as a comment holding its `display_string_of`, so the text stays lexically C++;
- a token sequence that is a value in the view (the JNI study's `members<demo::Calc>::body`) is laid out like the
  code it holds: `^^{` ends its line, the tokens follow over several lines in the same layout as the rest of the
  file, and `}` closes on its own line. So the methods of a class the program does not use can be read there too
  (user, 2026-12-17: "可以换成多行显示");
- templates: the restrictive version prints a template once, as read at its definition, and then each
  specialization of the translation unit that a block or decorator changed, as `template <> struct box<double>
  { ... };`. The permissive version prints each such specialization. A class template whose members a block makes
  for each specialization (the JNI study's `java::ref<Tag>` injects the members of the Java class `Tag`) is thus
  shown as the bindings of each class the program uses: `template <> struct java::ref<demo::Circle> { double area()
  { ... } ... };`. A member a block or decorator injected is printed with its body (its injected tokens), used or
  not; a member instantiated from the template that the translation unit did not use is printed as a declaration
  (user, 2026-12-17). A specialization the translation unit never forms is not printed: showing it is the
  library's and the tools' business, not a rule of the language (user: "这个问题不应该让标准来规定而是clangd和作者责任");
- every name is written in one form, fully qualified with the leading `::` (`::java::ref<::demo::Box<T>>`),
  whether it came from the library's tokens or from a type, so a text search finds every place (user, 2026-12-17:
  "我感觉应该默认采用完全qualified包括::", after a search for `java::ref<::demo::Box<` missed
  `java::ref<demo::Box<`);
- a member function of a class template specialization that the program never uses has no instantiated body, so
  the view prints its body from the template's tokens with each template parameter replaced by its argument in
  the one form (`Tag` becomes `::demo::Shape`), under a comment saying it is not instantiated; other names in
  it stay as the library wrote them, and so does a template parameter pack, which one argument cannot replace.
  The view does not instantiate code the program does not use (decided by main 2026-12-18);
- the file begins with a comment saying it is the generated view of the source file and is not compiled; it is
  laid out by the package's clang-format with the `.clang-format` that applies to the source file (LLVM if none).

```cpp
// src/main.cpp
consteval decorator_result with_id(info) { return add_members(^^{ int id = 42; int twice() const { return id * 2; } }); }
@with_id struct widget { int name = 1; };

// build/gcpp/generated/src/main.cpp.gen.cpp  (-fprint-generated)
// Generated view of src/main.cpp: what blocks, macros and decorators produced. Not compiled.
struct widget {
  int name = 1;
  // generated by @with_id (src/main.cpp:2)
  int id = 42;
  int twice() const { return id * 2; }
};
```

**CMake.** With `GCPP_PRINT_GENERATED` ON (a cache variable of the package's CMake, OFF by default), every
translation unit of a target linked to `gcpp::gcpp` writes its view to
`${CMAKE_BINARY_DIR}/gcpp/generated/<source path relative to the source directory>.gen.cpp`. The package also
writes `${CMAKE_BINARY_DIR}/gcpp/generated/.clangd`, which suppresses clangd's diagnostics there: the files end in
`.cpp`, so VS Code colors them as C++, and clangd colors and navigates them without marking what does not compile.

**clangd.** For a file with generated code, clangd writes the same view itself, into the directory above, when
its background index compiles the file whole, that is, after the file or a header it includes is saved, not
on every edit. Generated code that comes from headers (a library such as `vkw.hpp`) is in the view too, which the
editor's per-edit parse, reading headers from its preamble, could not give (decided by main 2026-12-17). Then:

- go-to-definition on an entity that was generated or changed (the member `w.id`, a class a decorator replaced)
  gives two places: the line in the view and the block or decorator that produced it; VS Code shows both to pick;
- hovering over such an entity adds a link to its line in the view;
- the other way (user, 2026-12-17): go-to-definition on the `consteval` of a block, on the name of a macro call or
  on the name of a decorator opens the view at what it produced; when it produced several separate declarations,
  VS Code shows the list to pick from;
- hovering over a macro call whose expansion holds a block shows, below "Expands to", what that block injected,
  as hovering over a decorator shows "Adds to": `register_jar!("shapes")` shows `int shapes_count();`.
- in the view itself, go-to-definition, hover and find-references are answered from the source file's
  translation unit: clangd maps the position in the view to the generated code it shows and answers as for that
  code. So in the view line `std::println("{}", ((1 + 2) * (1 + 2)));` `std::println` goes to `<print>`, and
  `to_string` or `lib::bind` to their definitions, although the view has no `#include` (user, 2026-12-17);
- hovering over a macro call, a block's `consteval` or a decorator's name has the link "Open in the generated
  view", to the place in the view where what it produced is (user, 2026-12-17).

The source location of the entity itself is unchanged (0.3a): diagnostics and `source_location` still name the
block or decorator. The view is one more place to look, not a new location.

**clangd builds what it needs** (user, 2026-12-17: "OK这个听着挺好"). clangd does not wait for the user's build:

- native code: when a file with native code is saved, clangd builds that module's native library in the
  background (the same step the build runs, for that module only) and then reads again the files that use it.
  VS Code shows the progress ("Building native code for module 'geo'"). A call whose library is missing or older
  than its source gets a diagnostic, "native library for module 'geo' is out of date", with the quick fix
  "Build native code";
- the view: go-to-definition on a generated entity first rewrites the file's view when it is older than the file
  ("Generating the code view"), then answers. If that takes more than about 10 seconds, it answers with the
  block or decorator only;
- clangd and the user's build never write the same build directory at once: each waits for the other
  (a lock file in `${CMAKE_BINARY_DIR}/gcpp`).

## 19. Profiling constant evaluation

User, 2026-12-11: "先做分析器" (after: "我感觉可能想要更快还是要有一些工具让在bytecode上面跑的可以更快"). The
profiler shows a metaprogram's author where compile time goes in their own code, so that they can rewrite it,
without profiling the compiler.

- `-fconsteval-profile` turns it on; `-fconsteval-profile=<file>` writes the report to `<file>`, otherwise to
  `<output>.consteval-profile.txt` next to the output (`-fsyntax-only`: the source's name in the current
  directory). Without the flag nothing is recorded and nothing costs extra.
  In a one-step compile and link the output is the program: `clang++ -fconsteval-profile p.cpp -o p` writes
  `p.consteval-profile.txt`; with several sources, `<output>-<source>.consteval-profile.txt`, as `-ftime-trace`
  names its files (clang-native-2, 2026-12-16).
- It records every constant evaluation of the translation unit: `consteval` blocks, decorators, initializers of
  `constexpr` variables, template arguments, `static_assert`, and calls of `consteval` functions.
- The unit of cost is the **step**: one instruction of the evaluator. Steps do not depend on the machine's load,
  so two reports can be compared. Wall time is recorded too.
- For each function evaluated (instantiations by their full name), the report gives: calls, self steps, total
  steps (with what it calls), self and total time, and its location. Reflection functions (`std::meta`, including
  `std::meta::raw`, 17.6) appear as entries of their own, with their calls and time, so a costly query is visible.
- For each evaluation (one `consteval` block, one decorator, ...): its location, steps, time, the time spent
  parsing what it injected, and the five functions with the most self steps inside it.
- The report is plain text: first the evaluations, then the functions, each sorted by cost, highest first, cut
  at 100 lines per table (`-fconsteval-profile-limit=<n>`, 0 = all).
- With `-ftime-trace`, each evaluation and each function taking at least the `-ftime-trace-granularity` appears
  in the trace too, named as in the report.
- Native calls (4.3) appear as entries of their own, with the time the call took and, separately, the one-time
  cost of compiling and loading it.

## 20. How errors are written

User, 2026-12-17: "语言要精确有依据，让人困惑的时候可以给出解释但是不需要给出明确建议，应该简洁，note要说明清楚什么被违反，按照标准的说法".
This holds for the compiler's own diagnostics and for errors that `<meta>`, gtl and the native support raise during
constant evaluation.

- **The error says, precisely, what in the user's code is wrong**, with the standard's and Clang's own wording where
  one exists (`is not a constant expression`, `use of undeclared identifier`, `cannot ... of type '...'`). No terms
  of this spec that a user does not write (crosses, wire, read, kept part): name what they wrote (macro, decorator,
  native function, consteval block).
- **A note states the rule or condition that is violated**, as a fact in the standard's terms (`'T' is a template
  parameter`, `'S' is already complete`). It gives no advice on what to write instead. When the reason would
  confuse, a note may explain the rule; it still explains, it does not prescribe.
- **Short.** One sentence; no note when the error is clear on its own. Lower case, no final period, names and types
  in single quotes, as Clang writes them.
- **One problem, one error**, at the user's code (the call, the declaration), not inside a library header; no
  cascade of follow-on errors or notes from library internals.
- An error raised by a library function reads like a compiler error: no `function_name:` prefix.
- A `std::meta::exception` that a library function throws, so that the caller can catch it, has one string,
  its `what()`, and no notes: the error comes first, then `: ` and the violated rule when the error alone would
  not say it (decided by main 2026-12-17): `cannot get the native name of type 'X': 'std::meta::wire<X>' does not
  define 'to' and 'from'`. Uncaught, it is shown as that string.

Examples (before, then after):

```
error: '\( )' takes a token sequence, a token or a reflection, not a value of type 'unsigned long long'
note: a value is inserted as '\(std::meta::reflect_constant(v))'

error: cannot interpolate value of type 'unsigned long long' into a token sequence
note: only a token sequence, a token or a reflection can be interpolated
```

```
error: the parameter type 'std::vector<P>' does not cross: std::meta::wire<std::vector<P>> is not defined

error: cannot pass argument of type 'std::vector<P>' to native function 'tv'
note: 'std::meta::wire<std::vector<P>>' is an incomplete type
error: cannot return value of type 'std::vector<P>' from native function 'tv'
```

```
error: 'sizeof(T)' is not a constant expression: 'T' is a template parameter

error: 'sizeof(T)' is not a constant expression
note: 'T' is a template parameter
```

```
error: explicit qualification required to use member 'made': a consteval block of the class template adds it,
so it is named as a member of a dependent base (write 'this->')

error: use of undeclared identifier 'made'
```

No note here, although the cause may confuse (user, 2026-12-17: "这个我还是认为不需要note。虽然容易造成困惑。因为你其实不太
容易确定这个到底是哪里来的"): the compiler cannot reliably tell where a name the user expected would have come from, and a
note that guesses can be wrong. A note is written only for a cause the compiler knows.

What counts as known (user, 2026-12-17: "大概就是在目前编译阶段很显然能看到的问题可以提示，而不是尝试evaluate之后的或是之后阶段的猜测"):
what is plainly there at the point and phase where the error is found, such as the declaration that was found, the
template parameter an expression names, or the class being incomplete. Not what the compiler would learn only by
evaluating something more, or at a later phase, such as an instantiation, a block not yet run, or a member a
decorator might add.

```
error: the native library does not link
note: the native linker said: undefined reference to `foo'

error: failed to link the native library for module 'cfg'
note: linker output: undefined reference to `foo'
```
