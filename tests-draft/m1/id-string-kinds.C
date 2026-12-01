// P4380R1 §2.1 — std::meta::id accepts string literals, std::string_view, identifier_of results and integers, in any mix
// (under P3294R2 the EDG implementation required std::string_view; R1's examples
// pass string literals directly, §2.1, and identifier_of results, §2.8)
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>
#include <string>
#include <string_view>

struct Widget { int size; };

// String literal.
static_assert(^^{ \(std::meta::id("hello", 1)) } == ^^{ hello1 });

// std::string_view.
static_assert(^^{ \(std::meta::id(std::string_view("hello"), 1)) } == ^^{ hello1 });

// The result of identifier_of, alone and mixed (§2.1 `id(identifier_of(mem))`,
// §2.8 `id(name, "_")`).
static_assert(^^{ \(std::meta::id(identifier_of(^^Widget))) } == ^^{ Widget });
static_assert(^^{ \(std::meta::id(identifier_of(^^Widget::size), "_")) } == ^^{ size_ });
static_assert(^^{ \(std::meta::id("get_", identifier_of(^^Widget::size))) } == ^^{ get_size });

// Integer types other than int.
static_assert(^^{ \(std::meta::id("v", 1u, 2L, 3ull)) } == ^^{ v123 });
static_assert(^^{ \(std::meta::id("v", static_cast<short>(4))) } == ^^{ v4 });

// TODO(api): the paper says "integers or strings" without listing the string
// types.  A pointer to a NUL-terminated string and a std::string are assumed
// to count.
constexpr const char* p = "hello";
static_assert(^^{ \(std::meta::id(p)) } == ^^{ hello });

consteval auto from_string() {
  std::string s = "hel";
  s += "lo";
  return ^^{ \(std::meta::id(s, 2)) };
}
static_assert(from_string() == ^^{ hello2 });
