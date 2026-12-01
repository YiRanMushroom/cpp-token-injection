// P4380R1 §2 — \(e) with e a token sequence inserts its tokens in place; two of them give all tokens of both
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

// A non-template way to name the type of a sequence that works both in M1
// (an info kind) and from M2 on (std::meta::token_sequence).
using seq = decltype(^^{ });

constexpr auto t1 = ^^{ c =  };
constexpr auto t2 = ^^{ a + b; };
constexpr auto t3 = ^^{ \(t1) \(t2) };
static_assert(t3 == ^^{ c = a + b; });

// Concatenation inside a constant evaluation.
consteval seq cat(seq x, seq y) {
  return ^^{ \(x) \(y) };
}
static_assert(cat(t1, t2) == t3);
static_assert(cat(cat(^^{ a }, ^^{ b }), ^^{ c }) == cat(^^{ a }, cat(^^{ b }, ^^{ c })));

consteval seq repeat(seq x, int n) {
  auto r = ^^{ };
  for (int i = 0; i < n; ++i)
    r = ^^{ \(r) \(x) };
  return r;
}
static_assert(repeat(^^{ x , }, 3) == ^^{ x , x , x , });
static_assert(repeat(^^{ x , }, 0) == ^^{ });
