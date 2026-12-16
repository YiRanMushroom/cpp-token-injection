# 2. Token sequences and injection

[spec]: ../../recon/spec/behavior.md

The model has two steps. You build source code as a value, a **token sequence**, and you **inject**
it: the compiler reads it as if you had written it there. Macros and decorators are built on the same
two steps.

## Token sequences

```cpp
using namespace std::meta;
using seq = token_sequence;

constexpr seq a = ^^{ int x = 1; };          // five tokens; nothing is parsed or looked up
static_assert(^^{ a  +  b } == ^^{ a + /*c*/ b });   // equality ignores spacing and comments
```

- Any tokens may stand inside, as long as the braces balance. The preprocessor has already run on them.
- `token_sequence` is built in, like `info`: literals, the type and its operations need no header.
  Functions such as `tokenize` or `id` come from `<meta>`.
- It is consteval-only, like `info`. Keep it in `consteval` functions, `constexpr` variables, and
  `consteval { }` blocks. A `constexpr` function that uses one becomes `consteval` by itself.
- `+` and `+=` concatenate. `size()`, `empty()`, `[i]`, and `subseq(pos, n)` work as you would expect.

### Interpolation: `\( )`

`\(e)` puts something into the sequence. `e` must be tokens, a single token, or a reflection:

```cpp
consteval seq wrap(seq body) { return ^^{ { \(body) } }; }        // tokens: inserted as they are
constexpr int n = 42;
static_assert(^^{ \(reflect_constant(n)) }.size() == 1);           // a value: through reflect_constant
static_assert(^^{ \(str_lit("text")) } == ^^{ "text" });           // a string literal
static_assert(^^{ \(id("get_", "x", 1)) } == ^^{ get_x1 });        // an identifier you compute
static_assert(^^{ \(tokenize("a + ", 3, "ull")) } == ^^{ a + 3ull });   // text, lexed once
```

| You have | Write |
|---|---|
| a value (`int`, an enumerator, a structural object) | `\(reflect_constant(v))` |
| a string you want as a literal | `\(str_lit(s))` |
| a name you build | `\(id("prefix_", name, 3))` |
| a type, variable, function, or member | `\(^^T)` or `\(r)`: means `[: r :]` there, with no lookup |
| text that should become tokens | `\(tokenize(text))` |

`\(n)` with a plain value or `\("text")` is an error that tells you to write `reflect_constant` or `str_lit`.

A reflection is never the name being declared. Write `int \(id(name)) = 0;`, not `int \(r) = 0;`.
As a template argument it needs no parentheses: `std::vector<\(^^int)>`, `A<\(reflect_constant(3))>`.

Packs expand inside `\( )`, with commas or with a separator you choose (spec 1.3):

```cpp
template <class... T> consteval seq list() { return ^^{ f(\(^^T...)) }; }
static_assert(list<int, long>() == ^^{ f(\(^^int), \(^^long)) });
template <class... T> consteval seq plus() { return ^^{ \(^^T...; ^^{ + }) }; }
static_assert(plus<int, long>() == ^^{ \(^^int) + \(^^long) });
```

When code generates code that itself contains a literal, `\^(e)` fills in the literal one level out
(spec 1.3a):

```cpp
consteval seq make_maker(seq field) {
  return ^^{
    consteval seq getter(seq name) {
      return ^^{ int \(name)() { return \^(field); } };   // \(name): later; \^(field): now
    }
  };
}
```

### Tokens from text, with their origin

A generator that reads a file makes tokens with `tokenize`. Give the text's origin first, and errors
in the generated code point into that file:

```cpp
consteval {
  std::string name = "user";                        // read from schema.txt, say
  queue_injection(tokenize(text_origin{"schema.txt", 12, 5}, "struct ", name, " {\n  intt id;\n};"));
}
// error: unknown type name 'intt', at schema.txt:13:3, with a note at the tokenize call
```

Without it, positions are `<tokenize>:line:column`. A piece of `tokenize` may also be a reflection;
it becomes one token, as `\(r)` would.

### Names mean what they mean where the tokens land

A plain name in a sequence is only a token. It is looked up where the tokens are injected, and there
is no hygiene. To pin an entity, put its reflection in: `\(^^::x)` always means that `x` (spec 1.4).

### Building lists

