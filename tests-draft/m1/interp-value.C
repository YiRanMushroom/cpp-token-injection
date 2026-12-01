// P4380R1 §2 — \(e) for a value that is not a sequence or a reflection inserts one token whose meaning is the value of e
// §2: "\(poem.size()) would be the value 16 (note: not an integer literal)".
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>
#include <string_view>

consteval auto lit_int(int v) { return ^^{ int x = \(v); }; }
consteval auto lit_str(std::string_view s) { return ^^{ auto s = \(s); }; }

// DECISION NEEDED: equality of value tokens — the paper does not define
// equality for the artificial tokens produced by \(e).  These asserts assume
// "same type and same value => equal".
static_assert(lit_int(1) == lit_int(1));
static_assert(lit_int(1) != lit_int(2));
static_assert(lit_str("a") == lit_str("a"));
static_assert(lit_str("a") != lit_str("b"));

// A value token is not the literal that spells the same value.
static_assert(^^{ \(16) } != ^^{ 16 });
static_assert(lit_int(1) != ^^{ int x = 1; });

// The interpolation is one token no matter how e is spelled.
constexpr int k = 3;
static_assert(^^{ \(k) } == ^^{ \(1 + 2) });
static_assert(^^{ \(k) } == ^^{ \((k)) });
static_assert(^^{ a \(k) b } != ^^{ a b });

// Other integer types.  Same value with a different type is a different token
// under the assumption above.
static_assert(^^{ \(true) \('c') \(42ull) \(-7) } == ^^{ \(true) \('c') \(42ull) \(-7) });
static_assert(^^{ \(1) } != ^^{ \(1u) });
static_assert(^^{ \(1) } != ^^{ \(true) });

// DECISION NEEDED: types accepted by value interpolation — R1 puts no limit
// on the type ("Otherwise, a token is inserted whose meaning is the value of
// e") and its examples interpolate a std::string_view (§2.2), a char const*
// (§2.3) and a std::source_location (§3.2).  Assumed: every structural type
// is accepted.  The rejected side is in interp-value-bad-type.C.
struct P { int a, b; };
enum class Colour { red, green };
constexpr const char* cstr = "text";
static_assert(^^{ \(1.5) } == ^^{ \(1.5) });
static_assert(^^{ \(1.5) } != ^^{ \(2.5) });
static_assert(^^{ \(nullptr) } == ^^{ \(nullptr) });
static_assert(^^{ \(P{1, 2}) } == ^^{ \(P{1, 2}) });
static_assert(^^{ \(P{1, 2}) } != ^^{ \(P{1, 3}) });
static_assert(^^{ \(Colour::green) } != ^^{ \(Colour::red) });
static_assert(^^{ \(cstr) } == ^^{ \(cstr) });
