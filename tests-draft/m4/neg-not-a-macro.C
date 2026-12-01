// P4380R1 §3, project form (raw-token macro) — what `name!(...)` rejects: names that are not functions with the macro signature (token_sequence receiver, token_sequence args) -> token_sequence
// PROJECT DESIGN (milestones-r1.md, M4).  There is no macro declaration,
// so "not a macro" means: the call `name(^^{ }, ^^{...})` is not a valid constant
// expression of type std::meta::token_sequence.
// DECISION NEEDED: how exact the fixed signature has to be.
// milestones-r1.md says the signature is fixed.  Assumed: the function must
// be callable with two token_sequence arguments and return something
// convertible to token_sequence (so returning a list_builder works, and
// `auto` return types are fine); lambdas, variables and function templates
// are not macros.
// TODO(diag): ideally the error says that `name!(...)` needs a consteval
// function over token sequences, not just "no matching function".
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <meta>

using seq = std::meta::token_sequence;

int variable = 0;
int plain(int);
struct Type {};
template <class T> struct Tmpl {};
namespace ns {}
enum E { enumerator };

consteval auto identity(seq, seq arg) -> seq { return arg; }

constexpr int a = variable!(1);              // { dg-error "" }
constexpr int b = plain!(1);                 // { dg-error "" }  plain(^^{ 1 }) is not viable
constexpr int c = Type!(1);                  // { dg-error "" }
constexpr int d = Tmpl!(1);                  // { dg-error "" }
constexpr int e = ns!(1);                    // { dg-error "" }
constexpr int f = enumerator!(1);            // { dg-error "" }
constexpr int g = undeclared!(1);            // { dg-error "" }
constexpr int h = int!(1);                   // { dg-error "" }
constexpr int i = 5!(1);                     // { dg-error "" }

// Without `!` the function is an ordinary function: its arguments are
// expressions, not tokens.
constexpr int j = identity(1);               // { dg-error "" }  not two token sequences
constexpr int k = identity(^^{ }, ^^{ 1 });         // { dg-error "" }  the value is a token sequence, not 1
static_assert(identity(^^{ }, ^^{ 1 }) == ^^{ 1 });
static_assert(identity!(1) == 1);

// `!` without a bracket after the name is not an invocation.
constexpr int l = identity! 1;               // { dg-error "" }
constexpr int m = identity!;                 // { dg-error "" }

// Wrong shapes of the function.
consteval auto one_param(seq x) -> seq { return x; }
consteval auto three_params(seq, seq, seq) -> seq { return ^^{ 0 }; }
consteval auto returns_int(seq, seq) -> int { return 0; }
consteval auto takes_ints(int, int) -> seq { return ^^{ 0 }; }
constexpr auto not_consteval(seq, seq x) -> seq { return x; }     // { dg-error "" "consteval-only types" }
constexpr auto lambda = [](seq, seq x) consteval -> seq { return x; };
constexpr int m1 = one_param!(1);            // { dg-error "" }  the compiler always passes two sequences
constexpr int m2 = three_params!(1, 2, 3);   // { dg-error "" }  and never splits
constexpr int m3 = returns_int!(1);          // { dg-error "" }
constexpr int m4 = takes_ints!(1, 2);        // { dg-error "" }
constexpr int m5 = lambda!(1);               // { dg-error "" }  `lambda !(1)` already has a meaning

// Accepted variations (see the DECISION NEEDED above).
consteval auto deduced(seq, seq x) { return x; }
consteval auto builder(seq, seq x) { auto b = std::meta::list_builder(^^{ + }); b += x; b += x; return b; }
static_assert(deduced!(4) == 4);
static_assert(builder!(4) == 8);
