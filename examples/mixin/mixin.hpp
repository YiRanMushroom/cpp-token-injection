// mixin.hpp: a small imitation of SpongePowered Mixin for C++ classes.
//
// A mixin is a class (or class template) whose members carry markers; the
// markers only annotate. @mixin::with(...) on a class derived from a target
// class generates that class's members from the target's members and the
// mixins' markers.
//
// Needs -std=c++26 -freflection -ftoken-injection -fdecorators
// -ftoken-reflections.
#pragma once

#include <gtl/tokens>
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
// The mixin cannot name the target's internals in a marker (they are not in
// scope there, and many are private), so it spells them as strings.
struct name {
  char chars[160]{};
  std::size_t size = 0;
  constexpr name() = default;
  consteval name(const char *s) {
    while (s[size] != '\0') {
      chars[size] = s[size];
      ++size;
    }
  }
  consteval std::string_view view() const { return {chars, size}; }
};

// Every marker is a struct. Written as an annotation, [[=mixin::unique]],
// it is the annotation value. Written as a decorator, @mixin::unique, its
// call operator adds the same annotation and keeps the declaration; on a
// member of a class template the decorator runs for each specialization, on
// its member.
#define MIXIN_MARKER_                                                          \
  consteval std::meta::decorator_result operator()(info member) const {        \
    std::meta::annotate(member, std::meta::reflect_constant(*this));           \
    return std::meta::keep();                                                  \
  }

// @Mixin: the class is a mixin. mixin::with refuses classes without it.
struct mixin_class_t {
  MIXIN_MARKER_
};
inline constexpr mixin_class_t mixin_class{};

// Every other member of a mixin has exactly one of the following roles.

// @Unique: a member the mixin adds to the target (a field or a function).
// It is an error if the target already has a member of that name.
struct unique_t {
  MIXIN_MARKER_
};
inline constexpr unique_t unique{};

// @Shadow: the member stands for the target's member of the same name, so
// the mixin's bodies can use that name. It is not copied: the copied bodies
// are in a class derived from the target, where the name finds the target's
// member. Its type only has to keep the bodies dependent (mixin::unknown<T>).
struct shadow_t {
  MIXIN_MARKER_
};
inline constexpr shadow_t shadow{};

// The type of a shadow field whose real type the mixin cannot name.
template <class... T> struct unknown_t {};
template <class... T> using unknown = unknown_t<T...>;

// @Accessor / @Invoker: the declared (not defined) member function becomes
// a function that returns the target member at `target` (a data member,
// by reference), or calls it (a member function), whatever its access.
struct accessor {
  name target;
  MIXIN_MARKER_
};

// @Inject: the mixin function (the handler) is called at the start (front)
// or at the end (tail) of every public member function of the target that
// satisfies `predicate`. The handler is a function without parameters, or a
// function template `template <std::meta::info target>` (the parameter must be
// named `target`), called with the reflection of the target function as its
// template argument.
//
// For a handler template the decorator (written before the template-head)
// records the handler on the mixin class: an inject value whose `handler` is
// the template. In a class template it runs once per specialization, on that
// specialization's member template.
enum class at { front, tail };

template <class Pred> struct inject {
  Pred predicate;
  mixin::at at = mixin::at::front;
  info handler = {}; // set by the decorator for a handler template

  consteval std::meta::decorator_result operator()(info member) const {
    if (is_function_template(member)) {
      auto entry = *this;
      entry.handler = member;
      std::meta::annotate(parent_of(member),
                          std::meta::reflect_constant(entry));
      return std::meta::keep();
    }
    std::meta::annotate(member, std::meta::reflect_constant(*this));
    return std::meta::keep();
  }
};

// @Redirect: in the bodies of the target functions named `method`, calls of
// `call` become calls of the mixin function.
struct redirect {
  name method;
  name call;
  MIXIN_MARKER_
};

// Token replacement in the bodies of the target functions named `function`:
// every occurrence of the tokens of `match` becomes the tokens of `with`.
// The member it is written on only holds it (it is not copied).
struct replace_token {
  name function;
  name match;
  name with;
  MIXIN_MARKER_
};

// @Overwrite: the mixin function replaces the target function of the same
// name and type.
struct overwrite_t {
  MIXIN_MARKER_
};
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
  return ""; // constructors, conversion functions
}

inline constexpr auto all_public = [](info) consteval { return true; };

