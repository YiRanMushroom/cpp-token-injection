# P4380R1 "Token Sequence Injection" versus the project plan

Written 2026-11-30. Compared documents:

- **Paper**: P4380R1, https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2026/p4380r1.html
- **Plan**: `token-injection-plan.md` (targets P3294R2), plus the "Paper ambiguities" and "Token reflection in related proposals" sections of `tests-draft/INDEX.md`.

## How the paper was read

- The HTML of R1 (521 KB) and R0 (452 KB) was downloaded with curl and converted to plain text (tags stripped, entities decoded). R1 came to 3092 lines. **I read every line of the R1 text, 1 to 3092, directly** (four consecutive ranges, no summarising step). Every statement below about R1 comes from that text.
- The HTML contains no `<ins>`/`<del>` markup, no images, no iframes, so tag stripping lost no content. Tables (§3.9, §4.2) were read as flattened cells.
- R0: I read its header, §1, the opening of §2, and all of §4 (summary, library API, interpolator choice) verbatim, and compared section headings. I did not read R0's example sections; they are only used here for the revision history.
- **Not read**: the Compiler Explorer demos and the blog post that the paper links to. Wherever the paper says "Demo" or "like this" and shows code, the code in the paper was read; code only reachable through a link was not.
- Section numbers are R1's. "§2 intro" means the text between the "2 Direct Injection of Token Sequences" heading and §2.1; "§3 intro" likewise.

One property of the paper matters for everything below: **P4380R1 is an example paper, not a specification.** It has no wording and very few stated rules. Most "rules" are visible only through examples and a commented API listing in §4.1. Where a fact is shown by example and not stated, this report says "by example".

## 1. Header facts

| Item | Value |
|---|---|
| Title | Token Sequence Injection |
| Document | P4380R1 |
| Date | 2026-10-22 |
| Audience | EWG |
| Reply-to | Barry Revzin; Daveed Vandevoorde (EDG); Andrei Alexandrescu (NVIDIA) |
| Previous revision | P4380R0, 2026-09-22, same authors, audience EWG |

**Revision history (R1, "Revision History").** Since R0: (a) the model changed so that `token_sequence` is a range of `token`; (b) every token-specific API now takes or returns `token` where it used `token_sequence`; (c) `$` was added as an interpolator; (d) examples were added for bitmask operators, `defer`, using-declarations and conditional data members (these are §2.10, §3.11, §3.12, §3.13). Checked against R0: R0 has no revision history; its §4 calls `token_sequence` itself the new fundamental kind (`decltype(^^{ })`), with free `begin/end/size/empty` and a `token_iterator`; `id` and `str_lit` returned `token_sequence`; `$` was only a listed alternative. So the history is accurate. One more R0→R1 change not listed in the history: R1 adds the requirement that `<meta>` be included to write a literal (§2 intro), and pack expansion inside interpolation (§2 intro).

**Relation to P3294 (§1).** The paper calls itself a follow-up to P3294R2. It says P3294R2 made the argument that token sequences are the right model, and that this paper shows what can be done with them through examples. It does not say it replaces, supersedes or revises P3294R2, and it does not restate P3294R2's rules. §4 names one explicit departure from P3294R2: the token sequence type is now distinct from `std::meta::info`. All examples are said to be implemented in Clang and available on Compiler Explorer under a compiler named "barry prototypes" (§1). The two parts of the paper are direct injection (§2) and macros (§3).

Consequence for the plan's §2 ("R2 之后 tracker 上没有新修订"): the continuation has a new paper number and went to EWG, so the P3294 tracker issue would not show it.

## 2. Syntax and API table

Status column: **same** / **renamed** / **changed** (semantics) / **new** / **removed** (present in R2 or plan, absent in R1).

### 2.1 Literal and type

