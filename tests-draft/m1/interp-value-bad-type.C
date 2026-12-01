// P4380R1 §2 — \(e) for "anything else" inserts a token meaning the value of e, so e must have a value that a token can hold
// DECISION NEEDED: types accepted by value interpolation — §2 puts no limit on
// the type of e in the fourth dispatch case.  Certain: `void` has no value.
// Assumed here: a type that is not structural (cannot be a constant template
// argument either) is rejected.  The accepted side is in interp-value.C.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

void f();
constexpr auto t1 = ^^{ \(f()) };              // { dg-error "" }

struct NonStructural {
  constexpr NonStructural(int v) : v(v) { }
private:
  int v;
};
constexpr auto t2 = ^^{ \(NonStructural(1)) }; // { dg-error "" }

// A braced-init-list is not an expression.
constexpr auto t3 = ^^{ \({1, 2}) };           // { dg-error "" }

// Neither is a type.
constexpr auto t4 = ^^{ \(int) };              // { dg-error "" }
