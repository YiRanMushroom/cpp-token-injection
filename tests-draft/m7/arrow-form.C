// P4380R1 §3.10, project form (receiver macro) — expr->name!(...): the receiver is the tokens left of the arrow; the macro decides whether to dereference
// PROJECT DESIGN (milestones-r1.md M7): "with `->` the receiver is still the
// tokens left of the arrow, and the macro itself decides whether to
// dereference; whether the macro needs to be able to tell `.` from `->` is
// undecided".
// DECISION NEEDED: can a macro tell `p->name!()` from `p.name!()`?
// Assumed for now: no.  Both pass `p`.  A macro meant for both forms lets the
// expanded code decide (overloading or `requires`), as below.  Alternatives:
// a query such as std::meta::macro_receiver_is_arrow(), or passing `(*p)` /
// `p.operator->()` tokens for the arrow form.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <memory>
#include <meta>

using seq = std::meta::token_sequence;

struct S { int v; };
constexpr S s{7};
constexpr const S* p = &s;

consteval auto recv_is(seq receiver, seq args) -> seq {
  return receiver == args ? ^^{ true } : ^^{ false };
}
// Both forms deliver the same tokens.
static_assert(p->recv_is!(p));
static_assert(p.recv_is!(p));
static_assert(s.recv_is!(s));
static_assert(s->recv_is!(s));                  // not checked against the type: S has no operator->

// A macro written for the dot form only.
consteval auto v_dot(seq receiver, seq) -> seq { return ^^{ (\(receiver)).v }; }
static_assert(s.v_dot!() == 7);
static_assert((*p).v_dot!() == 7);
constexpr int e1 = p->v_dot!();                 // { dg-error "" }  expands to (p).v

// A macro written for the arrow form only.
consteval auto v_arrow(seq receiver, seq) -> seq { return ^^{ (\(receiver))->v }; }
static_assert(p->v_arrow!() == 7);
static_assert(p.v_arrow!() == 7);               // same tokens, same expansion
constexpr int e2 = s.v_arrow!();                // { dg-error "" }

// A macro for both: the expansion chooses.
template <class T> constexpr decltype(auto) target(T& t) { return (t); }
template <class T> constexpr decltype(auto) target(T* t) { return (*t); }
template <class T> requires requires (T& t) { t.operator->(); }
constexpr decltype(auto) target(T& t) { return (*t); }
consteval auto v_any(seq receiver, seq) -> seq { return ^^{ ::target(\(receiver)).v }; }
static_assert(s.v_any!() == 7);
static_assert(p->v_any!() == 7);

// Smart pointers: an overloaded operator-> is not applied by the compiler;
// the macro sees the smart pointer's tokens.
int through_unique() {
  auto u = std::make_unique<S>(S{9});
  return u->v_any!() + u->v_arrow!();
}

// Chains.
struct Node { int v; const Node* next; };
constexpr Node n2{2, nullptr}, n1{1, &n2};
static_assert(n1.next->v_arrow!() == 2);
static_assert(n1.next->recv_is!(n1.next));

// `.*` and `->*` are not receiver forms.
consteval auto id(seq receiver, seq) -> seq { return receiver; }
constexpr int e3 = s.*id!();                    // { dg-error "" }
constexpr int e4 = p->*id!();                   // { dg-error "" }