`gtl::list_builder` joins pieces with a separator; `gtl::split_commas` takes macro arguments apart
(`#include <gtl/tokens>`):

```cpp
consteval seq joined(std::vector<std::string> names) {
  gtl::list_builder out(^^{ , });
  for (auto& n : names) out += ^^{ \(id(n)) };
  return out;
}
static_assert(joined({"a", "b", "c"}) == ^^{ a, b, c });
static_assert(gtl::split_commas(^^{ a, f(b, c), {d, e} }).size() == 3);   // brackets protect commas
```

`display_string_of(seq)` is text for people; its spacing is not specified. When the exact text
matters, use `source_text_of(seq)`: the source as written, for one unchanged stretch of source:

```cpp
static_assert(source_text_of(^^{ a  +  b }) == "a  +  b");
constexpr auto bad = source_text_of(^^{ a } + ^^{ b });   // error: an assembled sequence
```

For one token, `gtl::spelling_of(tok)` gives its spelling and `gtl::literal_value<T>(tok)` its value
([chapter 8](08-library.md)).

## Injection: `consteval { }` and `queue_injection`

A `consteval` block runs when the parser reaches it. `queue_injection(tokens)` records tokens. When the
block ends, they are put in its place, in order:

```cpp
consteval {
  queue_injection(^^{ constexpr int first = 1; });
  queue_injection(^^{ constexpr int second = first + 1; });
}
static_assert(second == 2);
```

Nothing exists until the block has finished, so a block cannot use what it injects itself.

A block works anywhere a declaration or a statement may stand: at namespace scope, in a class (the
tokens become members), and in a function body (statements):

```cpp
struct Point {
  consteval {
    for (std::string n : {"x", "y", "z"})
      queue_injection(^^{ double \(id(n)) = 0; });
  }
};

int g() {
  int r = 1;
  consteval { queue_injection(^^{ r = 7; }); }
  return r;                                         // 7
}
```

The tokens need not be complete on their own. `^^{ int fine }` followed by the `;` after the block
is `int fine;`. Helper functions may call `queue_injection` too, as long as they run inside a block.

Injected tokens are where the block is: `std::source_location` in them, and `source_location_of` of
what they declare, give the block's line.

### Into another namespace

`queue_injection(^^ns, tokens)` parses complete declarations in namespace `ns`, looked up from there:

```cpp
namespace gen { }
struct Host {
  consteval { queue_injection(^^gen, ^^{ struct Made { int v = 1; }; }); }
  gen::Made made;                                   // exists here
};
```

### Access in classes

Injected members get the access in effect where the block stands. An access specifier in the tokens
stays in effect after them. To change access and restore it:

```cpp
class K2 {
public:
  consteval {
    auto saved = current_access();
    queue_injection(^^{ private: int hidden = 0; \(access_specifier(saved)) });
  }
  int shown = 3;                                    // still public
};
```

### `(consteval { })`: a block in the middle of anything

In parentheses, a block may stand inside an expression or a declaration. It is replaced by its tokens:

```cpp
int x = 1 + (consteval { queue_injection(^^{ 2 * 3 }); });        // int x = 1 + 2 * 3;
(consteval { queue_injection(^^{ unsigned }); }) long y = 4;      // unsigned long y = 4;
int z = std::max((consteval { queue_injection(^^{ 1 }); }), 2);   // std::max(1, 2)
```

`(` followed by `consteval {` always opens the construct, so an argument needs its own parentheses:
`f((consteval { ... }))`.

This is also how code can be generated late. Put `(consteval { ... })` in a member function body, and
it runs when the body is parsed, after the class is complete (see [Recipes](09-recipes.md)).

### Would it compile? `is_well_formed`

`is_well_formed(tokens)` says whether injecting the tokens here would still be well-formed, up to their
last token. Nothing stays: names they declare do not exist afterwards.

```cpp
int counter = 0;
consteval bool is_constant(seq value) {
  return is_well_formed(^^{ constexpr auto probe_ = ( \(value) ); });
}
consteval {
  bool a = is_well_formed(^^{ int n = 1 });             // true: a ; may follow
  bool b = is_constant(^^{ 0x0004 });                    // true
  bool c = is_constant(^^{ counter });                   // false: a variable read at run time
}
```

