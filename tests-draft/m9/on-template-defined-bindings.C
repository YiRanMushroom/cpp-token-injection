// P4380R1 §2.5 — on_template_defined hook injects tuple_size/tuple_element partial specializations into std and get into the template's namespace
// The paper's first version, as written.
// { dg-do run { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <cstddef>
#include <cstdint>
#include <meta>
#include <tuple>

// ------------------------- the library -------------------------
namespace lib {
    template <class T, template <class...> class Z>
    concept specializes = has_template_arguments(remove_cvref(^^T))
                      and template_of(remove_cvref(^^T)) == ^^Z;

    struct inject_bindings_t {
        consteval auto on_template_defined(std::meta::info tmpl) const -> void {
            // \(tmpl)<Ts...>: the entity token is a template-name.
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

            queue_injection(parent_of(tmpl), ^^{
                template <size_t I, ::lib::specializes<\(tmpl)> Self>
                constexpr auto get(Self&& self) -> decltype(auto) {
                    return (((Self&&)self).[: self.tuple_elements[I] :]);
                }
            });
        }
    };

    inline constexpr inject_bindings_t inject_bindings{};
}

// ------------------------- the user code -------------------------
namespace user {
    template <class T>
    class [[=lib::inject_bindings]] wide_result {
        T hi;
        T lo;

    public:
        constexpr wide_result(T hi, T lo) : hi(hi), lo(lo) { }

        static constexpr std::meta::info tuple_elements[] = {^^hi, ^^lo};
    };

    // DECISION NEEDED: when tokens queued by on_template_defined are injected.
    // Assumed: when the hook call finishes, so `get` is declared in `user`
    // right after the template definition and before any specialization.
    template <class T> concept has_get = requires (T t) { get<0>(t); };
    static_assert(has_get<wide_result<int>>);
}

static_assert(std::tuple_size_v<user::wide_result<std::uint64_t>> == 2); // works!
static_assert(std::is_same_v<std::tuple_element_t<0, user::wide_result<short>>, short>);

int main() {
    auto [hi, lo] = user::wide_result<std::uint64_t>(123, 456);
    if (hi != 123 || lo != 456) __builtin_abort();
}
