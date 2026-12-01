// P4380R1 §3.7 — operator macro in the paper's form: my_tuple::operator[] with `this Self&& self` and a typed `size_t idx`
// { dg-skip-if "not planned: paper form of operator macros (__macro, explicit object parameter); project form is m8/exit-tuple-index.C" { *-*-* } }
// Operator macros in the paper's form are not implemented: no `__macro`
// declaration, no explicit object parameter, no typed parameters
// (milestones-r1.md, 不做).  The project's form (M8) is the macro_expr
// annotation on an ordinary `operator` declaration,
//   [[=std::meta::macro_expr(^^impl)]] decltype(auto) operator[](std::size_t) const;
// selected by normal operator overload resolution; then
// impl(receiver, args) runs on tokens (receiver empty, args = the operands'
// tokens joined by commas) and its result is parsed as one expression.
// Project tests: m8/exit-tuple-index.C (§3.7 `[]`), m8/operator-binary.C
// (§3.7 `or` / `and`), m8/operator-unary.C, m8/operator-overloads.C,
// m8/operator-in-template.C.
// Why the paper's declaration form was dropped: `size_t idx` is really a
// reflection of the argument expression, so `elems[0]` works and `elems[i]`
// with a non-constant i does not (m8/exit-tuple-index.C shows the same limit
// in the project form, where it is plainly an error in the expanded
// `std::get<i>`); `this Self&& self` looks like an object parameter but is a
// reflection of the object expression.
// The paper's example as written.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <cstddef>
#include <meta>
#include <string>
#include <tuple>

template <class... Ts>
struct my_tuple : std::tuple<Ts...> {
    using std::tuple<Ts...>::tuple;

    // A member macro needs an explicit object parameter "so that there is
    // actually an object parameter to interpolate"; operators take no `!`
    // at the call site.
    template <class Self>
    __macro operator[](this Self&& self, size_t idx) {
        return ^^{
            std::get<\(idx)>(\(self))
        };
    }
};

constexpr auto elems = my_tuple<int, std::string>(1, std::string("hello"));
static_assert(elems[0] == 1);
static_assert(elems[1] == "hello");

// The case the 不做 entry names: the index is an expression reflection, and
// the expansion puts it in a template argument, so a non-constant index
// cannot work although the declared parameter type is size_t.
int runtime_index(my_tuple<int, int>& t, std::size_t i) {
    return t[i];   // { dg-error "" }
}
