// println! as a native function, plain C++ over the C++ layer of the structured interface
// (token_injection_native.hpp): the same transformation as examples/println.cpp, run by the compiler
// as ordinary compiled code.
//
//   println!("{a:>8} {b} {}", x)        ->  std::println("{1:>8} {2} {0}", x, a, b)
//   println!("{s} {n}", s = f(), n = 3) ->  named arguments
//   println!(fmt_constant, x)           ->  not a literal: passed to std::println as is
//
// Program side (any TU compiled with -fnative-macro-lib=<this library>):
//   extern "C" tin_result println_native(const tin_api *, tin_seq, tin_seq *);
//   consteval auto println(seq, seq args) -> seq { return std::meta::native_call(^^println_native, args); }
//
// Build: g++ -std=c++17 -O2 -shared -fPIC -I<dir of token_injection_native.hpp> println_plain.cpp -o println_plain.so

#include "token_injection_native.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace {

bool ident_char(char c) {
  return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

struct tok {
  gtl::native::token t;
  gtl::native::token_kind kind;
  std::string_view spelling;  // empty for a bound element
};

using range = std::pair<std::size_t, std::size_t>;  // [first, last) into the token vector

}  // namespace

extern "C" tin_result println_native(const tin_api *api, tin_seq args, tin_seq *result) {
  return gtl::native::run(api, args, result, [](gtl::native::token_sequence in) {
    std::size_t n = in.size();
    std::vector<tok> ts;
    ts.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
      gtl::native::token t = in[i];
      ts.push_back({t, t.kind(), t.spelling().value_or(std::string_view())});
    }
    auto is_punct = [&](std::size_t i, std::string_view p) {
      return ts[i].kind == gtl::native::token_kind::punctuator && ts[i].spelling == p;
    };

    // Split at the commas outside (), [] and {} (what std::meta::split_commas does).
    std::vector<range> parts;
    int depth = 0;
    std::size_t start = 0;
    for (std::size_t i = 0; i < n; ++i) {
      if (ts[i].kind != gtl::native::token_kind::punctuator) continue;
      std::string_view p = ts[i].spelling;
      if (p == "(" || p == "[" || p == "{") ++depth;
      else if (p == ")" || p == "]" || p == "}") --depth;
      else if (p == "," && depth == 0) {
        parts.push_back({start, i});
        start = i + 1;
      }
    }
    if (n != 0) parts.push_back({start, n});
    if (parts.empty()) throw gtl::native::exception("println!: expected a format string");

    // The format string: adjacent narrow string literals, escapes kept as written.
    std::string in_fmt;
    bool literal = parts[0].first < parts[0].second;
    for (std::size_t i = parts[0].first; literal && i < parts[0].second; ++i) {
      std::string_view s = ts[i].spelling;
      if (ts[i].kind != gtl::native::token_kind::literal || s.size() < 2 || s.front() != '"' || s.back() != '"')
        literal = false;
      else
        in_fmt.append(s.substr(1, s.size() - 2));
    }
    gtl::native::token_sequence out;
    if (!literal) {
      out += "std::println(";
      out += in;
      out += ")";
      return out;
    }

    // `name = expr` is a named argument, anything else positional.
    std::vector<range> positional;
    std::vector<std::string_view> arg_names;
    std::vector<range> arg_values;
    for (std::size_t k = 1; k < parts.size(); ++k) {
      auto [b, e] = parts[k];
      if (e - b >= 3 && ts[b].kind == gtl::native::token_kind::identifier && is_punct(b + 1, "=")) {
        arg_names.push_back(ts[b].spelling);
        arg_values.push_back({b + 2, e});
      } else
        positional.push_back(parts[k]);
    }

    std::string fmt;
    fmt.reserve(in_fmt.size() + 16);
    std::size_t next_auto = 0;
    std::vector<std::string> names;  // distinct {name} in order of appearance
    for (std::size_t i = 0; i < in_fmt.size(); ++i) {
      char c = in_fmt[i];
      if ((c == '{' || c == '}') && i + 1 < in_fmt.size() && in_fmt[i + 1] == c) {
        fmt += c;
        fmt += c;
        ++i;
        continue;
      }
      if (c != '{') {
        fmt += c;
        continue;
      }
      std::size_t j = i + 1;
      while (j < in_fmt.size() && ident_char(in_fmt[j])) ++j;
      std::string_view name(in_fmt.data() + i + 1, j - i - 1);
      std::size_t index = 0;
      if (name.empty())
        index = next_auto++;
      else if (name[0] >= '0' && name[0] <= '9')
        for (char d : name) index = index * 10 + (d - '0');
      else {
        std::size_t k = 0;
        while (k < names.size() && names[k] != name) ++k;
        if (k == names.size()) names.emplace_back(name);
        index = positional.size() + k;
      }
      fmt += '{';
      fmt += std::to_string(index);
      i = j - 1;  // the rest (":spec}") is copied as is
    }

    auto append = [&](range r) {
      for (std::size_t i = r.first; i < r.second; ++i) out += ts[i].t;
    };
    out += "std::println(\"" + fmt + "\"";
    for (range p : positional) {
      out += ",";
      append(p);
    }
    for (const std::string &name : names) {
      std::size_t a = 0;
      while (a < arg_names.size() && arg_names[a] != name) ++a;
      if (a < arg_names.size()) {  // a named argument wins
        out += ",(";
        append(arg_values[a]);
        out += ")";
      } else  // otherwise the variable of the caller's scope
        out += "," + name;
    }
    out += ")";
    return out;
  });
}
