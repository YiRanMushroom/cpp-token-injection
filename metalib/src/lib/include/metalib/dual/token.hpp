#pragma once

// Tokens in both modes.
//
//   metalib::token          a view of one token: kind, spelling, punctuator, entity, value text, and where it
//                           came from (for diagnostics and to copy it as it is)
//   metalib::token_provider the type-erased source of tokens: size, token at i, subsequence
//   metalib::token_source   an owning handle of a provider (copies clone it): what cppsyn parses
//
// Providers: at compile time std::meta::token_sequence; at run time gtl::native::token_sequence (inside a native call) and
// a small lexer over text (the mock, unit tests). token_source::from_text(text) picks the one of the mode.
//
// Diagnostics, one name in both modes: error_at(token, msg), warning_at, note_at: std::meta::error_at at compile
// time, tin_api error_at inside a native call, and a list kept for tests otherwise (metalib::recorded_diagnostics).

#include <cstddef>
#include <cstdint>
#include <metalib/dual/meta.hpp>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#if !METALIB_CONSTEVAL
#include <token_injection_native.hpp>
#endif

namespace metalib::inline core {
#if METALIB_CONSTEVAL
    using token_kind = std::meta::token_kind;
    using punctuator = std::meta::punctuator;

    namespace details {
        /// The spelling of each punctuator, read from std::meta.
        consteval std::vector<char const *> punctuator_table() {
            std::vector<char const *> out;
            for (std::meta::info e: std::meta::enumerators_of(^^punctuator)) {
                out.push_back(std::define_static_string(std::meta::symbol_of(std::meta::extract<punctuator>(e))));
            }
            return out;
        }

        inline constexpr auto punctuator_spellings = std::define_static_array(punctuator_table());
    }
#else
    // The values of std::meta::token_kind and std::meta::punctuator (and of TIN_TOKEN_*), without needing
    // -ftoken-injection in run-time code.
    enum class token_kind { identifier, keyword, literal, punctuator, annotation, unknown };

    enum class punctuator {
        left_brace, right_brace, left_square, right_square, left_paren, right_paren, semicolon, colon, ellipsis,
        question, colon_colon, period, period_star, arrow, arrow_star, tilde, exclaim, plus, minus, star, slash,
        percent, caret, caret_caret, amp, pipe, equal, plus_equal, minus_equal, star_equal, slash_equal,
        percent_equal, caret_equal, amp_equal, pipe_equal, equal_equal, exclaim_equal, less, greater, less_equal,
        greater_equal, spaceship, amp_amp, pipe_pipe, less_less, greater_greater, less_less_equal,
        greater_greater_equal, plus_plus, minus_minus, comma, hash, hash_hash
    };

    namespace details {
        inline constexpr char const *punctuator_spellings[] = {
            "{", "}", "[", "]", "(", ")", ";", ":", "...", "?", "::", ".", ".*", "->", "->*", "~", "!", "+", "-",
            "*", "/", "%", "^", "^^", "&", "|", "=", "+=", "-=", "*=", "/=", "%=", "^=", "&=", "|=", "==", "!=",
            "<", ">", "<=", ">=", "<=>", "&&", "||", "<<", ">>", "<<=", ">>=", "++", "--", ",", "#", "##"};
    }
#endif

    namespace details {
        constexpr std::optional<punctuator> punctuator_of_spelling(std::string_view s) {
            for (std::size_t i = 0; i < std::size(punctuator_spellings); ++i) {
                if (std::string_view(punctuator_spellings[i]) == s) return punctuator(i);
            }
            return std::nullopt;
        }
    }

    constexpr std::string_view symbol_of(punctuator p) { return details::punctuator_spellings[std::size_t(p)]; }

    class token {
    public:
        token_kind kind = token_kind::unknown;
        std::string spelling;            // an ordinary token as written; empty for a bound element
        std::optional<punctuator> punct; // when kind == punctuator
        meta::info entity{};             // an entity token (run time; std::meta has no accessor yet)
        std::string value_text;          // a value token (run time)
#if METALIB_CONSTEVAL
        std::meta::token_sequence source; // the token itself (a sequence of one)
#else
        std::uint32_t native = 0;        // the tin_token handle; 0 for a lexed token
#endif

        METALIB_EVAL bool is(token_kind k) const { return kind == k; }
        METALIB_EVAL bool is_punct(punctuator p) const { return punct && *punct == p; }
        METALIB_EVAL bool is_identifier(std::string_view name) const {
            return kind == token_kind::identifier && spelling == name;
        }
    };

    class token_source;

