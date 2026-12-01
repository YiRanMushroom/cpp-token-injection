// P4380R1 §2 — braces inside a literal must balance: an unpaired opening brace is an error
// §2: "The sole requirement on the contents of a token sequence is that the
// { and } pairs are balanced."
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

// TODO(diag): the error may be reported here or at end of file.
constexpr auto t3 = ^^{ abc { def };  // { dg-error "" }

// { dg-excess-errors "the unterminated literal swallows the rest of the file" }
