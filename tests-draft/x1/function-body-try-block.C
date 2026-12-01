// project extension (plan §3.3) — function-try-block: function_body_of returns `try` through the last handler; for a constructor that includes the mem-initializer-list
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -ftoken-reflections" }

#include <meta>

int f(int x) try { return x; } catch (int) { return 1; } catch (...) { return 2; }

static_assert(function_body_of(^^f)
              == ^^{ try { return x; } catch (int) { return 1; } catch (...) { return 2; } });

struct S {
  int a, b;
  S(int v) try : a(v), b{v} { a += 1; } catch (...) { throw; }
};

consteval std::meta::info the_ctor(std::meta::info cls) {
  for (auto m : members_of(cls, std::meta::access_context::unchecked()))
    if (is_constructor(m) && is_user_provided(m)) return m;
  throw "no constructor";
}

static_assert(function_body_of(the_ctor(^^S))
              == ^^{ try : a(v), b{v} { a += 1; } catch (...) { throw; } });
// The list alone is still available separately.
static_assert(member_initializers_of(the_ctor(^^S)) == ^^{ a(v), b{v} });
