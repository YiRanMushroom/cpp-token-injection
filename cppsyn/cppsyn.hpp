// cppsyn: parsing helpers for token-sequence macros, modelled on Rust's syn. The dual header version: the same
// parsers run at compile time (consteval macros, over std::meta::token_sequence) and at run time (native
// functions, over gtl::native token sequences; unit tests, over text lexed by metalib), chosen like metalib
// (METALIB_RUNTIME / TOKEN_INJECTION_RUNTIME before the include).
//
//   METALIB_EVAL metalib::code m(metalib::token_source args) {
//     cppsyn::parse_stream in(args, "m");          // errors start with "m!: "
//     auto name = in.parse<cppsyn::ident>();
//     in.parse<cppsyn::tok<cppsyn::punctuator::comma>>();
//     auto value = in.parse<cppsyn::expr>();
//     metalib::code out;
//     out << "auto " << name << " = " << value << ";";
//     return out;
//   }
//
// The tokens come from a metalib::token_source (a type-erased provider: std::meta::token_sequence, a gtl::native
// sequence, or lexed text). Nodes are written to metalib::code with <<; at compile time they also convert to
// std::meta::token_sequence, so ^^{ f(\(node)) } works there.
//
// A parse error is reported at the offending token (metalib::error_at: std::meta::error_at, tin_api error_at, or
// metalib::recorded_diagnostics() without a compiler) and then thrown (std::meta::exception at compile time,
// cppsyn::parse_error at run time), which stops the macro.

#pragma once

#include <metalib/dual/code.hpp>
#include <metalib/dual/token.hpp>

#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace cppsyn {

using metalib::code;
using metalib::punctuator;
using metalib::token;
using metalib::token_kind;
using metalib::token_source;

#if !METALIB_CONSTEVAL
/// What a parse error throws at run time (its message: "name!: what").
class parse_error : public std::runtime_error {
public:
  using std::runtime_error::runtime_error;
};
#endif

namespace detail {
  [[noreturn]] METALIB_EVAL void fail(std::string const& message) {
#if METALIB_CONSTEVAL
    throw std::meta::exception(message, ^^metalib::token_source);
#else
    throw parse_error(message);
#endif
  }
}  // namespace detail

class parse_stream;

/// The tokens of a punctuator.
METALIB_EVAL token_source punct_tokens(punctuator p) { return token_source::from_text(metalib::symbol_of(p)); }

/// Anything with to_code(code&) is a node: it is written to metalib::code with <<, and at compile time it
/// converts to std::meta::token_sequence (so it can be interpolated: ^^{ f(\(node)) }).
template <class Derived>
struct node {
#if METALIB_CONSTEVAL
  consteval operator std::meta::token_sequence() const {
    code out;
    static_cast<const Derived&>(*this).to_code(out);
    return out.tokens();
  }
#endif
};

template <class T>
  requires requires(const T& n, code& out) { n.to_code(out); }
METALIB_EVAL code& operator<<(code& out, const T& n) {
  n.to_code(out);
  return out;
}

template <class T>
concept parse_node = requires(parse_stream& s) {
  { T::parse(s) } -> std::same_as<T>;
};

template <class T>
concept peek_node = requires(const parse_stream& s) {
  { T::peek(s) } -> std::same_as<bool>;
};

/// A cursor over a token_source. `name` is the macro's name: messages start with "name!: ".
class parse_stream {
  token_source ts_;
  std::size_t pos_ = 0;
  std::string name_;

public:
  METALIB_EVAL explicit parse_stream(token_source ts, std::string_view name = {}) : ts_(std::move(ts)), name_(name) {}
#if METALIB_CONSTEVAL
  /// The macro as a reflection (^^println): its identifier is the name.
  consteval parse_stream(token_source ts, std::meta::info from)
      : ts_(std::move(ts)), name_(std::meta::has_identifier(from) ? std::meta::identifier_of(from) : "") {}
#endif

  METALIB_EVAL bool empty() const { return pos_ >= ts_.size(); }
  METALIB_EVAL std::size_t remaining() const { return empty() ? 0 : ts_.size() - pos_; }
  METALIB_EVAL std::size_t position() const { return pos_; }
  METALIB_EVAL std::string_view name() const { return name_; }

