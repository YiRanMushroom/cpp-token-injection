// P4380R1 §2 — the expression inside \(e) is parsed (and names in it looked up) where the literal is written, unlike the surrounding tokens
// (not restated by R1; it follows from interpolation being "for some expression
// e" while "no parsing happens until injection" for the rest.  The exception
// is an interpolation inside a nested literal: interp-nested-literal.C.)
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

consteval auto ok() {
  return ^^{ undeclared_a + undeclared_b };          // fine: plain tokens
}

consteval auto bad1() {
  return ^^{ int x = \(undeclared_name); };          // { dg-error "" }
}

consteval auto bad2() {
  return ^^{ \(std::meta::id(also_undeclared)) };    // { dg-error "" }
}

consteval auto bad3() {
  return ^^{ \(1 +) };                               // { dg-error "" }
}
