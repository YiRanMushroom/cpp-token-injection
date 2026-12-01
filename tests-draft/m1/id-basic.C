// P4380R1 §2.1 — std::meta::id(e...) concatenates strings and integers into one identifier token
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>
#include <string_view>

static_assert(^^{ \(std::meta::id("hello")) } == ^^{ hello });
static_assert(^^{ \(std::meta::id("hello", 1)) } == ^^{ hello1 });
static_assert(^^{ \(std::meta::id("p", 0)) } == ^^{ p0 });       // the paper's own example
static_assert(^^{ \(std::meta::id("_", 0)) } == ^^{ _0 });
static_assert(^^{ \(std::meta::id("a", 1, "b", 22, "_c")) } == ^^{ a1b22_c });
static_assert(^^{ \(std::meta::id("x", 007)) } == ^^{ x7 });     // the value, not the spelling

consteval auto getter_name(std::string_view name) {
  return ^^{ \(std::meta::id("get_", name)) };
}
static_assert(getter_name("x") == ^^{ get_x });
static_assert(getter_name("author") == ^^{ get_author });

// One identifier, not a string literal and not several tokens.
static_assert(^^{ \(std::meta::id("ab")) } != ^^{ "ab" });
static_assert(^^{ \(std::meta::id("a", "b")) } != ^^{ a b });
static_assert(^^{ \(std::meta::id("a", "b")) } == ^^{ ab });

// id is a function, not syntax: its result can be named and interpolated more
// than once (§2.1: `auto pN = id("p", k++);`), and it can be found through a
// using-declaration (§2.1: `using std::meta::id;`).
consteval auto cast_arg(int k) {
  using std::meta::id;
  auto pN = id("p", k);
  return ^^{ static_cast<decltype(\(pN))&&>(\(pN)) };
}
static_assert(cast_arg(3) == ^^{ static_cast<decltype(p3)&&>(p3) });

// Two calls with the same resulting spelling give equal tokens.
static_assert(^^{ \(std::meta::id("ab", 1)) } == ^^{ \(std::meta::id("a", "b1")) });
