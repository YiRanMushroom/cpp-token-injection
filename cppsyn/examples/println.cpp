// Rust-style println! as a raw-token macro, written with cppsyn.
//
//   println!("{a:>8} {b} {}", x)        ->  std::println("{1:>8} {2} {0}", x, a, b)
//   println!("{s} {n}", s = f(), n = 3) ->  named arguments, like Rust
//   println!(fmt_constant, x)           ->  not a literal: passed to std::println as is
//
// Build: compile ../cppsyn.cppm with -fmodules first, then this file with
// -fmodules (see ../README.md).

#include <algorithm>
#include <meta>
#include <print>
#include <string>
#include <vector>
import cppsyn;

using seq = std::meta::token_sequence;
namespace syn = cppsyn;

consteval bool ident_char(char c) {
  return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

@std::meta::macro
consteval auto println(seq, seq args) -> seq {
  syn::parse_stream in(args, ^^println);
  if (in.empty()) in.expected("a format string");
  // The format string must be visible as text to rewrite {name}. Anything
  // else (a constexpr variable, an expression) is passed through unchanged.
  if (!in.peek<syn::lit_str>()) return ^^{ std::println(\(args)) };
  std::string fmt = in.parse<syn::lit_str>().value();     // "a" "b" -> "ab"

  std::vector<syn::expr> positional;
  std::vector<syn::named_arg> named;
  while (in.consume(syn::punctuator::comma)) {
    if (in.peek<syn::named_arg>()) named.push_back(in.parse<syn::named_arg>());
    else positional.push_back(in.parse<syn::expr>());
  }
  if (!in.empty()) in.expected("`,`");

  // Give every field an explicit index; {name} fields become extra arguments.
  std::string out;
  std::size_t next_auto = 0;
  std::vector<std::string> names;                 // distinct {name}, in order
  seq extra;                                      // , value-of-name ...
  for (std::size_t i = 0; i < fmt.size(); ++i) {
    char c = fmt[i];
    if ((c == '{' || c == '}') && i + 1 < fmt.size() && fmt[i + 1] == c) {
      out += {c, c}; ++i;                         // {{ or }}
      continue;
    }
    if (c != '{') { out += c; continue; }
    std::size_t j = i + 1;
    while (j < fmt.size() && ident_char(fmt[j])) ++j;
    std::string name = fmt.substr(i + 1, j - i - 1);

    std::size_t index = 0;
    if (name.empty()) index = next_auto++;                         // {} or {:spec}
    else if (name[0] >= '0' && name[0] <= '9')                     // {0}
      for (char d : name) index = index * 10 + (d - '0');
    else {                                                         // {name}
      std::size_t k = std::ranges::find(names, name) - names.begin();
      if (k == names.size()) {
        names.push_back(name);
        // A named argument wins; otherwise the variable from the caller's scope.
        auto a = std::ranges::find_if(named, [&](auto& n) { return n.name == name; });
        extra += a != named.end() ? ^^{ , (\(a->value)) } : ^^{ , \(syn::ident::from(name)) };
      }
      index = positional.size() + k;
    }
    out += '{' + std::to_string(index);
    i = j - 1;                                    // the rest (":spec}") is copied as is
  }

  seq call = syn::lit_str::from_value(out);
  for (auto& p : positional) call += ^^{ , \(p) };
  return ^^{ std::println(\(call) \(extra)) };
}

#define GREETING "hello, {who}"
constexpr const char* plain_fmt = "{} and {}";

int f() { return 10; }

int main() {
  int a = 42;
  double b = 3.14159;
  std::string name = "token";
  println!("[{a:>8}] [{b:.2f}] [{name}] [{{literal}}] [{}] [{a}]", 7);
  println!("{0} + {0} = {1}", 2, 4);
  println!("{x} {y:>4} {a}", x = a + 1, y = f());      // named arguments
  println!("two " "literals: {a}");                    // adjacent literals
  println!(GREETING, who = name);                      // a preprocessor macro
  println!(plain_fmt, 1, 2);                           // not a literal: passed through
}
