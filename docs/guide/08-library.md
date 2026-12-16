# 8. Library helpers

The API is in the headers: `<meta>` (`lib/clang/24/include/cxx/__meta/*.h`) and `<gtl/...>`
(`lib/clang/24/include/gtl/`). This page lists what you reach for most.

## `std::meta`, for writing code

| Helper | Use |
|---|---|
| `id(pieces...)` | one identifier from strings and integers: `id("get_", name)` |
| `str_lit(pieces...)` | one string literal token |
| `tokenize([text_origin,] pieces...)` | text lexed into tokens (not preprocessed) |
| `reflect_constant(v)` | a value as something `\( )` accepts |
| `decl_of(r)` | the start of a declaration of the same kind as `r`, for `replace` |
| `display_string_of(seq)`, `source_text_of(seq)` | text for people; the source as written |
| `error_at(tok, msg)`, `warning_at`, `note_at`, `error_at(r, msg)` | a diagnostic at a token or declaration; evaluation goes on |
| `library_error(msg)` | throw at the user's call, not inside the library |
| `current_access()`, `access_specifier(k)` | read and restore access in a class body |
| `macro_receiver_is_arrow()` | in a macro: was it called with `->`? |
| `token_kind_of`, `identifier_of(token)`, `is_joint`, `spelling_of`, `literal_of`, `entity_of` | inspect single tokens |
| `current_input()`, `token_at`, `skip_group`, `queue_resume_at` | read and skip the source after a block or call |
| `is_well_formed(seq)`, `try_queue_injection(items)` | would these tokens compile here? |

Queries the fork adds for generators that walk declarations:

```cpp
typedef unsigned VkFlags;
struct Info { VkFlags usage; };
static_assert(declared_type_of(^^Info::usage) == ^^VkFlags);   // the alias as written
static_assert(type_of(^^Info::usage) == ^^unsigned);           // P2996: the type
namespace geo { consteval int sq(int x) { return x * x; } struct Pet { }; }
static_assert(is_immediate_function(^^geo::sq) && is_constexpr(^^geo::sq));
static_assert(linkage_name_of(^^geo::Pet) == "N3geo3PetE");     // MinGW (Itanium ABI); the same in every TU
```

`declared_return_type_of(f)` is the same for return types. `has_linkage_name` tells whether an entity
has one (not in an unnamed namespace). `hash_of(r)` hashes a reflection.

`error_at` is how a macro reports bad input at the user's token rather than inside the library.
Evaluation goes on after it, so the macro still returns valid tokens:

```cpp
using seq = std::meta::token_sequence;
@std::meta::macro
consteval seq one_arg(seq, seq args) {
  if (gtl::split_commas(args).size() != 1) {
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

gtl is ordinary library code on public `std::meta` functions. Each header is also a module of the same
name (`import gtl.tokens;`, `import gtl;` for all; CMake: link `gcpp::gtl`).

| Header | What |
|---|---|
| `<gtl/tokens>` | `list_builder`, `split_commas`, `split_top_level`, `find_top_level`, `token_cursor`, `take_block`, `spelling_of`, `literal_value<T>` |
| `<gtl/reflect>` | `fields_of`, `is_specialization_of`, `annotation_of<Tag>`, `decl_name` |
| `<gtl/text>` | `to_string`, `cat`: constexpr text (`std::to_string` and `std::format` are not) |
| `<gtl/macros>` | `import_c_macros`, see [chapter 6](06-modules-and-preprocessor.md#a-whole-c-header-gtlimport_c_macros) |
| `<gtl/preprocessor>` | `import_macro(defs, "PP_NAME", "new_name", exported)` |
| `<gtl/syntax>` | `IF!`, `ELIF!`, `ELSE!`, `conditional_compile!`, `declared!` |
| `<gtl/native>` | `@gtl::native_eval`, `@gtl::native_only`, `@gtl::target_only` ([chapter 5](05-native-code.md)) |
| `<gtl/wire>` | `gtl::implement_wire<T>!()` / `!(qualified::name)`, `wire<T>` for a class you cannot change |
| `<gtl/string>`, `<gtl/vector>` | `gtl::string`, `gtl::vector<T>`: fast containers for constant evaluation |
| `<gtl/map>`, `<gtl/hash_map>` | `gtl::map<K, V>` (sorted), `gtl::hash_map<K, V>` (insertion order), `gtl::hash`, `gtl::hash_combine` |

```cpp
#include <gtl/tokens>
#include <gtl/reflect>
#include <gtl/text>
#include <gtl/hash_map>

constexpr std::meta::token_sequence t = ^^{ f(a, b), [c, d], e => g };
static_assert(gtl::split_top_level(t, ",").size() == 3);          // f(a, b) | [c, d] | e => g
static_assert(gtl::find_top_level(t, "=>") == 14);                // = and >, written together
static_assert(gtl::literal_value<int>(^^{ 0x10 }[0]) == 16);

struct P { int x; private: double y; static int s; };
static_assert(gtl::fields_of(^^P).size() == 2);                   // non-static data members, any access
static_assert(gtl::is_specialization_of(^^const std::vector<int>&, ^^std::vector));
static_assert(gtl::cat("line ", 7, ": ", 2.5) == "line 7: 2.5");

consteval int count_words() {
  gtl::hash_map<std::string, int> m;
  for (std::string w : {"a", "b", "a"}) ++m[w];
  return m["a"];                                                  // 2
}
```

`gtl::token_cursor` walks tokens for a hand-written parser; `error_here` reports at the current token:

```cpp
consteval std::meta::token_sequence pair_impl(std::meta::token_sequence, std::meta::token_sequence args) {   // pair!(k => v)
  gtl::token_cursor c(args);
  auto k = c.until_top_level("=>");
  if (!c.expect("=>", "pair!: expected '=>'")) return ^^{ 0 };
  auto v = c.until_top_level(",");
  return ^^{ std::pair(\(k), \(v)) };
}
```

`gtl::fields_of` returns static storage, so it drives `template for` directly:
`template for (constexpr info m : gtl::fields_of(^^T))`.

`gtl::string` and `gtl::vector` have the interfaces of `std::string` and `std::vector` and are faster
faster in constant evaluation. They live only inside one evaluation: convert to `std::string`,
`std::string_view`, a token sequence, or `define_static_string` to keep a result.

Ergonomics for library writers belong in `gtl`, as helpers, rather than in the language. When a
pattern keeps coming back, write a helper.
