// P4380R1 §3.4, project form (macro_expr) — macro_expr on operator[]: `elems[0]` on a tuple-like type expands to std::get<0>(elems)
// PROJECT DESIGN (milestones-r1.md M8, operator form).  The paper's version
// is an operator macro taking the index as a constant-expression parameter.
// DECISION NEEDED: operand passing for the operator form — receiver empty, args = the operands' tokens joined by commas.
// For `obj[i]`: args is `obj , i`.  For the multi-argument subscript
// `obj[i, j]`: `obj , i , j`.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <concepts>
#include <cstddef>
#include <meta>
#include <string>
#include <tuple>

using seq = std::meta::token_sequence;

consteval auto index_impl(seq receiver, seq args) -> seq {
  if (not receiver.empty()) throw "operator form passes no receiver";
  auto p = std::meta::split_commas(args);
  if (p.size() != 2) throw "one index expected";
  return ^^{ std::get<\(p[1])>((\(p[0])).elems) };
}

template <class... Ts>
struct Tuple {
  std::tuple<Ts...> elems;
  [[=std::meta::macro_expr(^^index_impl)]]
  decltype(auto) operator[](std::size_t) const;
  [[=std::meta::macro_expr(^^index_impl)]]
  decltype(auto) operator[](std::size_t);
};

constexpr Tuple<int, char, long> t{{1, 'c', 3L}};
static_assert(t[0] == 1 and t[1] == 'c' and t[2] == 3L);
static_assert(std::same_as<decltype(t[0]), const int&>);
static_assert(std::same_as<decltype(t[1]), const char&>);
static_assert(t[1 + 1] == 3L);                  // any constant expression: the tokens land in < >

void use(Tuple<int, std::string>& u) {
  u[0] = 5;                                     // lvalue of the element type
  u[1] = "text";
  static_assert(std::same_as<decltype(u[1]), std::string&>);
}

// The index must be usable where the expansion puts it.
constexpr int e1 = t[3];                        // { dg-error "" }  std::get<3> out of range
void neg(int i) {
  auto x = t[i];                                // { dg-error "" }  not a constant expression in std::get<i>
}
// DECISION NEEDED: an index whose tokens contain `>`, e.g. t[2 > 1].
// The tokens are pasted into `std::get< ... >`.  Assumed: the impl's
// problem (it can parenthesise); here it does not, so this is an error.
constexpr auto e2 = t[2 > 1];                   // { dg-error "" }
constexpr auto e3 = t[0, 1];                    // { dg-error "" }  impl throws: three pieces
