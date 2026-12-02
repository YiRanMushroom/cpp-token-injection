// token_injection.hpp at compile time: the generator and the macro of shared.hpp run in the compiler.

#include "shared.hpp"

#include <cstdio>

namespace geo {
    struct Inner {
        int a;
    };
}

struct Shape {
    geo::Inner in;
    float w;
    consteval { METALIB_INJECT(shared::getters, ^^Shape); }
};

consteval { std::meta::queue_injection(shared::constant(^^{ answer, 6 * 7 })); }
static_assert(answer == 42);

// metalib's compile-time-only parts are there too
constexpr metalib::class_type shape = metalib::reflect<^^Shape>;
static_assert(shape.get_members<metalib::data_member>().size() == 2);

// adapters and tokens
static_assert(metalib::from<metalib::class_type>(^^Shape) == shape);
static_assert(!metalib::try_from<metalib::enum_type>(^^Shape).has_value());
static_assert(metalib::token_source(^^{ a :: b }).size() == 3);
static_assert(metalib::token_source(^^{ a :: b })[1].is_punct(metalib::punctuator::colon_colon));
static_assert(std::meta::display_string_of(shared::constant(^^{ x, f(1, 2) }).tokens())
              == "constexpr auto x = f(1, 2);");
static_assert(cppsyn::lit_str::from_spelling(R"("a\n" "b")").value() == "a\nb");

// the entity behind an entity token (std::meta::entity_of), and the adapter from a token
static_assert(metalib::token_source(^^{ \(^^Shape) })[0].entity == ^^Shape);
static_assert(metalib::from<metalib::class_type>(metalib::token_source(^^{ \(^^Shape) })[0]) == shape);
static_assert(metalib::try_from<metalib::class_type>(metalib::token_source(^^{ x })[0]).error().message()
              == "token 'x' is not an entity token");
static_assert(metalib::token_source(^^{ \(42) })[0].value_text == "42");

int main() {
    Shape s{{8}, 2.5f};
    std::printf("compile time: %d %g %d\n", s.get_in().a, s.get_w(), answer);
    return !(s.get_in().a == 8 && answer == 42);
}
