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
- `token_sequence` is consteval-only, like `info`. Keep it in `consteval` functions, `constexpr`
  variables, and `consteval { }` blocks.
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

### Names mean what they mean where the tokens land

A plain name in a sequence is only a token. It is looked up where the tokens are injected, and there
is no hygiene. To pin an entity, put its reflection in: `\(^^::x)` always means that `x` (spec 1.4).

### Building lists

`list_builder` joins pieces with a separator; `split_commas` takes macro arguments apart:

```cpp
consteval seq joined(std::vector<std::string> names) {
  list_builder out(^^{ , });
  for (auto& n : names) out += ^^{ \(id(n)) };
  return out;
}
static_assert(joined({"a", "b", "c"}) == ^^{ a, b, c });
static_assert(split_commas(^^{ a, f(b, c), {d, e} }).size() == 3);   // brackets protect commas
```

`display_string_of(seq)` is text for people and may respell literals. When the spelling matters,
use `source_text_of(seq)`: the source exactly as written, for one unchanged stretch of source:

```cpp
static_assert(display_string_of(^^{ 3.50 }) == "3.5e+0" && display_string_of(^^{ 0x1F }) == "31");
static_assert(source_text_of(^^{ 3.50 }) == "3.50");
```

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

### In templates

A block in a template runs at each instantiation, never at the definition. Template parameters may be
used by name (`^^{ T value{}; }`). Names in the tokens are looked up as in any template: what was
visible at the definition, plus argument-dependent lookup (spec 2.4).

### `(consteval { })`: a block in the middle of anything

In parentheses, a block may stand inside an expression or a declaration. It is replaced by its tokens:

```cpp
int x = 1 + (consteval { queue_injection(^^{ 2 * 3 }); });        // int x = 1 + 2 * 3;
(consteval { queue_injection(^^{ unsigned }); }) long y = 4;      // unsigned long y = 4;
```

This is also how code can be generated late. Put `(consteval { ... })` in a member function body, and
it runs when the body is parsed, after the class is complete (see [Recipes](09-recipes.md)).

### Rules worth knowing

- **Brackets.** Injected brackets pair only with injected brackets, so injection cannot end a function
  or class early (spec 2.5).
- No `import` or `module` declarations in injected tokens. `export` works in a module interface.
- Errors in injected code point at the token inside the literal, with a note at the block.

## Token reflections (`-ftoken-reflections`)

With `-ftoken-reflections`, existing code can be read back as tokens: `default_argument_of`,
`default_initializer_of`, `body_tokens_of(function_body_of(f))`, and `member_initializers_of`
(spec 1.6). `examples/mixin` uses them to copy and patch function bodies.

See spec chapters 1 and 2 for the full rules.
