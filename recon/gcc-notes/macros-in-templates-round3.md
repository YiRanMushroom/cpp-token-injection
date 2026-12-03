## Macros in templates (round 3)

User decisions of 2026-12-02 (`recon/milestones-r1.md` 续二十五 with its
correction, 续二十六, 续二十七). Branch `macro-templates` on mainline
`7df893906eb`. This section is written as the specification for other
implementations (the Clang port): the rules first, without reference to
GCC, then how GCC implements them, then the accepted deviations from
hand-written two-phase lookup.

### 1. The rules

The single goal (user): code that uses no macro keeps its meaning exactly.
Everything below only concerns code that contains a macro call. "Macro
call" means every expansion written with `!`: a raw-token macro
`name!(...)`, a receiver call `expr.name!(...)` / `expr->name!(...)`, an
expression macro call, a token sequence variable `name!`, the new call
forms of rule R4, and an operator expression that selects an operator
macro.

**R1. Every macro call in a template waits for the instantiation**,
whether or not the macro, its receiver or its arguments depend on a
template parameter.

- *In a block* of a templated function (a function template, a member
  function of a class template, a lambda or local class inside one of
  them, a generic lambda), the call starts a *deferred region*: the
  block-level statement that contains the call and everything after it up
  to the `}` of the innermost enclosing block. The region is kept as
  tokens and parsed, as template code, for each instantiation (with the
  template arguments known for every macro call in it); the result is
  then instantiated like hand-written code. Code before the region is
  parsed and checked at the definition as usual. A template that is never
  instantiated gets no diagnostic from a region.
- *Outside of a block* (a default argument, a default member initializer,
  the initializer of a variable template or of a static data member of a
  class template, a mem-initializer, a trailing return type, a
  noexcept-specifier, a template argument, ...), a call in an expression
  waits as one expression: its expansion is parsed at the instantiation
  as one expression.
- Not covered (unchanged): macro calls that produce declarations at
  namespace scope or at class scope (the start of a member-declaration of
  a class template, a decl-specifier-seq after a template-head, a
  parameter type); they are expanded where they are written, also inside
  a class template. In a decl-specifier-seq or type-specifier-seq outside
  of a block no expression can wait; a call there is expanded where it is
  written. The body of an expansion statement (`template for`) in a
  function that is not a template is not a template in this sense: a call
  there that does not depend on the loop variable is expanded at once.
- A region is delimited by the brackets of the source as written (rule
  R5): the `}` that closes it is found without expanding anything.
- In a region, declarations made before the call in the same block,
  function parameters, template parameters, and declarations made by the
  region itself are visible as in hand-written code. Implicit captures of
  a lambda whose body has a region are made from the tokens of the region
  (every name of a variable of an enclosing function, and `this` for a
  member).

**R2. Name lookup in a deferred region is that of hand-written template
code at the start of the region.** Unqualified names and names qualified
by a namespace are looked up as of the point where the region starts:
declarations that a namespace receives after that point are not seen,
both for the tokens written in the template and for the tokens a macro
produces. Argument-dependent lookup is done at the instantiation, for
every call (it cannot be told whether the call was dependent; accepted).
Details, each with its reason:

- An entity declared before the point and redeclared after it is seen
  (it is the same entity); default arguments added by the later
  redeclaration are seen too (tolerated).
- A function added to a namespace by a using-declaration after the point
  is not seen through that using-declaration; a using-directive after
  the point does not apply. Block-scope using-directives and
  using-declarations before the call apply (block scope is rebuilt).
- A hidden name (a friend declared only in a class, an undeclared
  library builtin) that a namespace-scope declaration after the point
  makes visible is not seen. Argument-dependent lookup still finds
  friends, including those of class template specializations made at the
  instantiation.
- Compiler builtins are declared before everything and are seen.
- An entity of an imported module or header unit is seen if the import
  is before the point (decided by the position of the import, not by when
  the compiler happens to load the entity).
- Explicit and partial specializations declared after the point are used
  at the instantiation (lookup does not see specializations; for
  hand-written code this situation is ill-formed, no diagnostic required).
- Class scope is not limited (members of the class are visible in member
  function bodies anyway; dependent bases are not looked into, see the
  deviations).
- A raw-token macro at namespace scope declared after the point is not
  found; the call is diagnosed as "macro 'm' was not declared at the
  point of definition of the template".
- Outside of a block (one waiting expression) the point is the call.

