// P4380R1 §3 — the paper's macro declarations as written: __macro id(int x), both fwd forms (§3.1), the double-evaluation error (§3.3), define_op (§3.6), vec (§3.9)
// { dg-skip-if "not planned: the paper's __macro declarations; project macros are consteval functions over token_sequence (m4, m7) or macro_expr declarations with such a function as impl (m8)" { *-*-* } }
// milestones-r1.md, 不做: the paper's whole macro design (`__macro`
// declarations, typed parameters, macro templates, explicit-object member
// macros, operator macros, expression queries) is not implemented.  Reason:
// the declared type of a parameter does not match what the macro body
// receives (`int x` is a reflection of the argument expression, not an int).
// The project has instead:
//  - raw-token macros (M4, M7): ordinary consteval functions with the fixed
//    signature (token_sequence receiver, token_sequence args) ->
//    token_sequence, invoked `name!(...)` or `expr.name!(...)`; args is all
//    the tokens between the brackets, unsplit; no expression identity, no
//    single-evaluation guarantee (m4/precedence-pitfall.C,
//    m5/raw-args-pitfalls.C);
//  - macro_expr (M8): a function declaration annotated
//    `[[=std::meta::macro_expr(^^impl)]]` with return type `decltype(auto)`;
//    ordinary overload resolution selects the declaration, impl (same
//    signature) runs on the tokens, the result is parsed as one expression
//    (m8/basic.C).
// Project forms of the same examples: m8/basic.C (id), m4/exit-fwd.C and
// m6/exit-fwd-in-template.C (fwd), m4/exit-define-op.C, m4/exit-vec.C,
// m5/check-token-walk.C.  §3.3's "argument evaluated twice" error has no
// project counterpart: m5/raw-args-pitfalls.C shows the double evaluation.
// One more difference: a paper macro may declare a return type that the
// expansion is converted to (`__macro id(int x) -> int`); a macro_expr
// declaration must say `decltype(auto)` (m8/neg-declaration.C).
// The paper's code as written; the vec loop uses emplace_back instead of
// libc++'s __emplace_back_assume_capacity, and its do expression is replaced
// by an immediately-invoked lambda, so that only the declaration forms keep
// this file out of the planned set (the do-expression originals are in
// do-expr-macros.C).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <concepts>
#include <memory>
#include <meta>
#include <type_traits>
#include <utility>
#include <vector>

// --- §3 intro: a simple integer identity macro.
__macro id(int x) {
    return ^^{ \(x) };
}

// Expression identity: the interpolated token is the expression `1 + 2`.
// A macro_expr expansion is one expression too (m8/basic.C); a raw-token
// macro gives 7 (m4/precedence-pitfall.C).
static_assert(id!(1 + 2) * 3 == 9);
static_assert(std::same_as<decltype(id!(1)), int>);
// "conversions happen on the way in. So id!(2L) is still an int, even though
// the argument has type long."  The project does not convert: the impl
// sees tokens and id!(2L) is long (m8/basic.C).
static_assert(std::same_as<decltype(id!(2L)), int>);

// Inside the definition x is not an int: it is a reflection of an expression.
__macro id_checked(int x) {
    static_assert(std::same_as<decltype(x), std::meta::info>);
    return ^^{ \(x) };
}
static_assert(id_checked!(7) == 7);

// Conversion on the way in: user-defined conversions apply, failed
// conversions are errors at the invocation.
struct ToInt { constexpr operator int() const { return 42; } };
struct NoInt { };
static_assert(id!(ToInt{}) == 42);
static_assert(std::same_as<decltype(id!(ToInt{})), int>);
static_assert(std::same_as<decltype(id!('a')), int>);
int bad_conversion = id!(NoInt{});   // { dg-error "" }

// --- §3.1: fwd, "typed and untyped", as the paper shows them side by side.
// typed
template <class T>
__macro fwd(T&& t) {
    return ^^{ static_cast<\(type_of(t))&&>(\(t)) };
}

// untyped (under another name here: whether the two may be overloaded is not
// said).  The project's fwd (m4/exit-fwd.C) has this body, as a consteval
// function.
__macro fwd_untyped(std::meta::token_sequence toks) {
    return ^^{ static_cast<decltype(\(toks))&&>(\(toks)) };
}

struct Widget { };
void sink(Widget&);
void sink(Widget&&) = delete;
int  pick(Widget&);
char pick(Widget&&);

