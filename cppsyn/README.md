# cppsyn

> **Two versions.** `cppsyn.cppm` (this README) is the original compile-time module. `cppsyn.hpp` is the dual
> header that is part of the support library [`support/token_injection.hpp`](../support/README.md): the same
> parsers over `metalib::token_source` (a type-erased token provider), at compile time on
> `std::meta::token_sequence` and at run time on `gtl::native` token sequences (native functions) or text lexed by
> metalib (unit tests); nodes are written to `metalib::code`, and parse errors are reported at the offending
> token with `metalib::error_at` before they are thrown. Its stream takes the macro's name as a string
> (`parse_stream(args, "constant")`; a reflection works too at compile time).

A small parsing library for the token-sequence macros of this project's
C++ dialect, modelled on Rust's [`syn`](https://docs.rs/syn). A raw-token
macro receives its arguments as one unparsed `std::meta::token_sequence`;
cppsyn turns that into typed nodes (identifiers, literals, arguments,
bracketed groups) with useful error messages, and every node converts back
to tokens, so it can be interpolated into `^^{ ... }` directly.

Everything is `consteval`; it runs inside macros. It is library code only:
no compiler changes.

## Example

```cpp
#include <meta>
import cppsyn;
namespace syn = cppsyn;

// constant!(name, 42)  ->  constexpr auto name = 42;
consteval auto constant(std::meta::token_sequence, std::meta::token_sequence args)
    -> std::meta::token_sequence {
  syn::parse_stream in(args, ^^constant);       // errors start with "constant!: "
  auto name = in.parse<syn::ident>();
  in.parse<syn::tok<syn::punctuator::comma>>();
  auto value = in.parse<syn::expr>();
  if (!in.empty()) in.expected("end of input");
  return ^^{ constexpr auto \(name) = \(value); };
}

constant!(answer, 6 * 7);
constant!(1, 2);   // error: 'constant!: expected identifier, found `1`'
```

A node type of your own plugs in by providing `static T parse(parse_stream&)`
(and optionally `static bool peek(const parse_stream&)`):

```cpp
struct enumerator {                    // name [= integer]
  syn::ident name;
  std::optional<syn::lit_int> value;
  static consteval enumerator parse(syn::parse_stream& s) {
    enumerator e;
    e.name = s.parse<syn::ident>();
    if (s.consume(syn::punctuator::equal)) e.value = s.parse<syn::lit_int>();
    return e;
  }
};
// ... body.stream(^^m).parse_terminated<enumerator>(syn::punctuator::comma)
```

See `examples/println.cpp` (Rust-style `println!` with named fields and
named arguments) and `examples/enum_str.cpp` (an enum plus `to_string`
from `enum_str!{ Color : unsigned char { red = 1, green "text", blue } }`).

## Building

With an uninstalled compiler, `CXX` stands for the usual
`xg++ -B... -nostdinc++ -I... -std=c++26 -freflection -ftoken-injection -fproc-macro`.

```sh
$CXX -fmodules -fmacro-lookup=lexical -c -x c++ cppsyn.cppm -o cppsyn.o
$CXX -fmodules examples/println.cpp cppsyn.o -o println
```

`-fmacro-lookup=lexical` is needed when compiling the module, not its
importers (see Restrictions).

## API (namespace `cppsyn`)

### `parse_stream`

A cursor over a `token_sequence`.

| member | |
|---|---|
| `parse_stream(token_sequence ts, std::meta::info from = ...)` | `from` is the macro (`^^println`); messages start with `println!: ` and the exception carries it |
| `empty()`, `remaining()`, `position()` | |
| `peek_token(n = 0)` | the n-th token ahead (throws at the end) |
| `peek<T>()` | `T::peek(*this)`: whether a `T` comes next, consuming nothing |
| `peek_punct(p, n = 0)` | whether the n-th token ahead is punctuator `p` |
| `parse<T>()` | `T::parse(*this)`; throws `std::meta::exception` on mismatch |
| `parse_if<T>()` | `std::optional<T>`: parses only if `peek<T>()` |
| `parse_terminated<T>(sep = comma)` | `T (sep T)* sep?` to the end of the stream, as `std::vector<T>` |
| `expect(p)` / `consume(p)` | take punctuator `p` or throw / take it if present (`bool`) |
| `advance()` / `take(n)` | take one token / n tokens |
| `rest()` | the unconsumed tokens |
| `fork()` / `advance_to(fork)` | speculative parsing |
| `error(msg)` / `expected(what)` | throw `"name!: msg"` / `"name!: expected WHAT, found `tok`"` |

Free functions: `parse<T>(ts, from)` (the whole sequence as one `T`, error on
leftovers), `join(range, sep = comma)` (the nodes' tokens with separators),
`punct_tokens(p)`, `is_punct(token, p)`.

### Node types

Every node has `static parse(parse_stream&)`, `static peek(const parse_stream&)`,
`to_tokens()`, and converts implicitly to `token_sequence` (so `\(node)`
works in `^^{ ... }`; no separate `quote!` is needed).

| type | matches | members |
|---|---|---|
| `ident` | an identifier (not a keyword) | `name`, `tokens`; `ident::from("x")` makes a new one; `== "x"` |
| `keyword` | a keyword | `name`, `tokens` |
| `punct` | any punctuator | `kind` (`std::meta::punctuator`) |
| `tok<P>` | the punctuator `P`, like syn's `Token![=]` | |
| `lit_str` | one string literal or several adjacent ones (`"a" "b"`) | `pieces` (spellings as written), `spelling()`, `value()` (escapes decoded: `\n \t \\ \" \' \? \a \b \f \r \v`, octal, `\x`, `\o{}`, `\x{}`, `\u`, `\U`, raw strings; pieces concatenated), `tokens`; `from_value(v)` (via `str_lit`), `from_spelling(text)` (via `tokenize`) |
| `lit_int` | an integer literal | `spelling`, `value()` (hex, octal, binary, `'` separators, suffixes ignored), `tokens`; `from_value(n)` |
| `expr` | a non-empty, bracket-balanced run of tokens up to a top-level comma: a macro argument | `tokens` |
| `named_arg` | `name = expr` (an identifier followed by `=`; `==` is a different token) | `name`, `value` |
| `group` | `( ... )`, `[ ... ]` or `{ ... }` | `delim` (`delimiter::paren/bracket/brace`), `contents`, `stream(from)` |

Also re-exported: `token_sequence`, `token`, `token_kind`, `punctuator`.

## Restrictions

- `expr` does not parse C++; `<` is not a bracket, so `f<a, b>(x)` is two
  arguments (the same as `std::meta::split_commas` without
  `angle_brackets`).
- `lit_str::value()` returns bytes; for `u`/`U`/`L` literals it gives the
  UTF-8 text, and `from_value` always makes an ordinary literal.
  User-defined string literals (`"x"sv`) are not `lit_str`.
- Module restrictions of the current compiler (both are compiler
  limitations, worked around inside `cppsyn.cppm`):
  - A `TOKEN_SEQ` constant cannot be written into a CMI ("sorry,
    unimplemented: token sequences in modules"). So the module contains no
    `^^{ ... }` literal and never default-constructs a `token_sequence` (or a
    node holding one) into a local variable, whose constant initializer the
    compiler folds. Importers are not affected.
  - With `-fproc-macro`, the parser puts "operator marks" into template
    bodies that index a table private to the translation unit; they are
    streamed into the CMI, and instantiating such a template in an importer
    crashes the compiler. `-fmacro-lookup=lexical` makes no marks, hence the
    flag for the module.
