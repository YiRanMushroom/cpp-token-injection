// P4380R1 §3.5 — try_!: a control-flow macro (P2561) built on a P2806 do expression and macro_expansion_context()
// { dg-skip-if "not planned: §3.5 is under 不做 (depends on P2806 do expressions)" { *-*-* } }
// The paper's example as written.  milestones-r1.md, 不做: "§3.5 try_
// (depends on do expressions)".
// macro_expansion_context() itself is planned (M5) and tested there
// (m5/macro-expansion-context.C).  What is not planned: `type_of` on an
// argument expression (expression queries are 不做); the do expression the
// expansion consists of (`do [__r=e] -> decltype(auto) { ... do_return }`),
// through which `return` leaves the enclosing function; and the declaration
// form `template <class T> __macro try_(T&& e)`.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <expected>
#include <meta>
#include <type_traits>
#include <utility>

// Not shown in the paper: the traits of the P2561 design, for std::expected.
template <class T>
struct try_traits;

template <class T, class E>
struct try_traits<std::expected<T, E>> {
    static constexpr auto should_continue(std::expected<T, E> const& r) -> bool { return r.has_value(); }
    template <class R> static constexpr auto extract_continue(R&& r) -> decltype(auto) { return *std::forward<R>(r); }
    template <class R> static constexpr auto extract_break(R&& r) -> decltype(auto) { return std::forward<R>(r).error(); }
    template <class Err> static constexpr auto from_break(Err&& e) { return std::unexpected(std::forward<Err>(e)); }
};

// §3.1, typed
template <class T>
__macro fwd(T&& t) {
    return ^^{ static_cast<\(type_of(t))&&>(\(t)) };
}

template <class T>
__macro try_(T&& e) {
    // `try_` only means anything inside a function: it early-returns from one.
    std::meta::info where = std::meta::macro_expansion_context();
    if (not is_function(where)) {
        std::constexpr_error_str("bad-try-context",
                                 "try_ must be invoked inside a function");
    }

    // Computed in the macro body -- NOT injected as `using` aliases.
    std::meta::info CT = substitute(^^try_traits, {remove_cvref(type_of(e))});
    std::meta::info RT = substitute(^^try_traits, {return_type_of(where)});

    return ^^{
        do [__r=\(e)] -> decltype(auto) {
            if (not \(CT)::should_continue(__r)) [[unlikely]] {
                return \(RT)::from_break(\(CT)::extract_break(fwd!(__r)));
            }
            do_return \(CT)::extract_continue(fwd!(__r));
        }
    };
}

enum class E { };

template <class T>
auto get_data() -> std::expected<T, E>;

auto f1() -> std::expected<int, E> {
    auto&& data = try_!(get_data<int>()); // <== warning about dangling reference on this line
    return data;
}

auto consume(int x) -> int { return x; }

auto f2() -> std::expected<int, E> {
    auto&& data = consume(try_!(get_data<int>())); // <== no warning here
    return data;
}

// Outside a function the macro reports an error through P2758.
int at_namespace_scope = try_!(get_data<int>());   // { dg-error "try_ must be invoked inside a function" }
