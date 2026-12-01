// P4380R1 §3, project form (macro_expr) — errors at an annotated declaration: return type other than decltype(auto), a body, an impl without the macro signature, the annotation on a non-function
// PROJECT DESIGN (milestones-r1.md M8): "the return type must be written
// `decltype(auto)`; no function body is needed"; "impl has the same
// signature as an M4 macro".  The type of an invocation is the type of the
// expansion, so a declared return type would be a promise nobody checks.
// (The paper's macros may declare one: `__macro id(int x) -> int`.)
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <concepts>
#include <meta>

using seq = std::meta::token_sequence;

consteval auto impl(seq, seq args) -> seq { return args; }

// Accepted: leading and trailing form.
[[=std::meta::macro_expr(^^impl)]] decltype(auto) ok1(int);
[[=std::meta::macro_expr(^^impl)]] auto ok2(int) -> decltype(auto);
static_assert(ok1!(1) + ok2!(2) == 3);

// Rejected return types; the error is at the declaration, used or not.
[[=std::meta::macro_expr(^^impl)]] void r_void(int);                    // { dg-error "" }
[[=std::meta::macro_expr(^^impl)]] int r_int(int);                      // { dg-error "" }
[[=std::meta::macro_expr(^^impl)]] auto r_auto(int);                    // { dg-error "" }
[[=std::meta::macro_expr(^^impl)]] auto r_trailing_int(int) -> int;     // { dg-error "" }
[[=std::meta::macro_expr(^^impl)]] auto&& r_auto_ref(int);              // { dg-error "" }
[[=std::meta::macro_expr(^^impl)]] decltype(0) r_decltype_expr(int);    // { dg-error "" }
template <class T>
[[=std::meta::macro_expr(^^impl)]] T&& r_fwd(T&&);                      // { dg-error "" }
template <class T>
[[=std::meta::macro_expr(^^impl)]] auto r_tdecl(T t) -> decltype(t);    // { dg-error "" }
struct S {
  [[=std::meta::macro_expr(^^impl)]] decltype(auto) ok(int);
  [[=std::meta::macro_expr(^^impl)]] int r_mem(int);                    // { dg-error "" }
  [[=std::meta::macro_expr(^^impl)]] static void r_static();            // { dg-error "" }
};
// DECISION NEEDED: a constrained placeholder, `std::integral decltype(auto) f(int);`
// Assumed: rejected too; the rule is spelled "must be written decltype(auto)".
[[=std::meta::macro_expr(^^impl)]] std::integral decltype(auto) r_constrained(int);   // { dg-error "" }

// DECISION NEEDED: an annotated declaration that also has a body.
// "No function body is needed."  Assumed: a body is an error; it would
// deduce a return type that plays no role.
[[=std::meta::macro_expr(^^impl)]]
decltype(auto) defined(int x) { return x; }                             // { dg-error "" }

// The annotation's argument must reflect a consteval function with the macro
// signature (token_sequence receiver, token_sequence args) -> token_sequence.
// DECISION NEEDED: when the impl's signature is checked.
// Assumed: at the declaration, since the signature is fixed.  The 不做 list
// rules out impls that take one parameter per argument.
int not_a_function;
struct T {};
consteval auto one_param(seq args) -> seq { return args; }
consteval auto per_argument(std::meta::token, std::meta::token) -> seq { return ^^{ 0 }; }
consteval auto with_info(std::meta::info, seq) -> seq { return ^^{ 0 }; }
consteval auto returns_int(seq, seq) -> int { return 0; }
[[=std::meta::macro_expr(^^not_a_function)]] decltype(auto) n1(int);    // { dg-error "" }
[[=std::meta::macro_expr(^^T)]]              decltype(auto) n2(int);    // { dg-error "" }
[[=std::meta::macro_expr(42)]]               decltype(auto) n3(int);    // { dg-error "" }
[[=std::meta::macro_expr()]]                 decltype(auto) n4(int);    // { dg-error "" }
[[=std::meta::macro_expr(^^one_param)]]      decltype(auto) n5(int);    // { dg-error "" }
[[=std::meta::macro_expr(^^per_argument)]]   decltype(auto) n6(int, int);  // { dg-error "" }
[[=std::meta::macro_expr(^^with_info)]]      decltype(auto) n7(int);    // { dg-error "" }
[[=std::meta::macro_expr(^^returns_int)]]    decltype(auto) n8(int);    // { dg-error "" }

// Two annotations; the annotation on something that is not a function.
[[=std::meta::macro_expr(^^impl), =std::meta::macro_expr(^^impl)]]
decltype(auto) twice(int);                                              // { dg-error "" }
[[=std::meta::macro_expr(^^impl)]] int variable;                        // { dg-error "" }
struct [[=std::meta::macro_expr(^^impl)]] Class {};                     // { dg-error "" }

// An impl may itself be usable as a raw-token macro: it is an ordinary
// function with the macro signature.
static_assert(impl!(7) == 7);

// TODO(diag): "a macro_expr declaration must have return type decltype(auto)".
