# 8. Library helpers

The API is in the headers: `<meta>` (`lib/clang/24/include/cxx/__meta/*.h`) and `<gtl/...>`
(`lib/clang/24/include/gtl/`). This page lists what you reach for most.

## `std::meta`, for writing code

| Helper | Use |
|---|---|
| `id(pieces...)` | one identifier from strings and integers: `id("get_", name)` |
| `str_lit(pieces...)` | one string literal token |
| `tokenize(pieces...)` | text lexed into tokens (not preprocessed) |
| `reflect_constant(v)` | a value as something `\( )` accepts |
| `list_builder(sep)` | `+=` pieces, get them joined by `sep` |
| `split_commas(seq [, {.angle_brackets = true}])` | macro arguments, split at top-level commas |
| `display_string_of(seq)`, `pretty_string_of(seq)` | text for messages and debugging |
| `source_text_of(seq)` | the source text exactly as written (one unchanged stretch only) |
| `error_at(tok, msg)`, `warning_at`, `note_at` | a diagnostic at a token of a macro argument or literal |
| `current_access()`, `access_specifier(k)` | read and restore access in a class body |
| `macro_receiver_is_arrow()` | in a macro: was it called with `->`? |
| `token_kind_of`, `identifier_of(token)`, `is_entity_token`, `entity_of` | inspect single tokens |

`error_at` is how a macro reports bad input at the user's token rather than inside the library.
Evaluation goes on after it, so the macro still returns valid tokens:

```cpp
using seq = std::meta::token_sequence;
@std::meta::macro
consteval seq one_arg(seq, seq args) {
  if (split_commas(args).size() != 1) {
    error_at(args, "one_arg! takes exactly one argument");
    return ^^{ 0 };                      // a placeholder, so parsing can continue
  }
  return args;
}
```

For errors at a declaration, throw `std::meta::exception` ([chapter 4](04-decorators.md#reporting-errors)).

## Compile-time data at run time

`std::define_static_string(r)` and `std::define_static_array(r)` turn a compile-time string or vector
into a static array usable at run time. They take a range; for a `const char*`, pass
`std::string_view(p)`.

## `gtl`

| Header | What |
|---|---|
| `<gtl/preprocessor>` | `gtl::import_macro(defs, "PP_NAME", "new_name", exported)`, see [chapter 6](06-modules-and-preprocessor.md#preprocessor-macros-through-a-module) |
| `<gtl/wire>` | `gtl::implement_wire<T>!()` / `!(qualified::name)`, `wire<T>` for a class you cannot change ([chapter 5](05-native-code.md)) |
| `<gtl/map>` | `gtl::map<K, V>`, a sorted map usable in consteval code (the standard `std::map` is not constexpr in these libraries) |
| `<gtl/hash_map>` | `gtl::hash_map<K, V>`, keeps insertion order; also `gtl::hash`, `gtl::hash_combine` |

```cpp
consteval int count_words() {
  gtl::hash_map<std::string, int> m;
  for (std::string w : {"a", "b", "a"}) ++m[w];
  return m["a"];                                 // 2
}
```

Ergonomics for library writers belong in `gtl`, as helpers, rather than in the language. When a
pattern keeps coming back, write a helper.
