// P4380R1 §2 — adjacent string literals written in one literal are concatenated (phase 6) before capture; string tokens joined later are not
// (R1 only says "after preprocessing"; the phase-6 consequence is carried over
// from P3294R2 §4.3)
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

// A non-template way to name the type of a sequence that works both in M1
// (an info kind) and from M2 on (std::meta::token_sequence).
using seq = decltype(^^{ });

consteval seq cat(seq t1, seq t2) {
  return ^^{ \(t1) \(t2) };
}

static_assert(^^{ "abc" "def" } == ^^{ "abcdef" });

// This is the two-token sequence "abc" "def", not "abcdef".  It cannot be
// written as one literal, because there the two strings would be concatenated.
static_assert(cat(^^{ "abc" }, ^^{ "def" }) != ^^{ "abcdef" });
static_assert(cat(^^{ "abc" }, ^^{ "def" }) != ^^{ "abc" "def" });
static_assert(cat(^^{ "abc" }, ^^{ "def" }) == cat(^^{ "abc" }, ^^{ "def" }));
