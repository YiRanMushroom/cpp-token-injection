// The program: the generator and the macro run in native_lib through std::meta::native_call. With -DCASE=1 the
// macro gets a wrong argument: the error must point at the offending token.

#include <token_injection.hpp>

#include <cstdio>

METALIB_DECLARE_NATIVE_GENERATOR(getters);
extern "C" tin_result constant_native(tin_api const *, tin_seq, tin_seq *);

namespace geo {
    struct Inner {
        int a;
    };
}

struct Shape {
    geo::Inner in;
    float w;
    consteval { METALIB_INJECT_NATIVE(getters, ^^Shape); }
};

#if CASE == 1
consteval { std::meta::queue_injection(std::meta::native_call(^^constant_native, ^^{ 1, 2 })); }
#else
consteval { std::meta::queue_injection(std::meta::native_call(^^constant_native, ^^{ answer, 6 * 7 })); }
static_assert(answer == 42);
#endif

int main() {
    Shape s{{8}, 2.5f};
    std::printf("native: %d %g %d\n", s.get_in().a, s.get_w(), answer);
    return !(s.get_in().a == 8 && answer == 42);
}
