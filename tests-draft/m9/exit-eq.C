// P4380R1 §2.6 — M9 exit: Eq as a metaclass, inject_members generates operator== and operator!=
// The paper's example as written.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <algorithm>
#include <concepts>
#include <meta>

template <class T>
concept EqComparable = requires (T const& t) {
  static_cast<bool>(t == t);
};

struct Eq_t {
    consteval auto inject_members(std::meta::info r) const -> std::meta::token_sequence {
        auto subobjects = subobjects_of(r, std::meta::access_context::unchecked());
        if (not std::ranges::all_of(subobjects, [](std::meta::info o){
            return extract<bool>(substitute(^^EqComparable, {type_of(o)}));
            }))
        {
            // not all comparable? defined as deleted
            return ^^{
                friend constexpr bool operator==(\(r) const&, \(r) const&) = delete;
                friend constexpr bool operator!=(\(r) const&, \(r) const&) = delete;
            };
        }

        std::meta::token_sequence cmp = ^^{ true };
        for (std::meta::info s : subobjects) {
            // \(s) after a dot: the entity token names the base or member directly.
            cmp += ^^{ and (__lhs.\(s) == __rhs.\(s)) };
        }

        return ^^{
            friend constexpr bool operator==(\(r) const& __lhs [[maybe_unused]],
                                             \(r) const& __rhs [[maybe_unused]]) {
                return \(cmp);
            }
            friend constexpr bool operator!=(\(r) const& __lhs, \(r) const& __rhs) {
                return !(__lhs == __rhs);
            }
        };
    }
};
inline constexpr Eq_t Eq{};

struct [[=Eq]] P {
  int x;
  int y;
};

static_assert(P{1, 2} == P{1, 2});
static_assert(P{1, 2} != P{1, 3});

// A base class subobject: `__lhs.\(s)` with s reflecting the base P.
// TODO(api): `obj.<entity token for a base class>` has no ordinary-syntax
// equivalent (P2996 writes obj.[:base:]); the paper's example relies on it.
struct [[=Eq]] D : P {
    int z;
};

static_assert(D{{1, 2}, 3} == D{{1, 2}, 3});
static_assert(D{{1, 2}, 3} != D{{1, 2}, 4});
static_assert(D{{1, 2}, 3} != D{{1, 3}, 3});

template <class T> struct [[=Eq]] Wrap { T t; };
struct NonComparable { };

static_assert(std::equality_comparable<Wrap<int>>);
static_assert(!std::equality_comparable<Wrap<NonComparable>>);

// No subobjects: the comparison is just `true`.
struct [[=Eq]] Empty { };
static_assert(Empty{} == Empty{});
