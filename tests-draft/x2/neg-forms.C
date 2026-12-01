// project extension (milestones-r1.md X2) — `class(metafn) Name;` is an error (an ordinary forward declaration is the way); other shapes the milestone does not list
// PROJECT DESIGN (X2 细则): "`class(metafn) Name;` is an error, ordinary
// forward declarations as usual"; "class templates are postponed, not in
// the first version of X2" (not-planned/metaclass-class-template.C).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fmetaclass" }

#include <meta>
#include <type_traits>

consteval auto keep(std::meta::info) -> std::meta::token_sequence { return ^^{ int v; }; }

class(keep) Fwd;                                // { dg-error "" }  no metafunction on a declaration

// An ordinary forward declaration before and after is fine: Name is one
// real class.
struct Later;
Later* early_ptr = nullptr;
struct(keep) Later { };
struct Later;
static_assert(std::is_same_v<decltype(*early_ptr), Later&>);
static_assert(sizeof(Later) == sizeof(int));

// The class-key of the forward declaration follows the usual rules.
class Mixed;
struct(keep) Mixed { };                         // fine, as for ordinary classes

// Defined twice.
struct(keep) Twice { };
struct(keep) Twice { };                         // { dg-error "" }
struct Plain { };
struct(keep) Plain { };                         // { dg-error "" }

// Class templates and their specializations: postponed.
template <class T>
struct(keep) Tmpl { T w; };                     // { dg-error "" }
template <class T> struct Primary { };
template <>
struct(keep) Primary<int> { };                  // { dg-error "" }
// DECISION NEEDED: class(metafn) on a member class of a class template, or a local class in a function template.
// Both are templated entities.  Assumed: rejected with class templates
// (scopes.C has the local case).
template <class T> struct Enclosing {
  struct(keep) Member { };                      // { dg-error "" }
};

// Not listed by the milestone; assumed rejected.
// DECISION NEEDED: unnamed classes, unions, enums, qualified Name with class(metafn).
struct(keep) { int w; } anonymous;              // { dg-error "" }  a name is required
union(keep) Un { int w; };                      // { dg-error "" }  class and struct only
enum(keep) En { a };                            // { dg-error "" }
struct Outer { struct Nested; };
struct(keep) Outer::Nested { };                 // { dg-error "" }  no qualified Name

// Elaborated-type-specifier position is not a definition.
struct Existing { };
struct(keep) Existing* ptr;                     // { dg-error "" }
void take(struct(keep) Existing&);              // { dg-error "" }
