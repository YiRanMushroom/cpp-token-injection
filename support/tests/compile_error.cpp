// A parse error of a compile-time macro is reported at the offending token (std::meta::error_at).
#include "shared.hpp"

consteval { std::meta::queue_injection(shared::constant(^^{ 1, 2 })); }

int main() {
}
