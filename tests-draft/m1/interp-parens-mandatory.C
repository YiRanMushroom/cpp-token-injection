// P4380R1 §2 — the parentheses of \(e) are mandatory; a backslash not followed by `(` is an error, including the old \id and \tokens spellings
// §2: "The parentheses are mandatory (otherwise \u could begin a UCN ...)".
// R1 has a single interpolator, so `\id(...)` and `\tokens(...)` from P3294R2
// are a backslash followed by something that is not `(`.
// Not tested: whitespace between `\` and `(` (the paper never writes it).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

constexpr int x = 1;
constexpr auto ts = ^^{ a };

constexpr auto t1 = ^^{ \x };               // { dg-error "" }
constexpr auto t2 = ^^{ a \ };              // { dg-error "" }
constexpr auto t3 = ^^{ \id("a", x) };      // { dg-error "" }
constexpr auto t4 = ^^{ \tokens(ts) };      // { dg-error "" }
constexpr auto t5 = ^^{ \unknown(x) };      // { dg-error "" }
constexpr auto t6 = ^^{ \() };              // { dg-error "" }
