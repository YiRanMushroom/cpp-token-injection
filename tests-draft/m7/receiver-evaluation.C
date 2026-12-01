// P4380R1 §3.3, project form (receiver macro) — the receiver is tokens: it is evaluated as many times as the macro pastes it, zero, one or several
// PROJECT DESIGN (milestones-r1.md M7, 不做).  The paper guarantees that an
// argument or the object of a member macro is evaluated at most once and
// diagnoses a second interpolation (§3.3).  The project passes tokens, so
// there is no such guarantee and no diagnostic; a macro that wants single
// evaluation binds the receiver itself.  The compiler's own first parse of
// the receiver (to find its extent) is discarded and evaluates nothing.
// { dg-do run { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <meta>

using seq = std::meta::token_sequence;

struct Box { int v; };
Box box{3};
int calls = 0;
Box& get() { ++calls; return box; }

// Pastes the receiver twice: evaluated twice, like a C macro.
consteval auto square(seq receiver, seq) -> seq {
  return ^^{ ((\(receiver)).v * (\(receiver)).v) };
}
// Binds it once.
consteval auto square_once(seq receiver, seq) -> seq {
  return ^^{ [](auto&& r) { return r.v * r.v; }(\(receiver)) };
}
// Does not use it: never evaluated.
consteval auto ignore(seq, seq) -> seq { return ^^{ 0 }; }
// Uses it in an unevaluated operand only.
consteval auto size_of(seq receiver, seq) -> seq { return ^^{ sizeof(\(receiver)) }; }

int main() {
  if (get().square!() != 9 || calls != 2) __builtin_abort();
  if (get().square_once!() != 9 || calls != 3) __builtin_abort();
  if (get().ignore!() != 0 || calls != 3) __builtin_abort();
  if (get().size_of!() != sizeof(Box) || calls != 3) __builtin_abort();

  // The arguments are tokens as well (M4).
  int n = 0;
  int s = box.ignore!(++n);
  if (n != 0 || s != 0) __builtin_abort();
}

// DECISION NEEDED: side effects of the compiler's own parse of the receiver.
// milestones-r1.md: "the expression tree is discarded (side effects of this
// parse are kept)".  A receiver that contains a lambda-expression, or that
// instantiates a template, does so once in that parse and once more per
// paste in the expansion.  Assumed: accepted; the discarded parse leaves an
// unused closure type and already-instantiated specializations behind and
// evaluates nothing.  Errors found by that parse are reported even if the
// macro never pastes the receiver:
template <class T> struct Strict { static_assert(sizeof(T) > 1); int v; };
int unused1 = [] { return Box{1}; }().ignore!();
int unused2 = Strict<char>{}.ignore!();         // { dg-error "" }
int unused3 = undeclared_name.ignore!();        // { dg-error "" }
