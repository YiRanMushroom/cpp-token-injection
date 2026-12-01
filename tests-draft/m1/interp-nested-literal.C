// P4380R1 §3.10 — a literal written inside another one: an interpolation belongs to the innermost literal that contains it
// §3.10: the inner `\(level)` "isn't trying to immediately interpolate (which
// would fail, as there is no level variable)"; it is evaluated when the inner
// literal is evaluated, i.e. after the outer tokens have been injected.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

// The inner `^^{ ... }` is plain tokens of the outer literal (it is balanced,
// so that is always possible).
constexpr auto outer = ^^{ constexpr auto inner = ^^{ a b }; };
static_assert(outer != ^^{ a b });
static_assert(outer == ^^{ constexpr auto inner = ^^{ a b }; });

// A literal used inside an interpolation's EXPRESSION is an ordinary nested
// expression and is evaluated with it.
static_assert(^^{ x \(^^{ y z }) } == ^^{ x y z });
static_assert(^^{ \(^^{ \(^^{ deep }) }) } == ^^{ deep });

// Interpolation inside the inner literal: NOT evaluated by the outer one.
// `n` is not substituted, so the result does not depend on it and is not the
// sequence with `v1` written out.
consteval auto gen(int n) {
  return ^^{ auto t = ^^{ \(std::meta::id("v", n)) }; };
}
static_assert(gen(1) != ^^{ auto t = ^^{ v1 }; });
// DECISION NEEDED: equality of unevaluated inner interpolations — a sequence
// can now contain an interpolation that has not been evaluated; the paper does
// not say how such tokens compare.  Assumed: the same literal evaluated twice
// gives equal sequences.
static_assert(gen(1) == gen(2));

// Because the inner interpolation is not evaluated here, the names in it need
// not exist where the outer literal is written (the §3.10 `level` case).
consteval auto later() {
  return ^^{
    constexpr int level = 3;
    constexpr auto inner = ^^{ int x = \(level); };
  };
}
static_assert(later() == later());

// An interpolation directly in the outer literal is still evaluated by it,
// even when it stands next to an inner literal (`m` is deliberately not
// declared: it belongs to the inner literal's interpolation).
consteval auto mixed(int n) {
  return ^^{ auto \(std::meta::id("t", n)) = ^^{ \(std::meta::id("v", m)) }; };
}
static_assert(mixed(1) != mixed(2));
static_assert(^^{ \(mixed(7)) } == mixed(7));
