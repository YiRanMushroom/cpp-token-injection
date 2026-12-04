// mixin.hpp: a small imitation of SpongePowered Mixin for C++ classes.
//
// A mixin is a class (or class template) whose members carry markers; the
// markers only annotate. mixin::with(...) turns an alias of a target class
// into a new class derived from the target, and generates that class's
// members from the target's members and the mixin's markers.
//
// Needs the experimental GCC with
//   -std=c++26 -freflection -ftoken-injection -fmetaclass -ftoken-reflections -fproc-macro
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
// The mixin cannot name the target's internals in a marker (they are not in
// scope there, and many are private), so it spells them as strings.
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

// Every marker is a struct. Written as an annotation, [[=mixin::unique]],
// it is the annotation value. Written as a decorator, @mixin::unique, its
// call operator adds the same annotation and keeps the declaration (the
// annotation of the prototype carries over to the final member); on a
// member of a class template the decorator runs for each instantiation, on
// its member.
#define MIXIN_MARKER_                                                   \
  consteval std::meta::decorator_result operator()(info member) const { \
    std::meta::annotate(member, std::meta::reflect_constant(*this));   \
    return std::meta::keep();                                          \
  }

// @Mixin: the class is a mixin. mixin::with refuses classes without it.
struct mixin_class_t { MIXIN_MARKER_ };
inline constexpr mixin_class_t mixin_class{};

// Every other member of a mixin has exactly one of the following roles.

// @Unique: a member the mixin adds to the target (a field or a function).
// It is an error if the target already has a member of that name.
struct unique_t { MIXIN_MARKER_ };
inline constexpr unique_t unique{};

// @Shadow: the member stands for the target's member of the same name, so
// the mixin's bodies can use that name. It is not copied: the copied bodies
// are in a class derived from the target, where the name finds the target's
// member. Its type only has to keep the bodies dependent (mixin::unknown<T>).
struct shadow_t { MIXIN_MARKER_ };
inline constexpr shadow_t shadow{};

// The type of a shadow field whose real type the mixin cannot name.
template <class... T> struct unknown_t {};
template <class... T> using unknown = unknown_t<T...>;

// @Accessor / @Invoker: the declared (not defined) member function becomes
// a function that returns the target member at `target` (a data member,
// by reference), or calls it (a member function), whatever its access.
struct accessor { name target; MIXIN_MARKER_ };

// @Inject: the mixin function (the handler) is called at the start (front)
// or at the end (tail) of every public member function of the target that
// satisfies `predicate`. The handler is a function without parameters, or a
// function template `template <std::meta::info target>`, called with the
// reflection of the target function as its template argument.
//
// A template cannot be annotated, so the decorator (written before the
// template-head) records the handler on the mixin class instead: an inject
// value whose `handler` is the template. In a plain class it runs once; in a
// class template, once per specialization, on that specialization's member
// template, so the record is on the specialization weave is given.
enum class at { front, tail };

// The record of a handler template, made on the final member template (in a
// plain class the decorator runs on a prototype in a reserved class, whose
// parent is not the mixin class).
template <auto Entry>
consteval void record_handler(info member) {
  auto entry = Entry;
  entry.handler = member;
  std::meta::annotate(parent_of(member), std::meta::reflect_constant(entry));
}

template <class Pred>
struct inject {
  Pred predicate;
  mixin::at at = mixin::at::front;
  info handler = {};  // set by the decorator for a handler template

  consteval std::meta::decorator_result operator()(info member) const {
    if (is_function_template(member))
      return std::meta::on_finalize(
          substitute(^^record_handler, {std::meta::reflect_constant(*this)}));
    std::meta::annotate(member, std::meta::reflect_constant(*this));
    return std::meta::keep();
  }
};

// @Redirect: in the bodies of the target functions named `method`, calls of
// `call` become calls of the mixin function.
struct redirect { name method; name call; MIXIN_MARKER_ };

// Token replacement in the bodies of the target functions named `function`:
// every occurrence of the tokens of `match` becomes the tokens of `with`.
// The member it is written on only holds it (it is not copied).
struct replace_token { name function; name match; name with; MIXIN_MARKER_ };

// @Overwrite: the mixin function replaces the target function of the same
// name and type.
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

