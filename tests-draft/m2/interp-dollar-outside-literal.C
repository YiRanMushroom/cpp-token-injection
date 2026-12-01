// P4380R1 §4.2 — `$` is special only inside a token sequence literal; everywhere else it keeps its existing meaning as an identifier character
// "$ is a valid character to use in an identifier — so we would have to
// special case single $ in the lexer when inside of a token sequence."
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

// Ordinary code: `$` in identifiers as GCC has always accepted it
// (-fdollars-in-identifiers is the default on this target).
constexpr int $x = 1;
constexpr int a$b = 2;
constexpr int $ = 3;
constexpr int $$ = 4;
static_assert($x + a$b + $ + $$ == 10);

struct $S { int $m; };
static_assert($S{5}.$m == 5);

#define $M(v) (v + 1)
static_assert($M(1) == 2);

// Inside the EXPRESSION of an interpolation we are back in ordinary code:
// `$x` there is the variable, not a nested interpolation.
static_assert(^^{ \($x) } == ^^{ \(1) });
static_assert(^^{ ${$x + $} } == ^^{ \(4) });
static_assert(^^{ ${$S{6}.$m} } == ^^{ \(6) });

// Inside the literal itself, `$x` is an interpolation of the variable `$x`?
// No: the `$` starts the interpolation and the identifier is `x`.
constexpr int x = 100;
static_assert(^^{ $x } == ^^{ \(x) });
static_assert(^^{ $x } != ^^{ \($x) });
// To interpolate the variable named `$x` use braces; to write its name as a
// token use the escape.
static_assert(^^{ ${$x} } == ^^{ \(1) });
static_assert(identifier_of(^^{ \$x }[0]) == "$x");

// DECISION NEEDED: a preprocessor macro whose name starts with `$`, used
// inside a literal.  The preprocessor forms the pp-identifier `$M` before
// any literal exists, so either the macro is expanded (and `$name` can be
// silently hijacked by a macro), or the `$` special case has to be applied
// during preprocessing as well.  The paper says only "special case single $
// in the lexer when inside of a token sequence".  Not asserted here; `x`
// below is the same question for a non-macro: is `$x` lexed as one
// pp-identifier first?  The asserts above assume it is not.

// DECISION NEEDED: a lone `$` inside a literal — followed by whitespace, a
// punctuator other than `{`, or a digit.  §4.2 only says a single `$` is
// special-cased.  Assumed: error; the identifier `$` must be written `\$`.
constexpr auto lone1 = ^^{ $ };        // { dg-error "" }
constexpr auto lone2 = ^^{ a $ b };    // { dg-error "" }
constexpr auto lone3 = ^^{ $ (x) };    // { dg-error "" }
constexpr auto lone4 = ^^{ $ {x} };    // { dg-error "" }
static_assert(^^{ \$ }.size() == 1);

// DECISION NEEDED: `$$x` inside a literal.  Assumed: the first `$` starts an
// interpolation whose identifier is `$x` (an identifier may contain `$`
// after its first character, and `$x` taken as the text after the
// interpolator starts with one) — i.e. `$$x` == `${$x}`.
static_assert(^^{ $$x } == ^^{ \(1) });

// A string or character literal inside a token sequence is one token; a `$`
// in it is just a character.
static_assert(^^{ "$x" }.size() == 1);
static_assert(^^{ '$' }.size() == 1);
static_assert(^^{ "${x}" } == ^^{ \(std::meta::str_lit("${x}")) });

// Flag off: with -ftoken-injection disabled there is no literal and hence no
// place where `$` is special; that is covered by m1/flag-off.C.
