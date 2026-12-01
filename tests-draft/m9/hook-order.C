// P4380R1 §2.5 — order of hooks: several annotations on one class, and the three kinds of hook relative to each other
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

// Each hook appends one member `static constexpr int <tag> = <number of
// members named step_* seen so far>;` so the order can be read back.
consteval int steps_so_far(std::meta::info r) {
  int n = 0;
  for (auto m : members_of(r, std::meta::access_context::unchecked()))
    if (has_identifier(m) && identifier_of(m).starts_with("step_")) ++n;
  return n;
}

struct First {
  consteval auto inject_members(std::meta::info r) const -> std::meta::token_sequence {
    return ^^{ static constexpr int step_first = \(steps_so_far(r)); };
  }
};
struct Second {
  consteval auto inject_members(std::meta::info r) const -> std::meta::token_sequence {
    return ^^{ static constexpr int step_second = \(steps_so_far(r)); };
  }
};
inline constexpr First first{};
inline constexpr Second second{};

// DECISION NEEDED: order of inject_members hooks when a class has several annotations.
// The paper is silent.  Assumed: in the order the annotations are written,
// and each hook's tokens are injected before the next hook runs (so the
// second hook can observe what the first one added, as §2.4-style
// members_of on the incomplete class allows).
struct [[=first, =second]] A { };
static_assert(A::step_first == 0);
static_assert(A::step_second == 1);

struct [[=second, =first]] B { };
static_assert(B::step_second == 0);
static_assert(B::step_first == 1);

// Annotations in separate attribute-specifiers: same rule, left to right.
struct [[=first]] [[=second]] C { };
static_assert(C::step_first == 0 && C::step_second == 1);

// DECISION NEEDED: the same annotation value twice.
// Assumed: the hook runs once per annotation, so this is a redeclaration error.
struct [[=first, =first]] Twice { };   // { dg-error "" }

// One annotation with all hooks: inject_members strictly before on_complete
// (stated by §2.5: "right before the }" versus "becomes complete").
struct Both {
  consteval auto inject_members(std::meta::info) const -> std::meta::token_sequence {
    return ^^{ static constexpr int step_members = 0; };
  }
  consteval auto on_complete(std::meta::info r) const -> void {
    int n = steps_so_far(r);
    queue_injection(parent_of(r), ^^{
      constexpr int \(std::meta::id(identifier_of(r), "_steps_at_complete")) = \(n);
    });
  }
};
inline constexpr Both both{};

struct [[=both]] D { };
static_assert(D_steps_at_complete == 1);

// DECISION NEEDED: on a class template, on_template_defined versus the other two hooks.
// Assumed: on_template_defined once at the definition; inject_members and
// on_complete for each specialization when it is instantiated, never for the
// template itself.
struct Count {
  consteval auto on_template_defined(std::meta::info t) const -> void {
    queue_injection(parent_of(t), ^^{ constexpr int template_hook_ran = 1; });
  }
  consteval auto inject_members(std::meta::info) const -> std::meta::token_sequence {
    return ^^{ static constexpr int members_hook_ran = 1; };
  }
};
inline constexpr Count count{};

template <class T> struct [[=count]] E { };
static_assert(template_hook_ran == 1);
static_assert(E<int>::members_hook_ran == 1);
static_assert(E<char>::members_hook_ran == 1);

// DECISION NEEDED: two on_complete hooks queueing into the same namespace.
// Assumed: annotation order, each hook's queue flushed when that hook returns.
struct QA {
  consteval auto on_complete(std::meta::info) const -> void {
    queue_injection(^^::, ^^{ constexpr int ordered_a = 1; });
  }
};
struct QB {
  consteval auto on_complete(std::meta::info) const -> void {
    queue_injection(^^::, ^^{ constexpr int ordered_b = ordered_a + 1; });   // needs QA's tokens first
  }
};
inline constexpr QA qa{};
inline constexpr QB qb{};
struct [[=qa, =qb]] F { };
static_assert(ordered_b == 2);
