// project extension (plan §3.3) — "only entities written in the current translation unit": #include'd text counts; lambdas; bodies that contain token sequence literals
// Included text is this TU after preprocessing.  Modules and PCH cannot be
// exercised in a single-file test; see INDEX.md.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -ftoken-reflections" }

#include <meta>
#include <utility>

consteval bool has_body(std::meta::info f) {
  try { return !function_body_of(f).empty(); }
  catch (const std::meta::exception&) { return false; }
}

// A function from a textually included header has a body in this TU.
// TODO(api): assumes std::exchange is an ordinary inline function template in <utility>.
static_assert(has_body(^^std::exchange<int, int>));

// DECISION NEEDED: closure types' operator() — it is "any function"; assumed to work.
constexpr auto lam = [](int x) { return x + 1; };
static_assert(function_body_of(^^decltype(lam)::operator()) == ^^{ { return x + 1; } });

// A body containing a token sequence literal with an interpolation.
// The body's tokens are, as far as the body is concerned, source text: the
// `^^{ ... }` inside it is a literal that has not been evaluated, and its
// `\(n)` is an interpolation that has not happened.  function_body_of returns
// those tokens as written.
// P4380R1 §3.10 gives this a meaning the old drafts lacked: an interpolation
// belongs to the INNERMOST literal that contains it, so a sequence may hold an
// inner literal whose interpolations are still pending; they run when the
// inner literal is evaluated, i.e. after the body has been injected somewhere
// and that function is called.
consteval std::meta::token_sequence gen(int n) { return ^^{ int v = \(n); }; }
static_assert(has_body(^^gen));

// Re-injecting the body under another name gives a function that behaves the
// same: the pending `\(n)` binds to the new function's parameter `n`.
consteval {
  queue_injection(^^{
    consteval std::meta::token_sequence gen_copy(int n) \(function_body_of(^^gen))
  });
}
static_assert(gen_copy(3) == gen(3));
static_assert(gen_copy(3) == ^^{ int v = \(3); });
static_assert(gen_copy(3) != gen_copy(4));

// DECISION NEEDED: comparing sequences that hold a pending inner interpolation —
// writing the same body as a nested literal here gives an outer sequence whose
// inner `\(n)` is likewise pending (innermost rule).  Whether the two compare
// equal depends on how an unevaluated interpolation is represented as a token,
// which neither P4380R1 nor the plan defines.  Assumed equal (same spelling).
static_assert(function_body_of(^^gen) == ^^{ { return ^^{ int v = \(n); }; } });
// The number of tokens such a pending `\(n)` counts as is likewise open; only
// non-emptiness is relied on above.