| Item | P3294R2 / plan | P4380R1 | Status |
|---|---|---|---|
| Introducer | R2 writes `^{`; plan uses `^^{` | `^^{ ... }` (§2 intro) | same as plan |
| Header requirement | none stated | `<meta>` must be included to write any literal (§2 intro) | new |
| Content rule | only braces must balance; parens and brackets may not | identical (§2 intro) | same |
| Phase | phase-7 tokens, no token pasting | "after preprocessing", no `##` pasting (§2 intro) | same |
| Parsing | none until injection | lexed only; no parsing until injection (§2 intro) | same |
| Type of a literal | `std::meta::info` (a new reflection kind in the plan's M1) | `std::meta::token_sequence`, a **class type** (§2 intro, §4, §4.1) | changed |
| Element type | none | `std::meta::token`, a new scalar type / "new fundamental kind" (§2 intro, §4); `using token = /* unspecified scalar type */` (§4.1) | new |
| Why not `info` | R2 §4.5 uses `info`, discusses a separate type | §4: usage never overlaps with `info`, and a separate type can have indexing, concatenation, iteration | changed |
| Value semantics | not discussed | value type, copies independent; compiler-owned storage, so copy/`subseq`/index/concat are cheap (§2 intro) | new |
| Empty sequence | `^^{ }` | `^^{ }` or `token_sequence()` (§4.1) | same + new ctor |

### 2.2 `token_sequence` members (§4.1, all `consteval`)

All **new** relative to R2/plan unless noted.

| Member | Signature as listed in §4.1 |
|---|---|
| ctors | `token_sequence()`; `token_sequence(initializer_list<token>)`; `explicit token_sequence(R&&)` for a range of `token` |
| access | `data()`, `begin()`, `end()` all return `token const*`; `size()`; `empty()`; `operator[](size_t) -> token const&`; `front()`; `back()` |
| slicing | `subseq(size_t pos, size_t n = npos) -> token_sequence` |
| concatenation | `operator+=(token_sequence const&)`, `operator+=(token)`, `operator+(token_sequence const&) const`, `operator+(token) const`, friend `operator+(token, token_sequence)` |
| equality | `operator==(token_sequence const&) const`, `operator==(token) const` |

Notes: iterators are raw pointers, so the sequence is contiguous as seen from constant evaluation; §3.12 uses `lb[-1]`, `item.end() - 1`, `std::ranges::find_if` and `std::ranges::subrange` on it. §2 intro shows `poem[0] == ^^{ if }` (token compared with a one-token sequence) and `poem.subseq(0, 1) == ^^{ if }`. §2 intro has a typo `subeq()`.

| Item | P3294R2 / plan | P4380R1 | Status |
|---|---|---|---|
| Concatenation with `+`, `+=` | R2 contradictory (ambiguity 7); plan uses `\tokens` and M1 "拼接" without an operator | members of `token_sequence` (§2 intro, §4.1) | new (defined) |
| Equality | R2 "unclear"; plan M1 requires it | `==` exists for sequence/sequence and sequence/token (§2 intro, §4.1). What makes two tokens equal is **not stated** | same intent, now in API |
| `list_builder` | used undefined in R2 | `std::meta::list_builder`: ctor takes a delimiter sequence, `+=` of a sequence or token skips empty pieces, converts to `token_sequence` (§2.1 full definition, §4.1) | new (defined) |

### 2.3 Interpolation

| Item | P3294R2 / plan | P4380R1 | Status |
|---|---|---|---|
| `\(e)` | value of `e` as one pseudo-literal token; plan accepts `string_view`, integers, `meta::info` | **single interpolator, dispatched on the type of `e`** (§2 intro, §4). Order: (1) `e` is or converts to `token_sequence` → its tokens are inserted; (2) is or converts to `info` → one artificial token whose meaning is the reflected entity; (3) is a `token`, `std::meta::operators` or `std::meta::punctuator` → that token; (4) anything else → one token meaning the value of `e` ("not an integer literal") | changed |
| `\(e)` with `e` an `info` | a pseudo-literal holding an `info` value; used as `[:\(r):]` | the token *is* the type / template / member / expression / cloned declaration; used bare: `\(r) (*f)(...)`, `object.\(nsdm)`, `formatter<\(ty)>`, `\(tmpl)<Ts...>`, `\(CT)::should_continue`, `\(d) { ... }` (§2 intro, §2.1, §2.2, §2.5, §2.7, §3.5). The paper never writes `[:\(r):]` | changed |
| Parentheses | mandatory | mandatory, reason given: `\u` could start a UCN (§2 intro) | same |
| `\id(e, ...)` | interpolator; first arg string-like; plan accepts only `string_view` strings | **no such interpolator.** Library function `template <class... Ts> consteval auto id(Ts const&...) -> token`, any sequence of integers or strings, concatenated; result is a token of kind `identifier`; used as `\(id("p", k))` (§2.1, §4.1). String literals, `string_view` and `identifier_of(...)` results are all passed (§2.1, §2.8) | renamed + changed (now a value, not syntax) |
| `\tokens(e)` | interpolator that expands a sequence in place | **no such interpolator**; covered by `\(e)` case (1) (§2 intro). Conversion counts: a `list_builder` is interpolated directly, e.g. `\(params)` (§2.1) | removed (merged into `\(e)`) |
| Pack expansion | none | `\(e...)` interpolates each element separated by commas; `\(e...; sep)` uses `sep` (any interpolable value) as separator (§2 intro; example §3.9) | new |
| `$e`, `${e}` | none (plan rejected EDG spellings, kept paper's) | `${e}` is an alternative spelling of `\(e)`; `$e` allowed when `e` is a single identifier; `\$e` escapes an identifier that starts with `$`; the lexer special-cases a single `$` inside a token sequence. Both spellings are implemented; §4 says the proposal is one interpolator, "either" spelling, i.e. the choice is open (§4, §4.2; used in §2.10, §3.4, §3.11) | new |
| Other spellings considered | — | `\{e}`, `@e` / `@{e}` listed as options, not adopted (§4.2) | — |
| Literal nested in a literal | R2 silent; INDEX ambiguity 3 assumed the interpolator belongs to the **outer** literal | an interpolation belongs to the **innermost** literal containing it; it is evaluated when that inner literal is evaluated (§3.10) | changed (opposite of the tests' assumption) |
| When interpolated expressions are evaluated | parsed at the literal, evaluated when the literal expression is evaluated | not restated; only the nested rule above | not stated |

### 2.4 Helper functions (§4.1)

| Function | P3294R2 / plan | P4380R1 | Status |
|---|---|---|---|
| `id(Ts const&...) -> token` | `\id` interpolator | library function (§2.1) | renamed/changed |
| `str_lit(Ts const&...) -> token` | none in plan (R2 §6 lists string conversion as future) | concatenates arguments into one string-literal token (§2.2). The prose in §2.2 still says it returns a token sequence; the signature there and in §4.1 says `token` | new |
| `tokenize(Ts const&...) -> token_sequence` | plan 不做 | lexes text built from the arguments; `tokenize(v, "ull")` makes a suffixed literal (§2.3) | new |
| `stringize(token_sequence) -> char const*`, `stringize(token) -> char const*` | plan 不做 | (§2.3, §4.1) | new |
| `token_kind_of(token) -> token_kind` | plan 不做 | enumerators `identifier, keyword, literal, punctuator, annotation, unknown` (§4.1; used §3.4, §3.6, §3.12) | new |
| `identifier_of(token) -> string_view` | — | token must be an identifier (§4.1, §3.4) | new |
| `operator_of(token) -> operators` | — | token must be an operator (§4.1) | new |
| `punctuator_of(token) -> punctuator`, `symbol_of(punctuator) -> string_view`, `enum class punctuator` | — | enumerator list elided in §4.1; §3.12 uses `left_paren`, `left_square`, `left_brace`, the three `right_` ones, `comma`, `colon_colon` | new |

### 2.5 Injection

| Item | P3294R2 / plan | P4380R1 | Status |
|---|---|---|---|
| `queue_injection(e)` | `queue_injection(info)`; takes effect at the end of the current constant evaluation, into the context of the consteval block | `consteval auto queue_injection(token_sequence) -> void;` commented "into the current context" (§4.1) | same name, parameter type changed |
| `namespace_inject(ns, e)` | immediate injection into namespace `ns` | **not in the paper.** Replaced by the overload `consteval auto queue_injection(info target_ns, token_sequence) -> void;` (§4.1); used with `^^std` (§2.2, §2.5, §2.9) and `parent_of(tmpl)` (§2.5) | renamed + changed (queued, no longer described as immediate) |
| When queued tokens are injected | "end of the current constant evaluation" (R2 §4.4); plan: end of the consteval block | **never stated.** The word "immediately" occurs once in the paper, about interpolation (§3.10) | not stated |
| Implicit injection | none | "hooks" (§2 intro): member functions of an annotation's type, called by the compiler: `on_complete(info)` when the class is complete (§2.2; also on an enum, §2.10); `on_template_defined(info)` when a class template is defined, before any specialization (§2.5); `inject_members(info) -> token_sequence` right before the closing `}`, before special members are defined; the returned tokens go into the class (§2.5, §2.6). The first two return `void` and do their work through `queue_injection` | new |
| Where `queue_injection(ts)` puts tokens when called from a hook | — | not stated. In §2.10 a one-argument call inside `on_complete` for an enum produces namespace-scope operators, so by example it is the scope containing the annotated entity | not stated |
| What may be injected | R2 inconsistent (ambiguity 10); plan: class body, namespace scope, function body | by example: several member declarations in one sequence (§2.4, §2.10); access specifiers `public:` inside the tokens (§2.5, §2.7, §2.8, §2.9); member templates, variable templates, friend definitions, constructors (§2.1, §2.4); explicit and partial specializations into `std` (§2.2, §2.5); statements at block scope from a consteval block inside `main` (§2.3); macro declarations (§3.10). No "one declaration at a time" limit is mentioned. No normative list | same scope, shown more widely |
| Return value / handle to the injected entity | none | none (`void`) | same |

### 2.6 Templates, hygiene, diagnostics, token API

| Item | P3294R2 / plan | P4380R1 | Status |
|---|---|---|---|
| Consteval block in a class template | semantics unstated (ambiguity 17); plan M5: at instantiation | §2.1 says the injecting calls are not run until instantiation; the printed AST shows the members in the specialization only | same as plan, now said in passing |
| Names injected later, used by non-dependent code in the template | plan risk list | §2.1 describes exactly this failure (lookup at template definition cannot see names injected at instantiation), works around it by injecting fixed tokens, lists two possible language fixes, and leaves it open ("we simply note this problem") | open issue, acknowledged |
| Template parameters inside injected tokens | R2 `enable_if` relies on `T` (ambiguity 16) | no example relies on an enclosing template parameter by name; types are carried as `\(info)` entity tokens. No rule stated | not stated; idiom changed |
| Class templates as injection targets from outside | — | `on_template_defined` + injected partial specializations (§2.5, §2.9) | new |
| Block-scope injection inside function templates | plan M6 | not shown, not discussed | not stated |
| Hygiene of direct injection | unhygienic (plan), R2 non-normative | no statement for direct injection. For macros see section 3 | not stated |
| `__report_tokens` | implementation aid, plan M1 | **not in the paper.** Printing is `std::constexpr_print_str(stringize(ts))` using P2758R5 (§2.11); errors go through `std::constexpr_error_str` (§3.5, §3.8, §3.12, §3.13) | removed / replaced |
| Where errors in injected tokens are reported | plan M2: a location chain | by example, the diagnostic points at the token inside the literal's source text; for an identifier built with `id(...)` it points at the `id` call (§2.11). The paper also points to Clang's AST printer as a debugging aid (§2.1, §2.11) | shown by example |
| Token traversal and splitting API | plan 不做, because R2 had no design | **designed and used**: range-for over tokens (§3.4), indexing and `subseq` (§3.4, §3.6), classification (table 2.4), a user-written `split_commas` built from those (§3.12) | new |
| Declaration cloning | R2 `make_decl_of`, undefined | `declaration_of` family, see section 4 | new (defined) |

## 3. Macros

### 3.1 What P4380R1 says

**Declaration (§3 intro).** A macro is declared with the keyword `__macro`, which the paper calls "just a placeholder for now". The declaration has the shape of a function or function template but **no return type is written**: `__macro id(int x) { return ^^{ \(x) }; }`, `template <class T> __macro fwd(T&& t) { ... }`. The body returns a token sequence; the invocation is replaced by it. The design is said to be modelled on Swift expression macros.

**Invocation (§3 intro, §3.9).** `name!(args)`. Any of the three bracket kinds may be used: `name!(...)`, `name![...]`, `name!{...}`; with braces, and only with braces, a trailing comma is allowed (§3.9). Operator macros are invoked with no `!` at all (§3.7).

**Two kinds of parameter (§3 intro).**

1. *Typed parameters* (`int x`, `T&& t`, `Args&&... args`): the argument is parsed as an expression at the call site and converted to the parameter type ("conversions happen on the way in"), with ordinary template deduction. **Inside the macro body the parameter is not a value of that type; it is a `std::meta::info` reflecting the argument expression.** Interpolating it yields one token that *is* that expression, so `id!(1 + 2) * 3` is 9 and `decltype(id!(2L))` is `int` (§3 intro). A function parameter pack becomes a pack of `info` (`for (std::meta::info expr : {args...})`, §3.9).
2. *Token parameters* (declared `std::meta::token_sequence`): no parsing at the call site; the raw tokens are passed (§3 intro).

Both kinds can be mixed in one macro: `__macro maybe(bool cond, std::meta::token_sequence decl)` (§3.13).

**Argument splitting.** For several `token_sequence` parameters the compiler splits at commas (§3.6: `define_op!(left_shift, x << y)`). Commas nested in brackets are not split, by example only: `fun!((l, r) => l.y < r.y)` (§3.4) and `using_!(lib::{a, b})` (§3.12) each bind to a single parameter. The paper does not say what happens to a top-level comma when there is one token parameter, or whether argument tokens must have balanced brackets.

**Queries on a typed parameter (§4.1, used in §3.1–§3.8, §3.13).** `type_of(e)` (the `decltype` of the argument as written), `source_text_of(e)`, `source_location_of(e)`, `is_binary_operation(e)`, `operator_of(e)`, `operands_of(e)` (each operand is itself interpolable), `is_constant_expression(e)`, `constant_of(e)` (used in §3.13, mentioned only in a comment in §4.1), `as_lvalue(e)`. `macro_expansion_context()` returns the function, class or namespace that the expansion lands in and is usable only in macro bodies (§3.5, §3.13, §4.1).

**Double evaluation (§3.3).** If the expansion would evaluate the same expression argument more than once (the same expression reflection interpolated twice), the program is rejected with a diagnostic. An argument that is never interpolated is never evaluated (§3.10: `get()` is not called).

**Hygiene.** Typed macros are called "partially hygienic": because arguments enter as expressions and not as tokens, local names introduced by the expansion cannot clash with names in the arguments (§3.2). Token-parameter macros are not; the `λ` macro is called "necessarily unhygienic" (§3.4). No renaming mechanism (`make_unique_names` of R2) exists.

**Positions where a macro may be invoked.**

| Position | Evidence |
|---|---|
| expression | §3 intro, §3.1–§3.5, §3.9. Multi-statement expansions are written as P2806 `do { ... }` expressions returned without a trailing `;` (§3.2, §3.5, §3.9, §3.10) |
| statement | §3.11: `defer!{ ... };` whose expansion is a full declaration statement ending in `;` |
| namespace-scope declaration | §3.6, §3.12. The paper notes this is new and limited: only macro invocations, not arbitrary expressions, may appear at class or namespace scope (§3.6) |
| member declaration | §3.13: `maybe!(B, int sometimes);` inside a class template |
| mem-initializer-list | §3.13: `, init_if_member!(sometimes(y))`; in this position an expansion may only produce a mem-initializer-list |

The paper does not state how the required form of an expansion is checked per position, nor whether the expansion of an expression macro is treated as one unit in the surrounding expression. In the declaration and statement examples the invocation is followed by `;` although the expansion already ends with `;` or `}` (§3.6, §3.11, §3.12).

**Rescanning.** Expansions contain further macro calls (`fwd!(lhs)` inside `check`'s result, §3.2; `fwd!(l)` inside `define_op`'s result, §3.6), so expansions are processed for macro invocations. Not stated as a rule.

**Member and operator macros (§3.7, §3.8, §3.10).** A macro can be a class member. It must have an explicit object parameter (`this Self&& self`, `this Logger& self`) so that there is an object expression to interpolate. Invocation is `log.debug!("...", x, get())` (§3.10). Operators can be macros: `operator[]` (§3.7), `operator or` / `operator and` with real short-circuiting (§3.7), `operator()` on a function object (§3.8); these are invoked with ordinary operator syntax.

**Macros in templates.** No rule is stated. The examples require expansion when types and constants are known: `maybe!(B, int sometimes)` with `B` a template parameter reads the constant value (§3.13); typed `fwd!(l)` inside a member template needs the type of `l` (§3.6).

**Macros produced by injection (§3.10).** A `consteval` block injects `template <class... Args> __macro \(name)(this Logger& self, ...) { ... }` once per enumerator.

**Errors (§3.4, §3.5, §3.8).** A macro reports failure with `std::constexpr_error_str(tag, message)` (P2758) or by throwing.

**Open design point (§3.13).** The authors say the model for constant arguments may be wrong: a `bool cond` parameter is still an expression reflection, needing `extract<bool>(constant_of(cond))`. They sketch an alternative in which only parameters marked `^^` (`^^T&& cond`) are captured by reflection and the others are plain constants.

**Related work (§4.3).** P2826R4 expression aliases are called a strict subset.

### 3.2 Line by line against plan §3.2

| Plan §3.2 | P4380R1 | Verdict |
|---|---|---|
| `__immediately_inject(e)`: parser built-in, evaluates `e` on the spot and replaces the construct with the tokens | Nothing comparable. `immediately_inject`, which R2 §5.2 named, does not appear. A macro invocation is the only construct that is replaced in place | removed from the paper; plan-only |
| `e` must be evaluable at parse time; dependent `e` is an error | no counterpart | plan-only |
| Expansion must be a complete statement / expression / declaration according to position | positions exist (table above) plus mem-initializer-list; completeness rule stated only for mem-initializer-list (§3.13) | compatible, R1 has one more position |
| `name!(a b c)` ≡ `__immediately_inject(name(^^{ a b c }))` | invocation spelling `name!(...)` is the same; also `[...]` and `{...}` (§3.9). No desugaring is given | same spelling, wider |
| `name` is a `consteval` function with `info` parameter and `info` result | `name` is a separate kind of declaration introduced by `__macro`, with no written return type, returning `token_sequence` (§3 intro) | changed: macros are not ordinary functions |
| Parenthesised content is raw tokens, need not be valid; parentheses must balance | true only for `token_sequence` parameters (§3 intro); balance rule not stated | same for token parameters |
| One token-sequence parameter only; splitting left to the macro | several parameters; typed and token parameters mixed; compiler splits at commas (§3.6, §3.13). A macro can still take one sequence and split it itself with the token API (§3.12) | changed: this is the "parameter-type-driven splitting" the plan's §11 lists as undecided |
| In a template the argument is tokens, non-dependent, expanded at the template definition | not stated; typed and constant-reading examples need instantiation-time information (§3.6, §3.13) | differs for typed macros; unstated for token macros |
| `expr.func!(a b c)` ≡ `func(^^{ expr }, ^^{ a b c })` | `expr.func!(...)` exists (§3.10) but `func` is a **member macro** with an explicit object parameter, and the receiver arrives as an expression reflection, not as tokens (§3.7) | same spelling, changed semantics |
| Receiver is the postfix-expression left of the dot; parsed once, tree discarded, tokens re-used | receiver is parsed and bound as an expression and interpolated as that expression (`auto& self = \(self);`, §3.10); no re-parse from tokens | changed |
| `func` found by ordinary unqualified lookup, not by the type of `expr` | macros in §3.10 are declared inside `Logger`; by example they are found as members of the receiver's class. The paper does not describe the lookup | changed (by example) |
| Macro name is a simple identifier only | not stated; all examples use simple identifiers or operators; `->` receiver form not shown | not stated |
| Operator macros: 不做 | §3.7, §3.8 | R1 has them |
| `try_` (needs do-expressions): 不做 | §3.5, and §3.2, §3.9, §3.10 also depend on P2806 do-expressions | R1 relies on them heavily |
| (no counterpart) | typed parameters as expression reflections, the query functions, the double-evaluation check, `macro_expansion_context()` | new in R1 |

## 4. Getting tokens back from existing declarations

**R1 has no function that returns the tokens of a function body, a default argument, a default member initializer or a mem-initializer-list.** I looked for these while reading the whole text; none of plan §3.3's four functions, nor P3420R0-style per-part getters, appear in §2, §3 or the §4.1 listing. The statement in INDEX.md ("no body, default-argument or initializer getter") is confirmed by direct reading.

What R1 has instead is whole-declaration cloning (§2.7–§2.9, §4.1):

| Function (§4.1) | What it does |
|---|---|
| `declaration_of(info fn, clone_naming = {}) -> info` | Returns a reflection describing a clone of a declaration. **The result is an `info`, not tokens.** Interpolated as one token in declarator position: `\(d) { body }` (§2.7, §2.8). Also accepts a class template, to clone its template head (§2.9) |
| `clone_naming` | `name` (a token sequence; empty keeps the original name), `template_parameter_prefix` (default `"T"`, giving `T0, T1, ...`), `parameter_prefix` (default `"p"`, giving `p0, p1, ...`) |
| `is_declaration_spec(info)` | predicate for such reflections (listed only) |
| `make_override(info d) -> info` | clone declared `override`; not for templates |
| `make_noexcept(info d) -> info` | clone declared `noexcept`. Cloning drops `noexcept` by default and the paper calls proper `noexcept` handling an open question (§2.8) |
| `template_parameter_list_for(d, template_list_options = {}) -> token_sequence` | e.g. `class T0, size_t T1, class... T2`; option `defaults` (default true) |
| `template_argument_list_for(d) -> token_sequence` | e.g. `T0, T1, T2...`; refused for a non-terminal pack |
| `argument_list_for(d, argument_list_options = {}) -> token_sequence` | forwarding argument list over the clone's parameter names; option `forward` (default true) |
| `forwarding_call_for(d, token_sequence receiver, argument_list_options = {}) -> token_sequence` | the full call `(receiver).name<T0...>(args...)` with the receiver cast to the member's cv/ref qualifiers |

Stated reasoning (§2.7): a low-level interface that walks individual parameters is judged impossible to get right (new template parameters needing collision-free names, names private to the source class, default arguments that can contain anything, explicit versus deduced template arguments on the forwarding call), so the compiler does the cloning. Default arguments survive cloning: the mock of `increment(int x, int by = 1)` keeps its default (§2.8).

Against plan §3.3:

| Plan §3.3 | P4380R1 |
|---|---|
| `default_argument_of(p)` → tokens | no getter; a default argument is only carried along inside a cloned declaration (§2.8) |
| `default_initializer_of(m)` → tokens | nothing |
| `member_initializers_of(c)` → tokens | nothing |
| `function_body_of(f)` → tokens | nothing; a clone is a declaration without a body, and the user writes the body |
| returns tokens as written, unhygienic | the fragment functions return normalised names (`T0`, `p0`), and the clone is an opaque reflection, so the as-written-tokens question does not arise |
| "only entities of the current TU" rule | not applicable; cloning `std::vector<T>`'s members works (§2.7) |

The plan's M8 exit example (take a function body, wrap it with logging, inject it as another function) cannot be written with R1's API. R1's logging example (§2.7) wraps by forwarding to the original instead of copying its body.

Separately, R1 needs one extension to existing reflection: `members_of` must be usable on a class that is still being defined, observing the members declared so far (§2.4). Friend declarations are not observable (§2.4).

## 5. Class transformation / metaclass-like syntax

**R1 has no `class(metafn) Name { }` syntax and no syntax in the class-key position at all.** What it has is annotation-driven hooks, and §2.6 is titled "Eq as a metaclass" and cites P0707R5 as the promise being fulfilled.

| | Plan §3.4 | P4380R1 (§2.2, §2.5, §2.6, §2.10) |
|---|---|---|
| Syntax | `class(metafn) Name { ... };` | ordinary P3394-style annotation `struct [[=Eq]] P { ... };` |
| What is called | a `consteval` function `info → info` named in the parentheses | member functions of the annotation value's type: `inject_members(info) -> token_sequence`, `on_complete(info) -> void`, `on_template_defined(info) -> void` |
| When | after the class body, on a complete prototype class | `inject_members` just before the closing `}` while the class is incomplete and before special members exist; `on_complete` when complete; `on_template_defined` at template definition (§2.5) |
| Model | replace: the function returns a different complete class and `Name` becomes an alias for it | add: tokens are appended to the same class, or injected elsewhere; the class keeps its identity and name |
| Can it change or remove what the user wrote | yes, by building a new class | not shown; nothing in the paper removes or rewrites an existing member |
| Class templates | not supported in v1 | supported (`template <class T> struct [[=Eq]] Wrap`, §2.6; `wide_result<T>`, §2.5) |
| Enums | no | yes (`enum class [[=std::bitmask_type]]`, §2.10) |
| Arguments to the transformer | none in v1 | the annotation is a value and can carry data (general property of annotations; the paper's annotation types are empty) |

The plan's M9 exit example (P0707 `interface`: turn every member function into a pure virtual one and add a virtual destructor) needs existing members to be changed. R1 shows no way to do that with `inject_members`; with R1's pieces it would have to be written as a separate generated class.

## 6. The 31 R2 ambiguities (numbers from INDEX.md)

"Resolved" means R1 states or clearly shows an answer. "By example" means shown, not stated. "Silent" means R1 says nothing. "Gone" means the construct no longer exists in R1.

| # | Topic | R1 | How |
|---|---|---|---|
| 1 | Equality | partly | `==` exists for sequence/sequence and sequence/token (§2 intro, §4.1). Comparison criterion (spelling or value), and how artificial tokens compare, are silent |
| 2 | Introducer | resolved | `^^{` (§2 intro). Whitespace between `^^` and `{`: only a comment in §4.1 writes `^^ { }`; no rule. Alternative tokens `<%` `%>`: silent |
| 3 | Literal inside a literal | **resolved, against the tests' assumption** | interpolation binds to the innermost literal (§3.10). INDEX assumed the outer one |
| 4 | What `\(e)` accepts and becomes | partly | four-way type dispatch (§2 intro). A bare `\(r)` for an `info` is the entity itself, no splice needed. Other values become a value token that is "not an integer literal". Strings are interpolated as values in examples (`string_view` §2.2, `char const*` §2.3), a `source_location` in §3.2. Accepted types, the resulting type and value category: silent |
| 5 | `\id` arguments and result | partly | now `id(Ts const&...)`, integers or strings; string literals work (§2.1), which was the EDG limitation. Result has token kind `identifier`. Invalid spellings, keywords, reserved names: silent |
| 6 | When interpolated expressions are parsed/evaluated | silent | only the nesting rule of §3.10. Dependent expressions in templates: silent. New lexing fact: `$` is special-cased inside a literal (§4.2) |
| 7 | `+` and `+=` | resolved | member operators of `token_sequence`; `list_builder` is defined (§2 intro, §2.1, §4.1) |
| 8 | `tok2` macro example | gone | example not in R1; "after preprocessing" restated (§2 intro) |
| 9 | "End of the current constant evaluation" | silent | R1 does not say when queued tokens are injected. New call sites exist (annotation hooks) and are equally undefined |
| 10 | What may be injected | by example | access specifiers, several declarations per sequence, block-scope statements, specializations, macros (see table 2.5). No statement, no one-declaration limit mentioned. Whether one injection may leave a construct open: silent |
| 11 | Nested injection | silent | |
| 12 | `namespace_inject` | changed, partly | replaced by `queue_injection(info target_ns, ts)` (§4.1). Called from annotation hooks, i.e. while a class is being completed (§2.2, §2.5). Lookup inside the tokens is from the target namespace by example (unqualified `formatter`, `integral_constant` in a `^^std` injection). Still returns nothing. Aliases, inline/anonymous namespaces: silent |
| 13 | Ordering between the two injection functions | gone / silent | there is no immediate function any more; relative order of the two queueing overloads is silent |
| 14 | Type of a token sequence | resolved | distinct class `token_sequence` over scalar `token` (§2 intro, §4). The "what do `<meta>` queries do on a token sequence" question disappears. Use as a template argument: silent |
| 15 | `__report_tokens` | gone | `stringize` plus P2758 `constexpr_print_str` (§2.11). Output format only by example |
| 16 | Template parameters in injected tokens | silent | no example depends on it; types travel as `\(info)` tokens |
| 17 | Class-template injection in general | by example | consteval-block injectors run at instantiation and the members appear in the specialization (§2.1). The reverse problem (template-definition lookup of names injected later) is named and left open (§2.1) |
| 18 | Getting the injection context | partly | hooks receive the entity as an argument; macros have `macro_expansion_context()` (§3.5, §4.1). Nothing for a plain consteval block |
| 19 | `Tuple` example defects | gone | |
| 20 | `typename` before a splice | gone | R1 never splices an interpolated reflection; the entity token needs no `typename` (§2 intro) |
| 21 | Inconsistent §4.9–§4.11 examples | gone | rewritten; `make_decl_of` became `declaration_of` (§2.7) |
| 22 | Block-scope injection in templates | silent | block-scope injection shown only in non-template `main` (§2.3) |
| 23 | `fwd2` | resolved by redesign | `fwd` as a `__macro`, typed and untyped (§3.1); no `immediately_inject` |
| 24 | Expression versus statement macros | partly | positions listed in section 3.1 above; expression expansions are `do` expressions without `;`. How a position constrains the expansion: stated only for mem-initializer-list (§3.13). The *argument* is a unit (§3 intro); whether the *expansion* is a unit is silent |
| 25 | Macro argument splitting | resolved | driven by parameter types; commas split multiple parameters (§3 intro, §3.6). Nested-bracket and single-parameter cases by example only |
| 26 | Hygiene | partly | typed macros "partially hygienic", token macros unhygienic (§3.2, §3.4). No statement for direct injection |
| 27 | Macro names and lookup | changed, partly | macros are their own declaration kind; templates, member macros, operator macros exist (§3.7, §3.10). Overloading, qualified names, ADL: silent |
| 28 | Macros inside templates | silent, examples point away from the plan | see section 3.1 |
| 29 | Trailing `!` and existing syntax | partly | three bracket kinds (§3.9); operators need no `!` (§3.7). `name !(x)`, `name!=(x)`: silent |
| 30 | Tokens that are not phase-7 tokens | partly | `\(` is justified against UCNs (§2 intro); `$` and `\$` handled in the lexer inside literals (§4.2); `token_kind::unknown` exists (§4.1). Stray `\`, `#`, `##`: silent |
| 31 | Source locations | partly | diagnostics point into the literal's source (§2.11); `source_location_of(e)` for macro arguments (§3.2). `__LINE__`, `source_location::current()`, `__func__` inside injected code: silent |

Count: clearly resolved 5 (2, 7, 14, 23, 25), resolved against the tests' assumption 1 (3), gone 6 (8, 13, 15, 19, 20, 21), partly or by example 13, silent 6 (6, 9, 11, 16, 22, 28).

## 7. Recommendation inputs

Facts only. "Plan" means an implementation of P3294R2 as the plan describes it; the question is what would have to change to target P4380R1.

Context: M1 (literal, `\(e)`, `\id`, `\tokens`, value is a `std::meta::info` reflection kind) is being implemented now. The items marked **[M1]** touch what M1 is building.

### 7.1 Spelling only

- **[M1]** `\id(a, b)` → `\(id(a, b))`. The concatenation rule is the same; R1 additionally accepts string literals and any mix of strings and integers (§2.1).
- **[M1]** `\tokens(e)` → `\(e)` (§2 intro).
- **[M1]** `[:\(r):]` → `\(r)` at the use sites. (The implementation side of this is data model, see 7.2.)
- **[M1]** Optional second interpolator spelling `${e}` / `$e` / `\$e` (§4.2). R1 leaves the final choice open; both exist in the prototype.
- `namespace_inject(ns, ts)` → `queue_injection(ns, ts)` (§4.1). The spelling is trivial; the timing change is in 7.2.
- **[M1]** `__report_tokens(e)` → `std::constexpr_print_str(stringize(e))` (§2.11). Needs `stringize` and a P2758 implementation; whether the GCC baseline has P2758 was not checked here.
- Literal introducer `^^{`, brace-balance rule, phase-7 rule, "no parsing until injection": no change.
- `name!(...)` for a single token-sequence macro and `expr.func!(...)` keep their call-site spelling.

### 7.2 Data model

- **[M1] Type of the literal.** `std::meta::info` → class `std::meta::token_sequence` whose elements are a new scalar type `std::meta::token` (§4, §4.1). `constexpr std::meta::info t = ^^{ ... };` from plan §3.1 is not valid R1 code. Function signatures throughout change from `info` to `token_sequence`.
- **[M1] A single token as a first-class value.** `id` and `str_lit` return `token`; `ts[i]` yields `token const&`; `begin()`/`data()` yield `token const*`. The constant evaluator therefore has to present a sequence as contiguous `token` objects that pointers can address (§4.1, §3.12).
- **[M1] Members on the sequence type**: constructors (default, `initializer_list<token>`, from a range), `size`, `empty`, `[]`, `front`, `back`, `subseq`, `+`, `+=`, `==` with both a sequence and a token (§4.1). The plan's M1 has concatenation and equality as built-in operations on `info`.
- **[M1] `<meta>` dependency of the literal**: the literal's type is a library class, so the literal is only usable after `<meta>` is included (§2 intro).
- **[M1] Interpolation is dispatched on the type of the expression**, including implicit conversions to `token_sequence` and to `info` (§2 intro). The plan dispatches on the interpolator keyword.
- **[M1] An interpolated `info` is an entity token**, usable directly as a type-name, template-name, member name after `.`, nested-name-specifier head, expression, or (for a cloned declaration) a declarator (§2 intro and the uses listed in table 2.3). In the plan it is a pseudo-literal of type `info` that must be spliced. The parser has to accept this token kind in each of those grammar positions.
- **[M1] Interpolated `operators` / `punctuator` / `token` values** become the corresponding token (§2 intro).
- **[M1] Pack expansion inside an interpolation**, `\(e...)` and `\(e...; sep)` (§2 intro).
- **[M1] Nested literals**: an interpolation belongs to the innermost literal (§3.10). The current tests (`m1/interp-nested-literal.C`) encode the opposite.
- **Namespace injection is queued**, not immediate (§4.1). Plan M6 and ambiguities 12–13 assume immediacy; `m6/namespace-inject-immediate.C` and the R2 paper example depend on it.
- **Macros are not `consteval` functions.** They are a distinct declaration form (`__macro`, placeholder) without a return type; typed parameters hold expression reflections (§3 intro). The plan's desugaring `name!(x)` → `__immediately_inject(name(^^{x}))` has no R1 equivalent.
- **Receiver of `expr.func!()`** is an expression bound to an explicit object parameter of a member macro, not a token range passed to a free function (§3.7, §3.10).

### 7.3 New machinery (not in the plan at all, or on its 不做 list)

- Token classification and traversal: `token_kind`, `token_kind_of`, `identifier_of(token)`, `operator_of(token)`, `punctuator`, `punctuator_of`, `symbol_of` (§4.1). Plan: 不做.
- `tokenize`, `stringize`, `str_lit` (§2.2, §2.3, §4.1). Plan: 不做 (string conversions).
- `std::meta::list_builder` as a library class (§2.1, §4.1).
- Annotation hooks: the compiler calls `on_complete`, `on_template_defined`, `inject_members` on annotation values at three defined points of class/enum/template definition (§2.2, §2.5, §2.10).
- `members_of` on a class that is still being defined (§2.4).
- Declaration cloning: `declaration_of`, `clone_naming`, `is_declaration_spec`, `make_override`, `make_noexcept`, the four fragment functions, and a declaration reflection that can be interpolated in declarator position (§2.7–§2.9, §4.1).
- Typed macros: binding call-site expressions to parameters with conversion and template deduction, exposing them as expression reflections, and the queries `type_of`, `source_text_of`, `source_location_of`, `is_binary_operation`, `operator_of`, `operands_of`, `is_constant_expression`, `constant_of`, `as_lvalue` (§3, §4.1).
- The double-evaluation diagnostic (§3.3) and the guarantee that an uninterpolated argument is not evaluated (§3.10).
- `macro_expansion_context()` (§3.5, §3.13).
- Macro invocation with `[]` and `{}`, trailing comma in the brace form (§3.9).
- Compiler-side splitting of several `token_sequence` arguments at commas, and mixed typed/token parameter lists (§3.6, §3.13).
- Member macros with explicit object parameter; operator macros invoked without `!` (§3.7, §3.8). Plan: operator macros 不做.
- Macro invocation in member-declaration and mem-initializer-list positions (§3.13).
- Macro declarations appearing inside injected tokens (§3.10).
- Dependencies on other proposals used throughout the macro examples: P2806 `do` expressions (§3.2, §3.4, §3.5, §3.9, §3.10) and P2758 `constexpr_print_str` / `constexpr_error_str` (§2.11, §3.5, §3.8, §3.12, §3.13). The plan lists the do-expression-based `try_` under 不做.

### 7.4 Plan features with no counterpart in P4380R1

These would remain project extensions under either target.

- `__immediately_inject(e)` (plan §3.2, M3).
- The four token-reflection getters (plan §3.3, M8). R1's direction is the opposite one: opaque clones instead of as-written tokens (section 4).
- `class(metafn) Name { }` (plan §3.4, M9). R1's nearest facility is additive and annotation-based (section 5).
- `\id` and `\tokens` as distinct interpolators, `__report_tokens`, `namespace_inject` with immediate effect.

### 7.5 Things R1 leaves as undefined as R2 did

Relevant because switching targets does not remove these decisions: when queued injections take effect (ambiguity 9), nested injection order (11), enclosing template parameters in injected tokens (16), block-scope injection in function templates (22), macro expansion time in templates (28), token equality criterion (1), validity of `id` results (5). R1 itself flags three open issues: forward-declaring names that a later injection will introduce (§2.1), `noexcept` on cloned declarations (§2.8), and how constant macro arguments should be passed (§3.13). The macro keyword and the interpolator spelling are both explicitly provisional (§3 intro, §4, §4.2).

## 8. Sections not read verbatim

- P4380R1: none. All of §1–§5, the revision history and the header were read from the converted text.
- P4380R0: only the header, §1, the start of §2, and §4 were read; its example sections were not.
- External material linked from R1 (Compiler Explorer demos, a blog post, the cited papers P2806R5, P2758R5, P0707R5, P4148R2, P4313R1, P2826R4) was not opened. Statements here about those papers are limited to what R1 says about them.