  /// The n-th token ahead; an error at the end of input.
  METALIB_EVAL token peek_token(std::size_t n = 0) const {
    if (pos_ + n >= ts_.size()) error("unexpected end of input");
    return ts_[pos_ + n];
  }
  /// Whether a T can be parsed here (T::peek), without consuming anything.
  template <peek_node T>
  METALIB_EVAL bool peek() const { return T::peek(*this); }
  /// Whether the n-th token ahead is the punctuator p.
  METALIB_EVAL bool peek_punct(punctuator p, std::size_t n = 0) const {
    return pos_ + n < ts_.size() && ts_[pos_ + n].is_punct(p);
  }
  METALIB_EVAL bool peek_kind(token_kind k, std::size_t n = 0) const {
    return pos_ + n < ts_.size() && ts_[pos_ + n].kind == k;
  }

  template <parse_node T>
  METALIB_EVAL T parse() { return T::parse(*this); }
  /// Parse a T if one is next (needs T::peek).
  template <class T>
    requires parse_node<T> && peek_node<T>
  METALIB_EVAL std::optional<T> parse_if() {
    if (!T::peek(*this)) return std::nullopt;
    return T::parse(*this);
  }

  /// Consume one token.
  METALIB_EVAL token advance() {
    token t = peek_token();
    ++pos_;
    return t;
  }
  /// Consume n tokens and return them.
  METALIB_EVAL token_source take(std::size_t n) {
    if (n > remaining()) error("unexpected end of input");
    token_source r = ts_.subseq(pos_, n);
    pos_ += n;
    return r;
  }
  /// The tokens not consumed yet (not consumed by this call either).
  METALIB_EVAL token_source rest() const { return ts_.subseq(empty() ? ts_.size() : pos_); }

  /// A copy to try something on; adopt it with advance_to.
  METALIB_EVAL parse_stream fork() const { return *this; }
  METALIB_EVAL void advance_to(const parse_stream& f) { pos_ = f.pos_; }

  /// T (sep T)* sep?  until the end of the stream.
  template <parse_node T>
  METALIB_EVAL std::vector<T> parse_terminated(punctuator sep = punctuator::comma) {
    std::vector<T> r;
    while (!empty()) {
      r.push_back(T::parse(*this));
      if (empty()) break;
      expect(sep);
    }
    return r;
  }

  /// Consume the punctuator p or fail.
  METALIB_EVAL token expect(punctuator p) {
    if (!peek_punct(p)) expected(std::string("`") + std::string(metalib::symbol_of(p)) + "`");
    return advance();
  }
  /// Consume the punctuator p if it is next.
  METALIB_EVAL bool consume(punctuator p) {
    if (!peek_punct(p)) return false;
    ++pos_;
    return true;
  }

  /// "name!: msg", reported at the current token (the last one at the end of input), then thrown.
  [[noreturn]] METALIB_EVAL void error(std::string_view msg) const {
    std::string m;
    if (!name_.empty()) {
      m += name_;
      m += "!: ";
    }
    m += msg;
    if (ts_.size() != 0) metalib::error_at(ts_[pos_ < ts_.size() ? pos_ : ts_.size() - 1], m);
    detail::fail(m);
  }
  /// The same at a token of your choice.
  [[noreturn]] METALIB_EVAL void error_at(const token& t, std::string_view msg) const {
    std::string m = name_.empty() ? std::string(msg) : name_ + "!: " + std::string(msg);
    metalib::error_at(t, m);
    detail::fail(m);
  }
  /// "expected WHAT, found `tok`" / "..., found end of input".
  [[noreturn]] METALIB_EVAL void expected(std::string_view what) const {
    std::string m = "expected ";
    m += what;
    if (empty())
      m += ", found end of input";
    else {
      m += ", found `";
      m += ts_[pos_].spelling;
      m += "`";
    }
    error(m);
  }
};

/// Parse the whole source as one T; an error if tokens are left over.
template <parse_node T>
METALIB_EVAL T parse(token_source ts, std::string_view name = {}) {
  parse_stream s(std::move(ts), name);
  T r = T::parse(s);
  if (!s.empty()) s.expected("end of input");
  return r;
}

// ---------------------------------------------------------------- ident

struct ident : node<ident> {
  std::string name;
  token_source tokens;              // the identifier token

