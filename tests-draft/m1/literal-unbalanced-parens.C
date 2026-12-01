// P4380R1 §2 — parentheses and square brackets need not be balanced; code need not be meaningful
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

constexpr auto t2 = ^^{ a += ( };
constexpr auto t3 = ^^{ ) ] [ ( };
constexpr auto t4 = ^^{ f(1, };
constexpr auto t5 = ^^{ [[ };
constexpr auto t6 = ^^{ < > >> :: -> ... };

static_assert(t2 != t3);
static_assert(t4 == ^^{ f ( 1 , });

// Two halves that are unbalanced on their own make a balanced whole.
static_assert(^^{ \(t4) 2 \(^^{ ) }) } == ^^{ f(1, 2) });

// A `)` among the tokens does not end an interpolation that precedes it: the
// interpolation ended at its own closing parenthesis.
constexpr int n = 1;
static_assert(^^{ g(\(n)) ) } == ^^{ g ( \(n) ) ) });