// mixin::named!{"push_back", "clear", ...}: a raw-token macro; expands to
//   [](std::meta::info f) consteval {
//     return false || ::mixin::name_of(f) == "push_back" || ::mixin::name_of(f) == "clear" ...;
//   }
consteval token_sequence named(token_sequence, token_sequence names) {
  token_sequence test = ^^{ false };
  for (token_sequence n : std::meta::split_commas(names))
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
template <class T>
consteval bool has_marker(info r) { return !markers<T>(r).empty(); }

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
template <auto Marker> constexpr info inject_handler = Marker.handler;

// The roles of a mixin member (exactly one is allowed).
consteval std::vector<std::string_view> roles_of(info m) {
  std::vector<std::string_view> r;
  if (has_marker<unique_t>(m)) r.push_back("unique");
  if (has_marker<shadow_t>(m)) r.push_back("shadow");
  if (has_marker<accessor>(m)) r.push_back("accessor");
  if (!inject_markers(m).empty()) r.push_back("inject");
  if (has_marker<redirect>(m)) r.push_back("redirect");
  if (has_marker<overwrite_t>(m)) r.push_back("overwrite");
  if (has_marker<replace_token>(m)) r.push_back("replace_token");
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
      // A member function designated by a splice is called whatever its
      // access, like a spliced data member ([class.access.base]/5).
      if (is_static_member(m))
        return ^^{ \(m) };
      return ^^{ \(expr).\(m) };
    }
    expr = is_static_member(m) ? ^^{ \(m) } : ^^{ \(expr).\(m) };
    cls = remove_cvref(type_of(m));
  }
  return expr;
}

