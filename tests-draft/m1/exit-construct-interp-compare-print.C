// P4380R1 §2 — M1 exit: construct a token sequence, interpolate into it, compare, and print
// Everything here stays inside what M1 implements: `^^{ }` capture, the
// type-dispatched `\(e)`, std::meta::id, `==` / `!=`, and the internal
// __report_tokens builtin.  Sequences are only ever named `auto`, so the test
// keeps passing when M2 turns the value into std::meta::token_sequence.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>
#include <string_view>

// --- construct -------------------------------------------------------------
// The paper's opening example: not valid C++, but a valid token sequence.
constexpr auto poem = ^^{
    if volatile or bitor
    try short break
    goto this private void, float
    and return new
};
constexpr auto unbalanced = ^^{ f(1, [ };          // ( ) and [ ] need not balance
constexpr auto braces = ^^{ struct S { int x; }; };
constexpr auto empty = ^^{ };

// --- interpolate -----------------------------------------------------------
// A getter in the shape of the type-erasure forwarders of §2.1: a sequence, an
// identifier made by id, a reflection used bare as a type, and a value.
consteval auto make_getter(std::string_view name, std::meta::info type, int bias) {
  auto member = ^^{ \(std::meta::id("m_", name)) };
  return ^^{
    auto \(std::meta::id("get_", name))() const -> \(type) {
      return \(member) + \(bias);
    }
  };
}

consteval auto params(int n) {
  auto r = ^^{ };
  for (int i = 0; i < n; ++i) {
    auto p = std::meta::id("p", i);
    r = i == 0 ? ^^{ auto&& \(p) } : ^^{ \(r), auto&& \(p) };
  }
  return r;
}

// --- compare ---------------------------------------------------------------
static_assert(poem == poem);
static_assert(poem != empty);
static_assert(braces == ^^{ struct S{int x;}; });
static_assert(^^{ \(unbalanced) 2 ] ) } == ^^{ f(1, [ 2 ] ) });

static_assert(params(0) == empty);
static_assert(params(3) == ^^{ auto&& p0, auto&& p1, auto&& p2 });

static_assert(make_getter("x", ^^int, 1) == make_getter("x", ^^int, 1));
static_assert(make_getter("x", ^^int, 1) != make_getter("y", ^^int, 1));
static_assert(make_getter("x", ^^int, 1) != make_getter("x", ^^long, 1));
static_assert(make_getter("x", ^^int, 1) != make_getter("x", ^^int, 2));
// The identifiers are ordinary identifier tokens; the type and the value are
// artificial tokens, so the result is not the sequence written out by hand.
static_assert(make_getter("x", ^^int, 1)
              != ^^{ auto get_x() const -> int { return m_x + 1; } });

// --- print -----------------------------------------------------------------
// TODO(diag): format assumed as in report-tokens.C.
consteval {
  __report_tokens(params(2));                   // { dg-message "auto && p0 , auto && p1" }
  __report_tokens(make_getter("x", ^^int, 1));  // { dg-message "get_x" }
  __report_tokens(poem);                        // { dg-message "if volatile or bitor try" }
}
