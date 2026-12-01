// project extension (plan §3.3) — default_argument_of(p): the tokens after `=`, without the `=`
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -ftoken-reflections" }

#include <meta>
#include <type_traits>
#include <utility>

#define FORTY 40
constexpr int two = 2;

void f(int plain,
       int sum = 1 + two,
       const char* s = "ab" "cd",
       int m = FORTY + 2,
       std::pair<int, int> braced = {1, 2},
       int call = (two, 3),
       int (*fp)(int) = [](int v) { return v + 1; });

constexpr auto ps = parameters_of(^^f);

static_assert(!has_default_argument(ps[0]));
static_assert(has_default_argument(ps[1]));
static_assert(default_argument_of(ps[1]) == ^^{ 1 + two });
static_assert(default_argument_of(ps[1]) != ^^{ = 1 + two });       // `=` is not included
static_assert(default_argument_of(ps[1]) != ^^{ 3 });               // tokens, not the value
static_assert(default_argument_of(ps[2]) == ^^{ "abcd" });          // phase 6 already happened
static_assert(default_argument_of(ps[3]) == ^^{ 40 + 2 });          // macros already expanded
static_assert(default_argument_of(ps[4]) == ^^{ {1, 2} });          // braces are part of it
static_assert(default_argument_of(ps[5]) == ^^{ (two, 3) });      // stops at the right comma
static_assert(default_argument_of(ps[6]) == ^^{ [](int v) { return v + 1; } });   // last one stops at `)`

// The result is an ordinary token sequence.
static_assert(std::is_same_v<decltype(default_argument_of(ps[1])), std::meta::token_sequence>);
static_assert(default_argument_of(ps[1]).size() == 3);
static_assert(default_argument_of(ps[1])[1] == ^^{ + });
static_assert(^^{ x = \(default_argument_of(ps[1])); } == ^^{ x = 1 + two; });
static_assert(^^{ x = } + default_argument_of(ps[1]) + ^^{ ; } == ^^{ x = 1 + two; });

// Member functions: default arguments are parsed late (complete-class context),
// their tokens are still recorded.
struct S {
  int g(int a = later + 1) const;
  static constexpr int later = 5;
};
static_assert(default_argument_of(parameters_of(^^S::g)[0]) == ^^{ later + 1 });
