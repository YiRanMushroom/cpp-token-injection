// P4380R1 §2 — the contents are lexed: whitespace and comments only separate tokens and do not affect equality
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

constexpr auto t1 = ^^{ hello  = /* world */   "world" };
constexpr auto t2 = ^^{ /* again */ hello="world" };
static_assert(t1 == t2);

constexpr auto t3 = ^^{
  hello   // line comment
  =
  "world"
};
static_assert(t1 == t3);
