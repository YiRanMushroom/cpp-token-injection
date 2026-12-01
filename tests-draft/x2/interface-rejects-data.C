// project extension (milestones-r1.md X2) — a metafunction can reject a prototype (P0707 `interface` rule); the failure is reported at the class
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fmetaclass" }

#include <meta>

consteval auto no_data(std::meta::info proto) -> std::meta::token_sequence {
  if (not nonstatic_data_members_of(proto, std::meta::access_context::unchecked()).empty())
    throw "interfaces may not contain data";
  return ^^{ virtual int f() const = 0; };
}

struct(no_data) Good {
  int f() const;
};

struct(no_data) Bad {
  int f() const;
  int data;
};                         // { dg-error "" }

// DECISION NEEDED: what Name is after a failed transformation.
// Assumed: Name is declared and treated as an erroneous (or empty) class so
// that later uses do not cascade.
Bad* later_use = nullptr;  // { dg-bogus "" }

// TODO(diag): the exception's text at the class, with a note naming the
// metafunction.
