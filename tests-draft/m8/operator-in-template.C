// P4380R1 §3.4, project form (macro_expr) — an annotated operator used in a template: with dependent operands the selection and the expansion happen at instantiation
// PROJECT DESIGN (milestones-r1.md M8): "dependent calls are deferred to
// instantiation"; the same for the operator form.
// DECISION NEEDED: operand passing for the operator form — receiver empty, args = the operands' tokens joined by commas.
// { dg-do run { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <meta>

using seq = std::meta::token_sequence;

struct Lazy { bool b; };
struct Eager { bool b; };

consteval auto or_impl(seq, seq args) -> seq {
  auto p = std::meta::split_commas(args);
  return ^^{ ((\(p[0])).b ? ::Lazy{true} : ::Lazy{(\(p[1])).b}) };
}
[[=std::meta::macro_expr(^^or_impl)]] decltype(auto) operator or(Lazy, Lazy);
constexpr Eager operator or(Eager a, Eager b) { return {a.b or b.b}; }

int calls = 0;
template <class T> T touch(bool v) { ++calls; return T{v}; }

// Dependent operands: which `operator or` is selected, and so whether there
// is an expansion at all, is known per instantiation.
template <class T>
bool either(bool x, bool y) {
  return (touch<T>(x) or touch<T>(y)).b;
}

// Non-dependent operands inside a template: expanded when the template is
// parsed.
template <class T>
bool fixed(T) {
  return (touch<Lazy>(true) or touch<Lazy>(false)).b;
}

// The operands' tokens are parsed again at instantiation, in the template's
// context.
// DECISION NEEDED: names in the pasted operand tokens are looked up at instantiation (same question as dependent.C).
template <class T>
bool with_local(T a) {
  T local{false};
  return (local or a).b;
}

int main() {
  if (not either<Lazy>(true, false) or calls != 1) __builtin_abort();   // short-circuit
  calls = 0;
  if (not either<Eager>(true, false) or calls != 2) __builtin_abort();  // ordinary call
  calls = 0;
  if (not fixed(0) or calls != 1) __builtin_abort();
  if (not with_local(Lazy{true})) __builtin_abort();
  if (with_local(Eager{false})) __builtin_abort();
}
