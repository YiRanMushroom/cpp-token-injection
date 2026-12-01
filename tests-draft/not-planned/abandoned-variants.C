// P4380R1 §3, project form (abandoned variants) — macro designs the project discussed and dropped: compiler-side argument splitting, token-per-argument expression macros with queries, member receiver macros, macro_receiver(), callable_by, t![0]
// { dg-skip-if "not planned: design variants abandoned on 2026-11-30; the final forms are raw-token macros (m4, m5, m7) and macro_expr (m8); kept as a record only" { *-*-* } }
// milestones-r1.md, 不做, "discussed and abandoned, not to be revived".
// Each block is one variant as it was drafted, with the reason and the test
// that replaces it.  Nothing here is expected to compile.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <cstddef>
#include <meta>
#include <tuple>

using seq = std::meta::token_sequence;

// --- 1. The compiler splits the arguments at top-level commas. ---
// `m!(a, b)` called `m(seq a, seq b)`: one token_sequence parameter per
// argument, a `{ ... }` argument had its braces stripped, a pack took any
// number, and for a while the last parameter took all the rest.  Dropped:
// "top-level comma" is the compiler guessing at a grammar the macro owns
// (`< >`, a macro with its own separators), and arity overloading gave macros
// a second overload mechanism.
// Replaced by: one fixed signature (seq receiver, seq args); args is
// everything between the brackets (m4/args-unsplit.C) and the macro splits
// with the library helper std::meta::split_commas (m5/split-commas.C).
consteval auto v1_sub(seq a, seq b) -> seq { return ^^{ ((\(a)) - (\(b))) }; }
consteval auto v1_block(seq body) -> seq { return ^^{ { \(body) } }; }
template <std::same_as<seq>... Ts>
consteval auto v1_count(Ts... parts) -> seq { return ^^{ \(sizeof...(parts)) }; }
consteval auto v1_first(seq first, seq rest) -> seq { return ^^{ \(first) }; }
static_assert(v1_sub!(5, 3) == 2);
void v1_use() { v1_block!({ int a = 1, b = 2; }); }     // braces stripped, inner comma kept
static_assert(v1_count!(a, b, c) == 3);
static_assert(v1_first!(1, 2, 3) == 1);

// --- 2. Expression macros whose impl takes one std::meta::token per argument. ---
// `[[=std::meta::macro_expr(^^impl)]]` with `impl(std::meta::token x,
// std::meta::token y)`: each token stood for one parsed argument expression,
// could be interpolated once only (single evaluation), and could be asked
// type_of / operands_of / operator_of / is_lvalue.  Also drafted with
// std::meta::info parameters.  Dropped: a parsed expression has to survive
// being spliced into a different context, and the query functions are the
// paper's expression-reflection design, which is out of scope.
// Replaced by: the impl of a macro_expr declaration has the raw-token
// signature and receives tokens (m8/basic.C); overload resolution only
// selects the declaration (m8/overloads.C).  No single-evaluation guarantee
// (m5/raw-args-pitfalls.C), no expression queries.
consteval auto v2_impl(std::meta::token x) -> seq {
  if (not is_lvalue(x)) throw "lvalue expected";
  return ^^{ static_cast<\(type_of(x))&&>(\(x)) };
}
[[=std::meta::macro_expr(^^v2_impl)]] decltype(auto) v2_fwd(int&);
int v2_obj;
int&& v2_use = v2_fwd!(v2_obj);

// --- 3. Raw-token macros found through the receiver's type. ---
// `obj.name!(args)` looked `name` up as a `static consteval` member of the
// receiver's class, then by ordinary lookup, then in the namespace of the
// type, and passed the receiver as the first parameter.  Dropped: the lookup
// needs the receiver's type, which a template does not have for
// `t.name!(x)`.
// Replaced by: the receiver form finds `name` by ordinary lookup only and
// never looks at the receiver's type (m7/receiver-lookup.C,
// m7/receiver-in-template.C); selection by type is macro_expr
// (m8/exit-debug-overload.C, m8/dependent.C).
struct V3 {
  int v;
  static consteval auto scaled(seq self, seq k) -> seq {
    return ^^{ ((\(self)).v * (\(k))) };
  }
};
constexpr int v3 = V3{7}.scaled!(3);

// --- 4. macro_receiver(): the macro asks for the object expression. ---
// Dropped: the function's signature does not say it needs a receiver.
// Replaced by: the receiver is always the first parameter, empty when there
// is none (m7/receiver-basic.C).
struct V4 {
  int v;
  static consteval auto twice() -> seq {
    return ^^{ (\(std::meta::macro_receiver()).v * 2) };
  }
};
constexpr int v4 = V4{21}.twice!();

// --- 5. callable_by(op): a raw-token macro invoked by an operator. ---
// First by class membership, later by "functions in the namespace of the
// operand's type".  Dropped: a second, parallel overload mechanism, and no
// answer for dependent operands.
// Replaced by: macro_expr on an `operator` declaration, selected by normal
// operator overload resolution (m8/exit-tuple-index.C,
// m8/operator-in-template.C).
template <class... Ts>
struct V5 : std::tuple<Ts...> {
  using std::tuple<Ts...>::tuple;
  [[=std::meta::callable_by(std::meta::operators::op_square_brackets)]]
  static consteval auto index(seq self, seq idx) -> seq {
    return ^^{ std::get<\(idx)>(\(self)) };
  }
};
constexpr V5<int, int> v5(1, 2);
static_assert(v5[0] == 1);

// --- 6. `t![0]`: marking the operator use at the call site. ---
// Would have told the parser, inside a template, that `[0]` on a dependent
// `t` is a macro invocation.  Dropped: with expansion at instantiation the
// mark is not needed (m8/operator-in-template.C).
template <class T>
constexpr auto v6(const T& t) { return t![0]; }
