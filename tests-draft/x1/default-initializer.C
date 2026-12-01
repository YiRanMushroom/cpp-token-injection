// project extension (plan §3.3) — default_initializer_of(m): `= e` yields e; `{ ... }` yields the braces and all
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -ftoken-reflections" }

#include <meta>
#include <string_view>

#define SEVEN 7

struct S {
  int none;
  int eq = 1 + 2;
  int braced{3};
  int eq_braced = {4};
  int empty_braces{};
  int macro = SEVEN;
  std::string_view str = "ab" "cd";
  int uses_later = later * 2;        // complete-class context
  int bits : 4 = 5;
  int arr[2] = {1, 2};
  static constexpr int later = 21;
};

static_assert(!has_default_member_initializer(^^S::none));
static_assert(has_default_member_initializer(^^S::eq));
static_assert(default_initializer_of(^^S::eq) == ^^{ 1 + 2 });
static_assert(default_initializer_of(^^S::braced) == ^^{ {3} });
static_assert(default_initializer_of(^^S::braced) != ^^{ 3 });
static_assert(default_initializer_of(^^S::braced).size() == 3);       // `{`, `3`, `}`
// `= {4}`: the `= e` rule with e being `{4}`.  Indistinguishable from `{4}` written directly.
static_assert(default_initializer_of(^^S::eq_braced) == ^^{ {4} });
static_assert(default_initializer_of(^^S::empty_braces) == ^^{ {} });
static_assert(default_initializer_of(^^S::macro) == ^^{ 7 });
static_assert(default_initializer_of(^^S::str) == ^^{ "abcd" });
static_assert(default_initializer_of(^^S::uses_later) == ^^{ later * 2 });
static_assert(default_initializer_of(^^S::bits) == ^^{ 5 });         // not the width
static_assert(default_initializer_of(^^S::arr) == ^^{ {1, 2} });

// Reached through nonstatic_data_members_of as well.
consteval int count_with_initializer(std::meta::info cls) {
  int n = 0;
  for (auto m : nonstatic_data_members_of(cls, std::meta::access_context::unchecked()))
    if (has_default_member_initializer(m) && !default_initializer_of(m).empty()) ++n;
  return n;
}
static_assert(count_with_initializer(^^S) == 9);
