// P4380R1 §2 — without -ftoken-injection, `^^{` is not a token sequence literal
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection" }

#include <meta>

constexpr auto t = ^^{ a + b };  // { dg-error "" }
