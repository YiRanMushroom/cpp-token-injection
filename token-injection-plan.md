# GCC Token Injection experimental project description

> Translated from the Chinese original `token-injection-plan.zh.md` (frozen as of 2026-12-03).

Status: M0 done, M1 in progress
Date: 2026-11-30

> **Superseded macro declaration syntax (2026-12-04)**: every `[[=std::meta::macro_expr(^^impl)]] decltype(auto) f(...) = default;` in this document is obsolete. Expression macros are declared `consteval name!(params) = impl;` (milestones-r1 Part 27; a first parameter with `this` makes a receiver macro) and operator macros `consteval operator or(Bool, Bool) = or_impl;` (no `!`; milestones-r1 Part 40, 2026-12-04). The annotation form is removed. `recon/milestones-r1.md` is authoritative where it differs from this plan.

> **Change of target (2026-11-30)**: the specification target changed from P3294R2 to P4380R1 "Token Sequence Injection".

## 1. What this project is

Implement P4380R1 "Token Sequence Injection" on a fork of GCC trunk: direct injection of token sequences (literals, the `token` / `token_sequence` types, interpolation, library API, `queue_injection`, annotation hooks, declaration cloning) and token sequence macros (raw token macros `name!(...)`, `expr.name!(...)`, and `macro_expr` expression macros; the macro design deviates from the paper, see section 3.2), and on top of that keep two extensions of this project: token reflection and the `class(metafn)` class transformation.

This is a highly experimental project. Priorities from high to low:

1. Start as soon as possible and see features running as soon as possible.
2. Verify whether the design is feasible, and accumulate a record of "where the paper is unclear".
3. Rigor of the implementation. Lack of rigor, even a few memory problems, are acceptable early on; record them, and later a subagent fixes them specifically.

Merging into GCC upstream is not a goal.

## 2. Specification sources and current state

- Paper: P3294R2, 2024-10-15, authors Andrei Alexandrescu, Barry Revzin, Daveed Vandevoorde.
  https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3294r2.html
- WG21 tracker: https://github.com/cplusplus/papers/issues/1946
  Targeting C++29, stuck in SG7, marked needs-revision in May 2026. No new revision on the tracker after R2.
- The introducer in the paper's original text is `^{`. After P2996 changed the reflection operator to `^^`, this project uniformly uses `^^{`.
- Reference implementations: EDG (available on Compiler Explorer; the interpolator spelling differs from the paper); bloomberg/clang-p2996 PR #359 (third party, not merged, Apache 2.0 with LLVM exception; only the ideas may be compared, code may not be copied).

- Successor paper: P4380R1 "Token Sequence Injection", 2026-10-22, the same authors, audience EWG, describing itself as a follow-up to P3294R2.
  https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2026/p4380r1.html
  The paper says all examples have been implemented in Clang; the "barry prototypes" compiler on Compiler Explorer is available and can serve as a behavioral reference.
- Adjacent but unrelated: P4395R0 "Reflecting Function Bodies" (2026-10-23, Bloomberg, SG7) takes the semantic route, with `body_of` returning reflections of statements rather than tokens; it does not affect this project.

The specification will still change. This project takes P4380R1 as its fixed target; P3294R2 serves only as motivation and background reference.

### 2.1 Changes in P4380R1 relative to the old plan

The following comes from directly reading P4380R1's introduction, the start of §2, §2.2, §2.5, §2.6, the start of §3 and §4.

| Item | Old plan (per R2) | P4380R1 |
|---|---|---|
| Literal | `^^{ ... }` | Same |
| Type | `std::meta::info` | Class `std::meta::token_sequence`, a random-access range of the scalar type `std::meta::token` |
| Interpolation | `\(e)`, `\id(...)`, `\tokens(e)` | Only `\(e)`, dispatched on the type of `e`; another spelling `${e}`, and `$e` when `e` is a single identifier. The paper does not settle between the two spellings |
| Dispatch of `\(e)` | None | Token sequence: expanded in place. Other `info`: one artificial token meaning the entity the reflection refers to. `token` / `operators` / `punctuator`: the corresponding token. Others: one token meaning that value |
| Pack | None | `\(e...)` expands separated by commas, `\(e...; sep)` specifies the separator |
| Identifiers and strings | `\id(...)` | `std::meta::id(...)`, `std::meta::str_lit(...)` return tokens; `tokenize(...)` lexes text into a sequence; `stringize` the reverse |
| Concatenation | Only via `\tokens` | `+`, `+=`, `list_builder` |
| Traversal | Not done | Subscript, `subseq`, `size`, `token_kind_of`, `identifier_of`, `operator_of`, `punctuator_of` |
| Injection | `queue_injection(e)`, `namespace_inject(ns, e)` | `queue_injection(ts)`, `queue_injection(ns, ts)` |
| Implicit injection | None | Hooks on annotation objects: `on_complete(r)`, `on_template_defined(r)`, `inject_members(r)`, written `struct [[=Eq]] P { ... };` |
| Macro declaration | Ordinary consteval function | `__macro name(params) { ... }`; the keyword is a placeholder of the paper |
| Macro call | `name!(...)` | `name!(...)`, also `name![...]`, `name!{...}`; operator macros do not write `!` at the call site |
| Macro parameters | A single token sequence | Typed parameters (the argument is parsed as an expression; inside the macro it is the reflection of that expression, with expression identity preserved) or `token_sequence` parameters (taking tokens as is); several parameters possible |
| With receiver | `expr.func!(...)` | Member macros, explicit object parameter `__macro operator[](this Self&& self, size_t idx)` |
| Expression queries | None | `type_of`, `source_text_of`, `operands_of`, `macro_expansion_context`, etc. |
| Declaration cloning | None | `declaration_of(fn, clone_naming)`, `argument_list_for`, `forwarding_call_for`, etc. |

Where this project's own extensions stand under the new target:

- `__immediately_inject`: not kept as syntax. The same mechanism is used to implement macros and is opened to users as the library function `std::meta::immediate_injection(ts)` (section 3.1).
- `expr.func!(...)`: kept. The receiver's tokens are passed as `receiver` to the macro found by ordinary name lookup (section 3.2).
- The four `*_of` functions of section 3.3: the paper has no counterpart; kept as extensions of this project.
- `class(metafn) Name { }` of section 3.4: kept, coexisting with the paper's annotation hooks. The two have different models: a hook appends members to the class body the user wrote, while `class(metafn)` has a function regenerate the whole class body.

Places where this project deliberately differs from P4380R1 (settled by the user 2026-11-30; details and the summary table are in section 3.2):

- The paper's whole macro design is not done: `__macro` declarations, typed parameters, macro templates, member macros with explicit object parameters, operator macros, query functions on expressions. The user's reason: a macro should get exactly what the compiler sees in the source, that is, tokens.
- A macro is an ordinary consteval function with a fixed signature: `(std::meta::token_sequence receiver, std::meta::token_sequence args) -> std::meta::token_sequence`.
- `name!(...)`: `receiver` is empty, `args` is all tokens inside the brackets. The compiler does not split arguments.
- `expr.name!(...)`, `expr->name!(...)`: `receiver` is the tokens on the left. The macro is looked up by ordinary name lookup, not looking at the type of the receiver.
- This project additionally adds `std::meta::immediate_injection(ts)`: parses the tokens immediately at the location that triggered the evaluation, taking effect before the call returns. The paper has only the queued `queue_injection`.
- When selection by type is needed, use expression macros: put `[[=std::meta::macro_expr(^^impl)]]` on an ordinary function declaration, write the return type as `decltype(auto)`, let the ordinary function call rules select the declaration, then evaluate `impl(receiver, args)`.

## 3. Syntax

In this section, § numbers refer to sections of P4380R1, and "section N" refers to this document.

Switches:

| Switch | Content | Depends on |
|---|---|---|
| `-ftoken-injection` | The direct-injection part of the paper (3.1) | `-freflection` |
| `-fproc-macro` | Macros: raw token macros `name!(...)`, `expr.name!(...)`, and `macro_expr` expression macros (3.2) | `-ftoken-injection` |
| `-ftoken-reflections` | Extension of this project: token reflection (3.3) | `-ftoken-injection` |
| `-fmetaclass` | Extension of this project: `class(metafn) Name { }` (3.4) | `-freflection` |

P4380R1 is an examples paper with no normative wording. Each rule is followed by its basis:

| Mark | Meaning |
|---|---|
| Explicit | Stated in the paper's text |
| API | Appears only in the API list of §4.1 (signature plus comment) |
| Example | Not written as a rule in the paper; can only be inferred from examples |
| Unspecified | The paper does not say. Followed by this project's default |
| Deviation | A design in which this project deliberately differs from the paper |

[translation note: the marks are 明文, API, 示例, 未说明, 偏离 in the Chinese original]

Defaults marked "Unspecified" are all to be checked against the "barry prototypes" compiler, and the results recorded in `IMPLEMENTATION_NOTES.md`.

### 3.1 Direct injection (switch `-ftoken-injection`, depends on `-freflection`)

**Literals**

```cpp
#include <meta>
constexpr std::meta::token_sequence t = ^^{ int x = 1; };
```

| Rule | Basis |
|---|---|
| The introducer is `^^{ ... }`, the type is `std::meta::token_sequence` | Explicit §2 |
| `<meta>` must be included before a literal can be written | Explicit §2 |
| Only braces must be balanced; parentheses and square brackets need not be | Explicit §2 |
| The content is only lexed. When written it is not parsed or checked; parsing and semantic analysis all happen at the injection point | Explicit §2 |
| Tokens are taken after preprocessing; `##` pasting cannot be used | Explicit §2 |
| The empty sequence is written `^^{ }` or `token_sequence()` | API |
| Whether adjacent string literals are concatenated at capture | Unspecified. Default: not concatenated at capture, each is one token; concatenated by the ordinary rules when parsed after injection |
| Whether direct injection is hygienic | Unspecified. Default: not hygienic; names are looked up at the injection point |
| Tokens produced by `#pragma` appearing in a sequence | Unspecified. Default: an error |

**Types**

| Rule | Basis |
|---|---|
| `std::meta::token` is a new scalar type | Explicit §2, §4 |
| `std::meta::token_sequence` is a class type, a random-access range of `token`, subscriptable | Explicit §2, §4 |
| Value semantics; each copy is independent. Storage is held by the compiler; copying, `subseq`, subscripting and concatenation are all cheap | Explicit §2 |
| `data()`, `begin()`, `end()` return `token const*`, i.e., contiguous storage as seen from constant evaluation | API; §3.12 uses `lb[-1]`, `item.end() - 1` |
| Two sequences can be compared with `==`, and a sequence can also be compared with a single token: `poem[0] == ^^{ if }` | Explicit §2, API |
| When two tokens are equal | Unspecified. Default: same kind and same content (identifiers compare names, literals compare values, artificial tokens compare the referenced entity or value), not comparing location and whitespace. Consequence: `0x10` equals `16`, because GCC's number tokens do not keep their spelling |
| A token sequence as a template argument | Unspecified. Default: not supported, reports sorry |

