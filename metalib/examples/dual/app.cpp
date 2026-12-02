// The program the generated code goes into (compile time). Built twice:
//   app_consteval: the compiler runs the generators of generators.hpp itself;
//   app_native (-DEXAMPLE_NATIVE): the compiler calls them in the shared library (generators_native.cpp)
//                through std::meta::native_call (-fnative-macro-lib=).
// The output is the same.

#include <metalib/dual/inject.hpp>

#ifdef EXAMPLE_NATIVE
METALIB_DECLARE_NATIVE_GENERATOR(accessors);
METALIB_DECLARE_NATIVE_GENERATOR(enum_to_string);
#define INJECT METALIB_INJECT_NATIVE
#define GENERATED METALIB_GENERATED_NATIVE
#else
#include "generators.hpp"
using example::accessors;
using example::enum_to_string;
#define INJECT METALIB_INJECT
#define GENERATED METALIB_GENERATED
#endif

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
        INJECT(accessors, ^^Shape);
    }
};

enum class color { red, green, blue };

consteval {
    INJECT(enum_to_string, ^^color);
}

// The generated code as text, to compare the two builds.
constexpr const char *shape_code = std::define_static_string(std::meta::display_string_of(GENERATED(accessors, ^^Shape)));
constexpr const char *color_code =
    std::define_static_string(std::meta::display_string_of(GENERATED(enum_to_string, ^^color)));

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
