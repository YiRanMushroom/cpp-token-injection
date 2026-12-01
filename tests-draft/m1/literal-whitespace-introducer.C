// P4380R1 §2 — the introducer is the two tokens `^^` and `{`; whitespace between them is allowed
// DECISION NEEDED: whitespace in the introducer — the paper writes `^^{`
// everywhere and `^^ { }` only once, in a comment in §4.1; no rule is stated.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

constexpr auto t1 = ^^{ a };
constexpr auto t2 = ^^ { a };
constexpr auto t3 = ^^
  {
    a
  };
static_assert(t1 == t2);
static_assert(t1 == t3);
