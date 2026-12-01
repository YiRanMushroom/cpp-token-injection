// P4380R1 §3.11, project form (raw-token macro) — a macro invocation at the start of a statement, whatever it expands to
// Every statement and declaration example in the paper writes `;` after the
// invocation although the expansion already ends in `;` or `}` (§3.6
// `define_op!(...);`, §3.11 `defer!{ ... };`, §3.12 `using_!(...);`), and does
// not say what that `;` is.  PROJECT DESIGN (milestones-r1.md, M4): the
// returned tokens are parsed in place, so the `;` is an ordinary token after
// the expansion: (a) after a complete expansion it is an empty statement,
// (b) an expansion without its final `;` is completed by it (the milestone
// example `assert_eq!(x + 1, y);` relies on this), (c) an invocation with no
// `;` after a complete expansion is also fine.  Consequence: a macro meant to
// be the controlled statement of an if/else must leave its last `;` to the
// caller (the `do { } while (false)` idiom), exactly as with C macros.
// { dg-do run { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <meta>

using seq = std::meta::token_sequence;

consteval auto stmt(seq, seq body) -> seq { return ^^{ \(body); }; }
consteval auto bare(seq, seq body) -> seq { return ^^{ \(body) }; }
consteval auto block(seq, seq body) -> seq { return ^^{ { \(body) } }; }
consteval auto repeat3(seq, seq body) -> seq {
  return ^^{ for (int i_ = 0; i_ < 3; ++i_) { \(body) } };
}

int main() {
  stmt!(int n = 1);           // expands to a declaration; (a)
  stmt!(n += 1);              // expands to an expression statement; (a)
  block!(n *= 2; n += 1;);    // expands to a compound statement; (a)
  repeat3!(n += 10;);
  if (n != 35) __builtin_abort();

  bare!(n += 1);              // (b)
  stmt!(n += 1)               // (c)
  if (n != 37) __builtin_abort();

  // Nested in control flow; the expansion is the controlled statement.
  if (n == 37)
    bare!(n = 0);
  else
    bare!(n = -1);
  if (n != 0) __builtin_abort();

  // (a) under if/else is the classic mistake: `stmt!(x);` is two statements.
  // Not written here because it is an error (`else` without `if`).

  // The other bracket kinds (§3.9), as in the paper's defer!{ ... };
  block!{ n = 7; };
  if (n != 7) __builtin_abort();

  // An expression statement that merely begins with an invocation.
  bare!(n) = 8;
  if (n != 8) __builtin_abort();
  bare!(n) += bare!(1) + 1;
  if (n != 10) __builtin_abort();

  // A label and a jump produced by expansions.
  int loops = 0;
  bare!(again:) ++loops;
  if (loops < 3) stmt!(goto again);
  if (loops != 3) __builtin_abort();
}
