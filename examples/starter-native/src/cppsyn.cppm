native module;

// cppsyn: parsing helpers for token-sequence macros, modelled on Rust's syn.
//
//   consteval auto m(std::meta::token_sequence, std::meta::token_sequence args)
//       -> std::meta::token_sequence {
//     cppsyn::parse_stream in(args, ^^m);
//     auto name = in.parse<cppsyn::ident>();
//     in.parse<cppsyn::tok<cppsyn::punctuator::comma>>();
//     auto value = in.parse<cppsyn::expr>();
//     return ^^{ auto \(name) = \(value); };   // nodes convert to
//     token_sequence
//   }
//
// Everything is consteval: it runs inside macros.
//
// Restriction of the compiler: a token_sequence literal ^^{ ... } may not
// appear in a module (writing the CMI is a "sorry"), so this file builds
// every token with std::meta::tokenize, id and str_lit instead.

#include <meta>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
export native module cppsyn;

export namespace cppsyn {

using std::meta::punctuator;
using std::meta::token;
using std::meta::token_kind;
using std::meta::token_sequence;

class parse_stream;

// The token for a punctuator.
consteval token_sequence punct_tokens(punctuator p) {
    return std::meta::tokenize(std::meta::symbol_of(p));
}

// Anything with to_tokens() also converts to token_sequence, so a node can
// be interpolated directly: ^^{ f(\(node)) }.
template <class Derived> struct node {
    consteval operator token_sequence() const {
        return static_cast<const Derived &>(*this).to_tokens();
    }
};

template <class T>
concept parse_node = requires(parse_stream &s) {
    { T::parse(s) } -> std::same_as<T>;
};

template <class T>
concept peek_node = requires(const parse_stream &s) {
    { T::peek(s) } -> std::same_as<bool>;
};

consteval bool is_punct(token t, punctuator p) {
    return std::meta::token_kind_of(t) == token_kind::punctuator &&
           std::meta::punctuator_of(t) == p;
}

// A cursor over a token_sequence.  `from` is the macro (^^println): error
// messages start with its name and the exception carries it.
class parse_stream {
    token_sequence ts_;
    std::size_t pos_ = 0;
    std::meta::info from_;

public:
    consteval explicit parse_stream(token_sequence ts,
                                    std::meta::info from = ^^parse_stream)
        : ts_(ts), from_(from) {}

    consteval bool empty() const { return pos_ >= ts_.size(); }
    consteval std::size_t remaining() const {
        return empty() ? 0 : ts_.size() - pos_;
    }
    consteval std::size_t position() const { return pos_; }
    consteval std::meta::info from() const { return from_; }

    // The n-th token ahead; throws at the end of input.
    consteval token peek_token(std::size_t n = 0) const {
        if (pos_ + n >= ts_.size())
            error("unexpected end of input");
        return ts_[pos_ + n];
    }
    // Whether a T can be parsed here (T::peek), without consuming anything.
    template <peek_node T> consteval bool peek() const {
        return T::peek(*this);
    }
    // Whether the n-th token ahead is the punctuator p.
    consteval bool peek_punct(punctuator p, std::size_t n = 0) const {
        return pos_ + n < ts_.size() && is_punct(ts_[pos_ + n], p);
    }

    template <parse_node T> consteval T parse() { return T::parse(*this); }
    // Parse a T if one is next (needs T::peek).
    template <class T>
        requires parse_node<T> && peek_node<T>
    consteval std::optional<T> parse_if() {
        if (!T::peek(*this))
            return std::nullopt;
        return T::parse(*this);
    }

    // Consume one token.
    consteval token advance() {
        token t = peek_token();
        ++pos_;
        return t;
    }
    // Consume n tokens and return them.
    consteval token_sequence take(std::size_t n) {
        if (n > remaining())
            error("unexpected end of input");
        token_sequence r = ts_.subseq(pos_, n);
        pos_ += n;
        return r;
    }
    // The tokens not consumed yet (not consumed by this call either).
    consteval token_sequence rest() const {
        return ts_.subseq(empty() ? ts_.size() : pos_);
    }

    // A copy to try something on; adopt it with advance_to.
    consteval parse_stream fork() const { return *this; }
    consteval void advance_to(const parse_stream &f) { pos_ = f.pos_; }