**R3. Macro arguments are never evaluated before the macro runs.** A
macro receives tokens; an expression macro's arguments are parsed to
select a declaration and that parse is reused where the expansion pastes
an argument whole (the parse cache), but nothing is evaluated unless the
expansion uses it.

**R4. New call forms.**

- `[: M :]!(...)`, `expr.[: M :]!(...)`, `expr->[: M :]!(...)`: `M` is a
  reflection of a macro: of a raw-token macro, or of an expression macro,
  whose reflection is that of its implementation function (R6). The
  macro is called on the tokens as a raw-token macro (no selection by
  parameter types), with the tokens of `expr` as receiver. A splice that
  does not depend on a template parameter is resolved at once and the
  call behaves like a call of the macro by name; one that depends waits
  (R1). A macro reflection works as a template argument
  (`template <std::meta::info M> ... [:M:]!(x)`; `f<^^twice>(4)`).
  Recognition: a balanced splice-specifier `[: ... :]` immediately
  followed by `!` and then `(`, `[` or `{`. So `[:r:] != x` (the token
  `!=`), `![:r:]` and `a.[:m:] != b` keep their meaning. A splice
  followed by `!` and no bracket is not a call.
- `C::m!(...)` for a class `C`, in particular `P::m!(...)` with a
  template parameter `P` (or another dependent class): the macros that `C`
  or a base of `C` declares as friends under the name `m`, as for
  `obj.C::m!(...)`, without a receiver. A raw-token macro among them gets
  an empty receiver; expression macros among them are selected with the
  arguments only (no argument-dependent lookup). A `C` that depends on a
  template parameter waits (R1). (Before this round `C::m!()` without a
  receiver found nothing.)

**R5. Brackets.** Within any bracketed scope (parentheses, brackets,
braces), expanding or not expanding the macros inside must not change
the position of the bracket that closes it. A single expansion need not
be balanced: a macro that produces only `{` and one that produces only
`}`, used as a pair in the same scope, are fine. A violation is
ill-formed, no diagnostic required. (The implementation does diagnose
the cases it sees: an expansion that closes the body of the function,
class or namespace in which the macro is called; in a deferred region,
an expansion that closes the block in which the region is, and a region
whose `}` cannot be found in the source.)

**R6. Declaration of expression macros.**

    template-head(opt) friend(opt) consteval name ! ( parameter-list ) = impl ;

- The parameter list is used for overload resolution only. There is no
  return type. `impl` names the implementation function, a consteval
  function `(std::meta::token_sequence receiver, std::meta::token_sequence
  args)` that receives the tokens.
- A first parameter written with `this` (explicit object parameter
  syntax) makes a receiver macro, called as `obj.name!(...)` with `obj` as
  the first argument for overload resolution; otherwise the macro is
  called as `name!(a, b)`. A declaration is not considered for the other
  call form.
- At namespace scope and at class scope. At class scope the declaration
  declares a friend whether or not `friend` is written (macros are not
  members); it is found through objects of the class (`obj.name!()`), as
  `C::name!()` (R4) and by argument-dependent lookup. In a block it is an
  error.
- `^^name` is the reflection of `impl`. A name with more than one such
  declaration is ambiguous like an overloaded function name: an error.
- The annotation form
  `[[=std::meta::macro_expr(^^impl)]] decltype(auto) name(params) = default;`
  keeps working; a declaration written so can be called in both forms
  and `^^name` is the reflection of the declaration (and `[: ^^name :]!`
  calls its implementation).

### 2. Implementation

This supersedes "Names in the region are looked up at instantiation (not
two-phase)" of the round 2026-12-02 b and "A non-dependent macro is
expanded at the definition" wherever it was said.

**R1 in blocks** (`parser.cc`). `cp_parser_statement_or_defer` already
probed every block-level statement of a function template
(`cp_defer_parser`) and deferred the rest of the block when a dependent
call was met (`cp_splice_defer_hit`, the region `late_macro_entry` with
`block_p`, `MACRO_EXPR_CALL`, parse at the instantiation by
`cp_late_parse_cache` mode 1 between `cp_region_begin` and
`cp_region_end`, `cp_region_tsubst`). Now `cp_macro_waits_in_block_p`
(the statement is probed and `cp_templated_context_p`: a template
parameter level that is not empty is in scope, which excludes the empty
level that an expansion statement outside of a template pushes) is asked
first by every place where a call is expanded:

- `cp_parser_macro_call` (all name forms, receiver forms, the splice
  form): `cp_parser_skip_waiting_macro_call` consumes the call (up to the
  `!` found by the recognizer, and the balanced argument brackets)
  without looking anything up, calls `cp_splice_defer_hit` and returns
  null, which the callers turn into an erroneous placeholder;
