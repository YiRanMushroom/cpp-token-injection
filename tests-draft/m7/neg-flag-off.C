// P4380R1 §3.10, project form (receiver macro) — obj.name!(...) and ptr->name!(...) are recognised only with -fproc-macro
// PROJECT DESIGN.  The functions themselves are ordinary consteval functions
// and need only -ftoken-injection; the `!` syntax needs -fproc-macro.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

consteval auto twice(std::meta::token_sequence receiver, std::meta::token_sequence)
    -> std::meta::token_sequence {
  return ^^{ ((\(receiver)).m * 2) };
}

struct S { int m; };
constexpr S x{1};
constexpr const S* p = &x;

// Calling the function directly is fine without the flag.
static_assert(twice(^^{ x }, ^^{ }) == ^^{ ((x).m * 2) });

constexpr int a = x.twice!();           // { dg-error "" }
constexpr int b = p->twice!();          // { dg-error "" }
constexpr int c = x.m!();               // { dg-error "" }
constexpr int d = twice!(x);            // { dg-error "" }
