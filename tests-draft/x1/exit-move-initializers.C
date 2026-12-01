// project extension (plan §3.3) — X1 exit: carry a class's default member initializers and its constructors' mem-initializer-lists over to another class
// { dg-do run { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -ftoken-reflections" }

#include <meta>
#include <string_view>

struct Src {
  int a = 1 + 2;
  int b{4};
  int c;
  int d = a * 10;
  Src() : c(a + b) {}
  Src(int v, int w) : a(v), c(v * w) { d += 1; }
  Src(char) { c = -1; }                       // no mem-initializer-list
};

struct Dst {
  consteval {
    constexpr auto ctx = std::meta::access_context::unchecked();

    // Members, each with its initializer if it has one.
    for (auto m : nonstatic_data_members_of(^^Src, ctx)) {
      std::meta::token_sequence decl = ^^{ \(type_of(m)) \(std::meta::id(identifier_of(m))) };
      if (has_default_member_initializer(m))
        // `= e` and `{...}` both re-inject after `=` (copy-list-initialization for
        // the latter): the two written forms cannot be told apart, see
        // default-initializer.C.
        decl += ^^{ = \(default_initializer_of(m)) };
      queue_injection(decl + ^^{ ; });
    }

    // Constructors: same parameters, same mem-initializer-list, same body.
    for (auto c : members_of(^^Src, ctx)) {
      if (!is_constructor(c) || !is_user_provided(c)) continue;

      auto params = std::meta::list_builder(^^{ , });
      int k = 0;
      for (auto p : parameters_of(c)) {
        auto name = has_identifier(p) ? std::meta::id(identifier_of(p)) : std::meta::id("unnamed", k);
        params += ^^{ \(type_of(p)) \(name) };
        ++k;
      }

      std::meta::token_sequence inits = member_initializers_of(c);
      // An empty list must not be preceded by `:`.
      std::meta::token_sequence ctor_init = inits.empty() ? ^^{ } : ^^{ : \(inits) };

      queue_injection(^^{ Dst(\(params)) \(ctor_init) \(function_body_of(c)) });
    }
  }
};

int main() {
  Dst d0;
  if (d0.a != 3 || d0.b != 4 || d0.c != 7 || d0.d != 30) __builtin_abort();
  Dst d1(2, 5);
  if (d1.a != 2 || d1.b != 4 || d1.c != 10 || d1.d != 21) __builtin_abort();
  Dst d2('x');
  if (d2.a != 3 || d2.c != -1) __builtin_abort();
}
