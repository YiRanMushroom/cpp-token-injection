# M6: token injection in templates — investigation and basic implementation

**Result: the basic cases work.** A consteval block in a class template or in a function template body can call `queue_injection` / `immediate_injection`; the tokens are parsed when the template is instantiated, as members of the specialization or as statements of the instantiated body. The paper's §2.1 type-erasure example and a `switch` generated over the alternatives of any `std::variant` compile and run.
**What is hard is not the parsing but the rules**: what the template's own code may see, packs, when a block runs, and whether an ill-formed injection can be a substitution failure. Those are listed in §4 for the user to decide.

- Branch `m6-templates` in `/opt/p3294/gcc-d` (on `c082a3d789d`), build dir `/opt/p3294/build-d`. Local only.
- Notes: section "M6" in the tree's `IMPLEMENTATION_NOTES.md`; `KNOWN_ISSUES.md` items 61–69.
- Tests: `gcc/testsuite/g++.dg/token-injection/template-*.C` (22 files: the 15 drafts of `tests-draft/m6`, 7 new).

## 1. What was needed

The feasibility spike (`spike-late-parse.md`) had already shown that a fresh `cp_parser` can parse saved tokens during instantiation. M3 had left the queue arriving in `tsubst_stmt` with a `sorry`. The work was:

