// P4380R1 §2 — the contents are lexed only: tokens are neither parsed nor looked up where the literal is written
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

// The paper's first example: "This may not be valid C++, but it is a valid
// token sequence".
constexpr auto poem = ^^{
    if volatile or bitor
    try short break
    goto this private void, float
    and return new
};
static_assert(poem == poem);
static_assert(poem != ^^{ });

// None of these names are declared; none of this is grammatical.
constexpr auto t1 = ^^{ no_such_type no_such_var = no_such_fn(1, 2); };
constexpr auto t2 = ^^{ class class return return 1 2 3 . . . };
constexpr auto t3 = ^^{ template <typename> struct ; else };

// Inside a template the tokens are not subject to two-phase lookup either.
template <class T>
consteval auto in_template() {
  return ^^{ T::nonexistent<<<>>> typename typename };
}
static_assert(in_template<int>() == in_template<int>());
// `T` in the literal is the identifier token, not the template argument.
static_assert(in_template<int>() == in_template<long>());
