// P4380R1 §2.5 — malformed hooks and ill-formed hook output are diagnosed at the annotated entity
// The paper gives the three signatures by example only (inject_members returns
// a token_sequence, the other two return void); everything here is this
// project's reading.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

// inject_members must return something convertible to token_sequence.
struct ReturnsInt {
  consteval auto inject_members(std::meta::info) const -> int { return 0; }
};
inline constexpr ReturnsInt returns_int{};
struct [[=returns_int]] A { };   // { dg-error "" }

struct ReturnsVoid {
  consteval auto inject_members(std::meta::info) const -> void { }
};
inline constexpr ReturnsVoid returns_void{};
struct [[=returns_void]] B { };   // { dg-error "" }

// Convertible to token_sequence is enough: a list_builder (§2.1 interpolates
// one directly, and it has a conversion operator).
struct ReturnsBuilder {
  consteval auto inject_members(std::meta::info) const {
    auto lb = std::meta::list_builder();
    lb += ^^{ int from_builder; };
    return lb;
  }
};
inline constexpr ReturnsBuilder returns_builder{};
struct [[=returns_builder]] B2 { };
static_assert(sizeof(B2) == sizeof(int));

// DECISION NEEDED: a hook that is not consteval.
// Hooks are called by the compiler during translation and take a
// std::meta::info, so a non-consteval one cannot be an immediate function
// call with a reflection argument.  Assumed: an error at the annotated class.
// A hook template keeps the info parameter out of the declaration, so only
// the hook rule can reject it.
struct NotConsteval {
  constexpr auto on_complete(auto) const -> void { }
};
inline constexpr NotConsteval not_consteval{};
struct [[=not_consteval]] C { };   // { dg-error "" }

// A hook that cannot be called with one reflection argument.
struct WrongParams {
  consteval auto on_complete() const -> void { }
};
inline constexpr WrongParams wrong_params{};
struct [[=wrong_params]] D { };   // { dg-error "" }

// DECISION NEEDED: a non-void result from on_complete / on_template_defined.
// Assumed: accepted and discarded (the paper says "the first two callbacks
// are void", not that they must be).
struct ReturnsSomething {
  consteval auto on_complete(std::meta::info) const -> int { return 1; }
};
inline constexpr ReturnsSomething returns_something{};
struct [[=returns_something]] E { };

// A hook that throws: reported at the annotated class.
struct Throws {
  consteval auto inject_members(std::meta::info r) const -> std::meta::token_sequence {
    if (nonstatic_data_members_of(r, std::meta::access_context::unchecked()).empty())
      throw std::meta::exception(u8"needs at least one data member", ^^Throws);
    return ^^{ };
  }
};
inline constexpr Throws throws_{};
struct [[=throws_]] F { };       // { dg-error "" }
struct [[=throws_]] F2 { int x; };

// Ill-formed tokens from inject_members: the error points into the literal
// (§2.11), with a note leading back to the annotated class.
struct BadTokens {
  consteval auto inject_members(std::meta::info) const -> std::meta::token_sequence {
    return ^^{ int int oops; };   // { dg-error "" }
  }
};
inline constexpr BadTokens bad_tokens{};
// TODO(diag): assumed note wording and location.
struct [[=bad_tokens]] G { };    // { dg-message "" }

// DECISION NEEDED: inject_members tokens that are not complete member-declarations.
// Assumed: the returned sequence must parse as zero or more complete
// member-declarations on its own; it cannot lean on the class's closing brace
// (a braced literal cannot close the class anyway: braces balance).
struct Unfinished {
  consteval auto inject_members(std::meta::info) const -> std::meta::token_sequence {
    return ^^{ int unfinished };   // { dg-error "" }
  }
};
inline constexpr Unfinished unfinished{};
struct [[=unfinished]] G2 { };   // { dg-message "" }

// Ill-formed tokens queued by on_complete into another namespace.
struct BadQueued {
  consteval auto on_complete(std::meta::info r) const -> void {
    queue_injection(^^::, ^^{ constexpr undeclared_type_xyz bad_var = 0; });   // { dg-error "" }
  }
};
inline constexpr BadQueued bad_queued{};
struct [[=bad_queued]] H { };    // { dg-message "" }
