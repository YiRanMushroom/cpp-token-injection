// P4380R1 §2.2 — the annotation is a value: a hook can read data members of the annotation object it is called on
// The paper's annotation types are all empty; this follows from hooks being
// member functions of the annotation value (P3394 annotations are values).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

// Structural type carrying configuration.
struct Getters {
  bool with_setters = false;
  int prefix_kind = 0;        // 0: get_/set_, 1: Get/Set

  consteval auto inject_members(std::meta::info r) const -> std::meta::token_sequence {
    std::meta::token_sequence out = ^^{ public: };
    auto get = prefix_kind == 0 ? "get_" : "Get";
    auto set = prefix_kind == 0 ? "set_" : "Set";
    for (auto m : nonstatic_data_members_of(r, std::meta::access_context::unchecked())) {
      auto type = type_of(m);
      out += ^^{
        constexpr auto \(std::meta::id(get, identifier_of(m)))() const -> \(type) const& {
          return \(m);
        }
      };
      if (with_setters) {
        out += ^^{
          constexpr void \(std::meta::id(set, identifier_of(m)))(\(type) const& v) {
            \(m) = v;
          }
        };
      }
    }
    return out;
  }
};

class [[=Getters{}]] ReadOnly {
  int x = 1;
  long y = 2;
};
static_assert(ReadOnly().get_x() == 1 && ReadOnly().get_y() == 2);
template <class T> concept has_set_x = requires (T t) { t.set_x(0); };
static_assert(!has_set_x<ReadOnly>);

class [[=Getters{.with_setters = true, .prefix_kind = 1}]] ReadWrite {
  int x = 1;
};
constexpr int roundtrip() {
  ReadWrite rw;
  rw.Setx(5);
  return rw.Getx();
}
static_assert(roundtrip() == 5);

// Two annotations of the same type with different values are two hook calls.
struct AddConstant {
  int value;
  char name;
  consteval auto inject_members(std::meta::info) const -> std::meta::token_sequence {
    char buf[2] = {name, '\0'};
    return ^^{ static constexpr int \(std::meta::id(buf)) = \(value); };
  }
};
struct [[=AddConstant{1, 'a'}, =AddConstant{2, 'b'}]] Two { };
static_assert(Two::a == 1 && Two::b == 2);

// The hook can also find its own annotation value through annotations_of;
// it is the same value `*this` has.
struct SelfCheck {
  int tag;
  consteval auto on_complete(std::meta::info r) const -> void {
    for (auto a : annotations_of_with_type(r, ^^SelfCheck))
      if (extract<SelfCheck>(a).tag == tag) return;
    throw "annotation value not found on the annotated class";
  }
};
struct [[=SelfCheck{42}]] Checked { };