  METALIB_EVAL ident() {}
  METALIB_EVAL ident(std::string_view n, token_source t) : name(n), tokens(std::move(t)) {}
  /// A new identifier token (no source location).
  static METALIB_EVAL ident from(std::string_view name) {
#if METALIB_CONSTEVAL
    return ident(name, token_source(std::meta::token_sequence{std::meta::id(name)}));
#else
    return ident(name, token_source::from_text(name));
#endif
  }
  static METALIB_EVAL bool peek(const parse_stream& s) { return s.peek_kind(token_kind::identifier); }
  static METALIB_EVAL ident parse(parse_stream& s) {
    if (!peek(s)) s.expected("identifier");
    std::string n = s.peek_token().spelling;
    return ident(n, s.take(1));
  }
  METALIB_EVAL void to_code(code& out) const { out << tokens; }
  METALIB_EVAL bool operator==(std::string_view s) const { return name == s; }
};

// ---------------------------------------------------------------- keyword

struct keyword : node<keyword> {
  std::string name;
  token_source tokens;

  METALIB_EVAL keyword() {}
  METALIB_EVAL keyword(std::string_view n, token_source t) : name(n), tokens(std::move(t)) {}
  static METALIB_EVAL bool peek(const parse_stream& s) { return s.peek_kind(token_kind::keyword); }
  static METALIB_EVAL keyword parse(parse_stream& s) {
    if (!peek(s)) s.expected("keyword");
    std::string n = s.peek_token().spelling;
    return keyword(n, s.take(1));
  }
  METALIB_EVAL void to_code(code& out) const { out << tokens; }
};

// ---------------------------------------------------------------- punct

/// Any punctuator.
struct punct : node<punct> {
  punctuator kind = punctuator::comma;
  static METALIB_EVAL bool peek(const parse_stream& s) { return s.peek_kind(token_kind::punctuator); }
  static METALIB_EVAL punct parse(parse_stream& s) {
    if (!peek(s)) s.expected("punctuator");
    punct p;
    p.kind = *s.advance().punct;
    return p;
  }
  METALIB_EVAL void to_code(code& out) const { out << punct_tokens(kind); }
};

/// One specific punctuator, like syn's Token![=]: tok<punctuator::equal>.
template <punctuator P>
struct tok : node<tok<P>> {
  static METALIB_EVAL bool peek(const parse_stream& s) { return s.peek_punct(P); }
  static METALIB_EVAL tok parse(parse_stream& s) {
    s.expect(P);
    return tok{};
  }
  METALIB_EVAL void to_code(code& out) const { out << punct_tokens(P); }
};

// ---------------------------------------------------------------- literals

namespace detail {
  /// Length of an encoding prefix u8 / u / U / L, then an optional R.
  METALIB_EVAL std::size_t prefix_len(std::string_view s, bool& raw) {
    std::size_t i = 0;
    if (s.starts_with("u8")) i = 2;
    else if (!s.empty() && (s[0] == 'u' || s[0] == 'U' || s[0] == 'L')) i = 1;
    raw = i < s.size() && s[i] == 'R';
    return raw ? i + 1 : i;
  }

  METALIB_EVAL bool is_string_spelling(std::string_view s) {
    bool raw;
    std::size_t i = prefix_len(s, raw);
    return s.size() >= i + 2 && s[i] == '"' && s.back() == '"';
  }

