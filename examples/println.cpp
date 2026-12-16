// Rust-style println! as a raw-token macro.
//
//   println!("{a:>8} {b} {}", x)        ->  std::println("{1:>8} {2} {0}", x, a, b)
//   println!("{s} {n}", s = f(), n = 3) ->  named arguments, like Rust
//   println!(fmt_constant, x)           ->  not a literal: passed to std::println as is
//
// Compile: clang++ -std=c++26 -freflection -ftoken-injection println.cpp

#include <gtl/text>
#include <gtl/tokens>
#include <meta>
#include <print>
#include <string>
#include <string_view>
#include <vector>

using seq = std::meta::token_sequence;

consteval bool ident_char(char c) {
  return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

consteval bool is_punct(std::meta::token t, std::meta::punctuator p) {
  return std::meta::token_kind_of(t) == std::meta::token_kind::punctuator
         && std::meta::punctuator_of(t) == p;
}

// The contents of a sequence of adjacent narrow string literals ("a" "b"),
// escapes kept as written; false if the sequence is anything else.
consteval bool literal_text(seq s, std::string& text) {
  if (s.empty()) return false;
  for (auto t : s) {
    if (std::meta::token_kind_of(t) != std::meta::token_kind::literal) return false;
    std::string lit(std::meta::display_string_of(t));
    if (lit.size() < 2 || lit.front() != '"' || lit.back() != '"') return false;
    text += lit.substr(1, lit.size() - 2);
  }
  return true;
}

consteval auto println(seq, seq args) -> seq {
  auto parts = gtl::split_commas(args);
  if (parts.empty())
    throw std::meta::exception("println!: expected a format string", ^^println);

  // The format string must be visible as text to rewrite {name}. Anything
  // else (a constexpr variable, an expression) is passed through unchanged,
  // so only positional fields work there.
  std::string in;
  if (!literal_text(parts[0], in))
    return ^^{ std::println(\(args)) };

  // Arguments after the string: `name = expr` is a named argument, anything
  // else is positional.
  std::vector<seq> positional;
  std::vector<std::string> arg_names;
  std::vector<seq> arg_values;
  for (std::size_t k = 1; k < parts.size(); ++k) {
    seq p = parts[k];
    if (p.size() >= 3
        && std::meta::token_kind_of(p[0]) == std::meta::token_kind::identifier
        && is_punct(p[1], std::meta::punctuator::equal)) {
      arg_names.push_back(std::string(std::meta::display_string_of(p[0])));
      arg_values.push_back(p.subseq(2));
    } else
      positional.push_back(p);
  }

  std::string out;
  std::size_t next_auto = 0;                   // for {} without a name
  std::vector<std::string> names;              // distinct {name} in order of appearance
  std::vector<seq> name_exprs;                 // what each {name} refers to

  for (std::size_t i = 0; i < in.size(); ++i) {
    char c = in[i];
    if ((c == '{' || c == '}') && i + 1 < in.size() && in[i + 1] == c) {
      out += c; out += c; ++i;                 // {{ or }}
      continue;
    }
    if (c != '{') { out += c; continue; }

    std::size_t j = i + 1;
    std::string name;
    while (j < in.size() && ident_char(in[j])) name += in[j++];

    std::size_t index;
    if (name.empty())
      index = next_auto++;                     // {} or {:spec}
    else if (name[0] >= '0' && name[0] <= '9') {
      index = 0;                               // {0}
      for (char d : name) index = index * 10 + (d - '0');
    } else {                                   // {name}
      std::size_t k = 0;
      while (k < names.size() && names[k] != name) ++k;
      if (k == names.size()) {
        names.push_back(name);
        // A named argument wins; otherwise the variable from the caller's scope.
        std::size_t a = 0;
        while (a < arg_names.size() && arg_names[a] != name) ++a;
        if (a < arg_names.size())
          name_exprs.push_back(^^{ (\(arg_values[a])) });
        else
          name_exprs.push_back(^^{ \(std::meta::id(std::string_view(name))) });
      }
      index = positional.size() + k;
    }
    out += '{';
    out += gtl::to_string(index);              // every field gets an explicit index
    i = j - 1;                                 // the rest (":spec}") is copied as is
  }

  seq call_args = ^^{ };
  for (auto& p : positional) call_args += ^^{ , \(p) };
  for (auto& e : name_exprs) call_args += ^^{ , \(e) };

  seq fmt = std::meta::tokenize("\"" + out + "\"");
  return ^^{ std::println(\(fmt) \(call_args)) };
}
consteval println!(...) = println;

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
