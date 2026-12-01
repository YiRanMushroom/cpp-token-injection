// project extension (milestones-r1.md X2) — class(metafn) definitions in scopes other than a namespace: nested and local classes
// DECISION NEEDED: scopes where class(metafn) is allowed — the milestone does not restrict the scope.
// Assumed: anywhere a class definition may appear.  Since the metafunction
// returns the body and nothing is injected into a namespace, local classes
// need no special rule.
// { dg-do run { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fmetaclass" }

#include <meta>

consteval auto with_next(std::meta::info proto) -> std::meta::token_sequence {
  std::meta::token_sequence body = ^^{ };
  for (auto m : nonstatic_data_members_of(proto, std::meta::access_context::unchecked()))
    body += ^^{ \(type_of(m)) \(std::meta::id(identifier_of(m))) = 41; };
  body += ^^{ int next() const { return v + 1; } };
  return body;
}

struct Outer {
  struct(with_next) Inner {
    int v;
  };
  Inner member;                        // usable by later members
  int get() const { return member.next(); }
  // The nested class's returned body is a complete-class context of Inner,
  // not of Outer: Outer's later members are not visible in default member
  // initializers of Inner beyond the usual rules.
};

int local_use() {
  int captured = 1;
  struct(with_next) Local {
    int v;
  };
  return Local{}.next() + captured - 1;
}

// Inside a template body the local class is a templated entity: postponed
// together with class templates (neg-forms.C,
// not-planned/metaclass-class-template.C).
template <class T>
T in_template(T t) {
  struct(with_next) Local { int v; };           // { dg-error "" }
  return t;
}

int main() {
  if (Outer{}.get() != 42) __builtin_abort();
  if (local_use() != 42) __builtin_abort();
}