| Piece | Size | Where |
|---|---|---|
| A parser per class instantiation that parses each injected sequence as member declarations and runs the late passes (member function bodies, default arguments, NSDMIs, noexcept) when the class is complete | ~120 lines, plus splitting the late passes out of `cp_parser_class_specifier` | `parser.cc`, `pt.cc:instantiate_class_template` |
| A parser per injection for statements in a function body being instantiated | ~40 lines | `parser.cc` |
| Template parameter names bound to the arguments in a scope around the class / in the current block (spike's "bind" scheme) | ~60 lines, copied from the spike | `parser.cc:cp_bind_template_parms` |
| Access of a member consteval block recorded at the definition | 10 lines | `semantics.cc`, `pt.cc` |
| A member template declared inside an implicit instantiation was silently dropped as a "specialization in class scope" | 3 lines | `pt.cc:check_explicit_specialization` |
| `immediate_injection` routed to the same two parsers | ~30 lines | `parser.cc`, `pt.cc` |

Only the member-template drop was a surprise; everything else worked on the first build.

## 2. What works (all are tests that pass)

- The exit example: `template <class T> struct Box { T value; consteval { queue_injection(^^{ T get() const { return value; } void set(T v) { value = v; } }); } };` — run.
- Tokens built from reflection of the specialization: one getter per non-static data member declared so far (`nonstatic_data_members_of(^^Rec, ...)` inside `Rec<T>`'s block).
- In the injected tokens: `T` and every other non-pack template parameter by name (type, non-type, template template, outer levels, the parameters of a partial specialization), members of the class, names of the enclosing namespace, dependent base members without `this->`.
- Injected: member functions with late-parsed bodies, constructors and constructor templates, static members, NSDMIs, default arguments, `noexcept(...)`, nested classes, member class templates, member function templates, variable templates, access specifiers.
- Blocks in: the primary template, partial specializations, nested classes of class templates, member class templates, function templates, member function templates, generic lambdas.
- Function templates: block-scope injection at instantiation; the injected statements name the function parameters, locals and template parameters; `return` statements that exist only in the injection give the deduced return type (`decltype(auto)`), also in constant expressions.
- `queue_injection(ns, ts)` and `immediate_injection(ts)` from blocks in templates.
- Literals, `\(e)` with dependent `e`, and raw-token macros written in templates (these needed no code; a macro call expands once, at the template definition).
- Paper §2.1 type erasure (`template-exit-type-erasure.C`), including its trick of injecting fixed tokens to defer name lookup.
- Variant switch (`template-variant-switch-template.C`): 1, 3 and 40 alternatives, lvalue / const / rvalue, run time and `static_assert`.

## 3. What does not work, and why

| Restriction | Why | Cost to lift |
|---|---|---|
| Packs by name (`sizeof...(Ts)`, a function parameter pack `ts`) | The tokens are parsed as non-dependent code; there is no non-dependent thing a pack name can be bound to | Template parameter packs: the spike's "retemplate" scheme (parse as a template, substitute at once) — then `typename`/`template` are needed in the tokens and the cost doubles. Function parameter packs: not possible by name in either scheme. Interpolating reflections works today |
| An ill-formed injection is always a hard error | The parser reports unconditionally | Same retemplate scheme, and only for failures that depend on a parameter |
| The template's own code cannot name injected declarations | Two-phase lookup; the paper notes it and leaves it | A language question, not an implementation one |
| `break` / `continue` / `case` in statements injected at instantiation | The new parser does not know the block is in a loop; `tsubst_stmt` does not track it | Small: record `in_statement` on the block when the template is parsed |
| Injected member bodies are checked for every specialization, used or not | They are plain members, parsed when the class is instantiated | Deferring the late pass per member would be new machinery |
| Lookup context is GCC's point of instantiation (often end of TU for function templates) | Instantiation is where the tokens are first parsed | Inherent to "parse at instantiation" |

Explicit specializations are not templates and take the M3 path. Not tested: modules, PCH, pragmas in tokens, friends, local classes in function templates.

## 4. What the user must decide

1. **When does a block that depends on no template parameter run?** Now: once per instantiation (GCC defers every block in a template). The draft test assumed "once, at the definition, and the template sees the result". That alternative would make non-dependent injected declarations visible to the template's own code, but needs injection into a template *pattern* (the tokens parsed as dependent code and then instantiated normally) — a second mechanism.
2. **Should the template's own code be able to use injected names at all?** Options: no (current, and the paper's workaround of injecting the users too); treat unknown names in a template with consteval blocks as dependent; or (1).
3. **Template parameter names in tokens: by name, or only through `\(^^T)`?** Now both work. By name is convenient and is what makes the variant switch readable; it is unhygienic (a library-made sequence that says `T` gets the template's `T`) and does not extend to packs.
4. **Packs.** Leave to interpolation (current), or pay for the retemplate scheme. Related to the open "packs versus tokens" question from X1.
5. **Errors: hard error or substitution failure?** Now hard, everywhere.
6. **Eager checking of injected member functions** (differs from members written in the template, which are instantiated on use).
7. **Access specifiers and loop context** (items 65, 68 of KNOWN_ISSUES): small, need only a yes.
8. **X2 on class templates**: with this in place, "transform once per instantiation" is: evaluate `metafn` in `instantiate_class_template`, parse its tokens with the M6 class parser. Open: whether `metafn` sees the instantiated prototype or the pattern, and that the prototype's own members must not also land in the real class.

## 5. Numbers

See the final report of the session for the test counts of the run that verified this state. Compile time, `-O0` checking compiler, a 40-alternative variant visited from three functions (machine was busy with other builds; ±20%): baseline with headers only 4.2 s; injected `visit1` 9.6 s; `std::visit` 10–12 s. The injected switch is not slower to compile than `std::visit` here; no claim beyond that.

## 6. Follow-up after the user's decisions (2026-12-01)

- Decided, unchanged: template parameters by name; hard errors, never substitution failures; non-dependent blocks run per instantiation. A cache of the queued sequences for such blocks was not built: GCC has no notion of a non-dependent block (the block is a lambda in a template), and the evaluation would have to prove it asked nothing about the specialization (KNOWN_ISSUES 70).
- Fixed: `break` / `continue` / `case` / `default` in statements injected at instantiation are valid where the block stands (`template-loop-context.C`).
- Fixed: an access-specifier left by injected tokens lasts until the next one written in the template (`template-access-specifier.C`).
- New: bodies of member functions injected into a class template specialization are parsed lazily, on first need (`template-lazy-bodies*.C`). This removes row 5 of the table in section 3 and decision 6 of section 4. What still differs from a hand-written member is in KNOWN_ISSUES 62: `constexpr` members are parsed at any first use, the parse happens at the first odr-use instead of the end of the translation unit, member function templates and default arguments stay eager.
