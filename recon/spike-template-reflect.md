# Spike: reflecting templates as first-class things

**Verdict: feasible, and cheaper than expected.** Template parameters, the template-head and trailing requires-clauses, the noexcept operand, and the dependent "pattern" declarations of an uninstantiated template can all be reached with about 150 lines in `reflect.cc`. No existing check had to be relaxed for `members_of` on a pattern class.
**Biggest obstacle:** nothing in `reflect.cc` was written for dependent handles evaluated outside a template. Most metafunctions give sensible answers, some give silently wrong ones, and a handful ICE. requires/noexcept exist only as expression trees; the tokens are gone.

- Branch `spike-template-reflect` in `/opt/p3294/gcc-c`, one commit `0b71ae54031` on top of `wt-c` = `b468bddbc67`. Local only.
- Tests: `gcc/testsuite/g++.dg/spike-template-reflect/` (7 files, hand-run, see `README` there). Working copies and probe files: `C:\Users\Yiran\AppData\Local\Temp\claude\813e5f1a4a9d4ae1\0130e495-b0dd-4dcf-b35b-79f737bff244\scratchpad\spike-tmpl`.
- How they were run: `/opt/p3294/scratch/spike-tmpl/cc.sh FILE.C` = `xg++ -B build-c/gcc -std=c++26 -freflection -fsyntax-only` with an include overlay (`/opt/p3294/scratch/spike-tmpl/inc`, a copy of `/opt/p3294/build`'s libstdc++ include directory with its symlinks retargeted to `gcc-c`). `build-c` has no libstdc++ (its background build stopped), so `check-g++` was **not** run and the `dg-` directives in the tests are untested.
- Scope note: during the spike the coordinator narrowed the scope to template queries (Q1, Q4). Q2, Q3 and Q5 are answered from experiments already done by then; no further prototype work went into them.
- Line numbers: `reflect.cc` numbers marked "(base)" are for `b468bddbc67`; the others are for the spike commit.

## What was added

Experimental `std::meta` functions (`metafns.gperf`, regenerated `metafns.h`, `<meta>`; not added to `std.cc.in`):

| Function | Returns | Code |
|---|---|---|
| `template_parameters_of(info tmpl)` | `vector<info>`, one per parameter of the innermost list | `reflect.cc:3091` |
| `template_parameter_defaults_of(info tmpl)` | parallel `vector<info>`; null reflection where there is no default | same function |
| `pattern_of(info tmpl)` | the pattern class / function / variable / aliased type (`DECL_TEMPLATE_RESULT`) | `reflect.cc:3123` |
| `is_template_parameter(info)`, `is_parameter_pack(info)` | `bool` | `reflect.cc:3137`, `3147` |
| `requires_clause_of(info)`, `noexcept_specifier_of(info)` | `string_view`: pretty-printed expression, `""` if none | `reflect.cc:3992` |

Two patches to existing code: `splice()` turns a constant template parameter into its `TEMPLATE_PARM_INDEX` (`reflect.cc:9016`; without it `[: r :]` segfaults in `mark_used`), and `eval_has_identifier` answers for template parameters (`reflect.cc:3691`). The `spike_pattern_class_p` guards in `class_members_of` turned out to be unnecessary (same results with `SPIKE_STRICT=1`).

## Q1. Template parameters — works

Representation chosen (no new `reflect_kind`): a type parameter is its `TEMPLATE_TYPE_PARM`, a constant parameter its `CONST_DECL` (`TEMPLATE_PARM_DECL` of the index), a template template parameter its `TEMPLATE_DECL`. These are the same handles `^^T` / `^^TT` produce inside the template. The source is `INNERMOST_TEMPLATE_PARMS (DECL_TEMPLATE_PARMS (tmpl))`, a `TREE_VEC` of `TREE_LIST` (value = parameter decl, purpose = default).

What exists today:
- No reflection kind for template parameters (`enum reflect_kind`, `cp-tree.h:1974`).
- `^^N` for a constant parameter is rejected (`reflect.cc:153` base). `^^T` and `^^TT` are accepted but are value-dependent (`pt.cc:30440`, `uses_template_parms` of the handle), so every metafunction call on them is deferred to instantiation and sees the argument, never the parameter. The parameter itself could not be observed before this spike.
- Outside a template `value_dependent_expression_p` is false, and `process_metafunction` forces `processing_template_decl = 0` (`reflect.cc:8186` base), so reflections with dependent handles evaluate normally there. That is what makes all of this work.

Results (`tparm1.C`, `tparm2.C`; `S` = `template<class T, int N = 3, template<class> class TT = std::allocator, class... Ts>`):

| Query | Result |
|---|---|
| count, order, class / function / alias / variable template, concept, `std::vector` | correct |
| pack | `is_parameter_pack` correct for type, constant and function-template packs |
| kind | `is_type` true only for type parameters. `is_template` / `is_class_template` are **false** for `TT`. `is_value` / `is_variable` / `is_object` false for `N`. A proper kind query is missing |
| `identifier_of` | `N` worked unpatched; `T`, `TT`, `Ts` needed the `has_identifier` patch (unpatched: `has_identifier` false, `identifier_of` throws) |
| `display_string_of` | `T`, `N`, `template<class> class TT`, `Ts` |
| `type_of(N)` | `int` |
| has default | via `template_parameter_defaults_of`; type and template defaults are proper reflections (`== ^^std::allocator`); the constant default `3` is a bare `INTEGER_CST` handle: `display_string_of` says `<unsupported reflection>`, `is_value` false |
| `parent_of` | **wrong**: `T` has no parent, `N` gives `::`, only `TT` gives `S` (only template template parameters get a `DECL_CONTEXT`, `pt.cc:5672`, `6497`) |
| `source_location_of(T)` | **wrong**: line 0 |
| equality | type parameters compare by level/index: `S::T == S2::T2` is **true**; constant parameters compare by declaration: `S::N != S2::M` |
| `is_complete_type(T)` false, `size_of(T)` throws, `add_pointer(T)` = `T*` | fine |
| `define_static_array(template_parameters_of(..))` | works |
| `define_static_array(template_parameter_defaults_of(..))` | **ICE** `reflection_mangle_prefix`, `reflect.cc:9914` (the `INTEGER_CST` default) |
| parameter reflection as a template argument, `W<r>` outside a template | error: `W<^^T>` "has incomplete type" (treated as a dependent specialization) |

## Q2. Pattern members — works without relaxing anything (reference only)

`members_of(pattern_of(^^S), ctx)` returned the members with `SPIKE_STRICT=1` too. The pattern class is `COMPLETE_TYPE_P`, so the complete-type checks (`reflect.cc:7375`, `7462` base) pass, and no dependent check exists on that path. The only thing missing was a way to get the pattern's reflection.

Correct (`pattern1.C`): `nonstatic_data_members_of`, `static_data_members_of`, `bases_of` (dependent base `T`), `subobjects_of`, `identifier_of`, `type_of` (`T`, `const T*`, `int [N]`, `typename T::type`, `T(const T&, int) const`), `type_of(member) == template_parameters_of(..)[0]`, `is_virtual`, `is_const`, `parameters_of` with names and `has_default_argument`, `return_type_of`, `is_function_template` for member templates, `is_type_alias` / `dealias`, nested class members, `has_default_member_initializer`, `is_bit_field`, `is_static_member`, `parent_of`, `source_location_of`, constructor / destructor / operator predicates, access contexts, `substitute(^^S, {..})`.

Wrong or missing:
- A member function with an undeduced `auto` return type is absent (`members_of_representable_p`, `reflect.cc:6984` base). No implicit special members are listed.
- `size_of(pattern)` returns 0, `alignment_of(member)` returns a number, `is_trivially_copyable_type(pattern)` returns true: silent nonsense.
- `has_template_arguments(pattern)` is false and `identifier_of(pattern)` is `S`, so the pattern looks like an ordinary class.

ICEs: `offset_of(member)` and `bit_size_of(bit-field)` (segfault under `fold_convert_loc`), `&[: member :]` (segfault in `byte_position`), `extent(int[N])` ("unexpected expression 'N' of kind template_parm_index"), `is_noexcept` on a function with a dependent noexcept (assert in `nothrow_spec_p`, `except.cc:1214`). Clean errors: `constant_of` / `extract` / splice of a static constexpr member with a dependent initializer; `size_of` of a `T` member; `define_aggregate` with a dependent member type.

## Q3. Function template pattern — works

`pattern_of(^^f)` is the pattern `FUNCTION_DECL`. `parameters_of`, parameter names, `type_of(param)` (`const T&`, `T*`, `Ts ...`), `has_default_argument`, `return_type_of` (`T`, `std::common_type_t<Ts ...>`), `type_of`, `identifier_of`, `parent_of` are correct. `parameters_of(^^f)` on the template itself throws ("does not represent a function"). `return_type_of` of a deduced-`auto` pattern throws. `is_noexcept` with a dependent noexcept ICEs as above.

## Q4. requires-clause and noexcept — trees only, no tokens

Storage (read in the source, printed by the prototype in `clause1.C`):
- Template-head requires-clause: `TEMPLATE_PARMS_CONSTRAINTS (DECL_TEMPLATE_PARMS (tmpl))` (`cp-tree.h:1780`; set at `parser.cc:14236`, `21977`, `37506`). A constrained parameter (`template<std::integral I>`) is folded into the same expression (`parser.cc:59212-59216`), so `requires_clause_of(^^f)` gives `(integral<I> && same_as<U, I*>)`.
- Trailing requires-clause: `CI_DECLARATOR_REQS (get_constraints (decl))` (`cp-tree.h:1771`, `constraint.cc:1026`, accessor `get_trailing_function_requirements`, `constraint.cc:1101`).
- noexcept: `TREE_PURPOSE (TYPE_RAISES_EXCEPTIONS (fntype))`. Plain `noexcept` is `boolean_true_node` (prints `true`). An instantiation holds a `DEFERRED_NOEXCEPT` whose pattern is the same uninstantiated expression.
- Token range: only for an in-class noexcept, and only until the class is complete: `cp_parser_save_noexcept` (`parser.cc:33134`) stores a `DEFERRED_PARSE` with `DEFPARSE_TOKENS`, and `cp_parser_late_noexcept_specifier` replaces it with the parsed tree (`parser.cc:31087`, `fixup_deferred_exception_variants`). Requires-clauses are parsed at once. After that nothing keeps `first`/`last` token pointers.
- What does exist: the expression trees with their locations, and (per the M1 recon §1.2) the main lexer buffer holding every token of the TU until the end of parsing. Recovering a token range from the tree's location range is conceivable; it was not tried.

The printed text is not a faithful token source: `std::copyable<T>` prints as `copyable<T>`, a late-parsed `noexcept(noexcept(member))` prints as `noexcept (((S<T, N>*)this)->S<T, N>::member)`, extra parentheses appear.

## Q5. Splicing a dependent reflection in another template — confirmed (reference only)

Confirmed by `splice1.C`, `splice2.C`: template parameters are identified by level and index (`comp_template_parms_position`, `typeck.cc:1359`), so a reflection of `Proto`'s `T` spliced inside `template<class U, int M, template<class> class UU, class... Us> struct Real` means `U`.

- `typename [: T of Proto :]`, and member types `const T*`, `typename T::type`, `int[N]`, `TT<T>`: instantiate to `X`, `const X*`, `long`, `int[5]`, `Box<X>` for `Real<X, 5, Box, ...>`.
- Constant parameter `[: N of Proto :]` gives `M` (needed the `splice()` patch). Template template parameter (`typename [: TT :]<int>`) and pack (`typename [: Ts :]...`) work.
- Also in a function template (return type, parameter, local).
- Levels differ: a level-1 `T` spliced inside `template<class W> struct Outer { template<class Q> struct In {..}; }` means `W`, the outer parameter. A level-2 parameter spliced in a depth-1 template is an error ("invalid use of template type parameter 'V'"). Outside any template: error ("has incomplete type").
- Kind mismatch at the same position (type parameter reflection used where index 0 is `int K`): **ICE** in `tsubst`, `pt.cc:17502`, at instantiation.

For the planned use (prototype class and real class share the template header) the answer is yes, as long as the two headers really match in depth, order and kinds; nothing checks that.

## Cost to do it properly

- Template parameter queries (Q1): **small to medium**. Small for what the spike has. Medium to make it sound: a real kind query, parent and source location (the parameter does not know its template: needs a `DECL_CONTEXT` or a new `REFLECT_TEMPLATE_PARM` kind whose handle is the `TREE_LIST`), default arguments as proper reflections (dependent defaults are arbitrary expressions), mangling and modules, and an audit of the roughly 235 `eval_*` functions for parameter handles.
- requires / noexcept (Q4): **small** as strings or as an opaque "has one" query. **Medium** if tokens are wanted: either keep the token range at parse time (a `cp_token_cache` per clause, as `DEFERRED_PARSE` does) or re-lex the pretty-printed text, which is lossy as shown.
- Pattern members and function patterns (Q2, Q3): **medium**. Enumeration is free; the work is hardening every metafunction that computes layout, constants or exception specifications against dependent trees (five ICEs found with about 60 probes), and deciding what the silent answers should be.
- Splicing back (Q5): works today; **small** to add a check that the two template headers are equivalent, which removes the `tsubst` ICE.

## Restrictions users would face

- Type parameters of different templates at the same position compare equal; constant parameters do not.
- A parameter or pattern-member reflection only means something inside a template whose header matches by depth, order and kind. Mismatches are errors at best, an ICE at worst.
- No layout, value or exception-specification queries on pattern members.
- Members with a deduced return type and implicit special members are invisible in a pattern.
- requires / noexcept are available as normalised text, not as the source tokens; names lose their qualification.
- Parameter reflections cannot be used as template arguments outside a template.
- Partial and explicit specialisations, and outer levels of a member template's parameter list, were not looked at.
