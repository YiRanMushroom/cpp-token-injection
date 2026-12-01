// P4380R1 §2 — interpolated expressions are evaluated each time the literal is evaluated, and may use non-constant locals of the enclosing constant evaluation
// (the paper does not restate this rule; its examples rely on it throughout,
// e.g. `id("f", k++)` in a loop in §2.1)
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

consteval auto numbered() {
  auto r = ^^{ };
  for (int i = 0; i < 3; ++i)          // `i` is not a constant expression here
    r = ^^{ \(r) \(std::meta::id("v", i)) };
  return r;
}
static_assert(numbered() == ^^{ v0 v1 v2 });

consteval auto twice_evaluated() {
  int n = 0;
  auto a = ^^{ \(std::meta::id("n", n)) };
  ++n;
  auto b = ^^{ \(std::meta::id("n", n)) };
  return ^^{ \(a) \(b) };
}
static_assert(twice_evaluated() == ^^{ n0 n1 });

// Side effects inside the interpolated expression happen once per evaluation
// of the literal, in order (§2.1 writes `\(id(name_prefix, k++))`).
consteval auto counted() {
  int k = 0;
  auto r = ^^{ };
  for (int i = 0; i < 3; ++i)
    r = ^^{ \(r) \(std::meta::id("p", k++)) };
  return ^^{ \(r) \(std::meta::id("end", k)) };
}
static_assert(counted() == ^^{ p0 p1 p2 end3 });

// A sequence already built is a value: later changes to the variables it was
// built from do not affect it.
consteval auto snapshot() {
  int n = 1;
  auto a = ^^{ \(std::meta::id("s", n)) };
  n = 2;
  return a;
}
static_assert(snapshot() == ^^{ s1 });
