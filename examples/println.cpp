#include <meta>
#include <print>
#include <string>
#include <string_view>
#include <vector>

using seq = std::meta::token_sequence;

consteval bool ident_char(char c) {
  return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

// println!("{a:>8} {b} {}", x)   ->   std::println("{1:>8} {2} {0}", x, a, b)
//
// {name} / {name:spec}  : the variable `name` from the caller's scope (like Rust)
// {} / {:spec}          : the next positional argument after the string
// {0} / {0:spec}        : positional argument 0
// {{ and }}             : literal braces
consteval auto println(seq, seq args) -> seq {
  auto parts = std::meta::split_commas(args);
  if (parts.empty() || parts[0].size() != 1
      || std::meta::token_kind_of(parts[0][0]) != std::meta::token_kind::literal)
    throw std::meta::exception("println!: the first argument must be a string literal", ^^println);

  // The literal exactly as written, quotes and escapes included.
  std::string lit(std::meta::display_string_of(parts[0][0]));
  if (lit.size() < 2 || lit.front() != '"' || lit.back() != '"')
    throw std::meta::exception("println!: expected a narrow string literal", ^^println);
  std::string in = lit.substr(1, lit.size() - 2), out;

  std::size_t positional = parts.size() - 1;   // arguments after the string
  std::size_t next_auto = 0;                   // for {} without a name
  std::vector<std::string> names;              // distinct {name} in order of appearance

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
    }
    else {                                     // {name}
      std::size_t k = 0;
      while (k < names.size() && names[k] != name) ++k;
      if (k == names.size()) names.push_back(name);
      index = positional + k;
    }
    out += '{';
    out += std::to_string(index);              // every field gets an explicit index
    i = j - 1;                                 // the rest (":spec}") is copied as is
  }

  seq call_args = ^^{ };
  for (std::size_t k = 1; k < parts.size(); ++k)
    call_args += ^^{ , \(parts[k]) };
  for (auto& n : names)
    call_args += ^^{ , \(std::meta::id(std::string_view(n))) };

  seq fmt = std::meta::tokenize("\"" + out + "\"");
  return ^^{ std::println(\(fmt) \(call_args)) };
}

int main() {
  int a = 42;
  double b = 3.14159;
  std::string name = "token";
  println!("[{a:>8}] [{b:.2}] [{name}] [{{literal}}] [{}] [{a}]", 7);
  println!("{0} + {0} = {1}", 2, 4);
  println!("plain text");
}
