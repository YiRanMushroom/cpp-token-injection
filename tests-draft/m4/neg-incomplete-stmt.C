// P4380R1 §3.11, project form (raw-token macro) — in statement position an expansion can neither leave a bracket open nor close one it did not open
// PROJECT DESIGN (milestones-r1.md, M4): the returned tokens are parsed in
// place as statements together with the tokens following the invocation, so
// `n += 1` followed by the written `;` is fine (macro-stmt-position.C).
// DECISION NEEDED: bracket balance of an expansion.
// Assumed (see neg-incomplete-expr.C): brackets opened by the expansion must
// be closed by it, and it cannot close brackets of the surrounding code.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <meta>

using seq = std::meta::token_sequence;

consteval auto open_call(seq, seq) -> seq { return ^^{ g( }; }
consteval auto close_paren(seq, seq) -> seq { return ^^{ ) }; }
consteval auto half_if(seq, seq) -> seq { return ^^{ if ( }; }

void g(int = 0);

void f() {
  open_call!();          // { dg-error "" }  `(` left open
}

void h() {
  g(1 close_paren!();    // { dg-error "" }  cannot close the caller's `(`
}

void i() {
  half_if!() true) { }   // { dg-error "" }  the condition may not continue outside the expansion
}

// An expansion cannot leave a `{` open at all: a token sequence must have
// balanced braces (§2), so such a value cannot be built.