// mixin::named!{"push_back", "clear", ...}: a macro; expands to
//   [](std::meta::info f) consteval {
//     return false || ::mixin::name_of(f) == "push_back" || ::mixin::name_of(f)
//     == "clear" ...;
//   }
@std::meta::macro
consteval token_sequence named(token_sequence, token_sequence names) {
  token_sequence test = ^^{ false };
  for (token_sequence n : gtl::split_commas(names))
    test = ^^{ \(test) || ::mixin::name_of(f) == \(n) };
  return ^^{ [](::std::meta::info f) consteval { return \(test); } };
}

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
template <class F> struct finally {
  F f;
  constexpr ~finally() { f(); }
};

// Annotation values of type T on r.
template <class T> consteval std::vector<T> markers(info r) {
  std::vector<T> out;
  for (info a : annotations_of(r))
    if (remove_const(type_of(a)) == ^^T)
      out.push_back(extract<T>(a));
  return out;
}
template <class T> consteval bool has_marker(info r) {
  return !markers<T>(r).empty();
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
template <auto Marker, info F>
constexpr bool inject_matches = Marker.predicate(F);
template <auto Marker> constexpr bool inject_at_tail = Marker.at == at::tail;
template <auto Marker> constexpr info inject_handler = Marker.handler;

// The roles of a mixin member (exactly one is allowed).
consteval std::vector<std::string_view> roles_of(info m) {
  std::vector<std::string_view> r;
  if (has_marker<unique_t>(m))
    r.push_back("unique");
  if (has_marker<shadow_t>(m))
    r.push_back("shadow");
  if (has_marker<accessor>(m))
    r.push_back("accessor");
  if (!inject_markers(m).empty())
    r.push_back("inject");
  if (has_marker<redirect>(m))
    r.push_back("redirect");
  if (has_marker<overwrite_t>(m))
    r.push_back("overwrite");
  if (has_marker<replace_token>(m))
    r.push_back("replace_token");
  return r;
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

// "a.b.c" -> tokens of (*this).[:a:].[:b:].[:c:]: each segment is a
// reflection, which is used without an access check, so private members work.
// A member function ends the path: the result is then the function as a
// callable expression.
consteval token_sequence member_path(info target, std::string_view path,
                                     info &last) {
  token_sequence expr = ^^{ (*this) };
  info cls = target;
  while (!path.empty()) {
    std::size_t dot = path.find('.');
    std::string_view seg = path.substr(0, dot);
    path = dot == path.npos ? std::string_view{} : path.substr(dot + 1);
    info m = find_member(cls, seg);
    if (m == info{})
      fail(std::string("mixin: the target has no member '") + std::string(seg) +
           "'");
    last = m;
    if (is_function(m))
      return is_static_member(m) ? ^^{ \(m) } : ^^{ \(expr).\(m) };
    expr = is_static_member(m) ? ^^{ \(m) } : ^^{ \(expr).\(m) };
    cls = remove_cvref(type_of(m));
  }
  return expr;
}

// Replaces every occurrence of the token sequence `match` by `with`.
consteval token_sequence replace_tokens(token_sequence in, token_sequence match,
                                        token_sequence with, bool &found) {
  token_sequence out;
  std::size_t n = match.size();
  for (std::size_t i = 0; i < in.size();) {
    if (n != 0 && i + n <= in.size() && in.subseq(i, n) == match) {
      out += with;
      i += n;
      found = true;
    } else {
      out += in.subseq(i, 1);
      ++i;
    }
  }
  return out;
}

// The name of the i-th parameter of a function: as declared, or __p<i>.
consteval token_sequence param_name(info p, std::size_t i) {
  return has_identifier(p) ? ^^{ \(id(identifier_of(p))) }
                           : ^^{ \(id("__p", i)) };
}

// The head of a function like f: `static`, return type, name, parameters
// (with their names and, if `defaults`, their default arguments) and the
// qualifiers. A body copied from f was written with these parameter names.
consteval token_sequence head_of(info f, bool defaults) {
  token_sequence params;
  std::size_t i = 0;
  for (info p : parameters_of(f)) {
    if (i != 0)
      params += ^^{ , };
    params += ^^{ \(type_of(p)) \(param_name(p, i)) };
    if (defaults && has_default_argument(p))
      params += ^^{ = \(default_argument_of(p)) };
    ++i;
  }
  token_sequence quals;
  if (is_const(f))
    quals += ^^{ const };
  if (is_volatile(f))
    quals += ^^{ volatile };
  if (is_lvalue_reference_qualified(f))
    quals += ^^{ & };
  if (is_rvalue_reference_qualified(f))
    quals += ^^{ && };
  if (is_noexcept(f))
    quals += ^^{ noexcept };
  token_sequence storage = is_static_member(f) ? ^^{ static } : ^^{};
  return ^^{ \(storage) \(return_type_of(f)) \(tokenize(name_of(f))) (\(params)) \(quals) };
}

// The arguments that pass f's parameters on, as they came.
consteval token_sequence forward_args(info f) {
  token_sequence args;
  std::size_t i = 0;
  for (info p : parameters_of(f)) {
    if (i != 0)
      args += ^^{ , };
    args += ^^{ static_cast<\(type_of(p))&&>(\(param_name(p, i))) };
    ++i;
  }
  return args;
}

// A function like f with `prelude` and then `body` (a compound-statement).
consteval token_sequence define_like(info f, token_sequence prelude,
                                     token_sequence body) {
  return ^^{ \(head_of(f, true)) { \(prelude) \(body) } };
}

consteval token_sequence access_of(info m) {
  if (is_public(m))
    return ^^{ public: };
  if (is_protected(m))
    return ^^{ protected: };
  return ^^{ private: };
}

// What happens to one function of the target.
struct plan {
  info fn;                   // the target's member function (or template)
  token_sequence front = {}; // handler calls at the start
  token_sequence tail = {};  // handler calls at the end
  token_sequence body = {};  // a patched copy of the target's body, or empty
};

consteval plan &plan_for(std::vector<plan> &plans, info f) {
  for (plan &p : plans)
    if (p.fn == f)
      return p;
  plans.push_back(plan{f});
  return plans.back();
}

consteval token_sequence body_of(info f) {
  try {
    return body_tokens_of(function_body_of(f));
  } catch (const std::meta::exception &) {
    fail("mixin: the body of '" + name_of(f) + "' is not available");
  }
}

// The public member functions of the target that @Inject may wrap.
consteval bool injectable(info f) {
  return (is_function(f) || is_function_template(f)) && !is_static_member(f) &&
         !is_special_member_function(f) && !is_constructor(f) &&
         !is_constructor_template(f) && !is_destructor(f) &&
         !is_conversion_function(f) && !is_conversion_function_template(f) &&
         name_of(f) != "operator=";
}

// A handler template, rebuilt: its parameter is `target` (the convention of
// mixin::inject), the rest comes from a specialization; its body is the
// template's as written.
consteval token_sequence handler_template(info h, token_sequence &body) {
  info spec = substitute(h, {reflect_constant(^^void)});
  token_sequence quals = is_const(spec) ? ^^{ const } : ^^{};
  body = body_of(spec);
  return ^^{ template <::std::meta::info target>
    \(return_type_of(spec)) \(id(identifier_of(h)))() \(quals) \(body) };
}

// The generated class is a class template whose base depends on its
// parameter, so an unqualified name in a copied body does not find a member of
// the target (the standard dependent-base rule). These using-declarations
// bring in every member of the target that the bodies name and the class may
// use: public for a public member of the target itself, protected otherwise.
// Names in `skip` have a using-declaration already.
consteval token_sequence target_usings(info target,
                                       const std::vector<token_sequence> &bodies,
                                       const std::vector<std::string> &skip) {
  std::vector<std::string> done(skip);
  // The target's own name (a specialization is named by its template).
  std::string_view own_name =
      identifier_of(has_template_arguments(target) ? template_of(target) : target);
  token_sequence out;
  for (const token_sequence &body : bodies)
    for (token t : body) {
      if (token_kind_of(t) != token_kind::identifier)
        continue;
      std::string n(spelling_of(t));
      bool seen = n == own_name; // the constructors
      for (const std::string &d : done)
        seen = seen || d == n;
      if (seen)
        continue;
      done.push_back(n);
      info m = find_member(target, n);
      if (m == info{} || is_private(m) || is_constructor(m))
        continue;
      bool own = parent_of(m) == target && is_public(m);
      out += own ? ^^{ public: } : ^^{ protected: };
      out += ^^{ using __mixin_target::\(tokenize(n)); };
    }
  return out;
}

// The members of the class derived from `target`, from the mixins.
consteval token_sequence weave(info target, std::vector<info> mixins) {
  std::vector<plan> plans;
  std::vector<std::string> hidden_names; // names the generated members hide
  std::vector<token_sequence> copied;    // the bodies copied as tokens
  token_sequence members;                // fields, copied functions, accessors
  auto copy = [&](info f) {
    copied.push_back(body_of(f));
    return copied.back();
  };
  auto hide = [&](info f) {
    std::string n = name_of(f);
    for (const std::string &h : hidden_names)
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

  // @Inject: the handler `n` is called from the wrapper of every public
  // member function f of the target that the marker `a` accepts; a handler
  // template gets f as its template argument.
  auto inject_calls = [&](info a, std::string_view n,
                          bool is_template_handler) {
    bool tail = extract<bool>(substitute(^^inject_at_tail, {constant_of(a)}));
    for (info f : members_of(target, access_context::unprivileged())) {
      if (!injectable(f) ||
          !extract<bool>(substitute(^^inject_matches,
                                    {constant_of(a), reflect_constant(f)})))
        continue;
      token_sequence call =
          is_template_handler
              ? ^^{ this->template \(id(n))<(\(reflect_constant(f)))>(); }
              : ^^{ this->\(id(n))(); };
      plan &p = plan_for(plans, f);
      (tail ? p.tail : p.front) += call;
      hide(f);
    }
  };

  for (info mx : mixins) {
    if (!has_marker<mixin_class_t>(mx))
      fail("mixin::with: '" + std::string(display_string_of(mx)) +
           "' is not marked with mixin::mixin_class");

    // Handler templates, recorded on the mixin class by their decorator.
    std::vector<info> handler_templates;
    for (info a : inject_markers(mx)) {
      info h = extract<info>(substitute(^^inject_handler, {constant_of(a)}));
      handler_templates.push_back(h);
      members += access_of(h);
      members += handler_template(h, copied.emplace_back());
      inject_calls(a, identifier_of(h), true);
    }

    for (info m : members_of(mx, any())) {
      if (is_type(m) || is_special_member_function(m) || is_constructor(m) ||
          is_destructor(m))
        continue;
      std::string n(identifier_of(m));

      // A function template has no annotations; only handler templates are
      // supported.
      if (is_template(m)) {
        bool handler = false;
        for (info h : handler_templates)
          handler = handler || h == m;
        if (!handler)
          fail("mixin: the member template '" + n +
               "' is not an inject handler");
        continue;
      }

      std::vector<std::string_view> roles = roles_of(m);
      if (roles.empty())
        fail("mixin: '" + n +
             "' has no role; mark it @mixin::unique if it is new");
      if (roles.size() > 1)
        fail("mixin: '" + n + "' has more than one role (" +
             std::string(roles[0]) + ", " + std::string(roles[1]) + ")");
      std::string_view role = roles[0];

      if (role == "shadow") {
        info t = find_member(target, n);
        if (t == info{})
          fail("mixin::shadow: the target has no member '" + n + "'");
        if (is_private(t))
          fail("mixin::shadow: '" + n +
               "' is private in the target; use mixin::accessor");
        continue;
      }

      if (role == "unique") {
        if (find_member(target, n) != info{})
          fail("mixin::unique: '" + n + "' already exists in the target");
        if (is_nonstatic_data_member(m)) {
          token_sequence init = has_default_member_initializer(m)
                                    ? ^^{ = \(default_initializer_of(m)) }
                                    : ^^{};
          members += ^^{ \(access_of(m)) \(type_of(m)) \(id(n)) \(init); };
        } else if (is_function(m)) {
          members += access_of(m);
          members += define_like(m, ^^{}, copy(m));
        } else {
          fail("mixin::unique: '" + n +
               "' must be a non-static data member or a function");
        }
        continue;
      }

      // Overloads whose body does not contain `match` are left alone.
      if (role == "replace_token") {
        for (replace_token r : markers<replace_token>(m)) {
          bool found_any = false;
          for (info f : target_functions(r.function.view())) {
            bool found = false;
            plan &p = plan_for(plans, f);
            token_sequence patched = replace_tokens(
                p.body.empty() ? body_of(f) : p.body, tokenize(r.match.view()),
                tokenize(r.with.view()), found);
            if (found) {
              p.body = patched;
              hide(f);
            }
            found_any = found_any || found;
          }
          if (!found_any)
            fail("mixin::replace_token: '" + std::string(r.match.view()) +
                 "' does not occur in '" + std::string(r.function.view()) +
                 "'");
        }
        continue;
      }

      if (!is_function(m))
        fail("mixin::" + std::string(role) + ": '" + n +
             "' must be a member function");

      // @Accessor: declared only; its definition is generated.
      if (role == "accessor") {
        info last;
        token_sequence path =
            member_path(target, markers<accessor>(m)[0].target.view(), last);
        token_sequence call = is_function(last)
                                  ? ^^{ return \(path)(\(forward_args(m))); }
                                  : ^^{ return \(path); };
        members += ^^{ \(access_of(m)) \(head_of(m, true)) { \(call) } };
        continue;
      }

      // @Overwrite: the mixin function, public, in place of the target's.
      if (role == "overwrite") {
        bool same = false;
        for (info f : target_functions(n))
          same = same || type_of(f) == type_of(m);
        if (!same)
          fail("mixin::overwrite: the target has no '" + n + "' of type " +
               std::string(display_string_of(type_of(m))));
        hide(m);
        members += ^^{ public: };
        members += define_like(m, ^^{}, copy(m));
        continue;
      }

      // @Redirect: the handler is copied; copies of the target's bodies call it
      // (every token `call` becomes the handler's name).
      if (role == "redirect") {
        members += access_of(m);
        members += define_like(m, ^^{}, copy(m));
        for (redirect r : markers<redirect>(m))
          for (info f : target_functions(r.method.view())) {
            plan &p = plan_for(plans, f);
            bool found = false;
            p.body =
                replace_tokens(p.body.empty() ? body_of(f) : p.body,
                               tokenize(r.call.view()), ^^{ \(id(n)) }, found);
            if (!found)
              fail("mixin::redirect: '" + std::string(r.method.view()) +
                   "' does not call '" + std::string(r.call.view()) + "'");
            hide(f);
          }
        continue;
      }

      // @Inject with a plain handler: no parameters; copied once.
      if (!parameters_of(m).empty())
        fail("mixin::inject: the handler '" + n +
             "' must have no parameters; for the "
             "target function use template <std::meta::info target>");
      members += access_of(m);
      members += define_like(m, ^^{}, copy(m));
      for (info a : inject_markers(m))
        inject_calls(a, n, false);
    }
  }

  // The target's overloads that are not regenerated stay visible.
  token_sequence usings;
  for (const std::string &n : hidden_names)
    usings += ^^{ using __mixin_target::\(tokenize(n)); };

  // One function per planned target function: the handlers around either a
  // patched copy of the target's body or a call of the target's function.
  // A member function template of the target is wrapped by a template that
  // forwards whatever it gets (its own declaration cannot be reflected), one
  // per name.
  token_sequence wrappers;
  std::vector<std::string> generic_done;
  for (const plan &p : plans) {
    if (p.front.empty() && p.tail.empty() && p.body.empty())
      continue;
    token_sequence prelude = p.front;
    if (!p.tail.empty())
      prelude +=
          ^^{ ::mixin::detail::finally __mixin_tail{[&] { \(p.tail) }}; };
    if (is_function_template(p.fn)) {
      std::string n = name_of(p.fn);
      bool done = false;
      for (const std::string &d : generic_done)
        done = done || d == n;
      if (done)
        continue;
      generic_done.push_back(n);
      wrappers += ^^{
        template <class... __A> decltype(auto) \(tokenize(n))(__A&&... __a) {
          \(prelude)
          return static_cast<__mixin_target&>(*this).\(tokenize(n))(static_cast<__A&&>(__a)...);
        }
      };
      continue;
    }
    token_sequence self = is_const(p.fn)
                              ? ^^{ static_cast<const __mixin_target&>(*this) }
                              : ^^{ static_cast<__mixin_target&>(*this) };
    if (!p.body.empty())
      copied.push_back(p.body);
    token_sequence body =
        !p.body.empty()
            ? p.body
            : ^^{ { return \(self).\(p.fn)(\(forward_args(p.fn))); } };
    wrappers += define_like(p.fn, prelude, body);
  }

  return ^^{ \(target_usings(target, copied, hidden_names)) \(members) public:
             \(usings) \(wrappers) };
}

template <std::size_t N> struct with_t {
  info mixins[N];

  // On each specialization of a class template derived from the target
  // (written after the template-head), or on a plain class: the first base is
  // the target. A mixin template gets the class's template arguments.
  consteval std::meta::decorator_result operator()(info cls) const {
    std::vector<info> bases = bases_of(cls, any());
    if (bases.empty())
      fail("mixin::with: '" + std::string(display_string_of(cls)) +
           "' must derive from the class it patches");
    info target = type_of(bases[0]);
    std::vector<info> ms;
    for (info m : mixins)
      ms.push_back(is_template(m) ? substitute(m, template_arguments_of(cls))
                                  : m);
    return add_members(^^{
        using __mixin_target = \(target);
      public:
        using __mixin_target::__mixin_target;
        \(weave(target, ms))
    });
  }
};

} // namespace detail

// template <class T> @mixin::with(^^m1, ^^m2, ...) class X : public Target<T> {
// }; A mixin template gets the class's template arguments.
template <class... M> consteval detail::with_t<sizeof...(M)> with(M... mixins) {
  return {{mixins...}};
}

} // namespace mixin