- token sequence variables in `cp_parser_splice_macro`;
- operator macros in `cp_parser_operator_macro` (the operator was
  selected; instead of the expansion the statement is deferred).

The statement is then parsed to its end with diagnostics buffered and
`errorcount` raised (code that receives an `error_mark_node` asserts that
an error was reported), and taken back as before. The mark for R2 is
taken at the first hit.

Implicit captures: `cp_region_note_captures` runs over the tokens of a
region in a lambda body with a capture-default: each identifier not after
`.`, `->`, `::` and not before `::` that names a variable or parameter of
an enclosing function is passed to `process_outer_var_ref`; `this` or a
name of a data member captures `this` (`lambda_expr_this_capture`, -1).

A token sequence variable whose value depends on a template parameter is
evaluated in a region with `cp_region_known_expr` (was "not implemented",
KNOWN_ISSUES 186).

**R1 outside of blocks.** `cp_parser_macro_call` computes `wait_expr_p`
(a caller that can take a waiting expression passed `dependent`, no
region is being parsed, no statement is probed, `cp_templated_context_p`).
A raw-token macro then waits with its arguments as tokens (the entry of a
type-dependent receiver: `raw_args_p`, now also with `qualified_p`,
`qual_class` and template arguments); an expression macro is selected as
before and its call waits as the existing dependent call (parsed
arguments, `arg_toks`) even when the selection succeeded, so mangling and
the parse cache are those of dependent calls. Callers in a
decl-specifier-seq or type-specifier-seq pass kind `-3` to
`cp_parser_splice_macro` and `cp_parser_receiver_macro_in_place`: no
waiting expression there.

**R2** (`name-lookup.cc`, `cp-tree.h`, `module.cc`). The mark is a value
of the decl uid counter (`allocate_decl_uid`) and the number of modules
read so far (`module_count`, new); `cp_lookup_mark_now`. Entries of
`late_macro_table` record it (`vis_uid`, `vis_modules`): the region (at
the first hit), a waiting expression, an expression macro call, an
operator mark. `cp_macro_expr_instantiate` and the operator re-parse
(`cp_operator_mark_end`) set it for their duration
(`cp_lookup_mark_scope`), together with the instantiation level
(`current_instantiation ()`); `cp_lookup_mark_active_p` is true only at
that level, so instantiations that the parse of a region causes are not
limited. An entry made while a mark is active takes that mark (a waiting
call inside a region parse).

The filter (`cp_lookup_mark_filter`, `cp_visible_at_mark_p`) is applied
to the value and type bindings found in `name_lookup::search_namespace_only`
(current-TU and imported slots), which serves unqualified and
namespace-qualified lookup; ADL uses its own walk and is not filtered. A
binding entry is visible if

- it is an `OVERLOAD` node of a using-declaration of a function, stamped
  when the using-declaration added it (`do_nonmember_using_decl`,
  `cp_stamp` in the GC map `cp_decl_stamps`): by its stamp;
- the entity is imported: by its module number (`get_importing_module`)
  against the module count of the mark;
- the declaration has a stamp because it was hidden and revealed by a
  namespace-scope declaration (`do_pushdecl`, both "unhiding" paths,
  `cp_note_revealed_decl`): by its stamp;
- otherwise by `DECL_UID`. A redeclaration merges into the first
  declaration and keeps its uid; a non-function using-declaration and a
  using-directive are `USING_DECL`s with uids of their own. Namespace-
  scope using-directives are filtered in `search_usings` and
  `queue_namespace` (`queue_usings (..., namespace_p)`); block-scope ones
  are not.

An overload set with some members filtered out is rebuilt with
`ovl_make`. The "macro declared after the template" diagnostic: where the
filtered lookup of a region finds no raw-token macro, an unfiltered
lookup that finds one at namespace scope gives the error (the earlier
source-location check stays for regions without a mark).

Modules. `cp_raw_macro_fn_p` recognizes `std::meta::token_sequence`
parameters by name and context, and the conversion of a macro's result
falls back to the parameter type, so that an importer that does not
include `<meta>` (the class is only reachable) can expand the macros of a
module's templates; the lookups of `token_sequence` use
`LOOK_want::ANY_REACHABLE`.

