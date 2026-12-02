// The compiler runs each generator both ways in one translation unit, consteval (metalib::generate) and native
// (std::meta::native_call into the library), and checks that the token sequences are spelled the same.
// Compiled with -DMETALIB_BACKEND=consteval and -fnative-macro-lib= of the library; every check is a
// static_assert.

#include "generators.hpp"

#include <token_injection_native.h>

extern "C" tin_result accessors_native(tin_api const *, tin_seq, tin_seq *);
extern "C" tin_result enum_to_string_native(tin_api const *, tin_seq, tin_seq *);

namespace geo {
    struct Inner {
        int a;
    };
}

struct Shape {
    geo::Inner in;
    float w;
};

enum class color { red, green, blue };

consteval bool same(std::meta::token_sequence a, std::meta::token_sequence b) {
    return std::meta::display_string_of(a) == std::meta::display_string_of(b) && a.size() == b.size();
}

static_assert(same(metalib::generate(example::accessors, ^^Shape),
                      std::meta::native_call(^^accessors_native, ^^{ \(^^Shape) })));
static_assert(same(metalib::generate(example::enum_to_string, ^^color),
                      std::meta::native_call(^^enum_to_string_native, ^^{ \(^^color) })));

int main() {
}
