// P4380R1 §3, project form (raw-token macro) — delimiters in a macro argument must balance
// DECISION NEEDED: which brackets must balance inside a macro argument.
// milestones-r1.md M4: "the brackets only have to pair up".  Assumed: the
// contents end at the bracket matching the opening one, and all three kinds
// must nest properly inside it.  That is stricter than a token sequence
// literal (where only braces must balance, §2).  `< >` is never tracked.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <meta>

consteval auto ignore(std::meta::token_sequence, std::meta::token_sequence) -> std::meta::token_sequence { return ^^{ 1 }; }

constexpr int ok1 = ignore!( ( [ { } ] ) );
constexpr int ok2 = ignore![ ( ) ];
constexpr int ok3 = ignore!{ [ ] };

constexpr int a = ignore!( } );    // { dg-error "" }
constexpr int b = ignore!( { );    // { dg-error "" }
constexpr int c = ignore!( [ );    // { dg-error "" }
constexpr int d = ignore!( ( ] );  // { dg-error "" }
constexpr int e = ignore![ ) ];    // { dg-error "" }

// The argument ends at the first unmatched `)`; the rest is ordinary code.
constexpr int f = ignore!( ) ) );  // { dg-error "" }
