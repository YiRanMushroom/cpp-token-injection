// The program the generated code goes into. Built twice:
//   -DMETALIB_BACKEND=consteval: the compiler runs the generators of generators.hpp itself;
//   -DMETALIB_BACKEND=native:    the compiler calls them in the shared library (generators_native.cpp)
//                                through std::meta::native_call (-fnative-macro-lib=).
// The output is the same.

#include <metalib/dual/inject.hpp>

#if METALIB_CONSTEVAL
#include "generators.hpp"
using example::accessors;
using example::enum_to_string;
#endif

METALIB_DECLARE_GENERATOR(accessors);
METALIB_DECLARE_GENERATOR(enum_to_string);

#include <cstdio>

namespace geo {
    struct Inner {
        int a;
    };
}

// Inner is not visible by its name inside Shape; the accessors name it through entity tokens.
struct Shape {
    geo::Inner in;
    float w;

    consteval {
        METALIB_INJECT(accessors, ^^Shape);
    }
};

enum class color { red, green, blue };

consteval {
    METALIB_INJECT(enum_to_string, ^^color);
}

// The generated code as text, to compare the two builds.
constexpr const char *shape_code = std::define_static_string(std::meta::display_string_of(METALIB_GENERATED(accessors, ^^Shape)));
constexpr const char *color_code =
    std::define_static_string(std::meta::display_string_of(METALIB_GENERATED(enum_to_string, ^^color)));

int main() {
    Shape s{{7}, 1.5f};
    s.set_w(2.5f);
    s.set_in(geo::Inner{8});
    std::printf("shape: %d %g\n", s.get_in().a, s.get_w());
    std::printf("color: %s %s %s (%d)\n", to_string(color::red), to_string(color::green), to_string(color::blue),
                enumerator_count(color{}));
    std::printf("--- accessors(Shape)\n%s\n--- enum_to_string(color)\n%s\n", shape_code, color_code);
    return !(s.get_in().a == 8 && s.get_w() == 2.5f && to_string(color::blue)[0] == 'b');
}
