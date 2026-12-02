// mixin.hpp: a small imitation of SpongePowered Mixin for C++ classes.
//
// A mixin is a class (or class template) whose members carry markers; the
// markers only annotate. mixin::with(...) turns an alias of a target class
// into a new class derived from the target, and generates that class's
// members from the target's members and the mixin's markers.
//
// Needs the experimental GCC with
//   -std=c++26 -freflection -ftoken-injection -fmetaclass -ftoken-reflections
#pragma once

#include <meta>
#include <string>
#include <string_view>
#include <vector>

namespace mixin {

using std::meta::info;
using std::meta::token_sequence;

// ---------------------------------------------------------------------------
// Markers
// ---------------------------------------------------------------------------

// A string that can be a member of an annotation value (structural type).
// The mixin cannot name the target's internals (they are not in scope, and
// many are private), so it spells them as strings.
struct name {
  char chars[160]{};
  std::size_t size = 0;
  constexpr name() = default;
  consteval name(const char* s) {
    while (s[size] != '\0') {
      chars[size] = s[size];
      ++size;
    }
  }
  consteval std::string_view view() const { return {chars, size}; }
};

// Every marker is a struct. Written as an annotation, [[=mixin::shadow{...}]],
// it is the annotation value. Written as a decorator, @(mixin::shadow{...}),
// its call operator adds the same annotation; decorators work on members of
// plain classes, not yet on members of class templates.
#define MIXIN_MARKER_                                                   \
  consteval void operator()(info member) const {                       \
    std::meta::annotate(member, std::meta::reflect_constant(*this));   \
  }

// @Mixin: the class is a mixin. mixin::with refuses classes without it.
struct mixin_class_t { MIXIN_MARKER_ };
inline constexpr mixin_class_t mixin_class{};

// @Shadow: the data member stands for a member of the target. Uses of its
// name in the mixin's function bodies become uses of the target's member.
// `target` is a member path such as "_M_impl._M_finish"; empty means a
// target member with the same name.
struct shadow { name target{}; MIXIN_MARKER_ };

// @Accessor / @Invoker: the declared (not defined) member function becomes
// a function that returns the target member at `target` (a data member,
// by reference), or calls it (a member function), whatever its access.
struct accessor { name target; MIXIN_MARKER_ };

// @Inject: the mixin function is called at the start (front) or at the end
// (tail) of every public member function of the target that satisfies
// `predicate`. A handler with one parameter gets the function's name.
enum class at { front, tail };
template <class Pred>
struct inject {
  Pred predicate;
  mixin::at at = mixin::at::front;
  MIXIN_MARKER_
};

// @Redirect: in the bodies of the target functions named `method`, calls of
// `call` become calls of the mixin function.
struct redirect { name method; name call; MIXIN_MARKER_ };

// Token replacement in the bodies of the target functions named `function`:
// every occurrence of the tokens of `match` becomes the tokens of `with`.
// The marker can be written on any member (it is not copied).
struct replace_token { name function; name match; name with; MIXIN_MARKER_ };

// @Overwrite: the mixin function replaces the target function of the same
// name and signature.
struct overwrite_t { MIXIN_MARKER_ };
inline constexpr overwrite_t overwrite{};

#undef MIXIN_MARKER_

// ---------------------------------------------------------------------------
// Predicates for mixin::inject
// ---------------------------------------------------------------------------

consteval std::string name_of(info f) {
  if (has_identifier(f))
    return std::string(identifier_of(f));
  if (is_operator_function(f) || is_operator_function_template(f))
    return "operator" + std::string(symbol_of(operator_of(f)));
  return "";  // constructors, conversion functions
}

inline constexpr auto all_public = [](info) consteval { return true; };

struct named {
  name names[12]{};
  consteval bool operator()(info f) const {
    for (const name& n : names)
      if (n.size != 0 && n.view() == name_of(f))
        return true;
    return false;
  }
};

// ---------------------------------------------------------------------------
// The generator
// ---------------------------------------------------------------------------

namespace detail {

using namespace std::meta;

[[noreturn]] consteval void fail(std::string_view what) {
  throw std::meta::exception(what, info{});
}

consteval access_context any() { return access_context::unchecked(); }

// Runs F at the end of a scope (the tail of an @Inject).
template <class F>
struct finally {
  F f;
  constexpr ~finally() { f(); }
};

// Annotation values of type T on r.
template <class T>
consteval std::vector<T> markers(info r) {
  std::vector<T> out;
  for (info a : annotations_of(r))
    if (remove_const(type_of(a)) == ^^T)
      out.push_back(extract<T>(a));
  return out;
}

// The @Inject markers on r (each is a specialization of mixin::inject).
consteval std::vector<info> inject_markers(info r) {
  std::vector<info> out;
  for (info a : annotations_of(r)) {
    info t = remove_const(type_of(a));
    if (has_template_arguments(t) && template_of(t) == ^^inject)
      out.push_back(a);
  }
  return out;
}
// The marker's type (the predicate's closure type) is known only as a
// reflection, so its members are read by substituting the annotation's value
// into these variable templates: extract<bool>(substitute(^^inject_matches,
// {constant_of(annotation), reflect_constant(f)})).
template <auto Marker, info F> constexpr bool inject_matches = Marker.predicate(F);
template <auto Marker> constexpr bool inject_at_tail = Marker.at == at::tail;

consteval bool is_marker_only(info m) {
  return !markers<accessor>(m).empty() || !markers<shadow>(m).empty() ||
         !markers<replace_token>(m).empty();
}

// A member of cls or of one of its bases, by name, whatever its access.
consteval info find_member(info cls, std::string_view n) {
  for (info m : members_of(cls, any()))
    if (has_identifier(m) && identifier_of(m) == n)
      return m;
  for (info b : bases_of(cls, any()))
    if (info m = find_member(type_of(b), n); m != info{})
      return m;
  return info{};
}

// "a.b.c" -> tokens of (*this).[:a:].[:b:].[:c:], each segment a splice of
// a reflection found with unchecked access, so private members work.
// A member function ends the path: the result is then the function as a
// callable expression.
consteval token_sequence member_path(info target, std::string_view path, info& last) {
  token_sequence expr = ^^{ (*this) };
  info cls = target;
  while (!path.empty()) {
    std::size_t dot = path.find('.');
    std::string_view seg = path.substr(0, dot);
    path = dot == path.npos ? std::string_view{} : path.substr(dot + 1);
    info m = find_member(cls, seg);
    if (m == info{})
      fail(std::string("mixin: the target has no member '") + std::string(seg) + "'");
    last = m;
    if (is_function(m)) {
      // Not [: m :](...): this GCC checks access when a member *function*
      // is spliced (not P2996; scratch/mixin/bug-splice-access-fn.C).
      // A pointer obtained with extract is not checked.
      if (is_static_member(m))
        return ^^{ ::std::meta::extract<\(add_pointer(type_of(m)))>(^^\(m)) };
      return ^^{ (\(expr).*::std::meta::extract<\(type_of(m)) \(parent_of(m))::*>(^^\(m))) };
    }
    expr = is_static_member(m) ? ^^{ [: \(m) :] } : ^^{ \(expr).[: \(m) :] };
    cls = remove_cvref(type_of(m));
  }
  return expr;
}

consteval bool is_member_access(token t) {
  if (token_kind_of(t) != token_kind::punctuator)
    return false;
  punctuator p = punctuator_of(t);
  return p == punctuator::period || p == punctuator::arrow || p == punctuator::colon_colon;
}

// Replaces the identifier `id` by `with`. With `only_unqualified`, not after
// `.`, `->` or `::` (a shadow field names a member of *this only).
consteval token_sequence replace_identifier(token_sequence in, std::string_view id,
                                            token_sequence with, bool only_unqualified) {
  token_sequence out;
  for (std::size_t i = 0; i < in.size(); ++i) {
    token t = in[i];
    bool hit = token_kind_of(t) == token_kind::identifier && identifier_of(t) == id &&
               !(only_unqualified && i > 0 && is_member_access(in[i - 1]));
    if (hit)
      out += with;
    else
      out += t;
  }
  return out;
}

// Replaces every occurrence of the token sequence `match` by `with`.
consteval token_sequence replace_tokens(token_sequence in, token_sequence match,
                                        token_sequence with, bool& found) {
  token_sequence out;
  std::size_t n = match.size();
  for (std::size_t i = 0; i < in.size();) {
    if (n != 0 && i + n <= in.size() && in.subseq(i, n) == match) {
      out += with;
      i += n;
      found = true;
    } else {
      out += in[i];
      ++i;
    }
  }
  return out;
}

// The cloned head of f (parameters named p0, p1, ...) followed by `body`
// (a compound-statement). A body copied from f was written with f's own
// parameter names: they are bound to p0, p1, ... first.
consteval token_sequence define_like(info f, token_sequence prelude, token_sequence body,
                                     bool copied_body) {
  token_sequence binds;
  if (copied_body && is_function(f)) {
    std::size_t i = 0;
    for (info p : parameters_of(f)) {
      if (has_identifier(p))
        binds += ^^{ [[maybe_unused]] auto&& \id(identifier_of(p)) = \id("p", i); };
      ++i;
    }
  }
  return ^^{ \(declaration_of(f)) { \(binds) \(prelude) \(body) } };
}

consteval token_sequence access_of(info m) {
  if (is_public(m)) return ^^{ public: };
  if (is_protected(m)) return ^^{ protected: };
  return ^^{ private: };
}

// What happens to one function of the target.
struct plan {
  info fn;                   // the target's member function (or template)
  token_sequence front = {};  // handler calls at the start
  token_sequence tail = {};   // handler calls at the end
  token_sequence body = {};   // a patched copy of the target's body, or empty
};

consteval plan& plan_for(std::vector<plan>& plans, info f) {
  for (plan& p : plans)
    if (p.fn == f)
      return p;
  plans.push_back(plan{f});
  return plans.back();
}

consteval token_sequence body_of(info f) {
  try {
    return body_tokens_of(function_body_of(f));
  } catch (const std::meta::exception&) {
    fail("mixin: the body of '" + name_of(f) + "' is not available");
  }
}

// Generates the members of the class being instantiated (derived from
// `target`) from the mixins. Called from that class's consteval block.
consteval void weave(info target, std::vector<info> mixins) {
  std::vector<plan> plans;
  std::vector<std::string> hidden_names;   // names the generated members hide
  token_sequence members;                  // fields, copied functions, accessors

  auto hide = [&](info f) {
    std::string n = name_of(f);
    for (const std::string& h : hidden_names)
      if (h == n)
        return;
    hidden_names.push_back(n);
  };

  // The target's functions by name, for @Redirect, replace_token, @Overwrite.
  auto target_functions = [&](std::string_view n) {
    std::vector<info> out;
    for (info m : members_of(target, any()))
      if (is_function(m) && !is_special_member_function(m) && name_of(m) == n)
        out.push_back(m);
    if (out.empty())
      fail("mixin: the target has no member function '" + std::string(n) + "'");
    return out;
  };

  for (info mx : mixins) {
    if (markers<mixin_class_t>(mx).empty())
      fail("mixin::with: '" + std::string(display_string_of(mx)) +
           "' is not marked with mixin::mixin_class");

    // @Shadow: name -> the tokens of the target member.
    struct shadowed { std::string name; token_sequence expr; };
    std::vector<shadowed> shadows;
    for (info m : nonstatic_data_members_of(mx, any()))
      for (shadow s : markers<shadow>(m)) {
        info last;
        std::string_view path = s.target.size ? s.target.view() : identifier_of(m);
        shadows.push_back({std::string(identifier_of(m)),
                           ^^{ (\(member_path(target, path, last))) }});
      }
    auto rewrite = [&](token_sequence body) {
      for (const shadowed& s : shadows)
        body = replace_identifier(body, s.name, s.expr, true);
      return body;
    };

    for (info m : members_of(mx, any())) {
      if (is_special_member_function(m) || is_constructor(m) || is_destructor(m))
        continue;

      // Data members without @Shadow are new fields of the generated class.
      if (is_nonstatic_data_member(m)) {
        if (is_marker_only(m))
          continue;
        token_sequence init = has_default_member_initializer(m)
                                  ? ^^{ = \(default_initializer_of(m)) }
                                  : ^^{};
        members += ^^{ \(access_of(m)) \(type_of(m)) \id(identifier_of(m)) \(init); };
        continue;
      }

      // replace_token, on any member.
      // Overloads whose body does not contain `match` are left alone.
      for (replace_token r : markers<replace_token>(m)) {
        bool found_any = false;
        for (info f : target_functions(r.function.view())) {
          bool found = false;
          plan& p = plan_for(plans, f);
          token_sequence patched =
              replace_tokens(p.body.empty() ? body_of(f) : p.body,
                             tokenize(r.match.view()), tokenize(r.with.view()), found);
          if (found) {
            p.body = patched;
            hide(f);
          }
          found_any = found_any || found;
        }
        if (!found_any)
          fail("mixin::replace_token: '" + std::string(r.match.view()) +
               "' does not occur in '" + std::string(r.function.view()) + "'");
      }

      if (!is_function(m))
        continue;

      // @Accessor: declared only; its definition is generated.
      if (std::vector<accessor> acc = markers<accessor>(m); !acc.empty()) {
        info last;
        token_sequence path = member_path(target, acc[0].target.view(), last);
        token_sequence call = is_function(last)
            ? ^^{ return \(path)(\(argument_list_for(declaration_of(m)))); }
            : ^^{ return \(path); };
        members += ^^{ \(access_of(m)) \(declaration_of(m)) { \(call) } };
        continue;
      }

      // Every other mixin function is copied, with @Shadow names rewritten.
      token_sequence own = rewrite(body_of(m));
      bool overwrites = !markers<overwrite_t>(m).empty();
      if (overwrites) {
        bool same = false;
        for (info f : target_functions(identifier_of(m)))
          same = same || type_of(f) == type_of(m);
        if (!same)
          fail("mixin::overwrite: the target has no '" + std::string(identifier_of(m)) +
               "' of type " + std::string(display_string_of(type_of(m))));
        hide(m);
      }
      members += ^^{ \(overwrites ? ^^{ public: } : access_of(m)) };
      members += define_like(m, ^^{}, own, true);

      // @Inject: register the handler with every matching target function.
      for (info a : inject_markers(m)) {
        bool tail = extract<bool>(substitute(^^inject_at_tail, {constant_of(a)}));
        for (info f : members_of(target, access_context::unprivileged())) {
          if (!(is_function(f) || is_function_template(f)) || is_static_member(f) ||
              is_special_member_function(f) || is_constructor(f) || is_constructor_template(f) ||
              is_destructor(f) || is_conversion_function(f) ||
              is_conversion_function_template(f) || name_of(f) == "operator=")
            continue;
          if (!extract<bool>(substitute(^^inject_matches, {constant_of(a), reflect_constant(f)})))
            continue;
          token_sequence args = parameters_of(m).empty() ? ^^{} : ^^{ \(str_lit(name_of(f))) };
          token_sequence call = ^^{ this->\id(identifier_of(m))(\(args)); };
          plan& p = plan_for(plans, f);
          if (tail)
            p.tail += call;
          else
            p.front += call;
          hide(f);
        }
      }

      // @Redirect: replace the callee in copies of the target's bodies.
      for (redirect r : markers<redirect>(m))
        for (info f : target_functions(r.method.view())) {
          plan& p = plan_for(plans, f);
          token_sequence from = p.body.empty() ? body_of(f) : p.body;
          p.body = replace_identifier(from, r.call.view(), ^^{ \id(identifier_of(m)) }, false);
          hide(f);
        }
    }
  }

  // The target's overloads that are not regenerated stay visible.
  token_sequence usings;
  for (const std::string& n : hidden_names)
    usings += ^^{ using __mixin_target::\(tokenize(n)); };

  // One function per planned target function: the handlers around either a
  // patched copy of the target's body or a call of the target's function.
  token_sequence wrappers;
  for (const plan& p : plans) {
    if (p.front.empty() && p.tail.empty() && p.body.empty())
      continue;
    bool is_const_fn = is_function(p.fn) && is_const(p.fn);
    token_sequence self = is_const_fn ? ^^{ static_cast<const __mixin_target&>(*this) }
                                      : ^^{ static_cast<__mixin_target&>(*this) };
    token_sequence body = !p.body.empty()
        ? p.body
        : ^^{ { return \(forwarding_call_for(declaration_of(p.fn), self)); } };
    token_sequence prelude = p.front;
    if (!p.tail.empty())
      prelude += ^^{ ::mixin::detail::finally __mixin_tail{[&] { \(p.tail) }}; };
    wrappers += define_like(p.fn, prelude, body, !p.body.empty());
  }

  token_sequence generated = ^^{ \(members) public: \(usings) \(wrappers) };
#ifdef MIXIN_DUMP
  std::constexpr_print_str(display_string_of(generated));
#endif
  queue_injection(generated);
}

template <std::size_t N>
struct with_t {
  info mixins[N];

