// P4380R1 §3.13 — conditional data members: maybe!(B, int sometimes); and macro expansion inside a mem-initializer-list
// { dg-skip-if "not planned: §3.13 is under 不做; needs the paper's __macro with a typed parameter and macro expansion in a mem-initializer-list" { *-*-* } }
// The paper's example as written.  milestones-r1.md, 不做: "§3.13 conditional
// data members".  It needs things the project does not have: the paper's
// `__macro` declaration with a typed parameter (`bool cond`, read with
// constant_of); a macro in member-declaration position whose result depends
// on a template argument (raw-token macros, M4, are expanded when the
// template is parsed and see only tokens; macro_expr, M8, is expression in,
// expression out); macro invocation inside a mem-initializer-list, and the
// rule that such an expansion may only produce a mem-initializer-list.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <meta>
#include <string_view>

// Mixed parameters: one typed (an expression reflection inside the body),
// one token sequence.
__macro maybe(bool cond, std::meta::token_sequence decl) {
    return extract<bool>(constant_of(cond))
        ? decl
        : ^^{ };
}

__macro init_if_member(std::meta::token_sequence init) {
    std::meta::info ctor = std::meta::macro_expansion_context();
    if (not std::meta::is_constructor(ctor)) {
        std::constexpr_error_str("init-if-member",
                                 "init_if_member! must initialize a constructor");
    }

    std::string_view name = identifier_of(init[0]);
    auto ctx = std::meta::access_context::unchecked();
    for (std::meta::info m : nonstatic_data_members_of(parent_of(ctor), ctx)) {
        if (has_identifier(m) && identifier_of(m) == name) {
            return init;
        }
    }
    return ^^{};
}

template <bool B>
struct C {
    int always;
    maybe!(B, int sometimes);

    constexpr C(int x, int y)
        : always(x)
        , init_if_member!(sometimes(y))
    { }
};

static_assert(sizeof(C<false>) == sizeof(int));
static_assert(sizeof(C<true>) == 2 * sizeof(int));
static_assert(C<true>(1, 2).sometimes == 2);
static_assert(C<false>(1, 2).always == 1);
template <class T> concept has_sometimes = requires (T t) { t.sometimes; };
static_assert(has_sometimes<C<true>>);
static_assert(!has_sometimes<C<false>>);

// Notes on the paper's code:
// - `maybe!(B, int sometimes);` leaves a lone `;` in the class when the
//   expansion is empty (an empty-declaration, valid in a class).
// - `, init_if_member!(sometimes(y))` leaves `always(x) ,` with nothing after
//   the comma when the expansion is empty; the paper does not say how the
//   dangling comma is treated.
// - constant_of is used here and mentioned in a §4.1 comment only
//   ("is_constant_expression: constant_of(e) would succeed"); it has no
//   declaration in the §4.1 listing.

// "No shenanigans like hijacking the constructor with an { allowed."
__macro hijack(std::meta::token_sequence) {
    return ^^{ always(0) { } int stray; C(int) : always(1) };
}
struct H {
    int always;
    constexpr H() : hijack!(x) { }   // { dg-error "" }
};

// The alternative the paper sketches for constant arguments: only parameters
// marked ^^ are captured by reflection, the others are plain constants.
//
//   __macro maybe(bool cond, std::meta::token_sequence decl) {
//       return cond ? decl : ^^{ };
//   }
//
//   template <class T>
//   __macro check(^^T&& cond) {
//       // perhaps now it is more obvious that here cond has
//       // type std::meta::info, not T&&
//   }
//
// The paper leaves the choice open ("the model might not quite be right when
// it comes to passing constants").
