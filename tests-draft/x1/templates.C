// project extension (plan §3.3) — for a template specialization the tokens of the template definition are returned unsubstituted; reinjecting them is unhygienic
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -ftoken-reflections" }

#include <meta>

template <class T>
T twice(T v = T{1}) { T r = v + v; return r; }

template <class T, int N = 3>
struct Box {
  T value = T(N);
  T other{};
  Box() : value(N), other() {}
  T get(T fallback = T()) const { return value ? value : fallback; }
};

static_assert(function_body_of(^^twice<int>) == ^^{ { T r = v + v; return r; } });
static_assert(function_body_of(^^twice<int>) == function_body_of(^^twice<double>));
static_assert(default_argument_of(parameters_of(^^twice<int>)[0]) == ^^{ T{1} });

static_assert(default_initializer_of(^^Box<int>::value) == ^^{ T(N) });       // not `int(3)`
static_assert(default_initializer_of(^^Box<long, 5>::other) == ^^{ {} });
static_assert(function_body_of(^^Box<int>::get) == ^^{ { return value ? value : fallback; } });
static_assert(default_argument_of(parameters_of(^^Box<int>::get)[0]) == ^^{ T() });

// The `T` in the returned tokens is the plain identifier, not an entity token
// for the template parameter (contrast `\(^^T)`, P4380R1 §2).
static_assert(token_kind_of(default_argument_of(parameters_of(^^twice<int>)[0])[0])
              == std::meta::token_kind::identifier);

consteval std::meta::info default_ctor(std::meta::info cls) {
  for (auto m : members_of(cls, std::meta::access_context::unchecked()))
    if (is_constructor(m) && is_user_provided(m)) return m;
  throw "no constructor";
}
static_assert(member_initializers_of(default_ctor(^^Box<int>)) == ^^{ value(N), other() });

// Querying a member does not need its definition to have been instantiated.
template <class T> struct Lazy { void f() { T::does_not_exist(); } };
static_assert(function_body_of(^^Lazy<int>::f) == ^^{ { T::does_not_exist(); } });

// DECISION NEEDED: querying the template itself rather than a specialization —
// the plan speaks of specializations only.  Assumed the template itself can be
// queried too and gives the same tokens.
static_assert(function_body_of(^^twice) == function_body_of(^^twice<int>));

// Explicit specializations have their own tokens.
template <> char twice<char>(char v) { return v; }
static_assert(function_body_of(^^twice<char>) == ^^{ { return v; } });

// Unhygienic: `T` means whatever it means at the injection point.
namespace has_T {
  using T = long;
  consteval { queue_injection(^^{ constexpr T copy(T v) \(function_body_of(^^twice<int>)) }); }
  static_assert(copy(2) == 4 && sizeof(copy(2)) == sizeof(long));
}
namespace no_T {
  constexpr auto body = function_body_of(^^twice<int>);
  consteval { queue_injection(^^{ int copy(int v) \(body) }); }   // { dg-error "" }
}
// TODO(diag): the unknown `T` is a token of `twice`'s body above; P4380R1 §2.11
// suggests the error points at that token, with a note at the injecting call.
// The dg-error line is a guess and may have to move to the template definition.