  // Called with the alias template (decorator before the template-head):
  // `template <class T> using X = Target<T>;` becomes
  // `template <class T> class X : public Target<T> { ... };`.
  consteval token_sequence operator()(info alias) const {
    token_sequence decl = declaration_tokens_of(alias);
    token_sequence head, target;
    std::vector<std::string> params;
    std::size_t i = 0;
    // template-head: up to `using`; the parameter names are the identifiers
    // followed by `,`, `>` or `=` (at the outer level of the brackets).
    int depth = 0;
    for (; i < decl.size(); ++i) {
      token t = decl[i];
      if (token_kind_of(t) == token_kind::keyword && display_string_of(t) == "using")
        break;
      if (token_kind_of(t) == token_kind::punctuator) {
        punctuator p = punctuator_of(t);
        if (p == punctuator::less) ++depth;
        if (p == punctuator::greater) --depth;
      }
      if (token_kind_of(t) == token_kind::identifier && depth == 1 && i + 1 < decl.size() &&
          token_kind_of(decl[i + 1]) == token_kind::punctuator) {
        punctuator q = punctuator_of(decl[i + 1]);
        if (q == punctuator::comma || q == punctuator::greater || q == punctuator::equal)
          params.push_back(std::string(identifier_of(t)));
      }
      head += t;
    }
    // aliased type: between `=` and the final `;`.
    for (; i < decl.size() && !(token_kind_of(decl[i]) == token_kind::punctuator &&
                                punctuator_of(decl[i]) == punctuator::equal); ++i) {}
    target = decl.subseq(i + 1, decl.size() - i - 2);

    list_builder args(^^{ , });
    for (const std::string& p : params)
      args += ^^{ \id(p) };
    list_builder mixin_list(^^{ , });
    for (info m : mixins)
      mixin_list += is_template(m) ? ^^{ ^^\(m)<\(args)> } : ^^{ ^^\(m) };

    return ^^{
      \(head) class \id(identifier_of(alias)) : public \(target) {
        using __mixin_target = \(target);
      public:
        using __mixin_target::__mixin_target;
        consteval { ::mixin::detail::weave(^^__mixin_target, { \(mixin_list) }); }
      };
    };
  }
};

}  // namespace detail

// @mixin::with(^^m1, ^^m2, ...) template <class T> using X = Target<T>;
// A mixin template gets the alias's template arguments.
template <class... M>
consteval detail::with_t<sizeof...(M)> with(M... mixins) {
  return {{mixins...}};
}

}  // namespace mixin
