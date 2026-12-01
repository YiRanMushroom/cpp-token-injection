// project extension (earlier X2 design) — class(metafn) where the metafunction returns a REFLECTION of a class and Name becomes an alias for it
// { dg-skip-if "not planned: X2 was decided as metafn(info) -> token_sequence (milestones-r1.md X2)" { *-*-* } }
// Record of the abandoned variant.  The decided form is in x2/: the
// metafunction returns the tokens of the body of the one real class Name
// (x2/basic.C, x2/exit-interface.C).  Reasons given in the milestone row: a
// queued injection has not taken effect when the metafunction returns, so a
// class built from tokens cannot be reflected yet; define_aggregate can only
// define data members.  Consequences of the alias model that went with it:
// Name could not be forward-declared, deduction saw the returned class, and
// inside the body `Name` was a different class than outside.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -fmetaclass" }

#include <meta>
#include <type_traits>
#include <vector>

template <class P>
struct Wrapped {
  using proto = P;
  P inner;
  int extra = 7;
};

// substitute route.
consteval std::meta::info wrapped(std::meta::info proto) {
  auto r = substitute(^^Wrapped, {proto});
  (void)size_of(r);
  return r;
}

struct(wrapped) Thing {
  int a = 1;
  Thing* self() { return this; }        // the prototype, not Wrapped<...>
};

static_assert(std::is_same_v<Thing, Wrapped<Thing::proto>>);
static_assert(not std::is_same_v<Thing, Thing::proto>);
static_assert(is_type_alias(^^Thing));
static_assert(template_of(dealias(^^Thing)) == ^^Wrapped);
struct Thing;                           // { dg-error "" }  cannot redeclare the alias as a class

// Identity: Name is an alias for the prototype.
consteval std::meta::info identity(std::meta::info proto) { return proto; }
struct(identity) Same { int v; };
static_assert(is_type_alias(^^Same));

// define_aggregate route: data members only.
template <std::meta::info Proto> struct Constified;
consteval std::meta::info constify(std::meta::info proto) {
  std::vector<std::meta::info> specs;
  for (auto m : nonstatic_data_members_of(proto, std::meta::access_context::unchecked()))
    specs.push_back(data_member_spec(add_const(type_of(m)), {.name = identifier_of(m)}));
  return define_aggregate(substitute(^^Constified, {std::meta::reflect_constant(proto)}), specs);
}
struct(constify) Point { int x; double y; };
static_assert(std::is_same_v<decltype(Point::x), const int>);

// The result had to be a complete class type.
struct Incomplete;
consteval std::meta::info ret_int(std::meta::info) { return ^^int; }
consteval std::meta::info ret_incomplete(std::meta::info) { return ^^Incomplete; }
struct(ret_int) A {};                   // { dg-error "" }
struct(ret_incomplete) B {};            // { dg-error "" }
