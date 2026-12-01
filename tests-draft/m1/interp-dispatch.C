// P4380R1 §2 — the single interpolator \(e) is dispatched on the type of e: sequence, reflection, other value
// Under P3294R2 this was the "alternate" design (§4.2.1) and the draft sat in
// not-planned.  M1 covers three of the four cases; the `token` / `operators` /
// `punctuator` case and conversions from class types need the M2 type model.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

// A non-template way to name the type of a sequence that works both in M1
// (an info kind) and from M2 on (std::meta::token_sequence).
using seq_t = decltype(^^{ });

// Case 1: e is a token sequence -> its tokens, in place.
constexpr auto seq = ^^{ a b };
static_assert(^^{ \(seq) } == ^^{ a b });
static_assert(^^{ \(seq) } == seq);
static_assert(^^{ \(^^{ }) } == ^^{ });

// Case 2: e is any other reflection -> one artificial token whose meaning is
// what e represents.  §2: `\(^^int)` "is the type int (note: it is not the
// keyword int)".
// DECISION NEEDED: equality of entity tokens — the paper does not say how an
// artificial entity token compares.  Assumed: equal to another entity token
// iff the reflections compare equal, and never equal to written tokens.
static_assert(^^{ \(^^int) } != ^^{ int });
static_assert(^^{ \(^^int) } == ^^{ \(^^int) });
static_assert(^^{ \(^^int) } != ^^{ \(^^long) });

// In M1 a sequence is itself an `info` kind, so case 1 must be tested before
// case 2: a sequence is never turned into a single entity token.
static_assert(^^{ x \(seq) y } == ^^{ x a b y });

// Case 4: anything else -> one token whose meaning is the value of e.
static_assert(^^{ \(42) } == ^^{ \(42) });
static_assert(^^{ \(42) } != ^^{ 42 });
static_assert(^^{ \(42) } != ^^{ \(^^int) });

// The three kinds side by side, in the shape of the P3294R2 §4.2.1 example.
// The dispatch uses the static type of each expression.
consteval seq_t f(seq_t e, std::meta::info type, int val) {
  return ^^{
    auto \(std::meta::id("_", 1)) = \(e);   // identifier token; token sequence
    \(type) v = \(val);                     // entity token; value token
  };
}
static_assert(f(^^{ g(1) }, ^^int, 3) == f(^^{ g(1) }, ^^int, 3));
static_assert(f(^^{ g(1) }, ^^int, 3) != f(^^{ g(2) }, ^^int, 3));
static_assert(f(^^{ g(1) }, ^^int, 3) != f(^^{ g(1) }, ^^long, 3));
static_assert(f(^^{ g(1) }, ^^int, 3) != f(^^{ g(1) }, ^^int, 4));
static_assert(f(^^{ g(1) }, ^^int, 3) != ^^{ auto _1 = g(1); int v = 3; });
