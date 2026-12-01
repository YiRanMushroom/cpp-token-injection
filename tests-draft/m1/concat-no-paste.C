// P4380R1 §2 — joining sequences by interpolation keeps token identity; adjacent tokens are never pasted
// (the `+` / `+=` form of the same check belongs to m2)
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

constexpr auto t1 = ^^{ abc };
constexpr auto t2 = ^^{ def };
constexpr auto t3 = ^^{ \(t1) \(t2) };
static_assert(t3 != ^^{ abcdef });
static_assert(t3 == ^^{ abc def });

// Same for punctuators and numbers.
constexpr auto gt = ^^{ > };
static_assert(^^{ \(gt) \(gt) } != ^^{ >> });
static_assert(^^{ \(gt) \(gt) } == ^^{ > > });
constexpr auto one = ^^{ 1 };
static_assert(^^{ \(one) \(one) } != ^^{ 11 });
static_assert(^^{ \(one) \(one) } == ^^{ 1 1 });
// No whitespace between the interpolations still means two tokens.
static_assert(^^{ \(t1)\(t2) } == ^^{ abc def });
// An interpolated sequence does not fuse with a written neighbour either.
static_assert(^^{ abc\(t2) } == ^^{ abc def });
static_assert(^^{ \(gt)> } == ^^{ > > });