**R4** (`parser.cc`). `cp_splice_macro_bang` recognizes `[: ... :] !
bracket` on raw tokens (nested splices and brackets balanced; a `;` at
depth 0 or an unbalanced closer ends the scan). `cp_parser_splice_macro`
accepts a `[:` token, `cp_parser_receiver_macro_p` accepts it after `.`
and `->`, and `cp_parser_receiver_macro_in_place` (statement position)
treats `x.[: M :]!(...)` as a raw-token call. `cp_parser_macro_call`
hands the splice form to `cp_parser_splice_macro_call`: the
constant-expression is parsed, then `!` and the arguments as tokens; a
value- or type-dependent operand is known in a region
(`cp_region_known_expr`) or waits (entry with `splice_p`, the operand in
`fns`, streamed as flag bit 7); `cp_splice_macro_fn` evaluates the
operand, takes a single function, maps an annotated expression macro to
its implementation and requires the raw-token shape
(`cp_raw_macro_fn_p`); `cp_macro_evaluate` then runs it.

`C::m!()`: in `cp_parser_macro_call`, a class scope without an object
(`class_scope_p`) is not looked into; the class (known in a region by
`cp_region_known_type`) gives its friend macros through
`cp_macro_friend_macros`; a dependent class waits (an entry with
`raw_args_p`, `qual_class`); `cp_macro_expr_instantiate` takes the
friend macros of the substituted class; `cp_macro_expr_select` selects
among friend expression macros without an object (`member_fns`, no ADL).

**R6** (`parser.cc`, `tree.cc`, `<meta>`). `cp_parser_decl_specifier_seq`
first calls `cp_parser_macro_declaration_rewrite`: tokens
`friend(opt) consteval identifier ! (` are a macro declaration; the
parameter tokens (without a leading `this`) and the implementation tokens
up to the `;` are collected and the declaration is replaced in the token
stream (`cp_parser_splice`, permanent) by

    [[=::std::meta::macro_expr(^^impl, FORM)]] friend(at class scope) decltype(auto) name(params) = default

followed by the original `;`. `std::meta::macro_expr` has a second
member `_M_form` (0 written out, 1 receiver, 2 plain) and a constructor
`macro_expr(info, int = 0)`; `macro_expr_form` (`tree.cc`) reads it and
`macro_expr_impl` accepts both shapes. `cp_macro_filter_form` drops the
declarations of the other form from the candidates (plain call: form 1;
receiver call: form 2), after ADL too; if nothing is left the error names
the other call form. `cp_macro_reflection_operand` (both name branches
of `cp_parser_reflect_expression`) maps a name whose declarations include
a form-1/2 macro to its implementation, and rejects a name with more than
one declaration.

**Interface for other code** (`cp-tree.h`). The mark is usable outside of
the macro code, for any tokens parsed at an instantiation that should see
the names of their definition point (planned: decorator hooks that
replace a class template specialization at instantiation):

    cp_lookup_mark m = cp_lookup_mark_take ();   // where the code is written
    ...
    {
      cp_lookup_mark_scope s (m);                // at the instantiation
      /* parse the tokens, e.g. cp_late_parse_expression (...) */
    }

The scope limits unqualified and namespace-qualified lookups made at the
instantiation level current when it is entered; `cp_lookup_mark_take`
inside an active scope returns that scope's mark. A mark is only
meaningful in the translation unit that took it (not streamed; a mark
with uid 0 limits nothing).

### 3. Accepted deviations from hand-written two-phase lookup

In a deferred region, compared with the same code written by hand in the
template:

1. Argument-dependent lookup is done at the instantiation for every call,
   also for calls that do not depend on a template parameter.
2. Unqualified names are not looked up in dependent base classes as such;
   `typename` and `template` are not required (the region is parsed with
   the template arguments known for the macro calls in it).
3. Default arguments and other properties added by redeclarations after
   the region start are seen; explicit and partial specializations
   declared after it are used.
4. Diagnostics of code in the region are given at each instantiation and
   not at the definition; a template that is never instantiated gets
   none (also for errors that do not depend on a template argument).
5. Implicit lambda captures are approximated from the tokens of the
   region (KNOWN_ISSUES 505).
6. In an importer, a region of a module's template is parsed without the
   limit to its definition point (KNOWN_ISSUES 500).

### 4. Decisions taken where the brief said "decide" or was silent

- Token sequence variables (`name!`) count as macro calls (they splice
  tokens): they start a region too.
- Operator macros selected in a block of a templated function start a
  region; with operands that do not depend on a template parameter
  outside of a block they are still expanded at the definition (no
  lexical marker; KNOWN_ISSUES 507).
- Expansion statements in non-template functions are not templates for
  rule R1 (KNOWN_ISSUES 506).
