// P4380R1 §2.6 — hooks on a class template: inject_members and on_complete run for each specialization as it is instantiated
// §2.6 shows `template <class T> struct [[=Eq]] Wrap { T t; };` with a result
// that differs per specialization; nothing else is stated.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>
#include <type_traits>

struct Describe {
  // r is the specialization (W<int>), not the template.
  consteval auto inject_members(std::meta::info r) const -> std::meta::token_sequence {
    if (!has_template_arguments(r)) throw "expected a specialization";
    auto arg = template_arguments_of(r)[0];
    auto n = nonstatic_data_members_of(r, std::meta::access_context::unchecked()).size();
    return ^^{
      using first_argument = \(arg);
      static constexpr int member_count = \(n);
      static constexpr bool arg_is_integral = \(is_integral_type(arg));
    };
  }
};
inline constexpr Describe describe{};

template <class T, class U = T>
struct [[=describe]] W {
  T t;
  U u;
};

static_assert(std::is_same_v<W<int>::first_argument, int>);
static_assert(std::is_same_v<W<double, char>::first_argument, double>);
static_assert(W<int>::member_count == 2);
static_assert(W<int>::arg_is_integral);
static_assert(!W<double>::arg_is_integral);

// A specialization that is named but never instantiated runs no hook.
struct Strict {
  consteval auto inject_members(std::meta::info r) const -> std::meta::token_sequence {
    if (template_arguments_of(r)[0] == ^^void) throw "void is not allowed";
    return ^^{ };
  }
};
inline constexpr Strict strict{};
template <class T> struct [[=strict]] S { };
using Unused = S<void>;            // OK: not instantiated
S<int> s_int;

// DECISION NEEDED: annotations and hooks on explicit and partial specializations.
// Assumed: each specialization definition carries its own annotations; the
// primary template's annotation does not apply to an explicit or partial
// specialization that does not repeat it.
template <class T> struct [[=describe]] X { T t; };
template <> struct X<char> { char c; };
template <class T> struct [[=describe]] X<T*> { T* p; T* q; T* r; };
static_assert(X<int>::member_count == 1);
template <class T> concept has_member_count = requires { T::member_count; };
static_assert(!has_member_count<X<char>>);
static_assert(X<int*>::member_count == 3);

// on_complete per specialization: the hook pushes an explicit specialization
// of a trait for each instantiated W2<T>.
template <class T> constexpr int rank = -1;
struct PushRank {
  consteval auto on_complete(std::meta::info r) const -> void {
    auto n = nonstatic_data_members_of(r, std::meta::access_context::unchecked()).size();
    queue_injection(^^::, ^^{ template <> constexpr int rank<\(r)> = \(n); });
  }
};
inline constexpr PushRank push_rank{};
template <class T> struct [[=push_rank]] W2 { T a; T b; };

// DECISION NEEDED: when tokens queued by a hook that runs during an implicit instantiation are injected.
// The instantiation of W2<int> is triggered in the middle of the declaration
// below; the queued explicit specialization of rank<W2<int>> must be injected
// at namespace scope before rank<W2<int>> is itself implicitly instantiated.
// Assumed: injected when the hook returns, i.e. inside the instantiation.
W2<int> w2;
static_assert(rank<W2<int>> == 2);