`try_queue_injection({a, b, ...})` checks and queues a batch in one pass, and returns which items it
took. Neither may be called from a decorator or a hook.

### In templates

A plain block in a template runs for each instantiation, never at the definition, and may use the
template parameters by name:

```cpp
template <class T>
struct Box {
  consteval { queue_injection(^^{ T value{}; }); }
};
Box<int> b;                                         // b.value is an int
```

Names in the tokens are looked up as in any template: what was visible at the definition, plus
argument-dependent lookup. A member of a base that depends on `T` needs `this->`. The macro mode
([chapter 3](03-macros.md#macros-in-templates-two-modes)) decides what the code after a block sees:

```cpp
template <class T>
struct S {
  consteval { queue_injection(^^{ T k = 1; void g(); }); }
  int f()  { return this->k; }                      // OK in both modes
  int f2() { return k; }                            // default: error, k is not declared yet; option: OK
};
template <class T> void S<T>::g() { }               // default: error, S has no g; option: OK
```

| | Default | `-fexperimental-macro-support` |
|---|---|---|
| Code after a plain block | read at the definition, does not see what it injects: write `this->k` | sees it |
| Injected member defined outside the class | error | OK |
| `current_input()` in a plain block | at the end | sees what follows |
| `(consteval { })` in a template | runs once, at the definition; using `T` in it is an error | runs for each specialization in a body or member list |

In the default mode, a `(consteval { })` block can still act per specialization by injecting a plain
block:

```cpp
template <class T>
struct S2 {
  (consteval { queue_injection(^^{
     consteval { if (size_of(^^T) > 4) queue_injection(^^{ int big; }); }
  }); })
};
```

A block that injects into a namespace does so when its specialization is instantiated. Do not make
the program depend on that moment; use `on_substitution` ([chapter 4](04-decorators.md#templates))
when the code must exist before anyone looks.

### Rules worth knowing

- **Brackets.** Injected brackets pair only with injected brackets, so injection cannot end a function
  or class early (spec 2.5).
- No `import` or `module` declarations in injected tokens. `export` works in a module interface.
- Errors in injected code point at the token inside the literal, with a note at the block.
- A `std::meta::exception` that escapes a block is reported at its `where()`, which you may give:
  `throw std::meta::exception(u8"must be public", m, source_location_of(m))` reports at `m`.

## Reading the source after a block: `current_input`

A block or a macro can look at the tokens that follow it and skip them (spec 2.9):

```cpp
consteval seq peek_impl(seq, seq) {
  auto t = token_at(current_input());
  return t.is_empty() ? ^^{ "end" } : ^^{ "more" };
}
consteval peek!(...) = peek_impl;
```

`next_input`, `skip_group` and `tokens_between` walk forward; `queue_resume_at(p)` skips the tokens up
to `p` when the block's tokens are inserted. `gtl::take_block()` packages the common case
([chapter 3](03-macros.md#reading-what-follows-the-call)).

## Token reflections (`-ftoken-reflections`)

With `-ftoken-reflections`, existing code can be read back as tokens: `default_argument_of`,
`default_initializer_of`, `body_tokens_of(function_body_of(f))`, and `member_initializers_of`
(spec 1.6). `examples/mixin` uses them to copy and patch function bodies.

## Smaller additions

- **Block expressions.** `({ ... })` is an expression; an expression written last without `;` is its
  value. An `if` with `else`, or a `switch` with `default`, whose branches end in such a value has a
  value too: `int v = ({ if (c > 0) { c * 2 } else { 0 } });`. `return` may be used as an operand,
  like `throw`: `int q = c ? c : return 0;`.
- **`operator return void`.** `static T operator return void();` in `T` gives the value a function
  returning `T` has when it reaches its end or `return;`, and the value of an `if` without `else` of
  type `T`.
- **`static { ... }`** runs once: in a class at program start, in a class template once per
  instantiated specialization, at namespace scope once per translation unit, in a function on first
  pass ([chapter 4](04-decorators.md#code-at-program-start-static---and-at_runtime)).
- **Addresses of consteval functions** may be kept in `constexpr` variables and passed as template
  arguments: `constexpr auto b = plus1; static_assert(b(1) == 2);`.

See spec chapters 1, 2, 6, 6a and 16a-16d for the full rules.
