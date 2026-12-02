#pragma once

#include <compare>
#include <concepts>
#include <cstddef>
#include <metalib/dual/meta.hpp>
#include <ranges>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>
#include <deque>
#include <vector>
#include <metalib/encoding.hpp>

namespace metalib::inline core {
    template<typename T>
    struct array_literal : std::ranges::view_interface<array_literal<T>> {
        T const *pointer = nullptr;
        std::size_t length = 0;

        constexpr array_literal() = default;

        template<std::ranges::input_range R>
            requires (!std::same_as<std::remove_cvref_t<R>, array_literal>)
                     && std::convertible_to<std::ranges::range_reference_t<R>, T>
        METALIB_EVAL array_literal(R &&range) {
            std::span<T const> array;
#if !METALIB_CONSTEVAL
            // run time: the elements are kept for the life of the program, like a static array
            static std::deque<std::vector<T>> pool;
            std::vector<T> &kept = pool.emplace_back();
            for (auto &&element: range) {
                kept.push_back(static_cast<T>(std::forward<decltype(element)>(element)));
            }
            array = kept;
#else
            if constexpr (std::same_as<std::ranges::range_value_t<R>, T>) {
                array = std::define_static_array(std::forward<R>(range));
            } else {
                array = std::define_static_array(std::forward<R>(range) | std::views::transform([](auto &&element) -> T {
                    return static_cast<T>(std::forward<decltype(element)>(element));
                }));
            }
#endif
            pointer = array.data();
            length = array.size();
        }

        constexpr T const *begin() const {
            return pointer;
        }

        constexpr T const *end() const {
            return pointer + length;
        }

        constexpr operator std::span<T const>() const {
            return {pointer, length};
        }
    };

    template<std::ranges::input_range R>
    array_literal(R &&) -> array_literal<std::ranges::range_value_t<R>>;

    template<typename CharT>
    struct basic_string_literal {
        CharT const *pointer = null_terminator;
        std::size_t length = 0;

        static constexpr CharT null_terminator[1] = {};

        constexpr basic_string_literal() = default;

        METALIB_EVAL_CONSTEXPR basic_string_literal(std::basic_string_view<CharT> text)
            : pointer(details::static_text(text)), length(text.size()) {
        }

        METALIB_EVAL_CONSTEXPR basic_string_literal(CharT const *text) : basic_string_literal(std::basic_string_view<CharT>(text)) {
        }

        constexpr std::basic_string_view<CharT> view() const {
            return {pointer, length};
        }

        constexpr operator std::basic_string_view<CharT>() const {
            return view();
        }

        constexpr CharT const *c_str() const {
            return pointer;
        }

        constexpr CharT const *data() const {
            return pointer;
        }

        constexpr std::size_t size() const {
            return length;
        }

        constexpr bool empty() const {
            return length == 0;
        }

        constexpr CharT const *begin() const {
            return pointer;
        }

        constexpr CharT const *end() const {
            return pointer + length;
        }

        constexpr CharT operator[](std::size_t i) const {
            return pointer[i];
        }

        friend constexpr bool operator==(std::basic_string_view<CharT> a, std::basic_string_view<CharT> b) {
            return a == b;
        }

        friend constexpr auto operator<=>(std::basic_string_view<CharT> a, std::basic_string_view<CharT> b) {
            return a <=> b;
        }
    };

    using string_literal = basic_string_literal<char>;
    using u8string_literal = basic_string_literal<char8_t>;
}

template<typename T>
constexpr bool std::ranges::enable_borrowed_range<metalib::array_literal<T>> = true;

template<typename CharT>
constexpr bool std::ranges::enable_borrowed_range<metalib::basic_string_literal<CharT>> = true;
