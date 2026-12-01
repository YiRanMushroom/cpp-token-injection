// P4380R1 §3.2 — the paper's macros whose expansion is a P2806 do expression, verbatim: check (§3.2), fun (§3.4), vec (§3.9)
// { dg-skip-if "not planned: needs P2806 do expressions and the paper's __macro declarations" { *-*-* } }
// The planned adaptations are raw-token macros: m5/check-token-walk.C
// (check, walking the argument's tokens), m4/exit-vec.C and
// m4/lambda-fun-arrow.C / m4/exit-lambda.C; the do expression becomes a
// statement or an immediately-invoked lambda.
// `fun` uses the $ spelling, which is implemented (M2, tests in
// m2/interp-dollar-*.C and m2/dollar-paper-forms.C); what keeps it here is
// the `__macro` declaration and the do expression in the macro body.  The
// expression queries check uses (operands_of / operator_of /
// is_binary_operation) are on the 不做 list.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <cstddef>
#include <memory>
#include <meta>
#include <print>
#include <source_location>
#include <type_traits>
#include <vector>

// §3.1, typed
template <class T>
__macro fwd(T&& t) {
    return ^^{ static_cast<\(type_of(t))&&>(\(t)) };
}

// ---------------------------------------------------------------- §3.2 check
consteval auto is_comparison(std::meta::operators op) -> bool {
    switch (op) {
        using enum std::meta::operators;
        case op_equals_equals:
        case op_exclamation_equals:
        case op_less:
        case op_greater:
        case op_less_equals:
        case op_greater_equals:
            return true;
        default:
            return false;
    }
}

template <class T, class U>
auto check_fail(char const* text, std::source_location sloc, T const& lhs, char const* op, U const& rhs) -> void {
    std::println("{}:{}: FAILED:", sloc.file_name(), sloc.line());
    std::println("  CHECK( {} )", text);
    std::println("with expansion:");
    std::println("  {} {} {}", lhs, op, rhs);
}

template <class T>
auto check_fail(char const* text, std::source_location sloc, T const& expr) -> void {
    std::println("{}:{}: FAILED:", sloc.file_name(), sloc.line());
    std::println("  CHECK( {} )", text);
    std::println("with expansion:");
    std::println("  {}", expr);
}

template <class T>
__macro check(T&& cond) {
    auto const text = std::meta::str_lit(source_text_of(cond));
    auto const sloc = source_location_of(cond);

    if (is_binary_operation(cond) and is_comparison(operator_of(cond))) {
        auto ops = operands_of(cond);
        char const* op = stringize(^^{ \(operator_of(cond)) });

        return ^^{
            do {
                auto&& lhs = \(ops[0]);
                auto&& rhs = \(ops[1]);
                if (not (fwd!(lhs) \(operator_of(cond)) fwd!(rhs))) {
                    ::check_fail(\(text), \(sloc), lhs, \(op), rhs);
                }
            }
        };
    }

    return ^^{
        do {
            auto&& expr = \(cond);
            if (!static_cast<bool>(expr)) {
                ::check_fail(\(text), \(sloc), expr);
            }
        }
    };
}

int f();
int g();

void use_check() {
    check!(f() == g());
    check!(f());
}

// ------------------------------------------------------------------ §3.4 fun
struct Fun {
    std::meta::token_sequence args;
    std::meta::token_sequence body;
};

__macro fun(std::meta::token_sequence tokens) {
    auto [args, body] = do -> Fun {
        auto args = std::meta::list_builder(^^{ , });
        for (size_t i = 0; i < tokens.size(); ++i) {
            auto const tok = tokens[i];
            if (token_kind_of(tok) == std::meta::token_kind::identifier) {
                args += ^^{ auto&& $tok };
            } else if (tok == ^^{ = }) {
                if (tokens[i + 1] != ^^{ > }) {
                    throw "expected '=>' token";
                }
                do_return {
                    .args = args,
                    .body = tokens.subseq(i + 2),
                };
            }
        }

        throw "failed to parse fun";
    };

    return ^^{
        [&]($args) -> decltype(auto) {
            return $body;
        }
    };
}

struct Pt { int x; int y; };
static_assert(fun!(p => p.x)(Pt{1, 2}) == 1);
static_assert(fun!((l, r) => l.y < r.y)(Pt{0, 1}, Pt{0, 2}));

// Notes on the paper's code:
// - the do expression is used INSIDE the macro body here (ordinary constant
//   evaluation), not in the expansion;
// - `.args = args` initialises a token_sequence from a list_builder through
//   its conversion operator;
// - `tok == ^^{ = }` and `tokens[i + 1] != ^^{ > }` compare a token with a
//   one-token sequence; `=>` reaches the macro as the two tokens `=` `>`.

// ------------------------------------------------------------------ §3.9 vec
template <class... Args>
__macro vec(Args&&... args) {
    using T = std::remove_cvref_t<Args...[0]>;

    auto emplace_back_loop = std::meta::token_sequence();
    for (std::meta::info expr : {args...}) {
        emplace_back_loop += ^^{
            res.__emplace_back_assume_capacity(\(expr));
        };
    }

    return ^^{
        do {
            auto res = ::std::vector<\(^^T)>();
            res.reserve(\(sizeof...(Args)));
            \(emplace_back_loop);
            do_return res;
        }
    };
}

auto v = vec!{
    std::make_unique<int>(1),
    std::make_unique<int>(2),
};

// The same loop as a single pack expansion (the paper's second column):
template <class... Args>
__macro vec2(Args&&... args) {
    using T = std::remove_cvref_t<Args...[0]>;

    auto emplace_back_loop = ^^{
        \(
            ^^{
                res.__emplace_back_assume_capacity(\(args));
            }...;
            ^^{ }
        )
    };

    return ^^{
        do {
            auto res = ::std::vector<\(^^T)>();
            res.reserve(\(sizeof...(Args)));
            \(emplace_back_loop);
            do_return res;
        }
    };
}

auto v2 = vec2![std::make_unique<int>(1), std::make_unique<int>(2)];

// TODO(api): __emplace_back_assume_capacity is a libc++ helper; libstdc++ has
// no public equivalent.
