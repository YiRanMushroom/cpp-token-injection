#pragma once

// metalib::code: the code a generator produces, in both modes.
//
//   out << "int get_" << m.get_identifier() << "() const { return " << m << "; }\n";
//
// Text pieces are joined first and lexed when something else follows or when the result is taken, so
// "get_" << name gives one identifier in every mode. A handle becomes an entity token: it names that entity
// wherever the code is injected, whatever is visible there. A token or a token_source (cppsyn nodes) is copied
// as it is (entity and value tokens stay what they are).
//
//   compile time: std::meta::token_sequence (tokenize for text, ^^{\(r)} for an entity)  -> tokens()
//   run time:     pieces (text, entity, token of the compiler); tokens() makes a gtl::native::token_sequence inside a
//                 native call, str() writes the text with an entity as \(display string)

#include <charconv>
#include <concepts>
#include <metalib/dual/meta.hpp>
#include <metalib/dual/token.hpp>
#include <metalib/handle.hpp>
#include <metalib/literal.hpp>
#include <string>
#include <string_view>
#include <vector>

namespace metalib::inline core {
    class code {
    public:
        METALIB_EVAL code() = default;

        METALIB_EVAL code &operator<<(std::string_view text) {
            m_pending += text;
            return *this;
        }

        METALIB_EVAL code &operator<<(char const *text) { return *this << std::string_view(text); }

        METALIB_EVAL code &operator<<(std::string const &text) { return *this << std::string_view(text); }

        METALIB_EVAL code &operator<<(string_literal const &text) { return *this << text.view(); }

        template<std::integral I>
            requires (!std::same_as<I, char> && !std::same_as<I, bool>)
        METALIB_EVAL code &operator<<(I n) {
            char digits[24]{};
            m_pending.append(digits, std::to_chars(digits, digits + sizeof digits, n).ptr);
            return *this;
        }

        /// An entity token for the reflection.
        METALIB_EVAL code &operator<<(handle const &h) {
            flush();
#if METALIB_CONSTEVAL
            meta::info r = h.info;
            m_tokens += ^^{\(r)};  // no space: an entity token of tin_api has no preceding whitespace either
#else
            m_pieces.push_back({{}, h.info, 0});
#endif
            return *this;
        }

        /// One token, as it is.
        METALIB_EVAL code &operator<<(token const &t) {
#if METALIB_CONSTEVAL
            flush();
            m_tokens += t.source;
#else
            if (t.native) {
                flush();
                m_pieces.push_back({{}, {}, t.native});
            } else if (t.entity.id) {
                flush();
                m_pieces.push_back({{}, t.entity, 0});
            } else {
                // a lexed token: its spelling, kept apart from the next one
                m_pending += t.spelling;
                m_pending += ' ';
            }
#endif
            return *this;
        }

        /// The tokens of a source (a cppsyn node), as they are.
        METALIB_EVAL code &operator<<(token_source const &s) {
#if METALIB_CONSTEVAL
            flush();
            m_tokens += s.sequence();
#else
            for (std::size_t i = 0; i < s.size(); ++i) *this << s[i];
#endif
            return *this;
        }

        /// The code of another builder, appended.
        METALIB_EVAL code &operator<<(code other) {
            flush();
            other.flush();
#if METALIB_CONSTEVAL
            m_tokens += other.m_tokens;
#else
            m_pieces.insert(m_pieces.end(), other.m_pieces.begin(), other.m_pieces.end());
#endif
            return *this;
        }

#if METALIB_CONSTEVAL
        consteval std::meta::token_sequence tokens() {
            flush();
            return m_tokens;
        }

        consteval operator std::meta::token_sequence() { return tokens(); }
#else
        struct piece {
            std::string text;          // text to lex
            meta::info entity{};       // or an entity token
            std::uint32_t native = 0;  // or a token of the compiler
        };

        std::vector<piece> const &pieces() {
            flush();
            return m_pieces;
        }

        /// A sequence of the compiler (inside a native call).
        gtl::native::token_sequence tokens() {
            flush();
            gtl::native::token_sequence out;
            for (piece const &p: m_pieces) {
                if (p.entity.id) out += gtl::native::info(p.entity.id);
                else if (p.native) out += gtl::native::token(p.native);
                else out += p.text;
            }
            return out;
        }

        /// The text, an entity written as \(its display string).
        std::string str() {
            flush();
            std::string out;
            for (piece const &p: m_pieces) {
                if (p.entity.id) {
                    out += "\\(";
                    out += meta::display_string_of(p.entity);
                    out += ")";
                } else if (p.native) {
                    gtl::native::token t(p.native);
                    out += t.spelling().value_or("?");
                    out += ' ';
                } else {
                    out += p.text;
                }
            }
            return out;
        }
#endif

    private:
        METALIB_EVAL void flush() {
            if (m_pending.empty()) {
                return;
            }
#if METALIB_CONSTEVAL
            m_tokens += std::meta::tokenize(std::string_view(m_pending));
#else
            m_pieces.push_back({m_pending, {}, 0});
#endif
            m_pending.clear();
        }

        std::string m_pending;
#if METALIB_CONSTEVAL
        std::meta::token_sequence m_tokens;
#else
        std::vector<piece> m_pieces;
#endif
    };
}