template <class T>
auto relay(T&& w) -> decltype(auto) {
    return pick(fwd!(w));
}
static_assert(std::same_as<decltype(relay(std::declval<Widget&>())), int>);
static_assert(std::same_as<decltype(relay(Widget{})), char>);

template <class T>
auto relay_untyped(T&& w) -> decltype(auto) {
    return pick(fwd_untyped!(w));
}
static_assert(std::same_as<decltype(relay_untyped(std::declval<Widget&>())), int>);
static_assert(std::same_as<decltype(relay_untyped(Widget{})), char>);

// "we need to be careful that in the typed case that we don't try to return
// ^^{ static_cast<T&&>(\(t)) }.  That would produce the literal tokens
// static_cast<T&&>(e), where the type T&& very likely isn't the intended
// type": the token `T` in the expansion is looked up at the invocation.
template <class T>
__macro fwd_wrong(T&& t) {
    return ^^{ static_cast<T&&>(\(t)) };
}
void no_T_here(Widget& w) {
    sink(fwd_wrong!(w));   // { dg-error "" }
}

// Deduction and overloading on parameter types (project: m8/overloads.C).
__macro kind(int)    { return ^^{ 1 }; }
__macro kind(double) { return ^^{ 2 }; }
static_assert(kind!(0) == 1);
static_assert(kind!(0.0) == 2);

// --- §3.3: double evaluation.  "We diagnose if an expression is evaluated
// multiple times": the same expression reflection interpolated twice.
// "error: expansion of expression macro would evaluate this argument more
// than once", reported at the argument.  The project has no such rule: macros
// see tokens, and a doubled argument is evaluated twice
// (m5/raw-args-pitfalls.C).
__macro square(int x) {
    return ^^{ (\(x) * \(x)) };
}
int next();
int sq = square!(next());   // { dg-error "" }

// An argument that is never interpolated is never evaluated (§3.10).
__macro ignore(int x) {
    return ^^{ 0 };
}
int ig = ignore!(next());

// --- §3.6: define_op, declared with __macro.  Two token_sequence
// parameters, "automatically parsing at the comma"; invoked at namespace
// scope.  The project form is m4/exit-define-op.C.
__macro define_op(std::meta::token_sequence name,
                  std::meta::token_sequence pattern) {
    // id op id
    if (pattern.size() == 3) {
        return ^^{
            struct \(name) {
                template <class L, class R>
                constexpr decltype(auto) operator()(L&& l, R&& r) const {
                    return fwd!(l) \(pattern[1]) fwd!(r);
                }
            };
        };
    }

    // id op or op id
    auto body = token_kind_of(pattern[0]) == std::meta::token_kind::identifier
        ? ^^{ fwd!(x) \(pattern[1]) }
        : ^^{ \(pattern[0]) fwd!(x) };

    return ^^{
        struct \(name) {
            template <class T>
            constexpr decltype(auto) operator()(T&& x) const {
                return \(body);
            }
        };
    };
}

define_op!(left_shift, x << y);
define_op!(negate, -x);
define_op!(post_inc, x++);

static_assert(left_shift{}(1, 4) == 16);
static_assert(negate{}(1) == -1);

// --- §3.9: vec, loop form, with a function parameter pack of expression
// reflections.  The project form (m4/exit-vec.C) is a raw-token macro that
// splits its argument tokens at commas itself.
template <class... Args>
__macro vec(Args&&... args) {
    using T = std::remove_cvref_t<Args...[0]>;

    auto emplace_back_loop = std::meta::token_sequence();
    for (std::meta::info expr : {args...}) {
        emplace_back_loop += ^^{
            res.emplace_back(\(expr));
        };
    }

    return ^^{
        [&] {
            auto res = ::std::vector<\(^^T)>();
            res.reserve(\(sizeof...(Args)));
            \(emplace_back_loop);
            return res;
        }()
    };
}

auto v = vec!{
    std::make_unique<int>(1),
    std::make_unique<int>(2),
};
static_assert(std::same_as<decltype(v), std::vector<std::unique_ptr<int>>>);

// The alternative the paper sketches in §3.13 for telling the two meanings
// apart: only parameters marked `^^` are captured by reflection.
//
//   template <class T>
//   __macro check(^^T&& cond) {
//       // perhaps now it is more obvious that here cond has
//       // type std::meta::info, not T&&
//   }