    // T (sep T)* sep?  until the end of the stream.
    template <parse_node T>
    consteval std::vector<T>
    parse_terminated(punctuator sep = punctuator::comma) {
        std::vector<T> r;
        while (!empty()) {
            r.push_back(T::parse(*this));
            if (empty())
                break;
            expect(sep);
        }
        return r;
    }

    // Consume the punctuator p or throw.
    consteval token expect(punctuator p) {
        if (!peek_punct(p))
            expected(std::string("`") + std::string(std::meta::symbol_of(p)) +
                     "`");
        return advance();
    }
    // Consume the punctuator p if it is next.
    consteval bool consume(punctuator p) {
        if (!peek_punct(p))
            return false;
        ++pos_;
        return true;
    }

    // Throw std::meta::exception("name!: msg", from).
    [[noreturn]] consteval void error(std::string_view msg) const {
        std::string m;
        if (std::meta::has_identifier(from_)) {
            m += std::meta::identifier_of(from_);
            m += "!: ";
        }
        m += msg;
        throw std::meta::exception(m, from_);
    }
    // "expected WHAT, found `tok`" / "..., found end of input".
    [[noreturn]] consteval void expected(std::string_view what) const {
        std::string m = "expected ";
        m += what;
        if (empty())
            m += ", found end of input";
        else {
            m += ", found `";
            m += std::meta::display_string_of(ts_[pos_]);
            m += "`";
        }
        error(m);
    }
};

// Parse the whole sequence as one T; throws if tokens are left over.
template <parse_node T>
consteval T parse(token_sequence ts, std::meta::info from = ^^parse_stream) {
    parse_stream s(ts, from);
    T r = T::parse(s);
    if (!s.empty())
        s.expected("end of input");
    return r;
}

// ---------------------------------------------------------------- ident

// (Inside this module, never default-construct a node or a token_sequence
// into a local variable: the compiler folds the constant initializer and
// cannot stream it into the CMI.  Hence the value constructors.)

struct ident : node<ident> {
    std::string name;
    token_sequence tokens; // the identifier token

    consteval ident() {}
    consteval ident(std::string_view n, token_sequence t)
        : name(n), tokens(t) {}
    // A new identifier token (no source location).
    static consteval ident from(std::string_view name) {
        return ident(name, token_sequence{std::meta::id(name)});
    }
    static consteval bool peek(const parse_stream &s) {
        return !s.empty() && std::meta::token_kind_of(s.peek_token()) ==
                                 token_kind::identifier;
    }
    static consteval ident parse(parse_stream &s) {
        if (!peek(s))
            s.expected("identifier");
        token t = s.advance();
        return ident(std::meta::identifier_of(t), token_sequence{t});
    }
    consteval token_sequence to_tokens() const { return tokens; }
    consteval bool operator==(std::string_view s) const { return name == s; }
};

// ---------------------------------------------------------------- keyword

struct keyword : node<keyword> {
    std::string name;
    token_sequence tokens;