    class token_provider {
    public:
        constexpr virtual ~token_provider() = default;
        METALIB_EVAL virtual token_provider *clone() const = 0;
        METALIB_EVAL virtual std::size_t size() const = 0;
        METALIB_EVAL virtual token at(std::size_t i) const = 0;
        METALIB_EVAL virtual token_provider *subseq(std::size_t pos, std::size_t n) const = 0;
#if METALIB_CONSTEVAL
        /// The tokens as a sequence, to inject them as they are.
        METALIB_EVAL virtual std::meta::token_sequence sequence() const = 0;
#endif
    };

    class token_source {
    public:
        constexpr token_source() = default;
        METALIB_EVAL explicit token_source(token_provider *p) : m_p(p) {}
        METALIB_EVAL token_source(token_source const &o) : m_p(o.m_p ? o.m_p->clone() : nullptr) {}
        METALIB_EVAL token_source(token_source &&o) noexcept : m_p(std::exchange(o.m_p, nullptr)) {}
        METALIB_EVAL token_source &operator=(token_source o) noexcept {
            std::swap(m_p, o.m_p);
            return *this;
        }
        constexpr ~token_source() { delete m_p; }

#if METALIB_CONSTEVAL
        consteval token_source(std::meta::token_sequence s);
        consteval std::meta::token_sequence sequence() const {
            return m_p ? m_p->sequence() : std::meta::token_sequence{};
        }
        consteval operator std::meta::token_sequence() const { return sequence(); }
#else
        token_source(gtl::native::token_sequence s);
#endif

        /// The tokens of the text: std::meta::tokenize at compile time; a sequence of the compiler inside a native
        /// call; the lexer of metalib otherwise.
        METALIB_EVAL static token_source from_text(std::string_view text);

        METALIB_EVAL std::size_t size() const { return m_p ? m_p->size() : 0; }
        METALIB_EVAL bool empty() const { return size() == 0; }
        METALIB_EVAL token operator[](std::size_t i) const { return m_p->at(i); }
        METALIB_EVAL token_source subseq(std::size_t pos, std::size_t n = std::size_t(-1)) const {
            std::size_t const total = size();
            if (pos > total) pos = total;
            if (n > total - pos) n = total - pos;
            if (!m_p) return {};
            return token_source(m_p->subseq(pos, n));
        }

    private:
        token_provider *m_p = nullptr;
    };

    // ------------------------------------------------------------------------------------------- providers

#if METALIB_CONSTEVAL
    namespace details {
        // std::meta::is_entity_token / entity_of / is_value_token / constant_of (branch native-structured), found
        // by argument-dependent lookup: with an older compiler a bound token keeps no entity.
        template<typename T>
        consteval void fill_bound(token &out, T const &t) {
            if constexpr (requires { is_entity_token(t); entity_of(t); }) {
                if (is_entity_token(t)) out.entity = entity_of(t);
            }
            if constexpr (requires { is_value_token(t); constant_of(t); }) {
                if (is_value_token(t)) out.value_text = std::meta::display_string_of(constant_of(t));
            }
        }

        class meta_tokens final : public token_provider {
        public:
            consteval explicit meta_tokens(std::meta::token_sequence s) : m_s(s) {}
            consteval token_provider *clone() const override { return new meta_tokens(m_s); }
            consteval std::size_t size() const override { return m_s.size(); }
            consteval token at(std::size_t i) const override {
                std::meta::token t = m_s[i];
                token out;
                out.kind = std::meta::token_kind_of(t);
                out.source = m_s.subseq(i, 1);
                if (out.kind != token_kind::annotation) out.spelling = std::meta::display_string_of(t);
                if (out.kind == token_kind::punctuator) out.punct = std::meta::punctuator_of(t);
                if (out.kind == token_kind::annotation) fill_bound(out, t);
                return out;
            }
            consteval token_provider *subseq(std::size_t pos, std::size_t n) const override {
                return new meta_tokens(m_s.subseq(pos, n));
            }
            consteval std::meta::token_sequence sequence() const override { return m_s; }

        private:
            std::meta::token_sequence m_s;
        };
    }

    consteval token_source::token_source(std::meta::token_sequence s) : m_p(new details::meta_tokens(s)) {}

    consteval token_source token_source::from_text(std::string_view text) {
        return token_source(std::meta::tokenize(text));
    }
#else
    namespace details {
        /// A range of a sequence of the compiler (inside a native call).
        class native_tokens final : public token_provider {
        public:
            native_tokens(gtl::native::token_sequence s, std::size_t pos, std::size_t n) : m_s(s), m_pos(pos), m_n(n) {}
            token_provider *clone() const override { return new native_tokens(*this); }
            std::size_t size() const override { return m_n; }
            token at(std::size_t i) const override {
                gtl::native::token t = m_s[m_pos + i];
                token out;
                out.kind = token_kind(int(t.kind()));
                out.native = t.handle();
                if (auto s = t.spelling()) out.spelling = *s;
                if (out.kind == token_kind::punctuator) out.punct = punctuator_of_spelling(out.spelling);
                out.entity = meta::info{t.entity().handle()};
                if (auto v = t.value_text()) out.value_text = *v;
                return out;
            }
            token_provider *subseq(std::size_t pos, std::size_t n) const override {
                return new native_tokens(m_s, m_pos + pos, n);
            }

