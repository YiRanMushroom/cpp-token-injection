// P4380R1 §2.2 — hooks may be const member functions (§2.2, §2.5, §2.6) or static member functions (§2.10); an annotation type may define any subset of them
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

// const non-static member functions (§2.2 form).
struct ConstHooks {
  consteval auto inject_members(std::meta::info) const -> std::meta::token_sequence {
    return ^^{ static constexpr int from_const = 1; };
  }
};
inline constexpr ConstHooks const_hooks{};

// static member functions (§2.10 form).
struct StaticHooks {
  static consteval auto inject_members(std::meta::info) -> std::meta::token_sequence {
    return ^^{ static constexpr int from_static = 2; };
  }
  static consteval auto on_complete(std::meta::info r) -> void {
    queue_injection(parent_of(r), ^^{ constexpr int static_on_complete_ran = 1; });
  }
};
inline constexpr auto static_hooks = StaticHooks();

struct [[=const_hooks]] A { };
struct [[=static_hooks]] B { };
static_assert(A::from_const == 1);
static_assert(B::from_static == 2);
static_assert(static_on_complete_ran == 1);

// An annotation written as a prvalue, not a named constant.
struct [[=ConstHooks{}]] A2 { };
static_assert(A2::from_const == 1);

// No hooks at all: an ordinary P3394 annotation, nothing is injected.
struct Marker { };
inline constexpr Marker marker{};
struct [[=marker]] C { int x; };
static_assert(sizeof(C) == sizeof(int));
static_assert(annotations_of(^^C).size() == 1);

// Annotations of non-class type have no member functions and are ignored.
struct [[=1, ="text"]] D { };

// A subset: only on_complete.  The absent hooks are simply not called.
struct OnlyComplete {
  consteval auto on_complete(std::meta::info r) const -> void {
    queue_injection(parent_of(r), ^^{ constexpr int only_complete_ran = 1; });
  }
};
inline constexpr OnlyComplete only_complete{};
template <class T> struct [[=only_complete]] T1 { };   // no on_template_defined: fine
struct [[=only_complete]] E { };
static_assert(only_complete_ran == 1);

// DECISION NEEDED: how a hook is recognised.
// The paper only shows examples.  Assumed: by name; a member named like a
// hook that cannot be called as `annot.hook(reflection)` is an error where
// the annotation is used, not silently skipped (see neg-hook-signature.C).
// A hook inherited from a base class of the annotation type is found too.
struct Derived : ConstHooks { };
inline constexpr Derived derived{};
struct [[=derived]] F { };
static_assert(F::from_const == 1);

// DECISION NEEDED: hooks on annotations of entities that are neither classes, enums nor class templates.
// Assumed: never called (a function, a variable, a data member, a namespace).
struct Loud {
  consteval auto on_complete(std::meta::info) const -> void { throw "unexpected on_complete"; }
  consteval auto inject_members(std::meta::info) const -> std::meta::token_sequence {
    throw "unexpected inject_members";
  }
};
inline constexpr Loud loud{};
[[=loud]] void fn();
[[=loud]] int var;
struct G { [[=loud]] int member; };