    consteval keyword() {}
    consteval keyword(std::string_view n, token_sequence t)
        : name(n), tokens(t) {}
    static consteval bool peek(const parse_stream &s) {
        return !s.empty() &&
               std::meta::token_kind_of(s.peek_token()) == token_kind::keyword;
    }
    static consteval keyword parse(parse_stream &s) {
        if (!peek(s))
            s.expected("keyword");
        token t = s.advance();
        return keyword(std::meta::display_string_of(t), token_sequence{t});
    }
    consteval token_sequence to_tokens() const { return tokens; }
};

// ---------------------------------------------------------------- punct

// Any punctuator.
struct punct : node<punct> {
    punctuator kind;
    static consteval bool peek(const parse_stream &s) {
        return !s.empty() && std::meta::token_kind_of(s.peek_token()) ==
                                 token_kind::punctuator;
    }
    static consteval punct parse(parse_stream &s) {
        if (!peek(s))
            s.expected("punctuator");
        return punct{{}, std::meta::punctuator_of(s.advance())};
    }
    consteval token_sequence to_tokens() const { return punct_tokens(kind); }
};

// One specific punctuator, like syn's Token![=]: tok<punctuator::equal>.
template <punctuator P> struct tok : node<tok<P>> {
    static consteval bool peek(const parse_stream &s) {
        return s.peek_punct(P);
    }
    static consteval tok parse(parse_stream &s) {
        s.expect(P);
        return tok{};
    }
    consteval token_sequence to_tokens() const { return punct_tokens(P); }
};

// ---------------------------------------------------------------- literals

namespace detail {
consteval std::string spelling(token t) {
    return std::string(std::meta::display_string_of(t));
}

// Length of an encoding prefix u8 / u / U / L, then an optional R.
consteval std::size_t prefix_len(std::string_view s, bool &raw) {
    std::size_t i = 0;
    if (s.starts_with("u8"))
        i = 2;
    else if (!s.empty() && (s[0] == 'u' || s[0] == 'U' || s[0] == 'L'))
        i = 1;
    raw = i < s.size() && s[i] == 'R';
    return raw ? i + 1 : i;
}

consteval bool is_string_spelling(std::string_view s) {
    bool raw;
    std::size_t i = prefix_len(s, raw);
    return s.size() >= i + 2 && s[i] == '"' && s.back() == '"';
}

consteval int hex_digit(char c) {
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

consteval void append_utf8(std::string &out, unsigned long cp) {
    if (cp < 0x80)
        out += char(cp);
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

// The value of one string literal spelling (prefix, quotes, escapes).
consteval std::string decode(std::string_view s, const parse_stream *err) {
    bool raw;
    std::size_t i = prefix_len(s, raw);
    std::string out;
    if (raw) { // R"delim( ... )delim"
        std::size_t open = s.find('(', i);
        std::size_t delim = open - i - 1;
        return std::string(
            s.substr(open + 1, s.size() - 1 - delim - 1 - (open + 1)));
    }
    std::string_view body = s.substr(i + 1, s.size() - i - 2);
    for (std::size_t k = 0; k < body.size(); ++k) {
        char c = body[k];
        if (c != '\\') {
            out += c;
            continue;
        }
        if (++k >= body.size())
            break;
        char e = body[k];
        switch (e) {
        case 'n':
            out += '\n';
            break;
        case 't':
            out += '\t';
            break;
        case 'r':
            out += '\r';
            break;
        case 'a':
            out += '\a';
            break;
        case 'b':
            out += '\b';
            break;
        case 'f':
            out += '\f';
            break;
        case 'v':
            out += '\v';
            break;
        case '\\':
        case '"':
        case '\'':
        case '?':
            out += e;
            break;
        case 'x': { // \x hex..., \x{hex}
            bool braced = k + 1 < body.size() && body[k + 1] == '{';
            if (braced)
                ++k;
            unsigned long v = 0;
            while (k + 1 < body.size() && hex_digit(body[k + 1]) >= 0)
                v = v * 16 + hex_digit(body[++k]);
            if (braced)
                ++k;
            out += char(v);
            break;
        }
        case 'o': { // \o{octal}
            ++k;
            unsigned long v = 0;
            while (k + 1 < body.size() && body[k + 1] >= '0' &&
                   body[k + 1] <= '7')
                v = v * 8 + (body[++k] - '0');
            ++k;
            out += char(v);
            break;
        }
        case 'u':
        case 'U': { // \uXXXX, \UXXXXXXXX, \u{X...}
            unsigned long v = 0;
            if (k + 1 < body.size() && body[k + 1] == '{') {
                ++k;
                while (k + 1 < body.size() && hex_digit(body[k + 1]) >= 0)
                    v = v * 16 + hex_digit(body[++k]);
                ++k;
            } else
                for (int n = (e == 'u' ? 4 : 8); n > 0 && k + 1 < body.size();
                     --n)
                    v = v * 16 + hex_digit(body[++k]);
            append_utf8(out, v);
            break;
        }
        default:
            if (e >= '0' && e <= '7') { // up to three octal digits
                unsigned v = e - '0';
                for (int n = 0; n < 2 && k + 1 < body.size() &&
                                body[k + 1] >= '0' && body[k + 1] <= '7';
                     ++n)
                    v = v * 8 + (body[++k] - '0');
                out += char(v);
            } else if (err)
                err->error(std::string("unknown escape sequence `\\") + e +
                           "` in string literal");
            else
                throw std::meta::exception(
                    "cppsyn: unknown escape sequence in string literal",
                    ^^decode);
        }
    }
    return out;
}
} // namespace detail

// A string literal, or several adjacent ones ("a" "b") taken as one.
struct lit_str : node<lit_str> {
    std::vector<std::string> pieces; // each literal's spelling as written
    token_sequence tokens;

    consteval lit_str() {}
    consteval lit_str(std::vector<std::string> p, token_sequence t)
        : pieces(std::move(p)), tokens(t) {}
    // The spelling as written, adjacent pieces separated by a space.
    consteval std::string spelling() const {
        std::string r;
        for (auto &p : pieces) {
            if (!r.empty())
                r += ' ';
            r += p;
        }
        return r;
    }
    // The value: escape sequences decoded, pieces concatenated.
    consteval std::string value() const {
        std::string r;
        for (auto &p : pieces)
            r += detail::decode(p, nullptr);
        return r;
    }

    // A literal whose value is v (escapes added as needed).
    static consteval lit_str from_value(std::string_view v) {
        token t = std::meta::str_lit(v);
        return lit_str({detail::spelling(t)}, token_sequence{t});
    }
    // The literal(s) written as text, e.g. R"("a\n" "b")".
    static consteval lit_str from_spelling(std::string_view text) {
        return cppsyn::parse<lit_str>(std::meta::tokenize(text));
    }

    static consteval bool peek(const parse_stream &s) {
        return !s.empty() &&
               std::meta::token_kind_of(s.peek_token()) ==
                   token_kind::literal &&
               detail::is_string_spelling(detail::spelling(s.peek_token()));
    }
    static consteval lit_str parse(parse_stream &s) {
        if (!peek(s))
            s.expected("string literal");
        std::vector<std::string> pieces;
        token_sequence toks = s.rest().subseq(0, 0);
        while (peek(s)) {
            token t = s.advance();
            std::string sp = detail::spelling(t);
            (void)detail::decode(sp, &s); // diagnose bad escapes here
            pieces.push_back(sp);
            toks += t;
        }
        return lit_str(std::move(pieces), toks);
    }
    consteval token_sequence to_tokens() const { return tokens; }
};

// An integer literal.
struct lit_int : node<lit_int> {
    std::string spelling; // as written, with suffix
    token_sequence tokens;

    consteval lit_int() {}
    consteval lit_int(std::string_view sp, token_sequence t)
        : spelling(sp), tokens(t) {}
    static consteval bool is_int_spelling(std::string_view s) {
        if (s.empty() || s[0] < '0' || s[0] > '9')
            return false;
        bool hex = s.starts_with("0x") || s.starts_with("0X");
        for (char c : s) {
            if (c == '.' || c == '"')
                return false;
            if (!hex && (c == 'e' || c == 'E'))
                return false;
            if (hex && (c == 'p' || c == 'P'))
                return false;
        }
        return true;
    }
    // The value; suffixes (u, l, ll, z) and digit separators ignored.
    consteval unsigned long long value() const {
        std::string_view s = spelling;
        unsigned base = 10;
        if (s.starts_with("0x") || s.starts_with("0X")) {
            base = 16;
            s.remove_prefix(2);
        } else if (s.starts_with("0b") || s.starts_with("0B")) {
            base = 2;
            s.remove_prefix(2);
        } else if (s.size() > 1 && s[0] == '0') {
            base = 8;
            s.remove_prefix(1);
        }
        unsigned long long v = 0;
        for (char c : s) {
            if (c == '\'')
                continue;
            int d = detail::hex_digit(c);
            if (d < 0 || unsigned(d) >= base)
                break; // the suffix
            v = v * base + d;
        }
        return v;
    }
    static consteval lit_int from_value(unsigned long long v) {
        std::string sp = std::to_string(v);
        return lit_int(sp, std::meta::tokenize(sp));
    }
    static consteval bool peek(const parse_stream &s) {
        return !s.empty() &&
               std::meta::token_kind_of(s.peek_token()) ==
                   token_kind::literal &&
               is_int_spelling(detail::spelling(s.peek_token()));
    }
    static consteval lit_int parse(parse_stream &s) {
        if (!peek(s))
            s.expected("integer literal");
        token t = s.advance();
        return lit_int(detail::spelling(t), token_sequence{t});
    }
    consteval token_sequence to_tokens() const { return tokens; }
};

// ---------------------------------------------------------------- group

enum class delimiter { paren, bracket, brace };

namespace detail {
consteval bool is_open(token t) {
    return is_punct(t, punctuator::left_paren) ||
           is_punct(t, punctuator::left_square) ||
           is_punct(t, punctuator::left_brace);
}
consteval bool is_close(token t) {
    return is_punct(t, punctuator::right_paren) ||
           is_punct(t, punctuator::right_square) ||
           is_punct(t, punctuator::right_brace);
}
} // namespace detail

// A bracketed sequence: ( ... ), [ ... ] or { ... }.
struct group : node<group> {
    delimiter delim = delimiter::paren;
    token_sequence contents; // without the brackets

    consteval group() {}
    consteval group(delimiter d, token_sequence c) : delim(d), contents(c) {}
    consteval parse_stream stream(std::meta::info from = ^^parse_stream) const {
        return parse_stream(contents, from);
    }
    static consteval bool peek(const parse_stream &s) {
        return !s.empty() && detail::is_open(s.peek_token());
    }
    static consteval group parse(parse_stream &s) {
        if (!peek(s))
            s.expected("`(`, `[` or `{`");
        token open = s.advance();
        delimiter d = is_punct(open, punctuator::left_paren) ? delimiter::paren
                      : is_punct(open, punctuator::left_square)
                          ? delimiter::bracket
                          : delimiter::brace;
        std::size_t depth = 0, n = 0;
        for (;; ++n) {
            if (n >= s.remaining())
                s.error("unbalanced brackets");
            token t = s.peek_token(n);
            if (detail::is_open(t))
                ++depth;
            else if (detail::is_close(t)) {
                if (depth == 0)
                    break;
                --depth;
            }
        }
        token_sequence contents = s.take(n);
        s.advance(); // the closing bracket
        return group(d, contents);
    }
    consteval token_sequence to_tokens() const {
        auto [o, c] =
            delim == delimiter::paren
                ? std::pair{punctuator::left_paren, punctuator::right_paren}
            : delim == delimiter::bracket
                ? std::pair{punctuator::left_square, punctuator::right_square}
                : std::pair{punctuator::left_brace, punctuator::right_brace};
        return punct_tokens(o) + contents + punct_tokens(c);
    }
};

// ---------------------------------------------------------------- expr

// An argument: a non-empty, bracket-balanced run of tokens up to a
// top-level comma or the end of the stream.  Not parsed as C++; `<` is not
// a bracket, so `f<a, b>(x)` is two expressions (as with split_commas).
struct expr : node<expr> {
    token_sequence tokens;

    consteval expr() {}
    consteval explicit expr(token_sequence t) : tokens(t) {}
    static consteval bool peek(const parse_stream &s) {
        return !s.empty() && !s.peek_punct(punctuator::comma);
    }
    static consteval expr parse(parse_stream &s) {
        std::size_t depth = 0, n = 0;
        for (; n < s.remaining(); ++n) {
            token t = s.peek_token(n);
            if (detail::is_open(t))
                ++depth;
            else if (detail::is_close(t)) {
                if (depth == 0)
                    s.error("unbalanced brackets");
                --depth;
            } else if (depth == 0 && is_punct(t, punctuator::comma))
                break;
        }
        if (depth != 0)
            s.error("unbalanced brackets");
        if (n == 0)
            s.expected("expression");
        return expr(s.take(n));
    }
    consteval token_sequence to_tokens() const { return tokens; }
};

// ---------------------------------------------------------------- named_arg

// name = expr   (peeked as identifier followed by `=`; `==` is another token)
struct named_arg : node<named_arg> {
    ident name;
    expr value;

    consteval named_arg() {}
    consteval named_arg(ident n, expr v) : name(n), value(v) {}
    static consteval bool peek(const parse_stream &s) {
        return ident::peek(s) && s.peek_punct(punctuator::equal, 1);
    }
    static consteval named_arg parse(parse_stream &s) {
        ident n = s.parse<ident>();
        s.expect(punctuator::equal);
        return named_arg(n, s.parse<expr>());
    }
    consteval token_sequence to_tokens() const {
        return name.to_tokens() + punct_tokens(punctuator::equal) +
               value.to_tokens();
    }
};

// ---------------------------------------------------------------- building

// The tokens of each item, separated by sep: join(args, punctuator::comma).
template <class Range>
consteval token_sequence join(const Range &items,
                              punctuator sep = punctuator::comma) {
    token_sequence r;
    bool first = true;
    for (auto &x : items) {
        if (!first)
            r += punct_tokens(sep);
        first = false;
        r += token_sequence(x);
    }
    return r;
}

} // namespace cppsyn
