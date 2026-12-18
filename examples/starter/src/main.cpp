// The three extensions, one small example each: reflection, a macro, a
// decorator.
#include <meta>
#include <print>
#include <string_view>
#include <type_traits>

using namespace std::meta;

// Reflection (-freflection): the name of an enumerator.
template <class E>
    requires std::is_enum_v<E>
constexpr std::string_view to_string(E e) {
    template for (constexpr info en : define_static_array(enumerators_of(^^E)))
        if (e == [:en:])
            return identifier_of(en);
    return "<unnamed>";
}

enum class color { red, green, blue };

// A macro (-ftoken-injection): square!(x) becomes ((x) * (x)).
consteval token_sequence square_impl(token_sequence /*receiver*/,
                                     token_sequence args) {
    return ^^{ ((\(args)) * (\(args))) };
}
consteval square!(...) = square_impl;

// A decorator (-fdecorators): @with_id adds a member to the class.
consteval decorator_result with_id(info) {
    return add_members(^^{ int id = 42; });
}

@with_id struct widget {
    std::string_view name = "w";
};

int main() {
    widget w;
    std::println("{} {} {} {}", to_string(color::green), square!(1 + 2), w.name,
                 w.id);
}