        private:
            gtl::native::token_sequence m_s;
            std::size_t m_pos, m_n;
        };

        /// Tokens lexed from text by metalib itself: identifiers, keywords, numbers, character and string
        /// literals (with prefixes, raw strings), punctuators (longest match). No preprocessing, no entities.
        class lexed_tokens final : public token_provider {
        public:
            explicit lexed_tokens(std::vector<token> tokens) : m_tokens(std::move(tokens)) {}
            token_provider *clone() const override { return new lexed_tokens(*this); }
            std::size_t size() const override { return m_tokens.size(); }
            token at(std::size_t i) const override { return m_tokens[i]; }
            token_provider *subseq(std::size_t pos, std::size_t n) const override {
                return new lexed_tokens(std::vector<token>(m_tokens.begin() + pos, m_tokens.begin() + pos + n));
            }

        private:
            std::vector<token> m_tokens;
        };

        inline bool is_keyword(std::string_view s) {
            static constexpr std::string_view keywords[] = {
                "alignas", "alignof", "asm", "auto", "bool", "break", "case", "catch", "char", "char8_t",
                "char16_t", "char32_t", "class", "concept", "const", "consteval", "constexpr", "constinit",
                "const_cast", "continue", "co_await", "co_return", "co_yield", "decltype", "default", "delete",
                "do", "double", "dynamic_cast", "else", "enum", "explicit", "export", "extern", "false", "float",
                "for", "friend", "goto", "if", "inline", "int", "long", "mutable", "namespace", "new", "noexcept",
                "nullptr", "operator", "private", "protected", "public", "register", "reinterpret_cast",
                "requires", "return", "short", "signed", "sizeof", "static", "static_assert", "static_cast",
                "struct", "switch", "template", "this", "thread_local", "throw", "true", "try", "typedef",
                "typeid", "typename", "union", "unsigned", "using", "virtual", "void", "volatile", "wchar_t",
                "while"};
            for (std::string_view k: keywords)
                if (k == s) return true;
            return false;
        }

