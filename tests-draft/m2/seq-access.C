// P4380R1 §4.1 — token_sequence element access: size, empty, operator[], front, back, data
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>
#include <type_traits>

using std::meta::token;
using std::meta::token_sequence;

constexpr auto s = ^^{ a + b };

static_assert(s.size() == 3);
static_assert(!s.empty());
static_assert((^^{ }).empty());
static_assert((^^{ }).size() == 0);

static_assert(s[0] == ^^{ a });
static_assert(s[1] == ^^{ + });
static_assert(s[2] == ^^{ b });
static_assert(s.front() == ^^{ a });
static_assert(s.back() == ^^{ b });

// Result types as listed in §4.1.
static_assert(std::is_same_v<decltype(s[0]), token const&>);
static_assert(std::is_same_v<decltype(s.front()), token const&>);
static_assert(std::is_same_v<decltype(s.back()), token const&>);
static_assert(std::is_same_v<decltype(s.data()), token const*>);
static_assert(std::is_same_v<decltype(s.size()), std::size_t>);
static_assert(std::is_same_v<decltype(s.empty()), bool>);

// The elements are contiguous objects that pointers can address.
consteval bool contiguous() {
  auto p = ^^{ x y z };
  return p.data() == p.begin()
      && p.data() + p.size() == p.end()
      && &p[0] == p.data()
      && &p[2] == p.data() + 2
      && &p.front() == &p[0]
      && &p.back() == &p[p.size() - 1];
}
static_assert(contiguous());

// size() counts phase-7 tokens.
static_assert((^^{ a >> b }).size() == 3);       // `>>` is one token
static_assert((^^{ a > > b }).size() == 4);
static_assert((^^{ x->*y }).size() == 3);
static_assert((^^{ "a" "b" }).size() == 1);      // concatenated before capture
static_assert((^^{ 1000 0x1p3 u8"s" 2.5f }).size() == 4);
static_assert((^^{ { } }).size() == 2);          // inner braces are tokens
static_assert((^^{ f(a, b) }).size() == 6);
static_assert((^^{ Ts... }).size() == 2);        // `...` is always a token here

// One interpolation of a non-sequence is exactly one token (§2).
static_assert((^^{ \(42) }).size() == 1);
static_assert((^^{ \(-42) }).size() == 1);                 // a value, not `-` `42`
static_assert((^^{ \(^^int) }).size() == 1);
static_assert((^^{ \(^^std::meta::token_sequence) }).size() == 1);   // not 5 tokens
static_assert((^^{ \(std::meta::id("p", 0)) }).size() == 1);
// A sequence contributes all its tokens, an empty one contributes none.
static_assert((^^{ [ \(s) ] }).size() == 5);
static_assert((^^{ [ \(^^{ }) ] }).size() == 2);

// DECISION NEEDED: out-of-range element access — §4.1 lists `operator[]`,
// `front()` and `back()` with no precondition.  Assumed here: the evaluation
// is not a constant expression, like any other out-of-bounds access during
// constant evaluation.
template <auto F>
constexpr bool is_constant = requires { typename std::integral_constant<int, (F(), 0)>; };
static_assert(is_constant<[] { return (^^{ a })[0] == ^^{ a }; }>);
static_assert(!is_constant<[] { return (^^{ a })[1] == ^^{ a }; }>);
static_assert(!is_constant<[] { return (^^{ }).front() == ^^{ a }; }>);
static_assert(!is_constant<[] { return (^^{ }).back() == ^^{ a }; }>);
