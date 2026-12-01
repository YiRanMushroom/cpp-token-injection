// P4380R1 §2.5 — inject_members returns the tokens to add to the class: structured bindings with a member get
// The paper's second ("tighter") version, as written.
// { dg-do run { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <cstddef>
#include <cstdint>
#include <meta>
#include <tuple>

struct inject_bindings_t {
    consteval auto on_template_defined(std::meta::info tmpl) const -> void {
        queue_injection(^^std, ^^{
            template <class... Ts>
            struct tuple_size<\(tmpl)<Ts...>>
                : integral_constant<size_t, size(\(tmpl)<Ts...>::tuple_elements)>
            { };

            template <size_t I, class... Ts>
            struct tuple_element<I, \(tmpl)<Ts...>> {
                using type = [: type_of(\(tmpl)<Ts...>::tuple_elements[I]) :];
            };
        });
    }

    // The parameter is unnamed: the tokens are fixed.  They start with an
    // access specifier and refer to a member (tuple_elements) of the class
    // they land in.
    consteval auto inject_members(std::meta::info) const -> std::meta::token_sequence {
        return ^^{
            public:
            template <size_t I, class Self>
            constexpr auto get(this Self&& self) -> decltype(auto) {
                return (((Self&&)self).[: tuple_elements[I] :]);
            }
        };
    }
};

inline constexpr inject_bindings_t inject_bindings{};

template <class T>
class [[=inject_bindings]] wide_result {
    T hi;
    T lo;

public:
    constexpr wide_result(T hi, T lo) : hi(hi), lo(lo) { }

    static constexpr std::meta::info tuple_elements[] = {^^hi, ^^lo};
};

static_assert(std::tuple_size_v<wide_result<std::uint64_t>> == 2);
static_assert(wide_result<int>(1, 2).get<1>() == 2);

// The class body ends in a private section; `public:` in the returned tokens
// makes get accessible all the same.
template <class T>
class [[=inject_bindings]] ends_private {
public:
    static constexpr ends_private make(T v) { return ends_private(v); }
private:
    T a;
    static constexpr std::meta::info tuple_elements[] = {^^a};
    constexpr ends_private(T a) : a(a) { }
};
static_assert(ends_private<int>::make(7).get<0>() == 7);

int main() {
    auto [hi, lo] = wide_result<std::uint64_t>(123, 456);
    if (hi != 123 || lo != 456) __builtin_abort();
}
