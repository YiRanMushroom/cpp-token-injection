// project extension (milestones-r1.md X2) — the parentheses hold names of consteval functions from std::meta::info to std::meta::token_sequence; what the function returns must parse as a class body
// PROJECT DESIGN: `consteval auto metafn(std::meta::info proto) ->
// std::meta::token_sequence`.  A metafunction that returns a reflection of a
// class (the earlier design) is an error:
// not-planned/metaclass-returns-reflection.C.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fmetaclass" }

#include <meta>
#include <string_view>

using seq = std::meta::token_sequence;

consteval auto good(std::meta::info) -> seq { return ^^{ }; }
constexpr auto not_consteval(std::meta::info) -> seq { return ^^{ }; }
consteval std::meta::info returns_info(std::meta::info p) { return p; }
consteval int returns_int(std::meta::info) { return 0; }
consteval std::string_view returns_text(std::meta::info) { return "int v;"; }
consteval auto takes_int(int) -> seq { return ^^{ }; }
consteval auto takes_tokens(seq) -> seq { return ^^{ }; }
consteval auto two_params(std::meta::info, std::meta::info) -> seq { return ^^{ }; }
consteval auto with_default(std::meta::info, int = 0) -> seq { return ^^{ }; }
template <int N> consteval auto templ(std::meta::info) -> seq { return ^^{ }; }
int variable;
struct Type {};
constexpr auto lambda = [](std::meta::info) consteval -> seq { return ^^{ }; };

struct(undeclared) A {};        // { dg-error "" }
struct(variable) B {};          // { dg-error "" }
struct(Type) C {};              // { dg-error "" }
struct(returns_info) D0 {};     // { dg-error "" }
struct(returns_int) D1 {};      // { dg-error "" }
struct(returns_text) D2 {};     // { dg-error "" }  no implicit tokenize
struct(takes_int) E0 {};        // { dg-error "" }
struct(takes_tokens) E1 {};     // { dg-error "" }
struct(two_params) F {};        // { dg-error "" }

// Names only: no arguments, no expressions.  A comma-separated list is a
// chain (chain.C).
struct(good(1)) G {};           // { dg-error "" }
struct(&good) J {};             // { dg-error "" }
struct((good)) K {};            // { dg-error "" }
struct(lambda) M {};            // { dg-error "" }
struct(good, variable) H {};    // { dg-error "" }  every element of a chain is checked
// DECISION NEEDED: a template-id as the metafunction, `struct(templ<1>) Name`.
// Assumed: accepted; it names one function.  
struct(templ<1>) I {};

// DECISION NEEDED: constexpr-but-not-consteval metafunctions, extra defaulted parameters, overload sets.
// Assumed: constexpr is rejected ("a consteval function"); extra defaulted
// parameters are accepted (callable with one info); an overloaded name is
// resolved as a call with one std::meta::info argument.
struct(not_consteval) N {};     // { dg-error "" }
struct(with_default) O {};
consteval auto over(std::meta::info) -> seq { return ^^{ int from_info; }; }
consteval auto over(int) -> seq { return ^^{ int from_int; }; }
struct(over) P {};
static_assert(sizeof(P::from_info) == sizeof(int));

// --- The returned tokens must be a class body (member-specification). ---
consteval auto statement(std::meta::info) -> seq { return ^^{ return 0; }; }
consteval auto ns_decl(std::meta::info) -> seq { return ^^{ namespace n { } }; }
consteval auto incomplete(std::meta::info) -> seq { return ^^{ int v }; }
consteval auto bad_type(std::meta::info) -> seq { return ^^{ undeclared_type v; }; }
struct(statement) Q1 {};        // { dg-error "" }
struct(ns_decl) Q3 {};          // { dg-error "" }
struct(incomplete) Q4 {};       // { dg-error "" }  cannot borrow a `;`
struct(bad_type) Q5 {};         // { dg-error "" }

// The written body must itself be a valid class body: it is parsed first.
struct(good) R { undeclared_type v; };          // { dg-error "" }

// TODO(diag): errors in the returned body point into the metafunction's
// literal, with a note at the class.