  METALIB_EVAL int hex_digit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
  }

  METALIB_EVAL void append_utf8(std::string& out, unsigned long cp) {
    if (cp < 0x80) out += char(cp);
    else if (cp < 0x800) {
      out += char(0xC0 | (cp >> 6));
      out += char(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
      out += char(0xE0 | (cp >> 12));
      out += char(0x80 | ((cp >> 6) & 0x3F));
      out += char(0x80 | (cp & 0x3F));
    } else {
      out += char(0xF0 | (cp >> 18));
      out += char(0x80 | ((cp >> 12) & 0x3F));
      out += char(0x80 | ((cp >> 6) & 0x3F));
      out += char(0x80 | (cp & 0x3F));
    }
  }

  /// The value of one string literal spelling (prefix, quotes, escapes). A bad escape is reported at `at`
  /// through `err` when there is a stream.
  METALIB_EVAL std::string decode(std::string_view s, const parse_stream* err, const token* at) {
    bool raw;
    std::size_t i = prefix_len(s, raw);
    std::string out;
    if (raw) {                                   // R"delim( ... )delim"
      std::size_t open = s.find('(', i);
      std::size_t delim = open - i - 1;
      return std::string(s.substr(open + 1, s.size() - 1 - delim - 1 - (open + 1)));
    }
    std::string_view body = s.substr(i + 1, s.size() - i - 2);
    for (std::size_t k = 0; k < body.size(); ++k) {
      char c = body[k];
      if (c != '\\') { out += c; continue; }
      if (++k >= body.size()) break;
      char e = body[k];
      switch (e) {
        case 'n': out += '\n'; break;
        case 't': out += '\t'; break;
        case 'r': out += '\r'; break;
        case 'a': out += '\a'; break;
        case 'b': out += '\b'; break;
        case 'f': out += '\f'; break;
        case 'v': out += '\v'; break;
        case '\\': case '"': case '\'': case '?': out += e; break;
        case 'x': {                              // \x hex..., \x{hex}
          bool braced = k + 1 < body.size() && body[k + 1] == '{';
          if (braced) ++k;
          unsigned long v = 0;
          while (k + 1 < body.size() && hex_digit(body[k + 1]) >= 0) v = v * 16 + hex_digit(body[++k]);
          if (braced) ++k;
          out += char(v);
          break;
        }
        case 'o': {                              // \o{octal}
          ++k;
          unsigned long v = 0;
          while (k + 1 < body.size() && body[k + 1] >= '0' && body[k + 1] <= '7') v = v * 8 + (body[++k] - '0');
          ++k;
          out += char(v);
          break;
        }
        case 'u': case 'U': {                    // \uXXXX, \UXXXXXXXX, \u{X...}
          unsigned long v = 0;
          if (k + 1 < body.size() && body[k + 1] == '{') {
            ++k;
            while (k + 1 < body.size() && hex_digit(body[k + 1]) >= 0) v = v * 16 + hex_digit(body[++k]);
            ++k;
          } else
            for (int n = (e == 'u' ? 4 : 8); n > 0 && k + 1 < body.size(); --n) v = v * 16 + hex_digit(body[++k]);
          append_utf8(out, v);
          break;
        }
        default:
          if (e >= '0' && e <= '7') {            // up to three octal digits
            unsigned v = e - '0';
            for (int n = 0; n < 2 && k + 1 < body.size() && body[k + 1] >= '0' && body[k + 1] <= '7'; ++n)
              v = v * 8 + (body[++k] - '0');
            out += char(v);
          } else {
            std::string m = std::string("unknown escape sequence `\\") + e + "` in string literal";
            if (err && at) err->error_at(*at, m);
            fail("cppsyn: " + m);
          }
      }
    }
    return out;
  }

  /// A string literal whose value is v.
  METALIB_EVAL std::string quote(std::string_view v) {
    std::string r = "\"";
    for (char c : v) {
      switch (c) {
        case '"': r += "\\\""; break;
        case '\\': r += "\\\\"; break;
        case '\n': r += "\\n"; break;
        case '\t': r += "\\t"; break;
        case '\r': r += "\\r"; break;
        default:
          if ((unsigned char)c < 0x20) {
            constexpr char digits[] = "01234567";
            r += '\\';
            r += digits[(c >> 6) & 7];
            r += digits[(c >> 3) & 7];
            r += digits[c & 7];
          } else
            r += c;
      }
    }
    return r + "\"";
  }
}  // namespace detail

/// A string literal, or several adjacent ones ("a" "b") taken as one.
struct lit_str : node<lit_str> {
  std::vector<std::string> pieces;  // each literal's spelling as written
  token_source tokens;

  METALIB_EVAL lit_str() {}
  METALIB_EVAL lit_str(std::vector<std::string> p, token_source t) : pieces(std::move(p)), tokens(std::move(t)) {}
  /// The spelling as written, adjacent pieces separated by a space.
  METALIB_EVAL std::string spelling() const {
    std::string r;
    for (auto& p : pieces) {
      if (!r.empty()) r += ' ';
      r += p;
    }
    return r;
  }
  /// The value: escape sequences decoded, pieces concatenated.
  METALIB_EVAL std::string value() const {
    std::string r;
    for (auto& p : pieces) r += detail::decode(p, nullptr, nullptr);
    return r;
  }

