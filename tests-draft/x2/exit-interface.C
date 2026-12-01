// project extension (milestones-r1.md X2) — X2 exit: P0707's `interface`: every member function becomes pure virtual and a virtual destructor is added
// The metafunction returns the tokens of the new class body.  (An earlier
// design had it return a reflection of a new class; see
// not-planned/metaclass-returns-reflection.C for why that was dropped.)
// P4380R1's own answer to P0707 is additive: annotation hooks that inject
// into the same class (§2.6 "Eq as a metaclass", m9/exit-eq.C).  That model
// cannot express this example, because it cannot turn the members the user
// wrote into pure virtual ones.
// Parameter and return types are copied as reflections, which is right for
// types that do not mention the class itself; a member such as
// `Shape* clone()` needs the name written out (proto-is-separate.C).
// { dg-do run { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fmetaclass" }

#include <meta>
#include <type_traits>

consteval auto interface(std::meta::info proto) -> std::meta::token_sequence {
  auto ctx = std::meta::access_context::unchecked();
  if (not nonstatic_data_members_of(proto, ctx).empty())
    throw "interfaces may not contain data";

  std::meta::token_sequence body = ^^{ public: };
  for (auto mem : members_of(proto, ctx)) {
    if (not is_function(mem) or is_special_member_function(mem) or not has_identifier(mem))
      continue;

    auto params = std::meta::list_builder(^^{ , });
    int k = 0;
    for (auto p : parameters_of(mem))
      params += ^^{ \(type_of(p)) \(std::meta::id("p", k++)) };
    auto quals = is_const(mem) ? ^^{ const } : ^^{ };

    body += ^^{
      virtual auto \(std::meta::id(identifier_of(mem)))(\(params)) \(quals)
          -> \(return_type_of(mem)) = 0;
    };
  }
  // The class's own name is written as a name: identifier_of(proto) is `Shape`.
  body += ^^{ virtual ~\(std::meta::id(identifier_of(proto)))() = default; };
  return body;
}

class(interface) Shape {
  int area() const;
  void scale_by(double factor);
};

static_assert(std::is_abstract_v<Shape>);
static_assert(std::is_polymorphic_v<Shape>);
static_assert(std::has_virtual_destructor_v<Shape>);
static_assert(std::is_same_v<decltype(&Shape::area), int (Shape::*)() const>);
static_assert(std::is_same_v<decltype(&Shape::scale_by), void (Shape::*)(double)>);
static_assert(is_pure_virtual(^^Shape::area) and is_pure_virtual(^^Shape::scale_by));
static_assert(is_public(^^Shape::area));
static_assert(identifier_of(^^Shape) == "Shape" and not is_type_alias(^^Shape));

int destroyed = 0;

struct Square : Shape {
  int side;
  explicit Square(int s) : side(s) {}
  int area() const override { return side * side; }
  void scale_by(double factor) override { side = static_cast<int>(side * factor); }
  ~Square() override { ++destroyed; }
};

int main() {
  Shape* s = new Square(3);
  if (s->area() != 9) __builtin_abort();
  s->scale_by(2.0);
  if (s->area() != 36) __builtin_abort();
  delete s;                             // through the generated virtual destructor
  if (destroyed != 1) __builtin_abort();
}
