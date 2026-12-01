// P4380R1 §3, project form (raw-token macro) — an expansion in expression position that does not parse there
// PROJECT DESIGN (milestones-r1.md, M4): the returned tokens are parsed in
// place, together with the tokens around the invocation (that is what makes
// `id!(1 + 2) * 3` equal 7, precedence-pitfall.C).  So an expansion is not
// required to be one complete expression; it is wrong only if the resulting
// token stream does not parse.
// DECISION NEEDED: bracket balance of an expansion.
// The paper states a rule only for mem-initializer-lists (§3.13).  Assumed:
// an expansion may not leave a ( [ { open for the following tokens to close,
// nor close one that the surrounding code opened, even though pure token
// substitution would allow both.  The last block depends on this.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <meta>

using seq = std::meta::token_sequence;

consteval auto raw(seq, seq e) -> seq { return e; }
consteval auto half(seq, seq) -> seq { return ^^{ 1 + }; }
consteval auto stmt(seq, seq) -> seq { return ^^{ 1; }; }
consteval auto nothing(seq, seq) -> seq { return ^^{ }; }
consteval auto declaration(seq, seq) -> seq { return ^^{ int x = 1; }; }

// Errors under any reading.
constexpr int a = half!();             // { dg-error "" }  `= 1 + ;`
constexpr int b = stmt!() + 1;         // { dg-error "" }  `= 1; + 1;` at namespace scope
constexpr int c = nothing!();          // { dg-error "" }  `= ;`
constexpr int e = declaration!();      // { dg-error "" }
constexpr int f = raw!(1 +);           // { dg-error "" }  the argument is fine, the expansion is not

// Consequences of in-place parsing: these are valid.
constexpr int g = half!() 2;           // 1 + 2
static_assert(g == 3);
constexpr int h = nothing!() + 1;      // unary plus
static_assert(h == 1);
constexpr int i = nothing!() 4;
static_assert(i == 4);

// Bracket balance (the DECISION NEEDED above).
consteval auto open_paren(seq, seq) -> seq { return ^^{ ( 1 + }; }
consteval auto close_paren(seq, seq) -> seq { return ^^{ ) }; }
consteval auto crossing(seq, seq) -> seq { return ^^{ 1 ) + ( 2 }; }
constexpr int j = open_paren!() 2 );   // { dg-error "" }
constexpr int k = ( 1 close_paren!();  // { dg-error "" }
constexpr int l = (crossing!());       // { dg-error "" }
