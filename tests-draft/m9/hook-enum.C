// P4380R1 §2.10 — on_complete on an enumeration: the hook receives the completed enum and can generate code from its enumerators
// §2.10 is the only place the paper shows a hook on an enum; only on_complete is shown.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>
#include <string_view>

// Generate `constexpr std::string_view to_string(E)` next to the enum.
struct EnumToString {
  consteval auto on_complete(std::meta::info e) const -> void {
    if (!is_enum_type(e)) throw "enum_to_string on a non-enum";
    if (!is_enumerable_type(e)) throw "the enum is not complete";
    std::meta::token_sequence cases = ^^{ };
    for (std::meta::info en : enumerators_of(e)) {
      // \(en): an entity token for the enumerator, usable as a constant
      // expression; str_lit gives the string literal.
      cases += ^^{ case \(en): return \(std::meta::str_lit(identifier_of(en))); };
    }
    queue_injection(parent_of(e), ^^{
      constexpr std::string_view to_string(\(e) v) {
        switch (v) {
          \(cases)
        }
        return "?";
      }
    });
  }
};
inline constexpr EnumToString enum_to_string{};

namespace app {
  enum class [[=enum_to_string]] Color { red, green, blue };
  enum [[=enum_to_string]] Plain : unsigned char { one = 1, two };
}

// DECISION NEEDED: when tokens queued by on_complete are injected.
// Assumed: when the hook call finishes (see hook-timing.C).
static_assert(to_string(app::Color::green) == "green");   // ADL: declared in app
static_assert(to_string(app::two) == "two");
static_assert(to_string(app::Color(17)) == "?");

// An opaque-enum-declaration is not a completion; the hook runs at the definition.
struct CountEnumerators {
  consteval auto on_complete(std::meta::info e) const -> void {
    queue_injection(parent_of(e), ^^{
      constexpr int \(std::meta::id(identifier_of(e), "_count")) = \(enumerators_of(e).size());
    });
  }
};
inline constexpr CountEnumerators count_enumerators{};

enum class [[=count_enumerators]] Later : int;
template <class = void> concept later_counted = requires { Later_count; };
static_assert(!later_counted<>);
enum class [[=count_enumerators]] Later : int { a, b, c };
static_assert(Later_count == 3);

// DECISION NEEDED: inject_members on an enumeration.
// The paper describes inject_members only for classes ("right before the }
// when the class ... is about to be complete").  Assumed: not called for
// enums, so the throwing hook below is never run.
// (If it were called, the natural meaning would be extra enumerators.)
struct NoMembersForEnums {
  consteval auto inject_members(std::meta::info) const -> std::meta::token_sequence {
    throw "inject_members called for an enum";
  }
};
inline constexpr NoMembersForEnums no_members_for_enums{};
enum class [[=no_members_for_enums]] Quiet { q };
