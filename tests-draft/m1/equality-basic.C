// P4380R1 §2 — token sequences compare equal iff they hold the same tokens in the same order
// DECISION NEEDED: token equality criterion — §2 and §4.1 give `==` but not what
// makes two tokens equal.  Assumed: token kind plus spelling (so `1` != `1u`,
// `0x10` != `16`).  Alternative tokens (`and` vs `&&`) and digraphs are not tested.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

static_assert(^^{ a + b } == ^^{ a + b });
static_assert(^^{ a + b } != ^^{ b + a });
static_assert(^^{ a + b } != ^^{ a + b + });
static_assert(^^{ a } != ^^{ A });
static_assert(^^{ 1 } != ^^{ 1u });        // spelling matters, not value
static_assert(^^{ 0x10 } != ^^{ 16 });
static_assert(^^{ "a" } != ^^{ 'a' });
static_assert(^^{ >> } != ^^{ > > });      // one token versus two
static_assert(^^{ } == ^^{ });

// Equality is by content, not by where the literal was written or how the
// value was produced.
constexpr auto x = ^^{ a + b };
constexpr auto y = x;                      // a copy
static_assert(x == y);
consteval auto make() { return ^^{ a + b }; }
static_assert(make() == x);
static_assert(!(make() != x));