  /// A literal whose value is v (escapes added as needed).
  static METALIB_EVAL lit_str from_value(std::string_view v) {
    std::string sp = detail::quote(v);
    return lit_str({sp}, token_source::from_text(sp));
  }
  /// The literal(s) written as text, e.g. R"("a\n" "b")".
  static METALIB_EVAL lit_str from_spelling(std::string_view text) {
    return cppsyn::parse<lit_str>(token_source::from_text(text));
  }

  static METALIB_EVAL bool peek(const parse_stream& s) {
    return s.peek_kind(token_kind::literal) && detail::is_string_spelling(s.peek_token().spelling);
  }
  static METALIB_EVAL lit_str parse(parse_stream& s) {
    if (!peek(s)) s.expected("string literal");
    std::vector<std::string> pieces;
    std::size_t n = 0;
    {
      parse_stream f = s.fork();
      while (peek(f)) {
        token t = f.advance();
        (void)detail::decode(t.spelling, &s, &t);  // diagnose bad escapes here
        pieces.push_back(t.spelling);
        ++n;
      }
    }
    return lit_str(std::move(pieces), s.take(n));
  }
  METALIB_EVAL void to_code(code& out) const { out << tokens; }
};

/// An integer literal.
struct lit_int : node<lit_int> {
  std::string spelling;             // as written, with suffix
  token_source tokens;

  METALIB_EVAL lit_int() {}
  METALIB_EVAL lit_int(std::string_view sp, token_source t) : spelling(sp), tokens(std::move(t)) {}
  static METALIB_EVAL bool is_int_spelling(std::string_view s) {
    if (s.empty() || s[0] < '0' || s[0] > '9') return false;
    bool hex = s.starts_with("0x") || s.starts_with("0X");
    for (char c : s) {
      if (c == '.' || c == '"') return false;
      if (!hex && (c == 'e' || c == 'E')) return false;
      if (hex && (c == 'p' || c == 'P')) return false;
    }
    return true;
  }
  /// The value; suffixes (u, l, ll, z) and digit separators ignored.
  METALIB_EVAL unsigned long long value() const {
    std::string_view s = spelling;
    unsigned base = 10;
    if (s.starts_with("0x") || s.starts_with("0X")) { base = 16; s.remove_prefix(2); }
    else if (s.starts_with("0b") || s.starts_with("0B")) { base = 2; s.remove_prefix(2); }
    else if (s.size() > 1 && s[0] == '0') { base = 8; s.remove_prefix(1); }
    unsigned long long v = 0;
    for (char c : s) {
      if (c == '\'') continue;
      int d = detail::hex_digit(c);
      if (d < 0 || unsigned(d) >= base) break;       // the suffix
      v = v * base + d;
    }
    return v;
  }
  static METALIB_EVAL lit_int from_value(unsigned long long v) {
    std::string sp = v == 0 ? "0" : "";
    for (; v; v /= 10) sp.insert(sp.begin(), char('0' + v % 10));
    return lit_int(sp, token_source::from_text(sp));
  }
  static METALIB_EVAL bool peek(const parse_stream& s) {
    return s.peek_kind(token_kind::literal) && is_int_spelling(s.peek_token().spelling);
  }
  static METALIB_EVAL lit_int parse(parse_stream& s) {
    if (!peek(s)) s.expected("integer literal");
    std::string sp = s.peek_token().spelling;
    return lit_int(sp, s.take(1));
  }
  METALIB_EVAL void to_code(code& out) const { out << tokens; }
};

// ---------------------------------------------------------------- group

enum class delimiter { paren, bracket, brace };

namespace detail {
  METALIB_EVAL bool is_open(const token& t) {
    return t.is_punct(punctuator::left_paren) || t.is_punct(punctuator::left_square)
           || t.is_punct(punctuator::left_brace);
  }
  METALIB_EVAL bool is_close(const token& t) {
    return t.is_punct(punctuator::right_paren) || t.is_punct(punctuator::right_square)
           || t.is_punct(punctuator::right_brace);
  }
}  // namespace detail

