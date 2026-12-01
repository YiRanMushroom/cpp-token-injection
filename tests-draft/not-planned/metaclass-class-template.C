// project extension (X2, postponed) — template <...> class(metafn) Name { }: per instantiation, the prototype class is instantiated, metafn runs, and the returned tokens are parsed during that instantiation
// { dg-skip-if "not planned: class templates are postponed, not in the first version of X2 (milestones-r1.md X2)" { *-*-* } }
// milestones-r1.md X2: "class templates are postponed ... the future way is
// to instantiate the prototype per instantiation, run metafn, and parse the
// returned tokens during the instantiation; depends on M6".  In the first
// version the form is an error (x2/neg-forms.C).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fmetaclass" }

#include <meta>
#include <string>
#include <type_traits>

consteval auto with_size(std::meta::info proto) -> std::meta::token_sequence {
  auto ctx = std::meta::access_context::unchecked();
  std::meta::token_sequence body = ^^{ };
  int n = 0;
  for (auto m : nonstatic_data_members_of(proto, ctx)) {
    body += ^^{ \(type_of(m)) \(std::meta::id(identifier_of(m))) {}; };
    ++n;
  }
  body += ^^{ static constexpr int count = \(n); };
  return body;
}

template <class T>
struct(with_size) Holder {
  T value;
  T* link;
};

// The metafunction sees the instantiated prototype: concrete member types.
static_assert(std::is_same_v<decltype(Holder<int>::value), int>);
static_assert(std::is_same_v<decltype(Holder<std::string>::link), std::string*>);
static_assert(Holder<int>::count == 2);
static_assert(not std::is_same_v<Holder<int>, Holder<long>>);
static_assert(template_of(^^Holder<int>) == ^^Holder);

// Nothing runs for a specialization that is only named.
consteval auto refuse_void(std::meta::info proto) -> std::meta::token_sequence {
  for (auto m : nonstatic_data_members_of(proto, std::meta::access_context::unchecked()))
    if (type_of(m) == ^^double) throw "no doubles";
  return ^^{ };
}
template <class T> struct(refuse_void) Picky { T v; };
Picky<double>* only_named = nullptr;            // no instantiation, no error
Picky<int> ok;
Picky<double> instantiated;                     // { dg-error "" }

// The prototype's members may differ per instantiation.
template <class... Ts>
struct(with_size) Many {
  Ts... members;                                // TODO(api): needs C++26 pack members, or drop this case
};
static_assert(Many<>::count == 0 and Many<int, char>::count == 2);

// The final class is named by name; inside the returned body that is the
// injected-class-name.
consteval auto self_ptr(std::meta::info proto) -> std::meta::token_sequence {
  return ^^{ \(std::meta::id(identifier_of(proto)))* self = this; };
}
template <class T> struct(self_ptr) Self { };
static_assert(std::is_same_v<decltype(Self<int>::self), Self<int>*>);

// The template definition alone runs nothing and checks nothing about the
// returned body.
consteval auto broken(std::meta::info) -> std::meta::token_sequence { return ^^{ int = ; }; }
template <class T> struct(broken) Never { T v; };       // no error
Never<int>* never_ptr = nullptr;                        // no error
Never<int> never_obj;                                   // { dg-error "" }

// Specializations and chains.
template <class T> struct(with_size) Spec { T a; };
template <> struct(with_size) Spec<void> { int a; int b; };
template <class T> struct(with_size) Spec<T*> { T* a; T* b; T* c; };
static_assert(Spec<int>::count == 1 and Spec<void>::count == 2 and Spec<int*>::count == 3);

// DECISION NEEDED: a dependent metafunction, `template <auto F> struct(F) Name` or `struct(T::transform) Name`.
// Assumed: not in the first version; the metafunction is named by a
// non-dependent (possibly qualified) name.
template <class T> struct(T::transform) Dep { };        // { dg-error "" }

// DECISION NEEDED: member functions of the prototype template — instantiated with the prototype or only on use?
// Assumed: the prototype is instantiated like any class template
// specialization (declarations only), which is all a metafunction can see.