**Interpolation**

There is only one interpolator, `\(e)`; the parentheses are required (otherwise `\u` might start a UCN). The meaning is determined by the type of `e`, in order (Explicit §2):

| Order | Type of `e` | Result |
|---|---|---|
| 1 | Is or is convertible to `token_sequence` | The tokens of `e` are inserted in place. `list_builder` takes this path through conversion (Example §2.1) |
| 2 | Otherwise, is or is convertible to `info` | One artificial token meaning the entity the reflection refers to. `\(^^int)` is the type `int`, not the keyword `int`; `\(^^std::vector<int>)` is one token, not six |
| 3 | Otherwise, is `token`, `std::meta::operators` or `std::meta::punctuator` | That corresponding token |
| 4 | Others | One token meaning the value of `e`. It is not a literal token |

| Rule | Basis |
|---|---|
| The entity token of item 2 can appear directly in these positions: type (`\(r) (*f)(...)`), member name after `.` (`__lhs.\(s)`), template name (`\(tmpl)<Ts...>`), the start of a nested-name qualifier (`\(CT)::should_continue`), expression, the declarator position of a cloned declaration (`\(d) { ... }`). The paper never writes `[:\(r):]` | Example §2.1, §2.5, §2.6, §2.7, §3.5 |
| Pack: `\(e...)` interpolates one by one, separated by commas; `\(e...; sep)` separates by `sep`, where `sep` is any interpolatable value | Explicit §2; Example §3.9 |
| When literals are nested, an interpolation belongs to the innermost literal containing it and is evaluated when that inner literal is evaluated | Explicit §3.10 |
| When the interpolation expression is parsed and when it is evaluated in the non-nested case | Unspecified. Default: parsed at the literal, evaluated when the literal expression is evaluated |
| Which types item 4 accepts | Unspecified. The examples have integers, `string_view` (§2.2), `char const*` (§2.3), `source_location` (§3.2). Default: support integers, `bool`, `string_view`, `char const*` first; add other types when they are used |
| Equivalent spelling `${e}`, where `e` is any expression | Explicit §4.2 |
| `$e` is usable only when `e` is a single identifier expression | Explicit §4.2 |
| `\$e` denotes an ordinary identifier beginning with `$`, not an interpolation | Explicit §4.2 |
| The paper implements both spellings and does not settle between them | Explicit §4, §4.2. This project does both; the `$` group comes at the end of M2 |

**Library API** (grouped as in §4.1; all are `consteval`, in `std::meta` in `<meta>`)

Token sequence:

| Name | Content | Basis |
|---|---|---|
| `token` | An unspecified scalar type | API |
| `token_sequence` construction | Default construction; `initializer_list<token>`; `explicit` construction from a range of `token` | API |
| Access | `data`, `begin`, `end`, `size`, `empty`, `operator[]`, `front`, `back` | API |
| Slicing | `subseq(pos, n = npos)` | Explicit §2, API |
| Concatenation | `+`, `+=`, the right operand being a sequence or a single token; also `token + token_sequence`. Concatenation does not paste tokens | Explicit §2, API |
| Equality | `==`, for sequences and for single tokens | Explicit §2, API |
| `id(args...) -> token` | Concatenates any number of integers or strings into one identifier token; `id("p", 0)` is `p0` | Explicit §2.1 |
| `str_lit(args...) -> token` | Concatenates the arguments into one string literal token. The text of §2.2 says it returns a sequence, the signature says `token`; the signature prevails | Explicit §2.2, API |
| `tokenize(args...) -> token_sequence` | Concatenates the arguments into text and then lexes it; `tokenize(v, "ull")` gives a literal with a suffix | Explicit §2.3 |
| `stringize(ts) -> char const*`, `stringize(tok)` | The reverse conversion | Explicit §2.3 |
| `list_builder` | Given a separator sequence at construction; `+=` a sequence or token, empty pieces skipped; convertible to `token_sequence` | Explicit §2.1 |

| Rule | Basis |
|---|---|
| The result of `id` is not a valid identifier, or has the same spelling as a keyword | Unspecified. Default: an error |

Token classification:

| Name | Content | Basis |
|---|---|---|
| `token_kind` | `identifier`, `keyword`, `literal`, `punctuator`, `annotation`, `unknown` | API |
| `token_kind_of(tok)` | | API; Example §3.4, §3.6, §3.12 |
| `identifier_of(tok) -> string_view` | The token must be an identifier | API |
| `operator_of(tok) -> operators` | The token must be an operator | API |
| `punctuator`, `punctuator_of(tok)`, `symbol_of(p) -> string_view` | The enumerators are omitted in §4.1. §3.12 uses `left_paren`, `left_square`, `left_brace`, the three `right_` ones, `comma`, `colon_colon` | API, Example |

Debug printing: `std::constexpr_print_str(stringize(ts))`, from P2758 (Example §2.11). In the M1 phase the type model has not landed yet, so the internal built-in `__report_tokens(ts)` is used instead; it is not part of the paper.

**Injection**

| Name | Content | Basis |
|---|---|---|
| `queue_injection(ts) -> void` | Injects into "the current context" | API |
| `queue_injection(ns, ts) -> void` | Injects into the namespace designated by `ns`. The examples use `^^std` and `parent_of(tmpl)` | API; Example §2.2, §2.5 |

| Rule | Basis |
|---|---|
| When queued tokens are injected | Unspecified. Default: immediately after the outermost constant evaluation that issued the call (a consteval block or hook call) ends, in queue order; if the evaluation result is not constant, the queue is discarded. Two overloads take effect at the same moment |
| Calling outside consteval blocks and hooks | Unspecified. Default: an error |
| There is no return value; the reflection of the injected entity cannot be obtained | API |
| One sequence can contain several member declarations, and can contain access specifiers like `public:` | Example §2.4, §2.5, §2.7, §2.10 |
| Member templates, variable templates, friend definitions and constructors can be injected; explicit specializations (also called full specializations) and partial specializations can be injected into `std`; a consteval block in `main` can inject statements; macro declarations can be injected | Example §2.1, §2.2, §2.3, §2.4, §2.5, §3.10 |
| Whether one injection can leave an unclosed construct | Unspecified. Default: no; each injection must be a complete sequence of declarations or statements |
| Whether an injected access specifier remains in effect after the injection ends | Unspecified. Default: it remains in effect, consistent with writing the tokens as is at that place |
| A consteval block in a class template runs only at instantiation, and the injected members appear only in the specialization | Explicit §2.1 (mentioned in passing) |
| Non-dependent code at the template definition cannot see names injected later | Explicit §2.1; the paper records it as an unsolved problem. This project does not handle it; following the paper, the related code is also written as injected tokens |
| Using enclosing template parameters by name in injected tokens | Unspecified; the examples all bring in types with `\(info)`. Default: visibility not guaranteed |
| Block scope injection inside function templates | Unspecified; no example. Default: reports sorry; evaluated in M6 |
| Diagnostics point to that token in the source text of the literal; identifiers made by `id(...)` point to the `id` call site | Example §2.11 |

This project additionally adds a diagnostic note "in token sequence injected here", pointing to the location that issued the injection.

**Immediate injection (extension of this project, Deviation)**

`std::meta::immediate_injection(ts) -> void`, named by the user 2026-11-30. The paper has no such function. Switch `-ftoken-injection`, implemented in M4, the same mechanism as macro expansion.

| | `queue_injection(ts)` | `immediate_injection(ts)` |
|---|---|---|
| When the tokens are parsed | After the evaluation that issued the call ends | Parsed immediately at the call, at the place that triggered this evaluation |
| Later code in the same evaluation | Does not see the injected declarations | Sees them. Takes effect before the call returns; this point is a default chosen from the name, awaiting the user's confirmation |

Usable in the same positions as `queue_injection(ts)`.

```cpp
namespace config {
    consteval {
        std::meta::immediate_injection(^^{ int answer = 42; });
        // By this point config::answer is already declared, and members_of(^^config, ...) contains it.
        // With queue_injection instead, it would exist only after this consteval block finishes evaluating.
    }
}
```

