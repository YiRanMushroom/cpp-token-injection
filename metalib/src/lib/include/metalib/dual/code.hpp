#pragma once

// metalib::code: the code a generator produces, in every backend.
//
//   out << "int get_" << m.get_identifier() << "() const { return " << m << "; }\n";
//
// Text pieces are joined first and lexed when an entity (a metalib handle) follows or when the result is taken,
// so "get_" << name gives one identifier in every backend. A handle becomes an entity token: it names that
// entity wherever the code is injected, whatever is visible there.
//
//   consteval: std::meta::token_sequence (std::meta::tokenize for text, ^^{ \(r) } for an entity)
//   native:    tin::token_sequence (seq_append_text, seq_append_entity)
//   mock:      pieces of text and entities; str() writes an entity as \(qualified name)

#include <charconv>
#include <concepts>
#include <metalib/dual/meta.hpp>
#include <metalib/handle.hpp>
#include <string>
#include <string_view>
#include <vector>

#if METALIB_NATIVE
#include <token_injection_native.hpp>
#endif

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

        template<typename CharT>
        METALIB_EVAL code &operator<<(basic_string_literal<CharT> const &text)
            requires std::same_as<CharT, char>
        {
            return *this << text.view();
        }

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
#elif METALIB_NATIVE
            sequence() += tin::info(h.info.id);
#else
            m_pieces.push_back({{}, h.info});
#endif
            return *this;
        }

        /// The code of another builder, appended.
        METALIB_EVAL code &operator<<(code other) {
            flush();
            other.flush();
#if METALIB_CONSTEVAL
            m_tokens += other.m_tokens;
#elif METALIB_NATIVE
            sequence() += other.sequence();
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
#elif METALIB_NATIVE
        tin::token_sequence tokens() {
            flush();
            return sequence();
        }
#else
        struct piece {
            std::string text;  // text, or empty for an entity
            meta::info entity{};
        };

        std::vector<piece> const &pieces() {
            flush();
            return m_pieces;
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
#elif METALIB_NATIVE
            sequence() += m_pending;
#else
            m_pieces.push_back({m_pending, {}});
#endif
            m_pending.clear();
        }

        std::string m_pending;
#if METALIB_CONSTEVAL
        std::meta::token_sequence m_tokens;
#elif METALIB_NATIVE
        // created on first use: a sequence needs the API of the running native call
        tin::token_sequence &sequence() {
            if (!m_sequence) {
                m_sequence.emplace();
            }
            return *m_sequence;
        }
        std::optional<tin::token_sequence> m_sequence;
#else
        std::vector<piece> m_pieces;
#endif
    };
}
