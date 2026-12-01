// project extension (plan §3.3) — the four token-reflection functions exist only with -ftoken-reflections
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

int f(int a = 1) { return a; }
struct S { int m = 1; S() : m(2) {} };

constexpr auto t1 = function_body_of(^^f);                              // { dg-error "" }
constexpr auto t2 = default_argument_of(parameters_of(^^f)[0]);         // { dg-error "" }
constexpr auto t3 = default_initializer_of(^^S::m);                     // { dg-error "" }
constexpr auto t4 = std::meta::member_initializers_of(^^S);             // { dg-error "" }
