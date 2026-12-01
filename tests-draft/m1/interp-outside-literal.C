// P4380R1 §2 — interpolation exists only inside a token sequence literal
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

constexpr int x = 1;
constexpr int y = \(x);                // { dg-error "" }
constexpr auto z = \(^^{ a });         // { dg-error "" }
