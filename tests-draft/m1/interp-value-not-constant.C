// P4380R1 §2 — a token sequence literal is a constant expression only if its interpolated expressions are
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

int n = 3;
constexpr auto t = ^^{ int x = \(n); };  // { dg-error "" }

// The same holds for the arguments of std::meta::id.
constexpr auto u = ^^{ \(std::meta::id("v", n)) };  // { dg-error "" }
