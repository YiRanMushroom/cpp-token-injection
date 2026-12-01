// project extension (plan §3.3) — default_argument_of throws std::meta::exception when there is no default argument, and rejects non-parameters
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -ftoken-reflections" }

#include <meta>

void f(int a, int b = 1);
struct S { int m = 1; };

consteval bool throws(std::meta::info r) {
  try { (void)default_argument_of(r); return false; }
  catch (const std::meta::exception&) { return true; }
}

// Catchable inside the constant evaluation...
static_assert(throws(parameters_of(^^f)[0]));
static_assert(!throws(parameters_of(^^f)[1]));
static_assert(throws(^^f));
static_assert(throws(^^int));
static_assert(throws(^^S::m));            // a member initializer is not a default argument
static_assert(throws(std::meta::info{}));

// ...and an error when it escapes.
constexpr auto t = default_argument_of(parameters_of(^^f)[0]);   // { dg-error "" }

// A token sequence is not a reflection any more (P4380R1 §4): passing one is a
// type error, not an exception.
constexpr auto u = default_argument_of(^^{ = 1 });                // { dg-error "" }