- An expression macro outside of a block waits through the existing
  dependent-call path (arguments parsed, selection again at the
  instantiation) so that mangling and the parse cache stay as for
  dependent calls; a raw-token macro waits with its tokens.
- Namespace-qualified names are limited like unqualified ones (they are
  bound at the definition in hand-written code; the fallback lookup of a
  macro name through the enclosing namespaces is qualified).
- Mark at the first macro call of the statement (no namespace-scope
  declaration can occur between the start of the statement and the
  call).
- Regions of an imported template: not limited; documented, not fixed
  (the mark is a position in another translation unit).
- `[: M :]!` needs a bracket; `M` may designate an annotated expression
  macro (its implementation is used) and a raw-token macro; anything else
  is "the reflection does not designate a macro".
- `C::m!()` for a class `C` means the friend macros of `C` (it found
  nothing before); this is what gives `P::m!()` a meaning.
- New declaration syntax: at class scope always a friend; in a block an
  error; overloaded `^^name` is an error; one parameter list cannot be
  both forms (the later declaration's form wins silently; KNOWN_ISSUES
  510); the implementation tokens are copied as written after `^^`.
- `std::meta::macro_expr` got a second member `_M_form` with a default,
  so the annotation form and modules carry the form without new
  attributes.
- `std::meta::token_sequence` is recognized by name and context in macro
  signatures (importers without `<meta>`).

### 5. What the declaration-producing macros at class and namespace scope do

Unchanged: a macro call at the start of a member-declaration of a class
template, at the start of a namespace-scope declaration, or in a
decl-specifier-seq after a template-head is expanded where it is written,
when the class template or template declaration is parsed (names looked
up there, diagnostics there, once). Inside a local class of a function
template it is part of a statement of the block and so waits with the
region.

### 6. Tests

New: `token-injection/templates-wait-1.C` (R1: plain, paired braces,
operator macro, token sequence variable, member function, default member
initializer, default argument, variable template, generic lambda,
implicit captures, dependent token sequence variable),
`templates-wait-neg.C`, `templates-lookup-1.C` (R2: the required
`g(long)`/`g(int)` case returns 1, ADL after the template, qualified
names, redeclaration, using-declaration and using-directive after,
revealed friend, rest of the block, builtin, friend of a class template
specialization), `templates-lookup-neg.C`, `macro-call-splice.C`,
`macro-call-splice-neg.C`, `macro-call-dependent-scope.C` (R4),
`macro-decl-syntax.C`, `macro-decl-syntax-neg.C` (R6),
`bracket-rule-1.C` (R5: pairs in deferred regions, nested, parentheses,
with a dependent receiver); `modules/tokseq-10_a.C`, `tokseq-10_b.C`
(module interface and importer without `<meta>`).

Ported to the new declaration syntax: `macro-expr-basic.C`,
`macro-expr-dependent.C`, `receiver-macros-only.C`; the other
`macro-expr-*.C` keep the annotation form.

Expectations changed: `expansion-context-deferral.C` (every expansion in
a function body is at the instantiation: the context is the
specialization), `macro-expr-dependent.C` (no error for an uninstantiated
template; `uses_helper`/`uses_helper2` give 2: `helper(int)` is declared
after the template), `seq-var-neg.C` (the dependent `local!` is no error
unless instantiated; it now works), `template-exit-fwd-in-template.C`
and `template-macro-in-template.C` (no errors for uninstantiated
templates; `uses_helper` stays 1, now by the lookup mark;
`dependent_callee<Lib>()` works), `receiver-lookup.C` (`Own::half!()`
finds the friend macro; its expansion without a receiver is the error). `friend-macro-neg.C`: `S::raw!()` (a static member
with the macro shape) is now "S has no friend macro named raw" in addition
to the member-function error of the unqualified call.

### 7. Module findings (part 2)

Function template with a deferred region in a module interface,
instantiated by an importer (`modules/tokseq-10`):

| region uses | before this round | after |
|---|---|---|
| (a) exported name | works if the importer includes `<meta>`; without it the macros are not recognized (`token_sequence` not visible) | works, also without `<meta>` |
| (b) name with module linkage | as (a) (GCC's instantiation context of the defining module makes it visible) | works |
| (c) macro of the module, not exported / exported | as (a) | works |
| (d) call not depending on a template parameter | expanded in the module (worked) | waits, works also without `<meta>` |
| (e) a function of the module declared after the template | (not tested) | seen in the importer: deviation, KNOWN_ISSUES 500 |

KNOWN_ISSUES 500-513.
