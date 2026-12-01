// P4380R1 §3, project form (macro_expr) — which kind of macro an invocation is: macro_expr when the arguments parse as expressions and lookup finds an annotated declaration, otherwise a raw-token macro (M4 / M7)
// PROJECT DESIGN (milestones-r1.md M8): "lookup order: `name!(...)` goes this
// way when all arguments can be parsed as expressions and lookup finds a
// declaration with the annotation; otherwise it is an M4 / M7 raw-token
// macro".
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <meta>

using seq = std::meta::token_sequence;

// A raw-token macro and a macro_expr declaration with the same body.
consteval auto raw_id(seq, seq args) -> seq { return args; }
consteval auto id_impl(seq, seq args) -> seq { return args; }
[[=std::meta::macro_expr(^^id_impl)]] decltype(auto) expr_id(int);

// Same tokens in, different unit out.
static_assert(raw_id!(1 + 2) * 3 == 7);         // tokens in place: 1 + 2 * 3
static_assert(expr_id!(1 + 2) * 3 == 9);        // one expression

// A raw-token macro takes anything; a macro_expr call needs expressions.
consteval auto count(seq, seq args) -> seq { return ^^{ \(args.size()) }; }
static_assert(count!(int + const 3) == 4);
constexpr int e1 = expr_id!(int + const 3);     // { dg-error "" }  not an expression, and `expr_id` is not a raw-token macro

// One name that is both.  The functions cannot overload each other in a way
// that confuses a call (the raw one takes two token sequences), but the
// invocation has to choose.
consteval auto both(seq, seq args) -> seq { return ^^{ 100 }; }
[[=std::meta::macro_expr(^^id_impl)]] decltype(auto) both(int);
static_assert(both!(5) == 5);                   // parses as an expression, annotated `both` found: macro_expr
static_assert(both!(int) == 100);               // does not parse as an expression: raw-token macro
// DECISION NEEDED: arguments parse as expressions and an annotated declaration is found, but none is viable — error or raw-token fallback?
// The milestone text makes the choice on "found", not on "viable".
// Assumed: no fallback; this is the overload-resolution error.
constexpr int e2 = both!("text");               // { dg-error "" }
// DECISION NEEDED: overload resolution selects the raw-token function itself (its two parameters are token sequences).
// Assumed: it is not annotated, so this is the "`!` on an unannotated
// function" error (neg-use.C), not a raw invocation.
constexpr int e3 = both!(^^{ a }, ^^{ b });     // { dg-error "" }

// Lookup decides per invocation, at the point of use.
consteval auto late(seq, seq args) -> seq { return ^^{ \(args) * 3 }; }
static_assert(late!(1 + 2) == 7);
consteval auto late_impl(seq, seq args) -> seq { return ^^{ (\(args)) * 3 }; }
[[=std::meta::macro_expr(^^late_impl)]] decltype(auto) late(int);
static_assert(late!(1 + 2) == 9);               // an annotated `late` is now found

// Receiver form: `obj.name!(...)`.
// DECISION NEEDED: obj.name!(...) — member lookup for an annotated declaration first, or ordinary lookup for a raw-token macro first?
// M7 finds `name` by ordinary lookup regardless of the receiver's type; M8
// selects `obj.name` as a member call.  Assumed: if ordinary unqualified
// lookup finds a raw-token macro `name`, the invocation is M7; otherwise the
// receiver is parsed, member lookup runs, and an annotated member makes it
// M8.  (The same order as for a type-dependent receiver, dependent.C, where
// member lookup is not possible at the definition.)
consteval auto val(seq receiver, seq) -> seq { return ^^{ ((\(receiver)).v + 1000) }; }
consteval auto member_val_impl(seq receiver, seq) -> seq { return ^^{ (\(receiver)).v }; }
struct S {
  int v;
  [[=std::meta::macro_expr(^^member_val_impl)]] decltype(auto) val() const;
  [[=std::meta::macro_expr(^^member_val_impl)]] decltype(auto) only_member() const;
};
constexpr S s{1};
static_assert(s.val!() == 1001);                // the visible raw-token macro wins
static_assert(s.only_member!() == 1);           // no raw-token macro of that name: the member
namespace no_raw {
  int val;                                      // hides ::val here
  static_assert(s.val!() == 1);                 // DECISION NEEDED (same): lookup finds a non-macro, so the member is used
}

// `name!(...)` without a receiver never considers members of some class
// unless ordinary lookup finds them (inside the class).
constexpr int e4 = only_member!();              // { dg-error "" }
