// P4380R1 §2.5 — when each hook runs: inject_members before the closing brace, on_complete at completion, on_template_defined at the template definition
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>
#include <type_traits>

// --- inject_members: the class is still incomplete, special members are not
// --- defined yet, and the members declared so far are observable (§2.4).
struct AtBrace {
  consteval auto inject_members(std::meta::info r) const -> std::meta::token_sequence {
    bool complete = is_complete_type(r);
    auto n = members_of(r, std::meta::access_context::unchecked()).size();
    bool has_ctor = false;
    for (auto m : members_of(r, std::meta::access_context::unchecked()))
      if (is_constructor(m)) has_ctor = true;
    return ^^{
      static constexpr bool was_complete = \(complete);
      static constexpr bool saw_members = \(n) >= 2;
      static constexpr bool saw_ctor = \(has_ctor);
    };
  }
};
inline constexpr AtBrace at_brace{};

struct [[=at_brace]] A {
  int x;
  int y;
};
static_assert(!A::was_complete);
static_assert(A::saw_members);
static_assert(!A::saw_ctor);        // implicit special members come later

// The injected tokens are part of the class when the special members are
// defined: a member with a default initializer added by the hook takes part
// in the implicit default constructor, and a non-trivial member added by the
// hook makes the class non-trivial.
struct NonTrivial { constexpr NonTrivial() : v(42) { } int v; };
struct AddMember {
  consteval auto inject_members(std::meta::info) const -> std::meta::token_sequence {
    return ^^{ NonTrivial added; int also = 7; };
  }
};
inline constexpr AddMember add_member{};

struct [[=add_member]] B { int x = 1; };
static_assert(!std::is_trivially_default_constructible_v<B>);
static_assert(B{}.added.v == 42 && B{}.also == 7);
static_assert(sizeof(B) >= 3 * sizeof(int));

// --- on_complete: the class is complete, including what inject_members added.
struct AtComplete {
  consteval auto on_complete(std::meta::info r) const -> void {
    if (!is_complete_type(r)) throw "on_complete on an incomplete class";
    auto n = nonstatic_data_members_of(r, std::meta::access_context::unchecked()).size();
    queue_injection(parent_of(r), ^^{
      constexpr int \(std::meta::id(identifier_of(r), "_members")) = \(n);
    });
  }
  consteval auto inject_members(std::meta::info) const -> std::meta::token_sequence {
    return ^^{ int from_hook; };
  }
};
inline constexpr AtComplete at_complete{};

struct [[=at_complete]] C { int a; int b; };
// DECISION NEEDED: when tokens queued by a hook are injected.
// Assumed: when the hook call finishes, so the variable exists here.
static_assert(C_members == 3);      // a, b and from_hook

// --- on_template_defined: runs once, at the definition, with a reflection of
// --- the template; no specialization exists yet.
struct AtTemplate {
  consteval auto on_template_defined(std::meta::info tmpl) const -> void {
    if (!is_class_template(tmpl)) throw "expected a class template";
    queue_injection(parent_of(tmpl), ^^{
      constexpr bool \(std::meta::id(identifier_of(tmpl), "_defined")) = true;
    });
  }
};
inline constexpr AtTemplate at_template{};

template <class T> struct [[=at_template]] W { T t; };
static_assert(W_defined);           // no W<...> has been named so far

// Instantiating does not run on_template_defined again (a second run would
// redeclare W_defined).
W<int> w1;
W<long> w2;

// on_template_defined is not called for a non-template class with the same annotation.
struct [[=at_template]] Plain { };
template <class = void> concept plain_defined = requires { Plain_defined; };
static_assert(!plain_defined<>);
