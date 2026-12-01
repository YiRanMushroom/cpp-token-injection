// project extension (plan §3.3) — member_initializers_of: non-constructors and constructors without a written definition
// DECISION NEEDED: constructors with no written body — the plan's "returns empty
// when there is no mem-initializer-list" and "throws for declared-only /
// = default / = delete / implicit" overlap for constructors.  Assumed: a
// constructor with no user-written body throws (there is nothing to look at); a
// user-written body without a list is empty.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -ftoken-reflections" }

#include <meta>

struct D {
  int v = 0;
  D() = default;
  D(const D&) = delete;
  D(int);                   // never defined in this TU
  ~D() {}
  void f() {}
};
struct Implicit { int v; };

consteval bool throws(std::meta::info r) {
  try { (void)member_initializers_of(r); return false; }
  catch (const std::meta::exception&) { return true; }
}

consteval bool all_ctors_throw(std::meta::info cls) {
  for (auto m : members_of(cls, std::meta::access_context::unchecked()))
    if (is_constructor(m) && !throws(m)) return false;
  return true;
}

static_assert(all_ctors_throw(^^D));          // defaulted, deleted, declared-only
static_assert(all_ctors_throw(^^Implicit));   // implicitly declared
static_assert(throws(^^D::f));                // not a constructor
static_assert(throws(^^D::~D));
static_assert(throws(^^D));
static_assert(throws(^^int));

struct One { int v; One() : v(1) {} };
consteval std::meta::info the_ctor() {
  for (auto m : members_of(^^One, std::meta::access_context::unchecked()))
    if (is_constructor(m) && is_user_provided(m)) return m;
  throw "no constructor";
}
static_assert(!throws(the_ctor()));

constexpr auto t = member_initializers_of(^^D::f);   // { dg-error "" }