An example of member injection (written by this project, using P4380R1's spelling):

```cpp
consteval auto make_getter(std::string_view name, std::meta::info type)
    -> std::meta::token_sequence {
    return ^^{
        auto \(std::meta::id("get_", name))() const -> \(type) const& {
            return \(std::meta::id("m_", name));
        }
    };
}

struct S {
    int m_x;
    consteval { queue_injection(make_getter("x", ^^int)); }
};
// S now has int const& get_x() const;
```

**Annotation hooks**

A hook is a member function on the type of the annotation value, called by the compiler (Explicit §2, §2.5):

| hook | When called | Effect |
|---|---|---|
| `on_complete(info r) -> void` | When the class represented by `r` becomes complete. Also used for enums (Example §2.10) | Does things outside the class: injects into some namespace with `queue_injection`, or performs checks |
| `on_template_defined(info r) -> void` | When the class template represented by `r` is defined, before any specialization | Same as above |
| `inject_members(info r) -> token_sequence` | Immediately before the class's `}`, before the special members are defined | The returned tokens are injected into this class |

| Rule | Basis |
|---|---|
| Written as an ordinary annotation: `struct [[=Eq]] P { ... };`; can also be used on class templates and enums | Example §2.6, §2.10 |
| A hook can be a `const` member function or a static member function | Example §2.6, §2.10 |
| Where a single-argument `queue_injection(ts)` in a hook injects | Unspecified. In §2.10 the enum's `on_complete` produces operators at namespace scope. Default: the scope in which the annotated entity lies |
| The calling order of several annotations with hooks on the same entity | Unspecified. Default: the order in which the annotations are written |

A simplified version of `Eq` (§2.6 with the branch "defined as deleted when some member is not comparable" and `operator!=` removed):

```cpp
struct Eq_t {
    consteval auto inject_members(std::meta::info r) const -> std::meta::token_sequence {
        std::meta::token_sequence cmp = ^^{ true };
        for (std::meta::info s : subobjects_of(r, std::meta::access_context::unchecked()))
            cmp += ^^{ and (__lhs.\(s) == __rhs.\(s)) };
        return ^^{
            friend constexpr bool operator==(\(r) const& __lhs, \(r) const& __rhs) {
                return \(cmp);
            }
        };
    }
};
inline constexpr Eq_t Eq{};

struct [[=Eq]] P { int x; int y; };
static_assert(P{1, 2} == P{1, 2});
```

**Declaration cloning**

The paper's reasoning (Explicit §2.7): a low-level interface that iterates over parameters one by one cannot get it right (name clashes of new template parameters, private names of the source class, default arguments, which template arguments must be given explicitly in the forwarding call), so the compiler clones as a whole.

| Name | Content | Basis |
|---|---|---|
| `declaration_of(info fn, clone_naming = {}) -> info` | Returns a reflection describing the cloned declaration. The result is an `info`, not tokens. Interpolated in declarator position: `\(d) { function body }`. Also accepts class templates, cloning their template head (§2.9) | Explicit §2.7, API |
| `clone_naming` | `name` (a token sequence; empty means keeping the original name), `template_parameter_prefix` (default `"T"`, giving `T0, T1, ...`), `parameter_prefix` (default `"p"`, giving `p0, p1, ...`) | Explicit §2.7 |
| `is_declaration_spec(info)` | Tells whether it is such a reflection | API |
| `make_override(d)`, `make_noexcept(d)` | Give a clone with `override` / `noexcept` added. Clones drop `noexcept` by default; the paper lists correct handling of `noexcept` as an unsolved problem | Explicit §2.8 |
| `template_parameter_list_for(d, opts)` | A token sequence, such as `class T0, size_t T1, class... T2` | API |
| `template_argument_list_for(d)` | Such as `T0, T1, T2...`; a non-trailing pack is rejected | API |
| `argument_list_for(d, opts)` | The forwarding argument list for the cloned parameter names; with `{.forward = false}` only the names are listed | API |
| `forwarding_call_for(d, receiver, opts)` | The complete call `(receiver).name<T0...>(args...)`, with `receiver` converted according to the member's cv/ref qualifiers | Explicit §2.7, API |

| Rule | Basis |
|---|---|
| Clones keep default arguments | Example §2.8 |
| The cloned object can come from another translation unit or the standard library; members of `std::vector<T>` can be cloned | Example §2.7 |

Usage (the core lines of §2.7, `m` being the reflection of a member function of `std::vector<T>`):

```cpp
auto d = std::meta::declaration_of(m);
auto call = std::meta::forwarding_call_for(d, ^^{ impl });
queue_injection(^^{
public:
    \(d) {
        ::log_call(\(std::meta::str_lit(identifier_of(m))));
        return \(call);
    }
});
```

There is one more requirement on existing reflection: `members_of` must be able to act on a class being defined and see the members already declared (Explicit §2.4). Friend declarations are not seen.

### 3.2 Macros (switch `-fproc-macro`, depends on `-ftoken-injection`)

> **Superseded macro declaration syntax (2026-12-04)**: every `[[=std::meta::macro_expr(^^impl)]] decltype(auto) f(...) = default;` in this document is obsolete. Expression macros are declared `consteval name!(params) = impl;` (milestones-r1 Part 27; a first parameter with `this` makes a receiver macro) and operator macros `consteval operator or(Bool, Bool) = or_impl;` (no `!`; milestones-r1 Part 40, 2026-12-04). The annotation form is removed. `recon/milestones-r1.md` is authoritative where it differs from this plan.

This project's macros deviate from the paper, settled by the user 2026-11-30. First the paper's form is listed (not done by this project), then this project's form, and at the end a summary table of the differences.

#### The paper's form

```cpp
__macro id(int x) {
    return ^^{ \(x) };
}

static_assert(id!(1 + 2) * 3 == 9);
static_assert(std::same_as<decltype(id!(2L)), int>);
```

| Rule | Basis |
|---|---|
| Keyword `__macro`, which the paper says is only a placeholder. The declaration has the same shape as a function or function template, without a return type | Explicit §3; Example |
| The macro body returns a token sequence, which replaces the macro call | Explicit §3 |
| Typed parameters (`int x`, `T&& t`, `Args&&... args`): the argument is parsed as an expression at the call site and converted to the parameter type. Inside the macro body the parameter is not a value of that type but a `std::meta::info` reflecting the argument expression | Explicit §3 |
| `std::meta::token_sequence` parameters: not parsed at the call site; tokens are taken as is | Explicit §3 |
| The two kinds of parameters can be mixed: `__macro maybe(bool cond, std::meta::token_sequence decl)` | Example §3.13 |
| Calls are written `name!(...)`, `name![...]`, `name!{...}`. Only the brace form allows one extra trailing comma | Explicit §3.9 |
| Several `token_sequence` parameters are split at commas: `define_op!(left_shift, x << y)` | Explicit §3.6 |
| Commas inside brackets do not split | Example §3.4, §3.12 |
| Interpolating a typed parameter gives that argument expression, not its tokens: `id!(1 + 2) * 3` is 9. The conversion is done on entering the macro: `decltype(id!(2L))` is `int` | Explicit §3 |
| An error when the expansion would evaluate the same argument expression more than once | Explicit §3.3 |
| Typed macros are "partially hygienic": local names introduced by the expansion do not clash with names in the arguments. Macros with `token_sequence` parameters are not hygienic | Explicit §3.2, §3.4 |
| The expansion result can contain further macro calls | Example §3.2, §3.6 |
| Member macros must have an explicit object parameter (`__macro debug(this Logger& self, ...)`), called as `log.debug!(...)` | Explicit §3.7; Example §3.10 |
| Operators can be macros (`operator[]`, `operator or` / `operator and`, `operator()`); the call site does not write `!`, and `or` / `and` have real short-circuiting | Explicit §3.7; Example §3.8 |
| Macro declarations can appear in injected tokens | Example §3.10 |
| Macros report failure with `std::constexpr_error_str(tag, message)` (P2758) or by throwing an exception | Example §3.4, §3.5, §3.8, §3.12 |
| Lookup of macros, overloading, qualified names, ADL, how to choose between macros and ordinary functions, when to expand in templates | Unspecified |

Positions where macro calls can appear in the paper:

| Position | Example | Basis |
|---|---|---|
| Expression | `id!(1 + 2) * 3`, `check!(f() == g())` | Explicit §3 |
| Statement | `defer!{ ... };`, the expansion being a declaration statement ending with `;` | Explicit §3.11 |
| Declaration at namespace scope | `define_op!(negate, -x);`, `using_!(lib::{a, b});`. The paper points out that only macro calls are allowed here, not arbitrary expressions | Explicit §3.6 |
| Member declaration | `maybe!(B, int sometimes);` | Example §3.13 |
| mem-initializer-list | `, init_if_member!(sometimes(y))`; an expansion in this position can only produce a mem-initializer-list | Explicit §3.13 |

The paper's query functions (§4.1), whose parameters are the expression reflections obtained from typed parameters: `type_of`, `source_text_of`, `source_location_of`, `is_binary_operation`, `operator_of`, `operands_of`, `is_constant_expression`, `as_lvalue`; also `macro_expansion_context()`, usable only inside a macro body, which returns the function, class or namespace the expansion lands in.

#### This project's form

There is no `__macro` declaration. Two kinds of macros coexist; both are ordinary consteval functions with the same signature:

```cpp
consteval auto name(std::meta::token_sequence receiver, std::meta::token_sequence args)
    -> std::meta::token_sequence;
```

| | Raw token macros (M4, M7) | Expression macros (M8) |
|---|---|---|
| Use | General macros | When overloading by argument type, making it a member, going through ADL or template deduction is needed |
| What to write | A consteval function with the signature above | An ordinary function declaration with the annotation `[[=std::meta::macro_expr(^^impl)]]`, plus an `impl` with the signature above |
| How the macro is found | Ordinary name lookup, not looking at the type of the receiver | Lookup and overload resolution as for an ordinary function call, selecting a declaration |
| What the macro gets | The tokens written in the source | Same as on the left (default, awaiting the user's confirmation) |
| Expansion result | Statement, declaration or expression | Only one expression |
| In templates | Expanded when the template is parsed | When the call depends on template parameters, expanded at instantiation |

The user's reason: a macro should get exactly what the compiler sees in the source, that is, tokens.

**Raw token macros**

```cpp
consteval auto debug(std::meta::token_sequence receiver, std::meta::token_sequence args)
    -> std::meta::token_sequence {
    return ^^{ (\(receiver)).do_log(\(args)) };
}

consteval auto defer(std::meta::token_sequence, std::meta::token_sequence body)
    -> std::meta::token_sequence {
    return ^^{ auto _ = scope_guard([&]{ \(body); }); };
}

log.debug!("hi");                      // receiver is log, args is "hi"
defer!{ std::println("deferred"); };   // receiver is an empty sequence
```

Calls without a receiver (M4):

| Rule | Explanation |
|---|---|
| A macro is an ordinary consteval function whose signature is fixed as the one above | |
| `name!(...)`, also `name![...]`, `name!{...}` | The brackets need only be balanced themselves |
| `receiver` is an empty sequence; `args` is all tokens inside the brackets | As written, not split, not parsed |
| The compiler finds `name` by ordinary name lookup; it may be a qualified name | |
| After evaluation, the returned tokens are parsed on the spot | In three positions: statement, declaration, expression |
| Splitting and parsing of the arguments is done by the macro itself | The library provides `split_commas` (M5) |
| Evaluating only once is not guaranteed | The same stretch of tokens can be interpolated several times |
| In a template, the arguments are tokens and do not depend on template parameters; expanded when the template is parsed | The expansion result is ordinary template code |

Calls with a receiver (M7):

| Rule | Explanation |
|---|---|
| `expr.name!(...)` and `expr->name!(...)` | |
| `receiver` is the tokens of the postfix expression to the left of the dot or arrow, passed as written | The receiver of `a + b.f!()` is `b`, that of `a.b.f!()` is `a.b`; to get the whole `a + b`, parentheses must be written |
| To determine the extent of the receiver, the compiler first parses it once as an ordinary expression, then passes a copy of that token range to the macro, and discards the expression tree already built | Side effects of this parse are kept |
| In the `->` form, `receiver` is still the tokens to the left of the arrow; the macro itself decides whether to dereference | Whether macros should be able to distinguish `.` from `->` is undecided |
| `name` is found by ordinary name lookup, not looking at the type of the receiver; it is not member lookup | Even when the receiver type depends on template parameters, the call is expanded directly when the template is parsed |
| The macro name is restricted to a simple identifier | |
| There is no implicit `*this` inside member functions | Write `this->name!(...)` |

Details the settled design does not specify, with this project's defaults:

| Question | Default |
|---|---|
| `name !(x)` (with whitespace in between) and `name!=(x)` | Whitespace is ignored; `identifier !` followed by an opening bracket is a macro call; `!=` is a different token and not a macro call |
| Requirements on the form of the expansion result in each position | In expression position it must be exactly one complete expression; in statement position a complete sequence of statements; in declaration position a complete sequence of declarations |
| The `;` after a call in declaration and statement position | Not part of the call; parsed as an empty declaration or empty statement |
| Macro calls in the expansion result | Expanded as usual, because the expansion result is parsed as ordinary code |

**Expression macros**

```cpp
consteval auto debug_text(std::meta::token_sequence receiver, std::meta::token_sequence args)
    -> std::meta::token_sequence {
    return ^^{ (\(receiver)).log_text(\(args)) };
}
consteval auto debug_number(std::meta::token_sequence receiver, std::meta::token_sequence args)
    -> std::meta::token_sequence {
    return ^^{ (\(receiver)).log_number(\(args)) };
}

struct Logger {
    void log_text(std::string_view);
    void log_number(long);

    [[=std::meta::macro_expr(^^debug_text)]]   decltype(auto) debug(std::string_view);
    [[=std::meta::macro_expr(^^debug_number)]] decltype(auto) debug(long);
};

log.debug!("hi");   // overload resolution selects the first declaration, expands to (log).log_text("hi")
log.debug!(42);     // selects the second declaration, expands to (log).log_number(42)
```

| Rule | Explanation |
|---|---|
| Put the annotation `[[=std::meta::macro_expr(^^impl)]]` on an ordinary function declaration | It may be a member function or a function template, and may be declared outside the class. No function body is needed |
| The return type must be written `decltype(auto)` | |
| The call is written `f!(a, b)` or `obj.f!(a, b)` | |
| The arguments are parsed as ordinary expressions; lookup and overload resolution are done as for an ordinary function call | Member lookup, ADL, template deduction all as usual. This step only selects a declaration and does no argument conversions |
| When the selected declaration carries the annotation, `impl(receiver, args)` is evaluated | `receiver` is the tokens left of the dot, or empty if there is none; `args` is all tokens in the brackets, not split |
| The tokens returned by `impl` are parsed on the spot into an expression, whose type is the type of the call | Input and output can only be expressions |
| When the call depends on template parameters, selecting the declaration and expanding are deferred to instantiation | Depends on M6's parsing during instantiation |
| Choice between this and raw token macros: when all arguments of `name!(...)` parse as expressions and lookup finds an annotated declaration, the expression macro applies; otherwise the raw token macro applies | |
| `impl` receives tokens, not parsed expressions | Not confirmed item by item by the user. This is a default chosen under the principle "a macro gets what is written in the source", awaiting the user's confirmation |
| Operator form: the annotation is put on an `operator` declaration; the call site writes the operator as usual, without `!`. When overload resolution selects the annotated declaration, it is expanded | To be done (user 2026-11-30: do it this way for now, the idea still needs polishing). `receiver` is empty, and `args` is the tokens of the operands joined by commas; this way of passing is a default, awaiting the user's confirmation |

**Supporting facilities (M5)**

| Function | Content |
|---|---|
| `macro_expansion_context() -> info` | The function, class or namespace the expansion lands in. Same as the paper |
| `source_text_of(ts) -> string_view` | The source spelling of a stretch of tokens |
| `source_location_of(ts) -> source_location` | |
| `split_commas(ts) -> std::vector<token_sequence>` | Splits at top-level commas; commas inside `()`, `[]`, `{}` do not count. Paper §3.12 gives an implementation written with the token API |

**Implementation conventions**

- Macro expansion and `std::meta::immediate_injection` (section 3.1) share one internal mechanism: when the parser reaches a macro call, it evaluates the macro on the spot, copies the returned tokens into a separate buffer, and continues parsing from there, without backtracking and without re-parsing earlier content.
- In the paper's examples, multi-statement expression expansions use P2806's `do { ... }` expressions. GCC has no P2806, so the tests are rewritten with GNU statement expressions `({ ... })`.

#### Differences from the paper (summary)

| Item | Paper | This project |
|---|---|---|
| Macro declaration | `__macro name(params) { ... }` | No `__macro`. A consteval function with a fixed signature |
| Parameters | Typed parameters (inside the macro body, reflections of expressions) and `token_sequence` parameters, mixable | Fixed two `token_sequence`s: `receiver` and `args` |
| Argument splitting | The compiler splits at commas for several `token_sequence` parameters | The compiler does not split; the macro splits itself, and the library provides `split_commas` |
| Expression identity, evaluated only once, conversion on entry | Typed parameters have these guarantees | None. The macro gets tokens |
| Macro templates | Yes | No |
| Member macros | `__macro` with an explicit object parameter, declared in the class | `expr.name!(...)` passes the tokens on the left as `receiver`, and the macro is looked up by ordinary name lookup; to select by type, use `macro_expr` |
| Overloading by type | Typed parameters | Function declarations annotated with `macro_expr`, selected by ordinary overload resolution |
| Operator macros | `__macro operator[](this Self&& self, size_t idx)` | The `macro_expr` annotation is put on an `operator` declaration |
| Query functions on expressions (`type_of`, `operands_of`, etc.) | Yes | Not done. Only `macro_expansion_context`, `source_text_of`, `source_location_of` |
| Multi-statement expression expansions | P2806's `do { ... }` expressions | Tests rewritten with `({ ... })` |
| `try_` (§3.5), conditional data members (§3.13), and macro calls in member declaration and mem-initializer-list positions | Yes | Not done, see section 4 |

### 3.3 Token reflection (extension of this project, switch `-ftoken-reflections`, depends on `-ftoken-injection`)

Designed by this project. Retrieves source fragments that have already been written as token sequences; all four functions return `std::meta::token_sequence`:

| Function | Parameter | Returns |
|---|---|---|
| `std::meta::default_argument_of(p)` | Reflection of a function parameter | The tokens after the `=` of the default argument, not including `=` |
| `std::meta::default_initializer_of(m)` | Reflection of a non-static data member | The default member initializer. For the `= e` form returns `e`; for the `{ ... }` form returns the whole including braces |
| `std::meta::member_initializers_of(c)` | Reflection of a constructor | The mem-initializer-list after `:`, not including `:` and the function body |
| `std::meta::function_body_of(f)` | Reflection of any function | The function body, including the outermost braces |

Difference from the paper's declaration cloning: `declaration_of` returns an opaque clone of the whole declaration (an `info`, with parameter names normalized to `T0`, `p0`, without the function body), while the functions in this section return the tokens of some part of the declaration as written. The paper has no functions to retrieve the tokens of function bodies, default arguments or initializers.

Provisional rules (adjustable during implementation; adjustments recorded in `IMPLEMENTATION_NOTES.md`):

- When there is no corresponding content, throw `std::meta::exception`: the parameter has no default argument, the member has no initializer, the function has only a declaration and no definition, `= default`, `= delete`, implicitly generated functions. The companion predicates reuse P2996's existing `has_default_argument` and `has_default_member_initializer`.
- When a constructor has no mem-initializer-list, `member_initializers_of` returns an empty sequence and does not throw.
- For a function-try-block, `function_body_of` returns all tokens from `try` to the end of the last handler; in this case the mem-initializer-list is inside the return value.
- When the reflection is taken of a specialization of a template, the original tokens at the template definition are returned, without substitution. Like injection, this is not hygienic; template parameter names are not necessarily in scope at the injection point.
- The returned tokens are those after preprocessing, with macros expanded.
- Valid only for entities written in the current translation unit. Entities from a module or PCH throw.

Implications for the implementation: when the switch is on, the parser must copy the tokens of each default argument, member initializer, mem-initializer-list and function body before parsing them, and attach the copy to the corresponding declaration. Recording only the range is not enough: tokens in the main buffer are rewritten in place by parsing, and are freed when parsing of the translation unit ends (see section 7).

### 3.4 Class transformation: `class(metafn) Name { ... };` (extension of this project, switch `-fmetaclass`, depends on `-freflection`)

Designed by this project; the spelling comes from P0707 metaclasses. Settled by the user 2026-11-30.

```cpp
consteval auto interface(std::meta::info proto) -> std::meta::token_sequence {
    std::meta::token_sequence body = ^^{ public: virtual ~\(id(identifier_of(proto)))() = default; };
    for (std::meta::info m : members_of(proto, std::meta::access_context::unchecked())) {
        if (!is_function(m) || is_special_member_function(m))
            continue;
        // params: the parameter list assembled from parameters_of(m); the assembly is omitted
        body += ^^{ virtual \(return_type_of(m)) \(id(identifier_of(m)))(\(params)) = 0; };
    }
    return body;
}

struct(interface) Shape {
    int area() const;
    void scale_by(double factor);
};
// The class body of Shape is the tokens returned by interface: a virtual destructor plus two pure virtual functions
```

| Rule | Explanation |
|---|---|
| The `class` or `struct` keyword is immediately followed by parentheses containing the name of a consteval function | |
| Signature `consteval auto metafn(std::meta::info proto) -> std::meta::token_sequence` | |
| The compiler first parses the written `{ ... }` into a hidden prototype class | The prototype class is a complete type; its name is invisible to the user |
| The reflection of the prototype class is passed to `metafn` | |
| The returned tokens are parsed as the class body of the real `Name` | `Name` is always the same real class, not an alias |

"`metafn` returns a reflection of a new class" is not adopted: queued injection has not yet taken effect when `metafn` returns, and `define_aggregate` can only define data members.

Comparison with the paper's `inject_members` hook:

| | `inject_members` hook | `class(metafn)` |
|---|---|---|
| Spelling | Annotation `struct [[=Eq]] P { ... };` | Parentheses after the class key |
| Model | Append: tokens are added into the class body the user wrote | Replace: the class body of `Name` is determined entirely by the tokens the function returns; the class body the user wrote serves only as input |
| When called | Before `}`, while the class is not yet complete | After the class body of the prototype class ends, when the prototype class is complete |
| Can members the user wrote be changed or removed | The paper shows no such means | Yes, the class body is regenerated by the function |
| Class templates | Supported | Not supported in the first version |

Both will exist: the hook in M9, `class(metafn)` in X2. P0707's `interface` (turning each member function into a pure virtual function) needs to change existing members and cannot be written with a hook.

Details the settled design does not specify, with this project's defaults:

- To keep the prototype class's members as they are, `metafn` must regenerate them as tokens itself (X1's token reflection can be used; M10's declaration cloning can also be used, but types mentioning the prototype class in the cloned declaration still refer to the prototype class, see the table below).
- Each item in the parentheses is a function name, possibly qualified, and accepts no arguments.

Details (2026-11-30):

| Rule | Explanation |
|---|---|
| The prototype class is a separate type. A reflection pointing to it still points to the prototype class after being inserted into the returned class body; the compiler does not substitute it | User decided |
| To get the final `Name`, it must be written by name: `\(id(identifier_of(proto)))` | The `identifier_of` of the prototype class is `Name` |
| Content that X1 extracts as tokens is re-parsed by name | It refers to the final class |
| M10's `declaration_of` returns a semantically cloned declaration description (`info`, not tokens) | Types in it still refer to the prototype class. For example, cloning the prototype class's member `Shape* clone()` gives a return type that is a pointer to the prototype class |
| `class(a, b) Name { ... }` chains from left to right | The output of `a` is parsed into a new hidden prototype class whose reflection is passed to `b`; only the output of the last one is the class body of `Name`. User decided |
| `class(metafn) Name;` is an error | An ordinary forward declaration `class Name;` works as usual |
| Class templates deferred, not in the first version of X2 | User decided. The future approach: at each instantiation, instantiate the prototype class, run `metafn`, and parse the returned tokens during instantiation; depends on M6 |

## 4. Milestones

The exit criterion of each milestone is "the listed examples compile and run with correct results". Rigor problems are recorded in `KNOWN_ISSUES.md` and do not block moving on to the next milestone. Section numbers refer to P4380R1. `do { ... }` expressions in the paper's examples are rewritten as `({ ... })`.

| ID | Content | Switch | Depends on | Status |
|---|---|---|---|---|
| M0 | Environment and baseline | | | Done |
| M1 | Token sequence as a value; internal representation | `-ftoken-injection` | M0 | In progress |
| M2 | Type model and library | `-ftoken-injection` | M1 | |
| M3 | Queued injection | `-ftoken-injection` | M1 | |
| M4 | Macros (deviating from the paper) | `-fproc-macro` | M3 | |
| M5 | Supporting facilities for macros | `-fproc-macro` | M4 | |
| M6 | Templates | `-ftoken-injection` | M3, M5 | |
| M7 | Macro calls with a receiver (deviating from the paper) | `-fproc-macro` | M4 | |
| M8 | Expression macros (deviating from the paper) | `-fproc-macro` | M6, M7 | |
| M9 | Annotation hooks | `-ftoken-injection` | M3, M6 | |
| M10 | Declaration cloning | `-ftoken-injection` | M6 | |
| X1 | Token reflection (extension of this project) | `-ftoken-reflections` | M2 | |
| X2 | `class(metafn) Name { }` (extension of this project) | `-fmetaclass` | M3 | |

### M0 Environment and baseline (done)

- Clone, patch, configure and build inside WSL, and get the existing reflection tests passing. Environment in section 6.
- First complete build 730 seconds.
- `g++.dg/reflect` baseline: 4962 passes, 6 unexpected failures. All 6 are in `diag2.C`, caused by the metalib patch applied beforehand, not regressions to chase.

### M1 Token sequence as a value; internal representation (in progress)

Start of paper §2.

- Capture of `^^{ ... }` and the brace balance check. Tokens are copied into the sequence's own storage and do not point into the main buffer.
- Let `\` reach the parser through `c-lex.cc` under `-ftoken-injection`.
- Type-dispatched `\(e)`.
- `id`.
- Equality comparison.
- Debug printing `__report_tokens`.
- For now the value is one kind of `std::meta::info`; the type model is switched in M2.

Exit: token sequences can be constructed, interpolated, compared and printed. There is no injection at this stage.

```cpp
static_assert(^^{ a b } == ^^{ a b });
static_assert(^^{ a b } != ^^{ a c });
consteval { __report_tokens(^^{ int \(std::meta::id("x", 1)) = \(42); }); }
```

### M2 Type model and library

Paper start of §2, §2.11, §4.1.

- Scalar type `std::meta::token`, class `std::meta::token_sequence`. The type of literals is switched to `token_sequence`.
- Subscript, `size`, `subseq`, iteration, `+`, `+=`, `==`. Constant evaluation must present a sequence as contiguous `token` objects addressable with `token const*`.
- `id`, `str_lit`, `tokenize`, `stringize`, `list_builder`.
- `token_kind_of`, `identifier_of`, `operator_of`, `punctuator_of`, `symbol_of`.
- `\(e...)` and `\(e...; sep)`.
- `constexpr_print_str(stringize(ts))`. Whether the baseline libstdc++ already has P2758's library interface has not been checked; check when starting; the front end already has `__builtin_constexpr_diag`.
- Last, the equivalent interpolation spellings (§4.2): `${e}` for any expression, `$e` only for a single identifier expression, `\$e` denoting an ordinary identifier beginning with `$`. GCC accepts `$` in identifiers by default, so `$e` reaches the parser as one identifier token and is recognized when capturing the literal.

Exit: the `poem` assertion at the start of §2.

```cpp
constexpr auto poem = ^^{
    if volatile or bitor
    try short break
    goto this private void, float
    and return new
};
static_assert(poem[0] == ^^{ if });
static_assert(poem.subseq(0, 1) == ^^{ if });
static_assert(poem.size() == 16);
```

### M3 Queued injection

Paper §2.1, §2.3, §2.4.

- `queue_injection(ts)` injects into the current context: class body, namespace, function body. Covers only consteval blocks lexically not inside any template; those inside templates report sorry for now, left to M6.
- `queue_injection(ns, ts)` injects into the given namespace.
- The queue hangs on the evaluation context of the current consteval block, not globally. After evaluation ends, the parser consumes it after the block: copies the tokens into a permanently kept buffer, pushes them onto the lexer, and runs a nested declaration loop or statement loop.
- Diagnostic chain for the injection location ("in token sequence injected here").
- The example of §2.4 needs `members_of` to act on a class being defined.
- Smoke-test first with the getter example of 3.1.

Exit: §2.3 literal testing; the non-template part of §2.4 iterator interface.

### M4 Macros (deviating from the paper, settled by the user 2026-11-30)

Paper §3, §3.1 untyped version, §3.4, §3.6, §3.11, §3.12. Design in section 3.2, "Raw token macros".

- A macro is an ordinary consteval function with the fixed signature `consteval auto name(std::meta::token_sequence receiver, std::meta::token_sequence args) -> std::meta::token_sequence`. There is no `__macro` declaration.
- `name!(...)`, also `[]`, `{}`. `receiver` is an empty sequence, `args` is all tokens inside the brackets, as written, not split, not parsed. The brackets need only be balanced themselves.
- The compiler finds `name` by ordinary name lookup (it may be a qualified name), evaluates it, and parses the returned tokens on the spot.
- Three positions: statement, declaration, expression. Statement and declaration positions are recognized before entering any tentative parsing; expression position uses a firewall plus `CPP_PREPARSED_EXPR` (see section 8, item 1).
- Splitting and parsing of the arguments is done by the macro itself; the library will later provide tools.
- Evaluating only once is not guaranteed.
- Inside a template, the arguments are tokens and do not depend on template parameters; expansion happens when the template is parsed, and the expansion result is ordinary template code.
- The same mechanism is opened to users as `std::meta::immediate_injection(ts)` (extension of this project, named by the user 2026-11-30, switch `-ftoken-injection`): when called, the tokens are parsed immediately at the location that triggered this evaluation, taking effect before the call returns, so later code in the same evaluation sees the injected declarations. Usable in the same positions as `queue_injection(ts)`. "Takes effect before returning" is a default chosen from the name, awaiting the user's confirmation.

Exit: `fwd`, `assert_eq`, `λ`, `defer`, `using_`, `define_op`, `vec`.

### M5 Supporting facilities for macros

Paper §3.2, §3.3, §3.12.

- `macro_expansion_context()`.
- `source_text_of`, `source_location_of`, applied to a `token_sequence`.
- Library function `split_commas(token_sequence) -> std::vector<token_sequence>`, which splits at top-level commas, not counting those inside `()`, `[]`, `{}`. Paper §3.12 gives an implementation written with the token API.

Exit: an assertion macro that prints, on failure, the original text obtained from `source_text_of`.

### M6 Templates

Paper §2.1, §2.7, §3.1.

- Literals and interpolation inside templates; expressions in interpolations take part in template substitution.
- Consteval block injection at class template instantiation, which requires parsing tokens during instantiation. Feasibility verified, see `recon/spike-late-parse.md`. Key points for the implementation are in section 8, item 7.
- Raw token macros themselves do not depend on this item; M8's expression macros depend on it.
- Block scope injection inside function templates is evaluated here; if it cannot be done, sorry is kept.

Exit: `fwd` used inside a template; §2.1 type erasure.

### M7 Macro calls with a receiver (deviating from the paper, settled by the user 2026-11-30)

Paper §3.10. Design in section 3.2, "Raw token macros".

- `expr.name!(...)` and `expr->name!(...)`. `receiver` is the tokens of the postfix expression to the left of the dot (or arrow), passed as written. The receiver of `a + b.f!()` is `b`, that of `a.b.f!()` is `a.b`.
- To determine the extent of the receiver, the compiler first parses it once as an ordinary expression, then passes a copy of that token range to the macro, and discards the expression tree already built. Side effects of this parse are kept.
- In the `->` form, `receiver` is still the tokens to the left of the arrow, and the macro itself decides whether to dereference. Whether macros need to distinguish `.` from `->` is undecided.
- `name` is found by ordinary name lookup, not looking at the type of the receiver; it is not member lookup. Therefore, inside a template, even when the receiver type depends on template parameters, the call is expanded directly when the template is parsed.
- The macro name is restricted to a simple identifier.

Exit: `Logger`'s `log.debug!(...)`, rewritten in this project's style; a call on an object of dependent type inside a template.

### M8 Expression macros (deviating from the paper, settled by the user 2026-11-30)

Paper §3.1 typed version, §3.7, §3.10. Design in section 3.2, "Expression macros". Used for overloading by type.

- On an ordinary function declaration (it may be a member function or a function template, and may be declared outside the class) put the annotation `[[=std::meta::macro_expr(^^impl)]]`. The return type must be written `decltype(auto)`; no function body is needed.
- The call is written `f!(a, b)` or `obj.f!(a, b)`. The arguments are parsed as ordinary expressions, lookup and overload resolution are done as for an ordinary function call (member lookup, ADL, template deduction all as usual), used only to select a declaration, with no argument conversions.
- When the selected declaration carries the annotation, `impl(receiver, args)` is evaluated. The signature of `impl` is the same as an M4 macro: `receiver` is the tokens left of the dot, or empty if there is none; `args` is all tokens in the brackets, not split.
- The returned tokens are parsed on the spot into an expression, whose type is the type of the call. Input and output can only be expressions.
- When the call depends on template parameters, selecting the declaration and expanding are deferred to instantiation; depends on M6's parsing during instantiation.
- Lookup order: when all arguments of `name!(...)` parse as expressions and lookup finds an annotated declaration, this item applies; otherwise the raw token macro of M4 / M7 applies.
- That `impl` receives tokens rather than parsed expressions is a default chosen under the principle "a macro gets what is written in the source"; the user has not confirmed it item by item.
- The operator form is also done (user 2026-11-30: do it this way for now, the idea still needs polishing): the annotation is put on an `operator` declaration, the call site writes the operator as usual, without `!`, and when overload resolution selects the annotated declaration it is expanded. `receiver` is empty, and `args` is the tokens of the operands joined by commas; this way of passing is a default, awaiting the user's confirmation.

Exit: the same name `debug` selecting different implementations by argument type; `Logger`'s member `debug` declared outside the class.

### M9 Annotation hooks

Paper §2.2, §2.5, §2.6, §2.10.

- `on_complete(r)`, `on_template_defined(r)`, `inject_members(r)`.

Exit: §2.6 `Eq`; §2.10 bitmask.

### M10 Declaration cloning

Paper §2.7, §2.8, §2.9, §4.1.

- `declaration_of`, `clone_naming`, `make_override`, `make_noexcept`. `declaration_of` returns an `info`, an opaque, semantically cloned declaration description, not tokens.
- `template_parameter_list_for`, `template_argument_list_for`, `argument_list_for`, `forwarding_call_for`. Only these four fragment functions return `token_sequence`.
- The reflection of a cloned declaration can be interpolated in declarator position.

Exit: §2.7 logging vector; §2.8 mocking.

### X1 Token reflection (`-ftoken-reflections`)

- The four functions of section 3.3, returning `token_sequence`.
- The parser copies the four kinds of tokens before parsing and attaches them to the declarations.

Exit: take out a function's body with `function_body_of`, wrap it in a layer of logging, and inject it with `queue_injection` as another function; move a class's member initializers and constructor initializer list to another class.

### X2 Class transformation `class(metafn) Name { ... }` (`-fmetaclass`)

Settled by the user 2026-11-30. Design in section 3.4.

- Signature `consteval auto metafn(std::meta::info proto) -> std::meta::token_sequence`.
- Parse `class (` / `struct (`, and first parse the written `{ ... }` into a hidden prototype class.
- After the class body of the prototype class ends, evaluate `metafn(^^prototype class)`.
- Parse the returned tokens as the class body of the real `Name`. `Name` is always the same real class.
- "Return a reflection of a new class" is not adopted: queued injection has not yet taken effect when `metafn` returns, and `define_aggregate` can only define data members.
- The prototype class is a separate type; a reflection pointing to it still points to the prototype class after being inserted into the returned class body, and the compiler does not substitute it (user decided). To get the final `Name`, write it by name; the `identifier_of` of the prototype class is `Name`. Content that X1 extracts as tokens is re-parsed by name and points to the final class; M10's `declaration_of` returns a semantically cloned declaration description (`info`, not tokens), in which types still point to the prototype class.
- `class(a, b) Name` chains from left to right, the output of the former being parsed into a new hidden prototype class passed to the latter (user decided).
- `class(metafn) Name;` is an error; ordinary forward declarations work as usual.
- Class templates deferred, not in the first version of X2 (user decided). The future approach is, at each instantiation, to instantiate the prototype class, run `metafn`, and parse the returned tokens during instantiation; depends on M6.

Exit: P0707's `interface` example, with all member functions turned into pure virtual functions and a virtual destructor added.

### Not done

- Streaming for modules / PCH, mangling. Token sequences therefore cannot be template arguments.
- The paper's whole macro design: `__macro` declarations, typed parameters (arguments parsed as expressions and converted, expression identity preserved, evaluated only once), macro templates, member macros with explicit object parameters, operator macros, query functions on expressions (`type_of`, `operands_of`, etc.). The user's reason: a macro should get exactly what the compiler sees in the source, that is, tokens.
- The compiler splitting arguments for macros. The whole content of the brackets is passed as one `token_sequence`, and the macro splits it itself.
- Raw token macros looked up by the type of the receiver (member macros, ADL). Raw token macros are looked up only by name; to select by type, use M8's `macro_expr`.
- Schemes proposed in the 2026-11-30 discussion and then dropped are listed in section 9; do not revive them without the user's consent.
- §3.5 `try_` (depends on do expressions).
- §3.13 conditional data members, together with macro calls in member declaration position and mem-initializer-list position, to be evaluated after all milestones.

### Parallel arrangement

- After M1 lands: M2 in the main worktree (`/opt/p3294/gcc`), M3 in the second worktree (`/opt/p3294/gcc-b`). M2 mainly changes `reflect.cc`, `constexpr.cc`, `<meta>`; M3 mainly changes `parser.cc`, `semantics.cc`; the conflict surface is small.
- After M2 and M3 are merged: M4 in the main worktree, X1 in the second worktree.
- After that M5, M7, M8 are serial, all on the macro path of `parser.cc`; M6, M9, M10, X2 can run in parallel with them.

### Correspondence with milestone numbering before 2026-11-30

The reconnaissance reports under `recon/` and the test drafts under `tests-draft/` use the old numbering; consult this table when comparing.

| Old | New |
|---|---|
| old M1 | M1 plus M2 |
| old M2 queued injection, old M6's `namespace_inject` | M3 |
| old M3 `__immediately_inject` | folded into M4, publicly named `std::meta::immediate_injection` |
| old M4 `name!(...)` | M4 plus M5 |
| old M5 templates, old M6's function template block scope injection | M6 |
| old M7 `expr.func!(...)` | M7, the receiver as the first argument, the bracket content as a whole as the second argument |
| old M8 token reflection | X1 |
| old M9 `class(metafn)` | X2 |

## 5. Way of working

### 5.1 Two phases

**Fast phase (first implementation of each milestone)**

- Code is written almost entirely by AI.
- Two worktrees, each with its own build directory: `/opt/p3294/gcc` with `/opt/p3294/build`, `/opt/p3294/gcc-b` with `/opt/p3294/build-b`. Two parallel milestones each occupy one.
- `gcc/cp/parser.cc` has only one writer at a time in each worktree.
- Development builds use `-O0 -g1` and do not build runtime libraries that are not needed (configuration in section 6). Rebuilding `cc1plus` after a change takes 14 to 19 seconds.
- Each change runs only the tests of the new feature plus a subset of `g++.dg/reflect`, not the full regression suite.
- When running the compiler, set the GC thresholds very high so that garbage collection basically never triggers:
  `--param ggc-min-expand=10000 --param ggc-min-heapsize=8388608`
  Reason: GCC manages memory internally with garbage collection, and the memory problem this project is most likely to have is not leaks but objects being collected prematurely, causing random crashes, which would interfere with functional verification. Turning collection off postpones this whole class of problems to the hardening phase.
  Turning collection off does not stop explicit freeing. The main token buffer is freed directly when parsing of the translation unit ends, so token sequence values and the buffers used for injection must hold their own copies from the start (see section 8, items 4 and 5).
- Problems found but not fixed are written into `KNOWN_ISSUES.md`, each noting the milestone and how to reproduce.

**Hardening phase (after every two to three milestones, or after everything is done)**

Carried out by a subagent, separately from feature development:

- Full `make check-c++`, compared with the baseline; fix regressions.
- GC stress test: `--param ggc-min-expand=0 --param ggc-min-heapsize=0`, forcing collection at every collectable point, turning sporadic problems into reproducible ones.
- Targeted review: GTY markings, the lifetime of injection buffers, paths related to `processing_template_decl`, expansion during tentative parsing.
- Clean up `KNOWN_ISSUES.md`.

### 5.2 Code review

There is no one familiar with GCC internals. Review is done by an independent AI session that does not take part in writing the code under review. Human review targets only language-design decisions (the defaults marked "Unspecified" in section 3, and the content of sections 3.3 and 3.4), not the GCC internal implementation.

### 5.3 Tests

- Placed in `gcc/testsuite/g++.dg/token-injection/`, in dejagnu format. `g++.dg/dg.exp` automatically recurses into subdirectories that have no `.exp` of their own, so no new `.exp` is needed.
- File header: `// { dg-do compile { target c++26 } }` and `// { dg-additional-options "-freflection -ftoken-injection" }`. `-pedantic-errors` is on by default, so pedwarns triggered by new syntax become errors.
- Sources: rewritten paper examples; positive and negative examples for each syntax rule. Drafts are in `tests-draft/`.
- The exit examples of each milestone must have corresponding tests.

### 5.4 Implementation notes

Maintain `IMPLEMENTATION_NOTES.md`, recording:

- Places where the paper is unclear or self-contradictory, and how this project handles them.
- Places that differ from the paper, and why.
- The rationale for the self-designed parts of sections 3.3 and 3.4.
- Behavioral differences found by comparison with the "barry prototypes" compiler.

This is the project's most valuable output for outsiders.

## 6. Environment

- WSL2, distribution `Ubuntu-24.04`. Called from the Windows side: `MSYS_NO_PATHCONV=1 wsl.exe -d Ubuntu-24.04 -e bash -lc '...'`.
- Everything is under `/opt/p3294`, inside the Linux file system: `gcc`, `gcc-b` (two worktrees), `build`, `build-b` (the corresponding build directories), `install`, `ccache`, `logs`, `scratch`. The paths are fixed so that ccache can hit when copied to another machine.
- Baseline: commit `871ec62eab32d9d079279b95aa308c837b3a3c95`, i.e., snapshot gcc-17-20261122, shared with the metalib project. The baseline is fixed and does not keep tracking trunk. Reasons for choosing trunk rather than `releases/gcc-16`: reflection fixes go into trunk first; constexpr `std::format` went into trunk only after 16.1, and the paper's examples use it to generate names at compile time.
- Branch `token-injection`; the first two commits are metalib's two reflection patches, and the HEAD after applying the patches is `11bd34f69fc`. The second worktree's branch `wt-b` is created from this HEAD.
- There is no GitHub fork yet, and nothing has been pushed. The branches are local only.
- ccache; every build carries this set of environment variables:
  `CCACHE_DIR=/opt/p3294/ccache CCACHE_BASEDIR=/opt/p3294 CCACHE_NOHASHDIR=1`
- `gperf` is used to regenerate `gcc/cp/metafns.h` from `metafns.gperf`. It was not installed in the distribution during M1 reconnaissance; install it before adding the first metafunction.
- Only one heavy build or test run at a time.

Full configuration (for baseline verification; first complete build 730 seconds, `-j28`, build directory 5.6G):

```sh
../gcc/configure --prefix=/opt/p3294/install \
    --enable-languages=c++ --disable-bootstrap --disable-multilib \
    --enable-checking=yes,extra --disable-nls \
    CC="ccache gcc" CXX="ccache g++"
```

Development configuration (complete build 516 seconds, `-j14`, build directory 1.8G) adds to the above:

```sh
    --disable-libsanitizer --disable-libgomp --disable-libitm --disable-libvtv \
    --disable-libquadmath --disable-libssp --disable-lto \
    CFLAGS="-O0 -g1" CXXFLAGS="-O0 -g1"
```

Everyday commands:

```sh
make -C /opt/p3294/build/gcc -j28 cc1plus                 # after changing gcc/cp or gcc/c-family
make check-c++ RUNTESTFLAGS="dg.exp=reflect/*"            # reflection test subset
```

`--disable-bootstrap` brings incremental builds down to seconds, at the cost of no bootstrap verification of the compiler, which is acceptable for an experimental project. Rebuilding `cc1plus` under the development configuration: 14 seconds after changing `cp-tree.h`, 19 seconds after changing `parser.cc` (`-j28`, without ccache).

The `g++.dg/reflect` baseline result is saved in `/opt/p3294/logs/reflect-baseline.sum`: 4962 passes, 38 expected failures, 6 unexpected failures (all in `diag2.C`).

## 7. Locations in the GCC code

The following were checked on the patched baseline (HEAD `11bd34f69fc`); line numbers correspond to this HEAD, and those with `≈` may be off by a line or two. Sources are `recon/m1-tokens-and-reflection.md` and `recon/m2-m3-injection-points.md`; finer line numbers and edit lists are in those two reports.

| Location | Content |
|---|---|
| `gcc/cp/parser.h:42-73` | `cp_token`. `u.value` is a tree, or `u.tree_check_value` |
| `gcc/cp/parser.h:84-128` | `cp_lexer`. `buffer` is a `vec<cp_token, va_gc> *`; `next_token`, `last_token`, `saved_tokens` are raw pointers not tracked by the GC |
| `gcc/cp/parser.h:137-143` | `cp_token_cache`. Only two raw pointers, `first` and `last`; the GC does not mark tokens through it |
| `gcc/cp/parser.cc:766` | `cp_lexer_new_main`, which lexes the whole translation unit into the buffer before parsing starts |
| `gcc/cp/parser.cc:5710-5712` | The end of `cp_parser_translation_unit` frees the main token buffer |
| `gcc/cp/parser.cc:10265` | `cp_parser_reflect_expression`. The branch point for `^^{` is between 10275 (after consuming `^^`) and 10281 (before the first tentative parse). Currently `^^{` reaches the hard error at 10374, so the syntax is free |
| `gcc/cp/parser.cc:4889`, `4903` | `cp_parser_push_lexer_for_tokens`, `cp_parser_pop_lexer`, which push a stretch of cached tokens back to the parser. Used by deferred parsing of member function bodies (`37073`, `37331`) and default arguments (`39233`, `37443`) |
| `gcc/cp/parser.cc:14155-14194` | OpenMP attribute code: allocates its own lexer, copies tokens in, appends `CPP_EOF`, then pushes it. A precedent for the injection buffer |
| `gcc/cp/parser.cc:17950-17968` | `cp_parser_consteval_block`. A consteval block is parsed into an immediately invoked `static consteval` lambda placed in a `static_assert`. The consumption point for queued injection is after `finish_static_assert` returns |
| `gcc/cp/parser.cc:31152`, `17603`, `15129` | The three loops for class members, namespace declarations and statements: `cp_parser_member_specification_opt`, `cp_parser_declaration_seq_opt`, `cp_parser_statement_seq_opt`. All exit at `CPP_EOF` |
| `gcc/cp/parser.cc:14337`, `17662`, `31235`, `8505` | Recognition points for macro calls: the entries of `cp_parser_statement`, `cp_parser_declaration`, `cp_parser_member_declaration`, `cp_parser_postfix_expression`, all before their respective tentative parsing starts |
| `gcc/cp/parser.cc:39443`, `39521`, `39458` | Tentative parsing: `cp_parser_parse_tentatively`, `cp_parser_parse_definitely`, `cp_parser_commit_to_tentative_parse` |
| `gcc/cp/parser.cc:5739`, `5753` | `cp_parser_start_tentative_firewall`, `cp_parser_end_tentative_firewall`. The latter folds an already parsed stretch into one `CPP_PREPARSED_EXPR` token. Used by lambdas and statement expressions |
| `gcc/cp/parser.cc:39177` | `cp_parser_cache_group`, which pre-scans by bracket balance. It cannot be used directly to capture `^^{ }`: it also counts `(`, and aborts on `;` at depth 0 |
| `gcc/c-family/c-lex.cc:728-743` | `case CPP_OTHER` of `c_lex_with_flags`: reports a "stray" error for `\` and discards the token, so the parser never sees it. Interpolation must change this. libcpp need not change |
| `gcc/c-family/c-common.h:414-433` | C++-specific token kinds: `CPP_TEMPLATE_ID`, `CPP_NESTED_NAME_SPECIFIER`, `CPP_DECLTYPE`, `CPP_PREPARSED_EXPR`. New kinds are added here |
| `gcc/cp/cp-tree.def:600`, `gcc/cp/cp-tree.h:1934`, `1952-1978` | `REFLECT_EXPR` has only one operand (the handle). The kind is not an operand; it is stored in the 8 bits of `address_space`, and the enumeration is `reflect_kind` |
| `gcc/cp/reflect.cc:99`, `141` | `get_reflection_raw` (static) and `get_reflection`. Tokens use the former; the latter carries checks meaningful only for entities |
| `gcc/cp/reflect.cc:9150` | `compare_reflections`, the implementation of `==`. Called by `constexpr.cc:5848-5852` and `tree.cc:4546` |
| `gcc/cp/reflect.cc:8057` | `process_metafunction`, the dispatch of metafunctions |
| `gcc/cp/reflect.cc:6336` | `eval_define_aggregate`, the existing metafunction with side effects, the template for `queue_injection`. The rejection "not inside a consteval block" is at 6421-6429 |
| `gcc/cp/reflect.cc:9583` | `reflection_mangle_prefix`, which reaches `gcc_unreachable` (9728) on an unknown reflection. A sorry must be added explicitly |
| `gcc/cp/metafns.gperf`, `gcc/cp/metafns.h` | The dispatch table from metafunction names to implementations, and the header generated from it and checked in. The regeneration rule is in `gcc/cp/Make-lang.in:192-204` and needs `gperf`. Currently there is no `void` return kind and no by-value `string_view` argument kind |
| `gcc/cp/constexpr.cc:4602-4628` | The metafunction branch in `cxx_eval_call_expression` |
| `gcc/cp/constexpr.cc:≈1182`, `1211`, `1413` | `constexpr_global_ctx`, its `consteval_block` field, and the accessor `cxx_constexpr_consteval_block`. The injection queue goes here |
| `gcc/cp/semantics.cc:13750` | `finish_static_assert`. The consteval block is evaluated at 13793-13797 by `cxx_constant_value`, only once |
| `gcc/cp/pt.cc:30461-30465` | A `LAMBDA_EXPR` in a template context is always type-dependent, so consteval blocks inside templates are always deferred |
| `gcc/cp/pt.cc:20484-20503`, `12908`, `13183-13184` | Deferred consteval blocks are evaluated in `tsubst_stmt`; the member loop of `instantiate_class_template` calls it. The injection point at class template instantiation is after 13184 |
| `gcc/cp/pt.cc:23677`, `1968`, `30371`; `gcc/cp/decl2.cc:3123` | Places that look into the `REFLECT_EXPR` handle; early returns must be added for token sequences |
| `gcc/cp/error.cc:4004`, `4470` | `cp_diagnostic_text_starter` and `maybe_print_constexpr_context`. The diagnostic chain for the injection location is written after the latter |
| `gcc/cp/decl.cc:5734-5741`, `gcc/cp/cp-tree.h:7260-7270`, `gcc/cp/constexpr.cc:2984`, `gcc/cp/tree.cc:561`, `gcc/cp/cp-gimplify.cc:1053` | Front-end built-in functions. `__builtin_constexpr_diag` is the template for "printing during constant evaluation" |
| `gcc/cp/module.cc:6411`, `6586-6596` | Module streaming. Without a branch written for a new node, content is silently dropped; a sorry must be added explicitly |
| `gcc/c-family/c.opt:2372-2374` | The definition of `-freflection`; new switches are added after it |
| `gcc/c-family/c-opts.cc:1284-1286` | Dependency checks between switches go here |
| `libstdc++-v3/include/std/meta` | The `<meta>` header |
| `libstdc++-v3/src/c++23/std.cc.in`, `libstdc++-v3/include/bits/version.def:2443-2451` | The export list for `import std;` and the feature-test macros. Must be changed together when the library adds names |
| `gcc/testsuite/g++.dg/reflect/` | Existing reflection tests, 665 `.C` files, no `.exp` |

Facts established by checking, which must not be assumed otherwise during implementation:

- The main token buffer lives only until the end of parsing. The end of `cp_parser_translation_unit` frees it, and `the_parser` is cleared at `parser.cc:58237`, both before the template instantiations at the end of the translation unit. Token sequences must copy their own tokens.
- Tokens in the buffer are rewritten in place by parsing: changed into `CPP_TEMPLATE_ID`, `CPP_NESTED_NAME_SPECIFIER`, `CPP_DECLTYPE`, `CPP_PREPARSED_EXPR`, or marked `purged_p`; `cp_lexer_new_from_tokens` also temporarily overwrites the token after the range with `CPP_EOF` (`parser.cc:962-967`). A stretch that has been parsed is no longer the original tokens.
- String literals are not concatenated at lex time. The C++ front end passes `C_LEX_STRING_NO_JOIN` (`parser.cc:773`); each string token keeps its original spelling, and concatenation and charset conversion happen when the string literal is parsed (`parser.cc:4955`).
- Number and character literals are already converted to constants at lex time; the source spelling is gone.
- Keywords are determined at lex time (`parser.cc:1151-1160`). An identifier made up afterwards does not automatically become a keyword token.
- GCC accepts `$` in identifiers by default, so `$e` in a literal is one identifier token, and `${e}` starts with the identifier `$`. The `$` group of interpolations is recognized when capturing the literal, with no need to change the lexer. The line numbers for this item were not checked in the reconnaissance reports.
- `^^` is lexed as `CPP_REFLECT_OP` in any C++26 mode, regardless of `-freflection` (`libcpp/lex.cc:4378-4385`).
- The `u.value` of `CPP_PREPARSED_EXPR` is directly an already built expression tree, and `cp_parser_primary_expression` accepts it where it accepts literals (`parser.cc:6686`). The value tokens and entity tokens of `\(e)` are modeled on it.
- There is no precedent in the existing code for parsing tokens during template instantiation. `DEFERRED_PARSE` is parsed only inside `parser.cc`, and all `cp_parser_late_*` are static.

## 8. Known risks

1. **Expansion during tentative parsing**. GCC's parser first tries parsing by one grammar and, on failure, rolls back the token position. The rollback restores only the token position; it does not undo semantic side effects, nor the rewriting of tokens. Countermeasure: macro calls in statement and declaration positions are recognized before entering tentative parsing; expression position uses a firewall: after expanding and parsing once, the whole call is folded into one `CPP_PREPARSED_EXPR` token, and the rescan after a rollback sees this one token. Cost: an expansion cannot provide only part of an expression; macro calls in abandoned tentative branches are evaluated all the same and report hard errors. A block scope consteval block is itself inside the tentative declaration parse of `cp_parser_statement` (`parser.cc:14637`), and that tentative parse must be committed before consuming the injection queue. Affects M3, M4, M7, M8.
2. **Consteval blocks inside templates are always deferred**. As long as it is lexically inside any template, including blocks that do not depend on template parameters and blocks in non-template member functions of class templates, it is not evaluated at parse time (`pt.cc:30464`). M3's target contexts therefore include only code outside templates; the rest belongs to M6.
3. **Injection needs nested loop instances**. All three declaration loops exit at `CPP_EOF`, and a pushed lexer cannot feed the same loop instance. When consuming the queue, another loop instance must be started after pushing the lexer, required to stop at `CPP_EOF`, and then the lexer is popped. Nested instances leave state behind: `current_access_specifier`, and the linkage and export flags.
4. **The injection buffer must be kept permanently, and each injection makes a copy**. Member function bodies, default arguments and NSDMIs injected into a class leave only raw pointers into the buffer, and are parsed only when the outermost class ends, by which time the lexer used for injection has long been popped. The buffer cannot be owned by the pushed lexer; it must hang on a GC root, with an empty slot at the end for `CPP_EOF` to overwrite. Parsing rewrites tokens, so injecting the same token sequence value twice needs two copies, and the value's own storage cannot be handed directly to the lexer.
5. **The main token buffer is freed when parsing ends**, and `ggc_collect` also runs between instantiation rounds (`decl2.cc:5890`). Raising the GC thresholds does not stop this explicit freeing.
6. **Bracket scanning sees `^^{` and `name!(` before the parser does**. `cp_parser_cache_group` (in-class member function bodies), `cp_parser_cache_defarg`, `cp_parser_skip_to_closing_parenthesis_1` etc. pre-scan tokens by bracket balance, counting `()`, `[]` and `{}`. Unbalanced parentheses or square brackets in a literal, as soon as they appear in an in-class member function body or default argument, will be cut wrongly before the parser sees them. Countermeasure, one of two: require all three kinds of brackets to be balanced in these positions, or teach these scanning functions to skip `^^{ ... }` and `name!( ... )` as a whole.
7. **Parsing during instantiation has no precedent**. Many instantiations happen after the translation unit has been parsed, when the global parser has already been destroyed; instantiations triggered in the middle of parsing meet a parser in an arbitrary state. A new parser must be created for injection, and the deferred parsing at the tail of `cp_parser_class_specifier` (default arguments, noexcept, NSDMI, function bodies) must be extracted and run again for the injected members after `finish_struct_1`; the new parser must live until then. At instantiation the template parameters are not in scope, and types must be brought in through `\(info)`. Members injected at instantiation have no template information, and explicit instantiation and code that iterates over members may have problems (inference). `the_parser` is a global variable used by pragma handling, so pragma tokens in a sequence are rejected outright. Affects M6, M9.
8. **The tokens of receivers and expression macro arguments must be saved before parsing**. Calls with a receiver and expression macros both first parse a stretch of tokens as an expression and then hand a copy of the same stretch to the macro. Tokens in the main buffer are rewritten in place by parsing (`CPP_TEMPLATE_ID`, `CPP_NESTED_NAME_SPECIFIER`, `CPP_DECLTYPE`, `CPP_PREPARSED_EXPR`, `purged_p`); copying after parsing does not give the tokens in the source. And before parsing a postfix expression it is not known whether `.name!` follows. Either save before parsing, or first scan ahead to find the `!`. Affects M7, M8.
9. **The same stretch of tokens is parsed twice**. The receiver (and the arguments of expression macros) is parsed once to determine the extent or select the declaration; the tree is discarded and the side effects kept; it is parsed again in the expansion result. Closure types of lambdas, triggered template instantiations and warnings all appear twice. Affects M7, M8.
10. **The choice between expression macros and raw token macros needs a tentative attempt**. The rule is that the expression macro applies only when "all arguments parse as expressions and lookup finds an annotated declaration", which requires first trying to parse the arguments as expressions and falling back to raw tokens on failure. This attempt falls within the scope of item 1, and the side effects of the failed parse cannot be undone. Affects M8.
11. **Expression macros are expanded after overload resolution**. When the declaration is selected, the parser is stopped in the middle of the call expression, possibly still within tentative parsing; the expansion must parse a new stretch of tokens into an expression at this position. When the call depends on template parameters, selection and expansion are both deferred to instantiation; at that point what must be parsed is not only the tokens the macro wrote but also the argument tokens the user wrote, and names in them must be looked up again in the scope at instantiation (items 7 and 16). Affects M8.
12. **Functions with the `macro_expr` annotation have only a declaration and no function body**. It is a real function declaration that can have its address taken, be bound to a function pointer, or be called without `!`. If these uses are not intercepted, they leave an undefined reference reported only at link time. Affects M8.
13. **`queue_injection` would be rejected in nested constant evaluation** if the check of `define_aggregate` were copied as is. The initializer of a local `constexpr` variable inside the block body is another outermost evaluation, in which the enclosing consteval block is not visible.
14. **Specification**. P4380R1 has no normative wording; behavior is inferred from examples, and can be compared with the "barry prototypes" Clang on Compiler Explorer. The `__macro` keyword and the interpolation spellings are placeholders, as the paper says explicitly; this project's macros do not use `__macro` (section 3.2). The paper itself lists three unsolved problems: names injected after being declared in advance (§2.1), `noexcept` of cloned declarations (§2.8), and how constant macro arguments are passed (§3.13).
15. **Dependence on other proposals**. The paper's macro examples use P2806's do expressions heavily, and P2758 for debugging and error reporting. GCC does not have the former, so the tests must be rewritten.
16. **Block scope injection in function template instantiations** has no precedent, and the paper has no example. Instantiated local variables are looked up through `local_specializations`, not through binding levels, so injected tokens cannot find them by name (inference).
17. **Injected content parsed later loses its diagnostic note**. Injected in-class function bodies are parsed only after the injection frame has been popped. The "injected here" location must be bound to the buffer, not to the dynamic extent of consuming the queue.
18. **The `saved_token_sentinel` of `cp_parser_statement` is bound to the lexer object** (`parser.cc:≈14355`). When macro calls are handled in this function, `parser->lexer` must still be the same object on return.

## 9. Designs already discussed and rejected

- **Rolling back the parser after injection and re-parsing**: rejected. Only the token position can be rolled back; declarations already in effect cannot be undone, and re-parsing would give redefinitions. The queuing scheme relies on the fact that "when a consteval block is evaluated, the parser happens to be stopped just after the block", so no rollback is needed.
- **Compiling the whole translation unit in several passes**: rejected. Only text can be passed between passes, not reflection values; the first pass may itself fail to compile when the injected content is missing.
- **Inserting the expansion result into the main token buffer**: rejected. The buffer is one contiguous array with many raw pointers into it (the lexer's current and saved positions, `cp_token_cache` in various places, local variables in parser stack frames), and insertion would invalidate them. Use separate buffers plus pushed lexers.
- **The paper's whole macro design** (`__macro` declarations, typed parameters, macro templates, member macros with explicit object parameters, operator macros, query functions on expressions): not done. The user's reason: a macro should get exactly what the compiler sees in the source, that is, tokens.
- **Raw token macros looked up by the type of the receiver** (member macros, ADL): rejected. Raw token macros are looked up only by name; to select by type, use `macro_expr`.
- Schemes proposed in the 2026-11-30 discussion and then dropped; do not revive them without the user's consent:
  - The compiler splitting the arguments at top-level commas into several `token_sequence`s, together with brace stripping, parameter packs, and "the last parameter takes the rest".
  - Using `std::meta::token` parameters to denote parsed expressions.
  - The receiver as the first parameter of a `static consteval` member macro of the class, looked up as "member, ordinary lookup, namespace of the type".
  - `[[=callable_by(op)]]` plus association by namespace.
  - Writing `t![0]` at the call site.
  - `macro_expr`'s `impl` receiving several `std::meta::token` or `info` parameters by argument count.
- **The `expr.!func(...)` prefix marker**: putting `!` before the member name was discussed; the benefit is that the macro name could be a qualified name or a template-id. Rejected: the paper writes calls with a receiver as `obj.name!(...)`, consistent with `name!(...)`, and the spelling at the call site follows the paper.
- **Following EDG's interpolator spellings** (`\[...]`, `\[: :]`, `\{ }`, `\val( )`, `\str( )`): rejected. The interpolator of the target paper prevails: `\(e)` dispatched by type covers the respective uses of these spellings; the paper's equivalent spellings `${e}` / `$e` are also done.

## 10. License

- Code under `gcc/` is GPLv3-or-later, and modifications must be released under the same license.
- libstdc++ and libgcc are GPLv3 plus the GCC Runtime Library Exception; modifications to `<meta>` keep the file header with the exception.
- Keep the original copyright notices and COPYING files; the README states that this is a modified version of GCC.
- When only source is released, public hosting satisfies the obligations.
- When releasing binaries, section 6 of GPLv3 applies: provide, in the same place, the corresponding source of the exact version used to build the binary (tagged), with COPYING and COPYING.RUNTIME attached; if GMP, MPFR and MPC are statically linked, their LGPL requirements also apply.

## 11. Pending

Undecided:

- When queued injection takes effect. The paper does not say. The default is in section 3.1 (injected immediately after the outermost constant evaluation that issued the call ends), to be checked with "barry prototypes".
- That the `impl` of expression macros receives tokens rather than parsed expressions is a default, awaiting the user's confirmation.
- The operator form of expression macros is to be done, decided; the way operands are passed (`receiver` empty, `args` being the tokens of the operands joined by commas) is a default, awaiting the user's confirmation.
- Whether `expr->name!(...)` should let macros distinguish `.` from `->`.
- How to handle an ordinary call without `!` that selects a function with the `macro_expr` annotation. The settled design does not specify this.
- The remaining defaults marked "Unspecified" in section 3, to be checked one by one with "barry prototypes".
- Whether to publish a fork of `gcc-mirror/gcc` on GitHub now.

Decided:

- `$e` / `${e}` are to be done, placed at the end of M2 (decided by the user 2026-11-30).
- `class(metafn)`: `metafn` receives the reflection of the prototype class and returns a `token_sequence`, used as the class body of the real `Name` (settled by the user 2026-11-30, see section 3.4).
- Macro design: raw token macros with a fixed signature plus `macro_expr` expression macros, settled by the user 2026-11-30, see section 3.2.
- Splitting of multiple arguments: the compiler does not split; all tokens in the brackets are passed as `args`, the macro splits itself, and the library provides `split_commas`.
- Strategy when expression position meets tentative parsing: use the approach given by the M2/M3 reconnaissance report, a tentative firewall plus `CPP_PREPARSED_EXPR` (section 8, item 1).
- Whether the four functions of 3.3 have counterparts in the paper: checked; P4380R1 has no functions to retrieve the tokens of function bodies, default arguments or initializers, and the four functions are kept as extensions of this project.
