# 10. Pitfalls

Only the ones a compiler message does not explain at once.

**Injected names are not hygienic.** A plain name in `^^{ }` means whatever it means where the tokens
land, at the call site or in the decorated class. To refer to a specific entity, interpolate its
reflection: `\(^^::detail::helper)`. In templates, the tokens see only what was visible at the template
definition, plus argument-dependent lookup. Something declared later is "undeclared" even though it
exists at the point of instantiation.

**The class is not complete while its decorators run.** `size_of(c)`, and `sizeof` of the class inside
added members, fail with "not suitable" or "incomplete type". Do it in `on_finalize`, or in a call
written into a member function body (parsed after completion).

**Members you add after completion are limited.** `on_finalize` and `queue_meta_function` may add
functions, static members, nested types, and friends, but not data members, bases, virtual functions,
or constructors.

**Throw `std::meta::exception`, not text.** A thrown `const char*` or `std::string` is reported as
`'&"plain text"[0]'` or worse. `throw std::meta::exception(u8"message", decl)` prints the message.

**`error_at` does not stop the macro.** Return valid placeholder tokens after it (`return ^^{ 0 };`),
or the parser reports follow-up errors.

**`std::to_string` and `std::format` are not constexpr** in the current standard libraries. Build text
by hand, or format in native code.

**In `template for`, keep consteval results in `constexpr` locals.** `info t = type_of(m);` and
`std::string s = name(m);` fail ("pointer to heap-allocated object"). Write
`constexpr info t = type_of(m);` and `constexpr const char* s = std::define_static_string(name(m));`.

**Token literals must be bracket-balanced.** A `\(head)` that ends in `{` cannot be closed later in
the literal: in `^^{ \(head) int a; }; }` the literal ends at the first `}`. Interpolate the body
instead: `^^{ struct X { \(body) }; }` (spec 2.5).

**A generated member named like its type hides the type.** After `role role;`, `role` in the rest of
the class means the member. Emit types as `::role` (or `\(^^role)`).

**Compile-time containers do not survive.** A `constexpr std::vector` or `std::string` variable is an
error, the usual C++ rule. Return them from `consteval` functions, inject declarations, or wrap them
with `define_static_string` / `define_static_array`. Native functions that return text return
`std::string`, and the program wraps the result.

**A macro call in a class template hides the rest of the class until instantiation.** Members after
the call cannot be defined out of line ("does not match any declaration"). Define them in the class.

**Native code sees only what its module exports.** Every type in a native function's signature must
be reachable by its qualified name from an import of the native module. A type from a header in the
module's global module fragment is not, so export it (`export { #include "types.hpp" }`, or
`export namespace third { using third::vec3; }`). The error says the native source "does not compile"
and lists the function with a strange type.

**Generated code is parsed in the importer.** Names in code that a module's decorator or macro
generates are looked up in the importer, which does not see the module's global module fragment. Pin
types and objects with `\(^^std::string)`; route operators and free functions through an exported
helper. See [chapter 6](06-modules-and-preprocessor.md#generated-code-is-parsed-where-it-lands-lesson-from-the-qt-example).

**Macro arguments arrive preprocessed.** In an importer whose headers define `ERANGE`, `m!(ERANGE)`
receives `34`.

**Named modules export no `#define`s.** Forward them with `gtl::import_macro`. Macros tested in `#if`
cannot be forwarded; export a `constexpr` value instead.

**Macro implementations may run more than once per call.** Do not count calls or rely on side effects
in them. Native calls likewise run on every evaluation; nothing is cached.

**`at_runtime` entries have no order.** Sort registries, test lists, and middleware chains at startup.

**Do not depend on when a template specialization is instantiated.** Injection into a namespace from a
class template's block or decorator happens at instantiation. A program whose meaning depends on that
moment is ill-formed, no diagnostic required. Use `on_substitution` when the code must exist before
anyone looks.
