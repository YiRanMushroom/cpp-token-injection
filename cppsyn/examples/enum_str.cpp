// enum_str!: an enum with a to_string function, parsed with cppsyn.
//
//   enum_str!{ Color : unsigned char { red = 1, green "grass \"green\"", blue = 0x10 } };
//
// becomes
//
//   enum class Color : unsigned char { red = 1, green = 2, blue = 16 };
//   constexpr std::string_view to_string(Color v) {
//     switch (v) { case Color::red: return "red"; case Color::green: return ...; ... }
//     return "?";
//   }
//
// Each enumerator is `name [= integer] [string literal]`; the string is the
// text to_string returns (default: the name).  A user-defined node type
// (`enumerator`) plugs into parse_stream like the library's own.
//
// Also str_info!("...") shows lit_str's spelling, value and from_value.

#include <cstdio>
#include <meta>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
import cppsyn;

using seq = std::meta::token_sequence;
namespace syn = cppsyn;

struct enumerator {
  syn::ident name;
  std::optional<syn::lit_int> value;
  std::optional<syn::lit_str> text;

  static consteval enumerator parse(syn::parse_stream& s) {
    enumerator e;
    e.name = s.parse<syn::ident>();
    if (s.consume(syn::punctuator::equal)) e.value = s.parse<syn::lit_int>();
    e.text = s.parse_if<syn::lit_str>();
    return e;
  }
};

@std::meta::macro
consteval auto enum_str(seq, seq args) -> seq {
  syn::parse_stream in(args, ^^enum_str);
  auto name = in.parse<syn::ident>();
  seq base;                                       // `: type`, kept as written
  if (in.peek<syn::tok<syn::punctuator::colon>>())
    while (!in.peek<syn::group>()) base += in.advance();
  auto body = in.parse<syn::group>();
  if (body.delim != syn::delimiter::brace) in.error("expected `{ enumerators }`");
  if (!in.empty()) in.expected("end of input");

  auto items = body.stream(^^enum_str).parse_terminated<enumerator>(syn::punctuator::comma);

  seq enumerators, cases;
  unsigned long long next = 0;
  for (auto& e : items) {
    if (e.value) next = e.value->value();
    auto text = e.text ? *e.text : syn::lit_str::from_value(e.name.name);
    enumerators += ^^{ \(e.name) = \(syn::lit_int::from_value(next)), };
    cases += ^^{ case \(name)::\(e.name): return \(text); };
    ++next;
  }
  return ^^{
    enum class \(name) \(base) { \(enumerators) };
    constexpr std::string_view to_string(\(name) v) {
      switch (v) { \(cases) }
      return "?";
    }
  };
}

// str_info!("lit" ...) -> prints the spelling, the decoded value and a
// literal rebuilt from the value.
@std::meta::macro
consteval auto str_info(seq, seq args) -> seq {
  auto s = syn::parse<syn::lit_str>(args, ^^str_info);
  std::string v = s.value();
  return ^^{
    std::printf("spelling %s | %zu bytes | value [%s] | rebuilt %s\n",
                \(syn::lit_str::from_value(s.spelling())), \(std::meta::reflect_constant(v.size())),
                \(s), \(std::meta::str_lit(std::meta::display_string_of(syn::lit_str::from_value(v).tokens))))
  };
}

enum_str!{ Color : unsigned char { red = 1, green "grass \"green\"", blue = 0x10 } };
enum_str!{ Answer { no, yes, maybe = 0b101, } };

int main() {
  for (Color c : {Color::red, Color::green, Color::blue})
    std::printf("%d %s\n", int(c), to_string(c).data());
  for (Answer a : {Answer::no, Answer::yes, Answer::maybe})
    std::printf("%d %s\n", int(a), to_string(a).data());
  static_assert(sizeof(Color) == 1);

  str_info!("tab\there" " \x41\102é" R"x(raw\n)x");
}
