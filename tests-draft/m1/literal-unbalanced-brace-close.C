// P4380R1 §2 — the literal ends at the first unmatched closing brace; what follows is ordinary code
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

constexpr auto t = ^^{ abc } def };  // { dg-error "" }
