// P4380R1 §3, project form (macro_expr) — errors at a use: an annotated function called without `!`, `!` selecting an unannotated function, an expansion that is not one expression, an impl that throws
// PROJECT DESIGN (milestones-r1.md M8): "input and output can only be
// expressions"; the `!` and the annotation on the selected declaration must
// agree.
// DECISION NEEDED: calling an annotated declaration without `!`, and `!` on an unannotated function selected by overload resolution.
// The milestone text does not state these.  Assumed: both are errors, decided
// on the declaration overload resolution selected.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <meta>

using seq = std::meta::token_sequence;

consteval auto id_impl(seq, seq args) -> seq { return args; }
[[=std::meta::macro_expr(^^id_impl)]] decltype(auto) macro_fn(int);
constexpr int plain_fn(int x) { return x; }
static_assert(macro_fn!(1) == 1);

// --- `!` and annotation must agree. ---
constexpr int a = macro_fn(1);                  // { dg-error "" }  annotated, no `!`
constexpr int b = plain_fn!(1);                 // { dg-error "" }  no annotated declaration found: a raw-token invocation of a non-macro
[[=std::meta::macro_expr(^^id_impl)]] decltype(auto) mixed(int);
constexpr int mixed(double) { return -1; }
static_assert(mixed!(1) == 1 and mixed(1.0) == -1);
constexpr int c = mixed!(1.0);                  // { dg-error "" }  selects mixed(double)
constexpr int d = mixed(1);                     // { dg-error "" }  selects mixed(int)
auto pf = &macro_fn;                            // { dg-error "" }  no definition, undeduced return type
static_assert(sizeof(macro_fn!(1)) == sizeof(int));
constexpr auto sz = sizeof(macro_fn(1));        // { dg-error "" }

consteval auto self_impl(seq receiver, seq) -> seq { return receiver; }
struct S {
  int v;
  [[=std::meta::macro_expr(^^self_impl)]] decltype(auto) self() const;
  constexpr int value() const { return v; }
};
constexpr S s{3};
static_assert(s.self!().v == 3);
constexpr int e = s.value!();                   // { dg-error "" }
constexpr S f = s.self();                       // { dg-error "" }

// --- The expansion must be exactly one expression. ---
consteval auto stmt_impl(seq, seq a) -> seq { return ^^{ if (\(a)) { } }; }
consteval auto decl_impl(seq, seq a) -> seq { return ^^{ int v = \(a); }; }
consteval auto semi_impl(seq, seq a) -> seq { return ^^{ \(a); }; }
consteval auto two_impl(seq, seq a) -> seq { return ^^{ \(a) 1 }; }
consteval auto empty_impl(seq, seq) -> seq { return ^^{ }; }
consteval auto open_impl(seq, seq a) -> seq { return ^^{ (\(a) }; }
consteval auto tail_impl(seq, seq a) -> seq { return ^^{ \(a) + }; }
consteval auto type_impl(seq, seq) -> seq { return ^^{ int }; }
[[=std::meta::macro_expr(^^stmt_impl)]]  decltype(auto) m_stmt(bool);
[[=std::meta::macro_expr(^^decl_impl)]]  decltype(auto) m_decl(int);
[[=std::meta::macro_expr(^^semi_impl)]]  decltype(auto) m_semi(int);
[[=std::meta::macro_expr(^^two_impl)]]   decltype(auto) m_two(int);
[[=std::meta::macro_expr(^^empty_impl)]] decltype(auto) m_empty(int);
[[=std::meta::macro_expr(^^open_impl)]]  decltype(auto) m_open(int);
[[=std::meta::macro_expr(^^tail_impl)]]  decltype(auto) m_tail(int);
[[=std::meta::macro_expr(^^type_impl)]]  decltype(auto) m_type(int);
void g() {
  m_stmt!(true);                                // { dg-error "" }  a statement, even in statement position
  m_decl!(1);                                   // { dg-error "" }
  m_semi!(1);                                   // { dg-error "" }
  int h = m_two!(1);                            // { dg-error "" }
  int i = m_empty!(1);                          // { dg-error "" }
  int j = m_open!(1);                           // { dg-error "" }  cannot borrow the `)` below
  int k = m_tail!(1) 2;                         // { dg-error "" }  cannot borrow the `2` (a raw-token macro could)
  m_type!(1) l = 0;                             // { dg-error "" }
}
// Not in a position that wants a declaration.
macro_fn!(1);                                   // { dg-error "" }

// --- Arguments. ---
// With an annotated declaration found, arguments that are not expressions
// leave only the raw-token path, and `macro_fn` is not a raw-token macro.
int v1 = macro_fn!(int);                        // { dg-error "" }
int v2 = macro_fn!(1 +);                        // { dg-error "" }
int v3 = macro_fn!();                           // { dg-error "" }  parses; no macro_fn() is viable
int v4 = macro_fn!(1, 2);                       // { dg-error "" }
// DECISION NEEDED: a braced-init-list argument, `f!({1, 2, 3})`.
// A call `f({1, 2, 3})` is valid although `{1, 2, 3}` is not an expression.
// Assumed: accepted for selection, as in a call; the impl gets the tokens.
struct Agg { int a, b; };
consteval auto agg_impl(seq, seq args) -> seq { return ^^{ ::Agg \(args) .b }; }
[[=std::meta::macro_expr(^^agg_impl)]] decltype(auto) second_of(Agg);
static_assert(second_of!({1, 2}) == 2);

// --- The impl fails. ---
consteval auto throwing_impl(seq, seq) -> seq { throw "not supported"; }
[[=std::meta::macro_expr(^^throwing_impl)]] decltype(auto) thrower(int);
int t = thrower!(1);                            // { dg-error "" }

// TODO(diag): "macro_fn is declared macro_expr; write macro_fn!(...)"; for
// expansion errors, point into the impl's literal and add a note at the use.
