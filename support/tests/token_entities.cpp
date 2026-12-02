// metalib::token at compile time: the entity and value behind bound tokens (std::meta::entity_of / constant_of,
// branch native-structured). Every check is a static_assert.

#include <token_injection.hpp>

struct Shape {
    int a;
};

constexpr metalib::class_type shape = metalib::reflect<^^Shape>;
// the entity behind an entity token (std::meta::entity_of), and the adapter from a token
static_assert(metalib::token_source(^^{ \(^^Shape) })[0].entity == ^^Shape);
static_assert(metalib::from<metalib::class_type>(metalib::token_source(^^{ \(^^Shape) })[0]) == shape);
static_assert(metalib::try_from<metalib::class_type>(metalib::token_source(^^{ x })[0]).error().message()
              == "token 'x' is not an entity token");
static_assert(metalib::token_source(^^{ \(42) })[0].value_text == "42");

int main() {
}
