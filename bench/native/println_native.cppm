// println! as a native function: the same transformation as examples/println.cpp, compiled as ordinary
// code in a native module (spec 4.1, 4.3) and run by the compiler. It reads the tokens with the
// std::meta::native queries (4.4) and returns the tokens of the std::println call.
//
//   println!("{a:>8} {b} {}", x)        ->  std::println("{1:>8} {2} {0}", x, a, b)
//   println!("{s} {n}", s = f(), n = 3) ->  named arguments
//   println!(fmt_constant, x)           ->  not a literal: passed to std::println as is
//
// Built by bench/run.py (native/native.json): --precompile to println_native.pcm, -c to an object, -shared to
// println_native.so; a program uses it with -fnative-module-file=native/println_native.pcm
// -fnative-macro-lib=native/println_native.so.

module;
#include <meta>
#include <string>
#include <string_view>
#include <vector>
export module println_native;

using namespace std::meta::native;

namespace {

bool ident_char(char c) {
  return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

struct tok {
  token t;
  token_kind kind;
  std::string spelling;
};

using range = std::pair<std::size_t, std::size_t>;  // [first, last) into the token vector

}  // namespace

export namespace bench {
// The program declares it with @native_consteval and calls it from the println! macro.
@std::meta::native_consteval_implementation token_sequence println_native(token_sequence in) {
  std::size_t n = in.size();
  std::vector<tok> ts;
  ts.reserve(n);
  for (std::size_t i = 0; i < n; ++i) {
    token t = in[i];
    ts.push_back({t, token_kind_of(t), spelling_of(t)});
  }
  auto is_punct = [&](std::size_t i, std::string_view p) {
    return ts[i].kind == token_kind::punctuator && ts[i].spelling == p;
  };

  // Split at the commas outside (), [] and {} (what gtl::split_commas does).
  std::vector<range> parts;
  int depth = 0;
  std::size_t start = 0;
  for (std::size_t i = 0; i < n; ++i) {
    if (ts[i].kind != token_kind::punctuator) continue;
    std::string_view p = ts[i].spelling;
    if (p == "(" || p == "[" || p == "{") ++depth;
    else if (p == ")" || p == "]" || p == "}") --depth;
    else if (p == "," && depth == 0) {
      parts.push_back({start, i});
      start = i + 1;
    }
  }
  if (n != 0) parts.push_back({start, n});
  if (parts.empty()) throw exception("println!: expected a format string");

  // The format string: adjacent narrow string literals, escapes kept as written.
  std::string in_fmt;
  bool literal = parts[0].first < parts[0].second;
  for (std::size_t i = parts[0].first; literal && i < parts[0].second; ++i) {
    std::string_view s = ts[i].spelling;
    if (ts[i].kind != token_kind::literal || s.size() < 2 || s.front() != '"' || s.back() != '"')
      literal = false;
    else
      in_fmt.append(s.substr(1, s.size() - 2));
  }
  token_sequence out;
  if (!literal) {
    out += tokenize("std::println(");
    out += in;
    out += tokenize(")");
    return out;
  }

  // `name = expr` is a named argument, anything else positional.
  std::vector<range> positional;
  std::vector<std::string_view> arg_names;
  std::vector<range> arg_values;
  for (std::size_t k = 1; k < parts.size(); ++k) {
    auto [b, e] = parts[k];
    if (e - b >= 3 && ts[b].kind == token_kind::identifier && is_punct(b + 1, "=")) {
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
  out += tokenize("std::println(\"" + fmt + "\"");
  for (range p : positional) {
    out += tokenize(",");
    append(p);
  }
  for (const std::string &name : names) {
    std::size_t a = 0;
    while (a < arg_names.size() && arg_names[a] != name) ++a;
    if (a < arg_names.size()) {  // a named argument wins
      out += tokenize(",(");
      append(arg_values[a]);
      out += tokenize(")");
    } else  // otherwise the variable of the caller's scope
      out += tokenize("," + name);
  }
  out += tokenize(")");
  return out;
  }
}  // namespace bench
