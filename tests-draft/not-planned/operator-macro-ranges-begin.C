// P4380R1 §3.8 — operator macro in the paper's form: ranges::begin as `template <class R> __macro operator()(this begin_fn, R&& r)`
// { dg-skip-if "not planned: paper form of operator macros (__macro, explicit object parameter); project form is macro_expr on an operator declaration (m8/operator-*.C)" { *-*-* } }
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
// The paper's example as written, including as_lvalue() and
// std::constexpr_error_str (P2758).  The project has no test for `()`:
// the milestone row lists operators in general, the drafts cover binary,
// unary and subscript; as_lvalue(expression) is an expression query (不做).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <concepts>
#include <iterator>
#include <meta>
#include <ranges>
#include <type_traits>
#include <vector>

namespace my {
namespace impl {
    void begin() = delete;

    template <class R>
    constexpr auto adl_begin(R&& r) noexcept(noexcept(auto(begin(r)))) -> decltype(auto(begin(r))) {
        return auto(begin(r));
    }
}

inline constexpr struct begin_fn {
    template <class R>
    __macro operator()(this begin_fn, R&& r) {
        if (not std::is_lvalue_reference_v<R>
            and not std::ranges::enable_borrowed_range<std::remove_cv_t<R>>) {
            std::constexpr_error_str("no-begin", "rvalue range is not borrowed");
        }
        else if (std::is_array_v<std::remove_reference_t<R>>) {
            if (not is_complete_type(remove_all_extents(^^std::remove_reference_t<R>))) {
                std::constexpr_error_str("no-begin", "T is an array with incomplete element type");
            } else {
                return ^^{ (\(as_lvalue(r)) + 0) };
            }
        }
        else if (requires(R&& t) { { auto(t.begin()) } -> std::input_or_output_iterator; }) {
            return ^^{ auto(\(as_lvalue(r)).begin()) };
        }
        else if (requires(R&& t) { { impl::adl_begin(t) } -> std::input_or_output_iterator; }) {
            return ^^{ ::my::impl::adl_begin(\(as_lvalue(r))) };
        }
        else {
            std::constexpr_error_str("no-begin", "no viable begin for this type");
        }
        return ^^{};  // unreachable: the error produces no expansion
    }
} begin{};
}

// Not in the paper: uses of each branch.
namespace user {
    struct AdlOnly { int data[2]; };
    constexpr int* begin(AdlOnly& a) { return a.data; }
    struct Nothing { };
}

constexpr bool array_case() {
    int arr[3] = {1, 2, 3};
    return my::begin(arr) == arr + 0;                    // (2.3)
}
static_assert(array_case());

constexpr bool member_case() {
    std::vector<int> v = {4, 5};
    return *my::begin(v) == 4;                           // (2.4)
}
static_assert(member_case());

constexpr bool adl_case() {
    user::AdlOnly a{{6, 7}};
    return *my::begin(a) == 6;                           // (2.5)
}
static_assert(adl_case());

void errors() {
    (void) my::begin(std::vector<int>{});   // { dg-error "rvalue range is not borrowed" }
    user::Nothing n;
    (void) my::begin(n);                    // { dg-error "no viable begin for this type" }
    extern struct Incomplete inc[];
    (void) my::begin(inc);                  // { dg-error "array with incomplete element type" }
}

// Notes on the paper's code:
// - the object parameter is the unnamed `this begin_fn`: it is never
//   interpolated, so the function object itself is never evaluated;
// - `is_complete_type(remove_all_extents(^^std::remove_reference_t<R>))`
//   mixes ordinary template code (R is a real template parameter of the
//   macro) with reflection queries;
// - `requires(R&& t) { ... }` in the macro body is evaluated when the macro
//   is invoked, with R deduced from the argument expression.
