#pragma once
// println! written once with cppsyn (support/token_injection.hpp), the code of cppsyn/examples/println.cpp
// over metalib::token_source and metalib::code instead of std::meta::token_sequence. The same function is
//   - a consteval macro (compile time, default mode of the header):
//       consteval auto println(seq, seq args) -> seq { return bench::println_dual(args).tokens(); }
//   - a native function (TOKEN_INJECTION_RUNTIME before the include, built as a shared library):
//       METALIB_NATIVE_MACRO(println_native, bench::println_dual)    (println_cppsyn.cpp)

#include <token_injection.hpp>

#include <algorithm>
#include <string>
#include <vector>

namespace bench {
namespace mb = metalib;
namespace syn = cppsyn;

METALIB_EVAL bool ident_char(char c) {
  return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

METALIB_EVAL mb::code println_dual(mb::token_source args) {
  syn::parse_stream in(args, "println");
  if (in.empty()) in.expected("a format string");
  mb::code out;
  // The format string must be visible as text to rewrite {name}. Anything
  // else (a constexpr variable, an expression) is passed through unchanged.
  if (!in.peek<syn::lit_str>()) {
    out << "std::println(" << args << ")";
    return out;
  }
  std::string fmt = in.parse<syn::lit_str>().value();  // "a" "b" -> "ab"

  std::vector<syn::expr> positional;
  std::vector<syn::named_arg> named;
  while (in.consume(syn::punctuator::comma)) {
    if (in.peek<syn::named_arg>()) named.push_back(in.parse<syn::named_arg>());
    else positional.push_back(in.parse<syn::expr>());
  }
  if (!in.empty()) in.expected("`,`");

  // Give every field an explicit index; {name} fields become extra arguments.
  std::string res;
  std::size_t next_auto = 0;
  std::vector<std::string> names;  // distinct {name}, in order
  mb::code extra;                  // , value-of-name ...
  for (std::size_t i = 0; i < fmt.size(); ++i) {
    char c = fmt[i];
    if ((c == '{' || c == '}') && i + 1 < fmt.size() && fmt[i + 1] == c) {
      res += {c, c};
      ++i;  // {{ or }}
      continue;
    }
    if (c != '{') {
      res += c;
      continue;
    }
    std::size_t j = i + 1;
    while (j < fmt.size() && ident_char(fmt[j])) ++j;
    std::string name = fmt.substr(i + 1, j - i - 1);

    std::size_t index = 0;
    if (name.empty()) index = next_auto++;          // {} or {:spec}
    else if (name[0] >= '0' && name[0] <= '9')      // {0}
      for (char d : name) index = index * 10 + (d - '0');
    else {                                          // {name}
      std::size_t k = std::ranges::find(names, name) - names.begin();
      if (k == names.size()) {
        names.push_back(name);
        // A named argument wins; otherwise the variable from the caller's scope.
        auto a = std::ranges::find_if(named, [&](auto& n) { return n.name == name; });
        if (a != named.end()) extra << ",(" << a->value << ")";
        else extra << "," << syn::ident::from(name);
      }
      index = positional.size() + k;
    }
    res += '{' + std::to_string(index);
    i = j - 1;  // the rest (":spec}") is copied as is
  }

  out << "std::println(" << syn::lit_str::from_value(res);
  for (auto& p : positional) out << "," << p;
  out << extra << ")";
  return out;
}
}  // namespace bench