        inline std::vector<token> lex(std::string_view text) {
            std::vector<token> out;
            auto ident_start = [](char c) {
                return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (unsigned char) c >= 0x80;
            };
            auto ident_char = [&](char c) { return ident_start(c) || (c >= '0' && c <= '9'); };
            std::size_t i = 0;
            while (i < text.size()) {
                char c = text[i];
                if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v') {
                    ++i;
                    continue;
                }
                if (text.substr(i, 2) == "//") {
                    while (i < text.size() && text[i] != '\n') ++i;
                    continue;
                }
                if (text.substr(i, 2) == "/*") {
                    std::size_t e = text.find("*/", i + 2);
                    i = e == text.npos ? text.size() : e + 2;
                    continue;
                }
                token t;
                std::size_t start = i;
                // literal with an encoding prefix, or an identifier
                if (ident_start(c)) {
                    while (i < text.size() && ident_char(text[i])) ++i;
                    std::string_view word = text.substr(start, i - start);
                    bool prefix = word == "u8" || word == "u" || word == "U" || word == "L" || word == "R"
                                  || word == "u8R" || word == "uR" || word == "UR" || word == "LR";
                    if (prefix && i < text.size() && (text[i] == '"' || text[i] == '\'')) {
                        c = text[i];
                    } else {
                        t.kind = is_keyword(word) ? token_kind::keyword : token_kind::identifier;
                        t.spelling = word;
                        out.push_back(std::move(t));
                        continue;
                    }
                }
                if (c == '"' || c == '\'') {
                    bool raw = c == '"' && i > start && text[i - 1] == 'R';
                    if (raw) {
                        std::size_t open = text.find('(', i);
                        std::string close = ")" + std::string(text.substr(i + 1, open - i - 1)) + "\"";
                        std::size_t e = text.find(close, open);
                        i = e == text.npos ? text.size() : e + close.size();
                    } else {
                        ++i;
                        while (i < text.size() && text[i] != c) i += text[i] == '\\' ? 2 : 1;
                        ++i;
                    }
                    if (i > text.size()) i = text.size();
                    while (i < text.size() && ident_char(text[i])) ++i;  // user-defined suffix
                    t.kind = token_kind::literal;
                    t.spelling = text.substr(start, i - start);
                    out.push_back(std::move(t));
                    continue;
                }
                if ((c >= '0' && c <= '9') || (c == '.' && i + 1 < text.size() && text[i + 1] >= '0'
                                               && text[i + 1] <= '9')) {
                    // pp-number
                    ++i;
                    while (i < text.size()) {
                        char d = text[i];
                        if ((d == '+' || d == '-') && (text[i - 1] == 'e' || text[i - 1] == 'E'
                                                       || text[i - 1] == 'p' || text[i - 1] == 'P'))
                            ++i;
                        else if (ident_char(d) || d == '.' || (d == '\'' && i + 1 < text.size()
                                                               && ident_char(text[i + 1])))
                            ++i;
                        else
                            break;
                    }
                    t.kind = token_kind::literal;
                    t.spelling = text.substr(start, i - start);
                    out.push_back(std::move(t));
                    continue;
                }
                // punctuator: the longest spelling that matches
                std::size_t best = 0;
                for (std::string_view p: punctuator_spellings)
                    if (p.size() > best && text.substr(i, p.size()) == p) best = p.size();
                if (best == 2 && text.substr(i, 2) == "^^") best = 1;  // not a C++ punctuator outside reflection
                if (best) {
                    t.kind = token_kind::punctuator;
                    t.spelling = text.substr(i, best);
                    t.punct = punctuator_of_spelling(t.spelling);
                    i += best;
                } else {
                    t.kind = token_kind::unknown;
                    t.spelling = text.substr(i, 1);
                    ++i;
                }
                out.push_back(std::move(t));
            }
            return out;
        }
    }

    inline token_source::token_source(gtl::native::token_sequence s)
        : m_p(new details::native_tokens(s, 0, s.size())) {}

    constexpr token_source token_source::from_text(std::string_view text) {
        if (gtl::native::detail::current) {
            gtl::native::token_sequence s;
            s += text;
            return token_source(s);
        }
        return token_source(new details::lexed_tokens(details::lex(text)));
    }
#endif

    // ------------------------------------------------------------------------------------------- diagnostics

    enum class severity { error, warning, note };

    struct recorded_diagnostic {
        severity level;
        std::string message;
        std::string spelling;  // of the token it is at
    };

#if !METALIB_CONSTEVAL
    /// Diagnostics issued with no compiler to report them (the mock, unit tests), in order.
    inline std::vector<recorded_diagnostic> &recorded_diagnostics() {
        static std::vector<recorded_diagnostic> list;
        return list;
    }

    namespace details {
        inline void diagnose(severity level, token const &t, std::string_view msg) {
            if (t.native && gtl::native::detail::current) {
                std::string const m(msg);
                gtl::native::token const where(t.native);
                if (level == severity::error) gtl::native::error_at(where, m);
                else if (level == severity::warning) gtl::native::warning_at(where, m);
                else gtl::native::note_at(where, m);
                return;
            }
            recorded_diagnostics().push_back({level, std::string(msg), t.spelling});
        }
    }
#endif

#if METALIB_CONSTEVAL
    namespace details::meta_diagnostics {
        // std::meta::error_at and friends exist in compilers with the structured native interface (version 2);
        // found by argument-dependent lookup, so an older compiler still compiles this (and throws instead).
        template<typename T>
        consteval void issue(severity level, T const &t, std::string_view msg) {
            if constexpr (requires { error_at(t, msg); }) {
                if (level == severity::error) error_at(t, msg);
                else if (level == severity::warning) warning_at(t, msg);
                else note_at(t, msg);
            } else if (level == severity::error) {
                throw std::meta::exception(msg, ^^token_kind);
            }
        }
    }
#endif

    /// An error at the token: the program is ill-formed, evaluation goes on (throw to stop).
    METALIB_EVAL void error_at(token const &t, std::string_view msg) {
#if METALIB_CONSTEVAL
        details::meta_diagnostics::issue(severity::error, t.source, msg);
#else
        details::diagnose(severity::error, t, msg);
#endif
    }

    METALIB_EVAL void warning_at(token const &t, std::string_view msg) {
#if METALIB_CONSTEVAL
        details::meta_diagnostics::issue(severity::warning, t.source, msg);
#else
        details::diagnose(severity::warning, t, msg);
#endif
    }

    METALIB_EVAL void note_at(token const &t, std::string_view msg) {
#if METALIB_CONSTEVAL
        details::meta_diagnostics::issue(severity::note, t.source, msg);
#else
        details::diagnose(severity::note, t, msg);
#endif
    }
}
