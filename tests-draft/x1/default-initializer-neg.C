// project extension (plan §3.3) — default_initializer_of throws when the member has no initializer or is not a non-static data member
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -ftoken-reflections" }

#include <meta>

struct S {
  int none;
  int with = 1;
  static constexpr int stat = 2;
  static inline int stat_inline = 3;
  void f(int p = 4);
};
int global = 5;

consteval bool throws(std::meta::info r) {
  try { (void)default_initializer_of(r); return false; }
  catch (const std::meta::exception&) { return true; }
}

static_assert(!throws(^^S::with));
static_assert(throws(^^S::none));
// DECISION NEEDED: static data members and namespace-scope variables — the plan
// says "non-static data member"; these have initializers too.  Assumed rejected.
static_assert(throws(^^S::stat));
static_assert(throws(^^S::stat_inline));
static_assert(throws(^^global));
static_assert(throws(parameters_of(^^S::f)[0]));
static_assert(throws(^^S));
static_assert(throws(^^S::f));

constexpr auto t = default_initializer_of(^^S::none);   // { dg-error "" }
