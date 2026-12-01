// P4380R1 §2.7 — limits of declaration cloning: what declaration_of rejects, and where a declaration description may be interpolated
// The paper shows declaration_of on member functions, member function
// templates (§2.7), virtual functions (§2.8) and a class template (§2.9), and
// states no limits.  Everything here is this project's reading.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

using namespace std::meta;

int var;
namespace ns { }
struct S {
  int data;
  S();
  ~S();
  void f(int);
  S& operator=(int);
  operator int() const;
};
enum E { e0 };
void fn(int);
template <class T> T vt;
template <class T> concept C = true;
using alias = int;

consteval bool throws(info r) {
  try {
    (void) declaration_of(r);
  } catch (std::meta::exception const&) {
    return true;
  }
  return false;
}

// DECISION NEEDED: which reflections declaration_of accepts.
// Assumed accepted: functions and function templates of every kind
// (including constructors, destructors, operators and conversion functions:
// §2.7 filters those out by hand, which suggests cloning them is not itself
// refused), and class templates (§2.9).  Assumed rejected with an exception:
// variables, data members, namespaces, types, enumerators, concepts, aliases,
// variable templates, values, the null reflection, token sequences'
// neighbours such as other declaration descriptions.
static_assert(!throws(^^fn));
static_assert(!throws(^^S::f));
static_assert(!throws(^^S::operator int));
static_assert(throws(^^var));
static_assert(throws(^^S::data));
static_assert(throws(^^ns));
static_assert(throws(^^S));
static_assert(throws(^^int));
static_assert(throws(^^e0));
static_assert(throws(^^C));
static_assert(throws(^^alias));
static_assert(throws(^^vt));
static_assert(throws(info()));
static_assert(throws(declaration_of(^^fn)));     // a description of a description

// The transformations and fragment functions accept only descriptions.
consteval bool fragment_throws() {
  try {
    (void) argument_list_for(^^fn);
  } catch (std::meta::exception const&) {
    return true;
  }
  return false;
}
static_assert(fragment_throws());

// DECISION NEEDED: a declaration description interpolated outside declarator position.
// §2 says an interpolated info becomes a token "whose meaning is what e
// represents"; for a description the paper only ever writes `\(d) { ... }`
// at the start of a member-declaration.  Assumed: building the sequence is
// always fine (nothing is parsed), and injecting it is an error unless the
// token stands where a function declarator (with its decl-specifiers) or a
// template head may start.
constexpr auto in_expression = ^^{ int x = \(declaration_of(^^fn)); };        // OK: just tokens
constexpr auto as_type = ^^{ \(declaration_of(^^fn)) variable; };            // OK: just tokens

consteval { queue_injection(in_expression); }   // { dg-error "" }
consteval { queue_injection(as_type); }         // { dg-error "" }

void block() {
  consteval {
    // a function definition at block scope is ill-formed however it is spelled
    queue_injection(^^{ \(declaration_of(^^fn, {.name = ^^{ local_fn }})) { } });   // { dg-error "" }
  }
}

// A member function clone injected at namespace scope: the clone of
// `void S::f(int)` there declares a free function `void f(int)`.
// DECISION NEEDED: cloning a member function into a non-class scope (and a free function into a class).
// Assumed: allowed when the declaration makes sense there; a cv- or
// ref-qualified or virtual member clone at namespace scope is the ordinary
// error for such a declaration.
namespace free_clones {
  consteval { queue_injection(^^{ \(declaration_of(^^S::f)) { } }); }
  static_assert(requires { f(1); });
  consteval { queue_injection(^^{ \(declaration_of(^^S::operator int)) { return 0; } }); }   // { dg-error "" }
}

// A declaration-only injection `\(d);` followed by a second, defining one
// with a different description of the same function: an ordinary
// redeclaration, fine.
namespace redecl {
  consteval { queue_injection(^^{ \(declaration_of(^^::fn)); }); }
  consteval { queue_injection(^^{ \(declaration_of(^^::fn)) { } }); }
  // Two definitions: ordinary redefinition error.
  consteval { queue_injection(^^{ \(declaration_of(^^::fn)) { } }); }   // { dg-error "" }
}

// The body of a clone sees the clone's names only (p0), and is parsed where
// it is injected like any other tokens.
namespace body {
  consteval { queue_injection(^^{ \(declaration_of(^^::fn)) { undeclared_name(p0); } }); }   // { dg-error "" }
}
