// P4380R1 §2 — \(r) for a reflection r is ONE token that is the reflected entity; it is used bare, never as [:\(r):]
// §2: `\(^^std::vector<int>)` "does not interpolate the 6 tokens that make up
// that type".  What the token means when parsed is tested from M3 on (it needs
// injection); here only its identity as a single token.
// Equality of entity tokens is assumed as in interp-dispatch.C.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>
#include <vector>

struct S { int m; static int sm; };
namespace N { int var; void fn(); }
template <class T> struct Tmpl { };

// One token, not the written spelling of the entity.
static_assert(^^{ \(^^std::vector<int>) } != ^^{ std::vector<int> });
static_assert(^^{ \(^^S) } != ^^{ S });
static_assert(^^{ \(^^N::var) } != ^^{ N::var });

// The same entity reached through different spellings is the same token.
using VI = std::vector<int>;
static_assert(^^{ \(^^std::vector<int>) } == ^^{ \(dealias(^^VI)) });
static_assert(^^{ \(^^S) } == ^^{ \(parent_of(^^S::m)) });
static_assert(^^{ \(^^Tmpl) } == ^^{ \(template_of(^^Tmpl<int>)) });

// Every kind of reflection the paper's examples interpolate: a type (§2.1), a
// template (§2.5), a non-static data member (§2.2), a variable, a function, a
// namespace.
consteval auto use(std::meta::info r) { return ^^{ before \(r) after }; }
static_assert(use(^^int) == use(^^int));
static_assert(use(^^Tmpl) != use(^^Tmpl<int>));
static_assert(use(^^S::m) != use(^^S::sm));
static_assert(use(^^N::var) != use(^^N::fn));
static_assert(use(^^N) != use(^^::));
static_assert(use(^^S::m) != ^^{ before m after });

// The entity token sits among ordinary tokens in the positions the paper uses
// it: as a type, before `<`, after `.`, before `::`.
consteval auto shapes(std::meta::info ty, std::meta::info tmpl, std::meta::info nsdm) {
  return ^^{
    \(ty) (*fp)(\(ty) const&);
    \(tmpl)<\(ty)> t;
    object.\(nsdm) = \(ty)::zero;
  };
}
static_assert(shapes(^^S, ^^Tmpl, ^^S::m) == shapes(^^S, ^^Tmpl, ^^S::m));
static_assert(shapes(^^S, ^^Tmpl, ^^S::m) != shapes(^^int, ^^Tmpl, ^^S::m));

// Splice brackets written in a literal are plain tokens; they do not unwrap
// the interpolation, so this is three more tokens than the bare form.
static_assert(^^{ [: \(^^int) :] } != ^^{ \(^^int) });