// Replaces the identifier `id` by `with` (used by @Redirect).
consteval token_sequence replace_identifier(token_sequence in, std::string_view id,
                                            token_sequence with) {
  token_sequence out;
  for (token t : in)
    if (token_kind_of(t) == token_kind::identifier && identifier_of(t) == id)
      out += with;
    else
      out += t;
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
  info fn;                    // the target's member function (or template)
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

// The public member functions of the target that @Inject may wrap.
consteval bool injectable(info f) {
  return (is_function(f) || is_function_template(f)) && !is_static_member(f) &&
         !is_special_member_function(f) && !is_constructor(f) && !is_constructor_template(f) &&
         !is_destructor(f) && !is_conversion_function(f) &&
         !is_conversion_function_template(f) && name_of(f) != "operator=";
}

consteval bool is_punctuator(token t, punctuator p) {
  try {
    return token_kind_of(t) == token_kind::punctuator && punctuator_of(t) == p;
  } catch (const std::meta::exception&) {
    return false;  // a punctuator-kind token outside the enumeration (`@`)
  }
}

// The declaration of the member template `n` as written in the class `cls`
// (token reflection of the class definition), from its `template` keyword to
// the end of its body: P2996 has no query for the names of a template's
// parameters, and the body uses them.
consteval token_sequence written_member_template(info cls, std::string_view n) {
  token_sequence ts = member_specification_tokens_of(class_definition_of(cls));
  std::size_t start = ts.size();
  int depth = 0;
  for (std::size_t i = 0; i < ts.size(); ++i) {
    token t = ts[i];
    if (is_punctuator(t, punctuator::left_brace)) {
      ++depth;
    } else if (is_punctuator(t, punctuator::right_brace)) {
      if (--depth == 0)
        start = ts.size();
    } else if (depth == 0 && is_punctuator(t, punctuator::semicolon)) {
      start = ts.size();
    } else if (depth == 0 && token_kind_of(t) == token_kind::keyword &&
               display_string_of(t) == "template") {
      start = i;
    } else if (depth == 0 && start != ts.size() && token_kind_of(t) == token_kind::identifier &&
               identifier_of(t) == n && i + 1 < ts.size() &&
               is_punctuator(ts[i + 1], punctuator::left_paren)) {
      std::size_t j = i;
      while (j < ts.size() && !is_punctuator(ts[j], punctuator::left_brace))
        ++j;
      for (int d = 0; j < ts.size(); ++j) {
        if (is_punctuator(ts[j], punctuator::left_brace)) ++d;
        if (is_punctuator(ts[j], punctuator::right_brace) && --d == 0) break;
      }
      return ts.subseq(start, j - start + 1);
    }
  }
  fail("mixin: the definition of the member template '" + std::string(n) + "' was not found");
}

// Generates the members of the class being instantiated (derived from
// `target`) from the mixins. Called from that class's consteval block;
// `here` is the access context of that class.
consteval void weave(info target, std::vector<info> mixins, access_context here) {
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

  // @Inject: the handler `n` is called from the wrapper of every public
  // member function f of the target that the marker `a` accepts; a handler
  // template gets f as its template argument.
  std::size_t trampolines = 0;
  auto inject_calls = [&](info a, std::string_view n, bool is_template_handler) {
    bool tail = extract<bool>(substitute(^^inject_at_tail, {constant_of(a)}));
    for (info f : members_of(target, access_context::unprivileged())) {
      if (!injectable(f) ||
          !extract<bool>(substitute(^^inject_matches, {constant_of(a), reflect_constant(f)})))
        continue;
      token_sequence call = is_template_handler ? ^^{ this->\id(n)<(\(std::meta::reflect_constant(f)))>(); }
                                                : ^^{ this->\id(n)(); };
      // Workaround: `this->n<^^f>()` for a function template f, written in
      // the (template) wrapper of f, crashes this GCC
      // (scratch/mixin/bug-ice-member-template-nttp.C); a non-template
      // function in between does not.
      if (is_template_handler && is_function_template(f)) {
        token_sequence via = ^^{ \id("__mixin_", n, "_", trampolines++) };
        members += ^^{ private: void \(via)() { \(call) } };
        call = ^^{ this->\(via)(); };
      }
      plan& p = plan_for(plans, f);
      (tail ? p.tail : p.front) += call;
      hide(f);
    }
  };

  for (info mx : mixins) {
    if (!has_marker<mixin_class_t>(mx))
      fail("mixin::with: '" + std::string(display_string_of(mx)) +
           "' is not marked with mixin::mixin_class");

    // Handler templates, recorded on the mixin class by their decorator; the
    // template is copied as written.
    std::vector<info> handler_templates;
    for (info a : inject_markers(mx)) {
      info h = extract<info>(substitute(^^inject_handler, {constant_of(a)}));
      handler_templates.push_back(h);
      members += access_of(h);
      members += written_member_template(mx, identifier_of(h));
      inject_calls(a, identifier_of(h), true);
    }

    for (info m : members_of(mx, any())) {
      if (is_type(m) || is_special_member_function(m) || is_constructor(m) || is_destructor(m))
        continue;
      std::string n(identifier_of(m));

      // A function template has no annotations; only handler templates are
      // supported.
      if (is_template(m)) {
        bool handler = false;
        for (info h : handler_templates)
          handler = handler || h == m;
        if (!handler)
          fail("mixin: the member template '" + n + "' is not an inject handler");
        continue;
      }

      std::vector<std::string_view> roles = roles_of(m);
      if (roles.empty())
        fail("mixin: '" + n + "' has no role; mark it @mixin::unique if it is new");
      if (roles.size() > 1)
        fail("mixin: '" + n + "' has more than one role (" + std::string(roles[0]) + ", " +
             std::string(roles[1]) + ")");
      std::string_view role = roles[0];

      if (role == "shadow") {
        info t = find_member(target, n);
        if (t == info{})
          fail("mixin::shadow: the target has no member '" + n + "'");
        if (!is_accessible(t, here))
          fail("mixin::shadow: '" + n + "' is not accessible in a class derived from the "
               "target; use mixin::accessor");
        continue;
      }

      if (role == "unique") {
        if (find_member(target, n) != info{})
          fail("mixin::unique: '" + n + "' already exists in the target");
        if (is_nonstatic_data_member(m)) {
          token_sequence init = has_default_member_initializer(m)
                                    ? ^^{ = \(default_initializer_of(m)) }
                                    : ^^{};
          members += ^^{ \(access_of(m)) \(type_of(m)) \id(n) \(init); };
        } else if (is_function(m)) {
          members += access_of(m);
          members += define_like(m, ^^{}, body_of(m), true);
        } else {
          fail("mixin::unique: '" + n + "' must be a non-static data member or a function");
        }
        continue;
      }

      // Overloads whose body does not contain `match` are left alone.
      if (role == "replace_token") {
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
        continue;
      }

      if (!is_function(m))
        fail("mixin::" + std::string(role) + ": '" + n + "' must be a member function");

      // @Accessor: declared only; its definition is generated.
      if (role == "accessor") {
        info last;
        token_sequence path = member_path(target, markers<accessor>(m)[0].target.view(), last);
        token_sequence call = is_function(last)
            ? ^^{ return \(path)(\(argument_list_for(declaration_of(m)))); }
            : ^^{ return \(path); };
        members += ^^{ \(access_of(m)) \(declaration_of(m)) { \(call) } };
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
        members += define_like(m, ^^{}, body_of(m), true);
        continue;
      }

      // @Redirect: the handler is copied; copies of the target's bodies call it.
      if (role == "redirect") {
        members += access_of(m);
        members += define_like(m, ^^{}, body_of(m), true);
        for (redirect r : markers<redirect>(m))
          for (info f : target_functions(r.method.view())) {
            plan& p = plan_for(plans, f);
            token_sequence from = p.body.empty() ? body_of(f) : p.body;
            p.body = replace_identifier(from, r.call.view(), ^^{ \id(n) });
            hide(f);
          }
        continue;
      }

      // @Inject with a plain handler: no parameters; copied once.
      if (!parameters_of(m).empty())
        fail("mixin::inject: the handler '" + n + "' must have no parameters; for the "
             "target function use template <std::meta::info target>");
      members += access_of(m);
      members += define_like(m, ^^{}, body_of(m), false);
      for (info a : inject_markers(m))
        inject_calls(a, n, false);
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
      mixin_list += is_template(m) ? ^^{ ^^\(m)<\(args)> } : ^^{ \(std::meta::reflect_constant(m)) };

    return ^^{
      \(head) class \id(identifier_of(alias)) : public \(target) {
        using __mixin_target = \(target);
      public:
        using __mixin_target::__mixin_target;
        consteval {
          ::mixin::detail::weave(^^__mixin_target, { \(mixin_list) },
                                 ::std::meta::access_context::current());
        }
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
