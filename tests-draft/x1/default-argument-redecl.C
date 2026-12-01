// project extension (plan §3.3) — default arguments added by a later redeclaration
// DECISION NEEDED: which declaration supplies a default argument — the plan does
// not say which declaration is consulted.  P3096 merges default arguments across
// declarations for has_default_argument; assumed default_argument_of follows it
// and sees whatever is visible at the point of the query.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -ftoken-reflections" }

#include <meta>

void f(int a, int b);

consteval bool has_none(std::meta::info p) {
  try { (void)default_argument_of(p); return false; }
  catch (const std::meta::exception&) { return true; }
}
static_assert(has_none(parameters_of(^^f)[1]));

void f(int a, int b = 7);
static_assert(default_argument_of(parameters_of(^^f)[1]) == ^^{ 7 });
static_assert(has_none(parameters_of(^^f)[0]));

void f(int a = 6, int b);
static_assert(default_argument_of(parameters_of(^^f)[0]) == ^^{ 6 });
static_assert(default_argument_of(parameters_of(^^f)[1]) == ^^{ 7 });

void f(int a, int b) {}      // the definition repeats neither
static_assert(default_argument_of(parameters_of(^^f)[0]) == ^^{ 6 });