/// A bracketed sequence: ( ... ), [ ... ] or { ... }.
struct group : node<group> {
  delimiter delim = delimiter::paren;
  token_source contents;            // without the brackets

  METALIB_EVAL group() {}
  METALIB_EVAL group(delimiter d, token_source c) : delim(d), contents(std::move(c)) {}
  METALIB_EVAL parse_stream stream(std::string_view name = {}) const { return parse_stream(contents, name); }
  static METALIB_EVAL bool peek(const parse_stream& s) { return !s.empty() && detail::is_open(s.peek_token()); }
  static METALIB_EVAL group parse(parse_stream& s) {
    if (!peek(s)) s.expected("`(`, `[` or `{`");
    token open = s.advance();
    delimiter d = open.is_punct(punctuator::left_paren)    ? delimiter::paren
                  : open.is_punct(punctuator::left_square) ? delimiter::bracket
                                                           : delimiter::brace;
    std::size_t depth = 0, n = 0;
    for (;; ++n) {
      if (n >= s.remaining()) s.error_at(open, "unbalanced brackets");
      token t = s.peek_token(n);
      if (detail::is_open(t)) ++depth;
      else if (detail::is_close(t)) {
        if (depth == 0) break;
        --depth;
      }
    }
    token_source contents = s.take(n);
    s.advance();                                    // the closing bracket
    return group(d, std::move(contents));
  }
  METALIB_EVAL void to_code(code& out) const {
    punctuator o = delim == delimiter::paren ? punctuator::left_paren
                   : delim == delimiter::bracket ? punctuator::left_square : punctuator::left_brace;
    punctuator c = delim == delimiter::paren ? punctuator::right_paren
                   : delim == delimiter::bracket ? punctuator::right_square : punctuator::right_brace;
    out << punct_tokens(o) << contents << punct_tokens(c);
  }
};

// ---------------------------------------------------------------- expr

/// An argument: a non-empty, bracket-balanced run of tokens up to a top-level comma or the end of the stream.
/// Not parsed as C++; `<` is not a bracket, so `f<a, b>(x)` is two expressions (as with split_commas).
struct expr : node<expr> {
  token_source tokens;

  METALIB_EVAL expr() {}
  METALIB_EVAL explicit expr(token_source t) : tokens(std::move(t)) {}
  static METALIB_EVAL bool peek(const parse_stream& s) { return !s.empty() && !s.peek_punct(punctuator::comma); }
  static METALIB_EVAL expr parse(parse_stream& s) {
    std::size_t depth = 0, n = 0;
    for (; n < s.remaining(); ++n) {
      token t = s.peek_token(n);
      if (detail::is_open(t)) ++depth;
      else if (detail::is_close(t)) {
        if (depth == 0) s.error_at(t, "unbalanced brackets");
        --depth;
      } else if (depth == 0 && t.is_punct(punctuator::comma))
        break;
    }
    if (depth != 0) s.error("unbalanced brackets");
    if (n == 0) s.expected("expression");
    return expr(s.take(n));
  }
  METALIB_EVAL void to_code(code& out) const { out << tokens; }
};

// ---------------------------------------------------------------- named_arg

/// name = expr   (peeked as identifier followed by `=`; `==` is another token)
struct named_arg : node<named_arg> {
  ident name;
  expr value;

  METALIB_EVAL named_arg() {}
  METALIB_EVAL named_arg(ident n, expr v) : name(std::move(n)), value(std::move(v)) {}
  static METALIB_EVAL bool peek(const parse_stream& s) {
    return ident::peek(s) && s.peek_punct(punctuator::equal, 1);
  }
  static METALIB_EVAL named_arg parse(parse_stream& s) {
    ident n = s.parse<ident>();
    s.expect(punctuator::equal);
    return named_arg(std::move(n), s.parse<expr>());
  }
  METALIB_EVAL void to_code(code& out) const { out << name << punct_tokens(punctuator::equal) << value; }
};

// ---------------------------------------------------------------- building

/// The code of each item, separated by sep: join(args, punctuator::comma).
template <class Range>
METALIB_EVAL code join(const Range& items, punctuator sep = punctuator::comma) {
  code r;
  bool first = true;
  for (auto& x : items) {
    if (!first) r << punct_tokens(sep);
    first = false;
    r << x;
  }
  return r;
}

}  // namespace cppsyn
