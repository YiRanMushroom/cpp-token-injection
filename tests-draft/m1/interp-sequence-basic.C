// P4380R1 §2 — \(e) with e a (possibly empty) token sequence expands it in place
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

// A non-template way to name the type of a sequence that works both in M1
// (an info kind) and from M2 on (std::meta::token_sequence).
using seq = decltype(^^{ });

constexpr auto args = ^^{ a, b, c };
static_assert(^^{ T{\(args)} } == ^^{ T{a, b, c} });

constexpr auto none = ^^{ };
static_assert(^^{ T{\(none)} } == ^^{ T{} });

// e is an arbitrary constant expression yielding a sequence, including a call.
consteval seq wrap(seq inner) { return ^^{ ( \(inner) ) }; }
static_assert(^^{ f \(wrap(wrap(args))) } == ^^{ f ( ( a, b, c ) ) });

// The inserted sequence may itself be unbalanced in ( ) and [ ].
constexpr auto open = ^^{ f( };
constexpr auto close = ^^{ ) };
static_assert(^^{ \(open) 1 \(close) } == ^^{ f(1) });

// Outside an interpolation, a name or a `+` inside a literal is just a token.
static_assert(^^{ T{ } + args + none } != ^^{ T{a, b, c} });
static_assert(^^{ args } != args);
