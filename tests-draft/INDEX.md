# tests-draft index

Draft dejagnu tests for the token-injection project. Target: **P4380R1 "Token Sequence Injection"** (2026-10-22), as laid out in `recon/milestones-r1.md` (M1–M10, X1, X2). The drafts were first written against P3294R2 and converted on 2026-11-30. None of these has been compiled: except for M1, the features do not exist yet. Expect to fix typos, `<meta>` names and diagnostic locations when each milestone lands.

The macro part (M4, M5, M7, M8) does **not** follow the paper. The project owner replaced the paper's `__macro` design on 2026-11-30 with two kinds of macro: raw-token macros (ordinary consteval functions with the fixed signature `(token_sequence receiver, token_sequence args) -> token_sequence`, invoked `name!(...)` or `expr.name!(...)`) and `macro_expr` declarations (a function or operator declaration annotated `[[=std::meta::macro_expr(^^impl)]]`, selected by ordinary overload resolution). The design is summarised under "Open points in the project's own design"; the paper's own forms and the variants the project dropped on the way are kept in `not-planned/`. X2 `class(metafn)` was decided the same day: the metafunction returns the tokens of the class body.

## Conventions

- One directory per milestone: `m1` … `m10` (paper content), `x1`, `x2` (project extensions), `not-planned` (paper content the project does not implement). A test sits in the first milestone at which it should pass. `m3` and later use the M2 library freely (`list_builder`, `+=`, `str_lit`, `tokenize`, `stringize`, token classification).
- Line 1 of every file: `// P4380R1 §<section> — <description>`; `§2` and `§3` mean the introductions of those sections. `, project form (raw-token macro | receiver macro | macro_expr)` after the section marks a test written in the project's deviating macro design. Extensions use `// project extension (plan §3.3) — …` (X1) and `// project extension (milestones-r1.md X2|M4) — …` (X2, and `immediate_injection` in `m4`). A description ending in "(example from P3294R2 §x)" is an R2 example kept as a regression test in R1 spelling.
- Spelling: `^^{ ... }`; only `\(e)` interpolation outside the `m2/interp-dollar-*` tests; `std::meta::id(...)`; types `std::meta::token_sequence` / `std::meta::token` (or `auto` where the paper uses it).
- `m1` is restricted to what M1 implements (`^^{}`, type-dispatched `\(e)`, `std::meta::id`, `==`, `__report_tokens`; the value is still an `info` kind). It never names `token_sequence` or `token`: sequence types are `auto` or `decltype(^^{ })`. `__report_tokens` is an implementation-internal debugging builtin, not in the paper; from M2 on printing is `std::constexpr_print_str(stringize(e))`.
- Flags: `-freflection -ftoken-injection`; plus `-fproc-macro` wherever a macro is invoked (`name!(...)`, the receiver form, a `macro_expr` call or operator: `m4`, `m5`, `m7`, `m8`, macro files of `m6`); plus `-ftoken-reflections` in `x1`; `-freflection -ftoken-injection -fmetaclass` in `x2`.
- Negative tests use `// { dg-error "" }` on the line where the error is expected. For errors inside injected tokens the `dg-error` is on the line where the tokens are written (§2.11: diagnostics point into the literal; for an identifier built with `id(...)`, at the `id` call) and `dg-message "injected here"` on the injecting call. All locations are guesses.
- `not-planned` tests carry `dg-skip-if` and keep the paper's code close to the original.
- No P2806 do-expressions in planned tests. Where the paper uses one, a statement-position expansion is `do { ... } while (false)` completed by the `;` after the invocation, and an expression-position expansion is an immediately-invoked lambda; the file says "adapted". The verbatim forms are in `not-planned/do-expr-macros.C`.
- P2758 (`std::constexpr_print_str`, `std::constexpr_error_str`) is used where the paper uses it, with a `TODO(api)`: its availability in the GCC baseline has not been checked.
- Timing assumption used throughout: queued tokens are injected when the constant evaluation that queued them finishes (the consteval block, or the hook call), in queue order. The paper does not say; every test that depends on it carries a `DECISION NEEDED`.
- Comment markers inside tests:
  - `DECISION NEEDED: <title> — …` — the test encodes a choice that neither the paper nor the milestone table makes. Listed under "Paper ambiguities" or "Open points in the project's own design" below.
  - `TODO(api)` — a `<meta>` name, signature or rule assumed.
  - `TODO(diag)` — diagnostic wording or location assumed.
- Exit examples of each milestone are the files named `exit-*.C`.

## Files

Kind: `C` compile, `R` run, `neg` has expected errors, `D` contains a `DECISION NEEDED`, `skip` not planned. Source: P4380R1 section, or the plan section for extensions.

### M1 — token sequences as values (M1 implementation subset) (31)

| File | Source | Kind | Checks |
|---|---|---|---|
| `m1/concat-no-paste.C` | §2 | C | joining sequences by interpolation keeps token identity; adjacent tokens are never pasted |
| `m1/equality-basic.C` | §2 | C, D | token sequences compare equal iff they hold the same tokens in the same order |
| `m1/equality-whitespace-comments.C` | §2 | C | the contents are lexed: whitespace and comments only separate tokens and do not affect equality |
| `m1/exit-construct-interp-compare-print.C` | §2 | C, **exit** | M1 exit: construct a token sequence, interpolate into it, compare, and print |
| `m1/flag-off.C` | §2 | C, neg | without -ftoken-injection, `^^{` is not a token sequence literal |
| `m1/id-basic.C` | §2.1 | C | std::meta::id(e...) concatenates strings and integers into one identifier token |
| `m1/id-invalid.C` | §2.1 | C, neg, D | std::meta::id must produce something that is a valid identifier |
| `m1/id-string-kinds.C` | §2.1 | C | std::meta::id accepts string literals, std::string_view, identifier_of results and integers, in any mix |
| `m1/interp-dispatch.C` | §2 | C, D | the single interpolator \(e) is dispatched on the type of e: sequence, reflection, other value |
| `m1/interp-eval-time.C` | §2 | C | interpolated expressions are evaluated each time the literal is evaluated, and may use non-constant locals of the enclosing constant evaluation |
| `m1/interp-info-entity.C` | §2 | C | \(r) for a reflection r is ONE token that is the reflected entity; it is used bare, never as [:\(r):] |
| `m1/interp-nested-literal.C` | §3.10 | C, D | a literal written inside another one: an interpolation belongs to the innermost literal that contains it |
| `m1/interp-outside-literal.C` | §2 | C, neg | interpolation exists only inside a token sequence literal |
| `m1/interp-parens-mandatory.C` | §2 | C, neg | the parentheses of \(e) are mandatory; a backslash not followed by `(` is an error, including the old \id and \tokens spellings |
| `m1/interp-parsed-eagerly.C` | §2 | C, neg | the expression inside \(e) is parsed (and names in it looked up) where the literal is written, unlike the surrounding tokens |
| `m1/interp-sequence-basic.C` | §2 | C | \(e) with e a (possibly empty) token sequence expands it in place |
| `m1/interp-sequence-concat.C` | §2 | C | \(e) with e a token sequence inserts its tokens in place; two of them give all tokens of both |
| `m1/interp-value-bad-type.C` | §2 | C, neg, D | \(e) for "anything else" inserts a token meaning the value of e, so e must have a value that a token can hold |
| `m1/interp-value-not-constant.C` | §2 | C, neg | a token sequence literal is a constant expression only if its interpolated expressions are |
| `m1/interp-value.C` | §2 | C, D | \(e) for a value that is not a sequence or a reflection inserts one token whose meaning is the value of e |
| `m1/literal-empty.C` | §2 | C | the empty token sequence is valid and is the identity for sequence interpolation |
| `m1/literal-nested-braces.C` | §2 | C | balanced nested braces are part of the sequence; the outer pair is not |
| `m1/literal-not-parsed.C` | §2 | C | the contents are lexed only: tokens are neither parsed nor looked up where the literal is written |
| `m1/literal-unbalanced-brace-close.C` | §2 | C, neg | the literal ends at the first unmatched closing brace; what follows is ordinary code |
| `m1/literal-unbalanced-brace-open.C` | §2 | C, neg | braces inside a literal must balance: an unpaired opening brace is an error |
| `m1/literal-unbalanced-parens.C` | §2 | C | parentheses and square brackets need not be balanced; code need not be meaningful |
| `m1/literal-whitespace-introducer.C` | §2 | C, D | the introducer is the two tokens `^^` and `{`; whitespace between them is allowed |
| `m1/phase7-macro.C` | §2 | C | token sequences operate after preprocessing: macros are expanded before tokens are captured, and never afterwards |
| `m1/phase7-string-concat.C` | §2 | C | adjacent string literals written in one literal are concatenated (phase 6) before capture; string tokens joined later are not |
| `m1/report-tokens-non-sequence.C` | §2.11 | C, neg | __report_tokens requires a token sequence (implementation-internal debugging builtin, not in the paper) |
| `m1/report-tokens.C` | §2.11 | C | __report_tokens(e) prints a token sequence during constant evaluation (implementation-internal debugging builtin, not in the paper) |

### M2 — type model and library (34)

| File | Source | Kind | Checks |
|---|---|---|---|
| `m2/concat-plus-no-paste.C` | §2 | C | concatenation with + / += never pastes tokens: sequences operate after preprocessing, there is no `##` |
| `m2/concat-plus.C` | §4.1 | C | concatenation with + and +=: all five forms (sequence/sequence, sequence/token, token/sequence) |
| `m2/dollar-paper-forms.C` | §4.2 | C, D | the paper's uses of the $ spelling (§2.10 bitmask operators, §3.4 fun, §3.11 defer) as token-value checks |
| `m2/equality-seq-token.C` | §4.1 | C, D | operator== between two sequences and between a sequence and a single token |
| `m2/exit-poem.C` | §2 | C, **exit** | M2 exit: the `poem` example, indexing, subseq, size and equality exactly as the paper has them |
| `m2/id-token.C` | §2.1 | C, D | std::meta::id(Ts const&...) returns one std::meta::token whose kind is identifier |
| `m2/interp-convertible.C` | §2 | C, D | interpolation dispatch looks at conversions: a type convertible to token_sequence takes case 1, else convertible to info takes case 2 |
| `m2/interp-dollar-braces.C` | §4.2 | C, neg | ${e} is an equivalent spelling of \(e): same type dispatch, same result, for an arbitrary expression e |
| `m2/interp-dollar-escape.C` | §4.2 | C, neg, D | \$e inside a literal is the ordinary identifier `$e` (one that starts with a dollar sign), not an interpolation |
| `m2/interp-dollar-ident.C` | §4.2 | C, neg, D | $e without braces interpolates a single identifier expression; the interpolation ends where the identifier ends |
| `m2/interp-dollar-nested-and-pack.C` | §4.2 | C, neg, D | the $ spelling with nested literals (binds to the innermost literal, §3.10) and with pack expansion |
| `m2/interp-dollar-outside-literal.C` | §4.2 | C, neg, D | `$` is special only inside a token sequence literal; everywhere else it keeps its existing meaning as an identifier character |
| `m2/interp-pack-neg.C` | §2 | C, neg | ill-formed pack interpolations: `...` with no pack, an unexpanded pack, a separator that is not interpolable |
| `m2/interp-pack-sep.C` | §2 | C, D | pack interpolation with a separator: \(e...; sep), where sep is any interpolable value |
| `m2/interp-pack.C` | §2 | C, D | pack expansion inside an interpolation: \(e...) interpolates every element, delimited by commas |
| `m2/interp-token-operators-punctuator.C` | §2 | C, D | interpolation dispatch case 3: a std::meta::token, std::meta::operators or std::meta::punctuator interpolates to that token |
| `m2/list-builder.C` | §2.1 | C | std::meta::list_builder: delimited concatenation that skips empty pieces and converts to token_sequence |
| `m2/literal-requires-meta.C` | §2 | C, neg | <meta> must be included in order to write any token sequence literal |
| `m2/literal-type.C` | §2 | C | a token sequence literal is a prvalue of class type std::meta::token_sequence; its elements are the scalar type std::meta::token |
| `m2/print-stringize.C` | §2.11 | C | std::constexpr_print_str(stringize(e)) prints a token sequence during constant evaluation |
| `m2/seq-access.C` | §4.1 | C, D | token_sequence element access: size, empty, operator[], front, back, data |
| `m2/seq-ctors.C` | §4.1 | C | token_sequence constructors: default, initializer_list<token>, explicit from a range of token |
| `m2/seq-iteration.C` | §4.1 | C | iterating a token_sequence: range-for, begin()/end() as token const*, pointer arithmetic, std::ranges algorithms |
| `m2/seq-subseq.C` | §4.1 | C, D | token_sequence::subseq(pos, n = npos) returns a slice as a new token_sequence |
| `m2/seq-value-semantics.C` | §2 | C | token_sequence is a value type: every copy is independent |
| `m2/split-commas.C` | §3.12 | C | the user-written split_commas / is / expand helpers of the using_ example, as plain consteval functions over literals |
| `m2/str-lit.C` | §2.2 | C, D | std::meta::str_lit(Ts const&...) concatenates its arguments into one string-literal token |
| `m2/stringize.C` | §2.3 | C, D | std::meta::stringize(token_sequence) and stringize(token) return the text as a char const* |
| `m2/token-identifier-of.C` | §4.1 | C | identifier_of(token) returns the spelling of an identifier token as a string_view |
| `m2/token-kind.C` | §4.1 | C, D | token_kind_of(token) classifies a token: identifier, keyword, literal, punctuator, annotation, unknown |
| `m2/token-operator-of.C` | §4.1 | C, D | operator_of(token) returns the std::meta::operators enumerator of an operator token |
| `m2/token-punctuator.C` | §4.1 | C, D | punctuator_of(token), enum class punctuator and symbol_of(punctuator) |
| `m2/token-queries-neg.C` | §4.1 | C, neg, D | identifier_of / operator_of / punctuator_of on a token of the wrong kind |
| `m2/tokenize.C` | §2.3 | C, D | std::meta::tokenize(Ts const&...) lexes text built from its arguments into a token_sequence |

### M3 — queued injection (40)

| File | Source | Kind | Checks |
|---|---|---|---|
| `m3/exit-iterator-interface.C` | §2.4 | R, **exit** | M3 exit: iterator_interface on non-template classes, direct path and adaptor path |
| `m3/exit-literal-testing.C` | §2.3 | R, **exit** | M3 exit: literal testing — tokenize suffixed literals, stringize the calls, queue test statements into main |
| `m3/forwarding-members.C` | §2.1 | R | build parameter and argument lists piecewise with list_builder, optional `const` token (example from P3294R2 §4.11) |
| `m3/getter.C` | §2 | R | the make_getter example: queue a member function into a class body (old plan §3.1 example, new spelling) |
| `m3/inject-access-specifier.C` | §2.5 | C, neg | access specifiers in injected tokens stay in effect after the injection |
| `m3/inject-conditional.C` | §2.4 | C | conditional injection decided by ordinary `if` (the enable_if idea of P3294R2 §4.7, non-template form) |
| `m3/inject-diag-location.C` | §2.11 | C, neg | errors in injected code point at the token inside the literal; for an identifier built with id(...), at the id call |
| `m3/inject-ill-formed.C` | §2.11 | C, neg | ill-formed tokens are diagnosed at injection, at the offending token inside the literal, with a pointer back to the injection |
| `m3/inject-info-entity-not-keyword.C` | §2 | C, neg, D | \(^^int) is the type int, not the keyword `int`; \(^^std::vector<int>) is one token, not the tokens of its spelling |
| `m3/inject-info-entity-positions.C` | §2 | C | a bare \(r) with r a reflection is a token that IS the entity: type-name, template-name, member after `.`, nested-name-specifier head, expression |
| `m3/inject-lookup-at-injection.C` | §2 | C | plain tokens are only lexed where written; name lookup happens in the injection context (unhygienic) |
| `m3/inject-members-of-incomplete.C` | §2.4 | C | members_of on a class that is still being defined observes the members declared so far |
| `m3/inject-multi-decl.C` | §2.4 | C | several declarations in one injected sequence |
| `m3/inject-nested-consteval-block.C` | §4.1 | C, D | injected tokens that themselves contain a consteval block which queues more |
| `m3/inject-never-injected-ok.C` | §2 | C | a token sequence that is never injected is never parsed or checked |
| `m3/inject-no-repreprocess.C` | §2 | C, neg | token sequences operate after preprocessing: a macro name captured alone is just an identifier at injection |
| `m3/inject-partial-pieces.C` | §2 | C | sequences that are unbalanced in ( ) on their own can be completed later and then injected |
| `m3/inject-specialization.C` | §2.2 | C, neg | explicit and partial specializations of a template injected into its namespace with queue_injection(ns, ts) |
| `m3/inject-string-no-concat.C` | §2 | C, neg | two string-literal tokens joined by interpolation or + are not concatenated at injection (translation phase 6 is over) |
| `m3/inject-value-roundtrip.C` | §2 | C, D | values interpolated with \(e) come back with the same type and value after injection |
| `m3/postfix-increment-context.C` | §4.1 | R | postfix increment; the target class is obtained from the injection context (example from P3294R2 §4.7) |
| `m3/postfix-increment.C` | §2.4 | R | postfix increment generated from the existing prefix increment |
| `m3/property-nontemplate.C` | §2 | R | the property example: member, getter and setter queued separately (example from P3294R2 §4.7) |
| `m3/queue-block-scope-statements.C` | §2.3 | R | injecting non-declaration statements into a function body |
| `m3/queue-block-scope.C` | §2.3 | R | queue_injection from a block-scope consteval block injects into the function body |
| `m3/queue-end-of-block.C` | §4.1 | C, D | queued tokens are injected when the consteval block finishes, not at the call, and they land where the block stands |
| `m3/queue-namespace-scope.C` | §4.1 | C | queue_injection(ts) from a namespace-scope consteval block injects at namespace scope |
| `m3/queue-non-sequence.C` | §4.1 | C, neg | queue_injection takes a std::meta::token_sequence; reflections and strings are not accepted |
| `m3/queue-not-visible-in-block.C` | §4.1 | C, neg, D | a name declared by queued tokens cannot be used later in the same consteval block |
| `m3/queue-ns-from-class.C` | §4.1 | C, D | queue_injection(ns, ts) called from a consteval block inside a class or function body |
| `m3/queue-ns-neg.C` | §4.1 | C, neg | queue_injection(target_ns, ts): the first argument must reflect a namespace, the second is a token sequence |
| `m3/queue-ns-outside-block.C` | §4.1 | C, neg, D | queue_injection(ns, ts) from a constant evaluation that is not a consteval block |
| `m3/queue-ns-paper-example.C` | §4.1 | R, D | introductory example using both queue_injection overloads (example from P3294R2 §4.4) |
| `m3/queue-ns-targets.C` | §4.1 | C | queue_injection(ns, ts) targets: global, nested, alias, enclosing namespace, parent_of(entity); lookup is done from the target |
| `m3/queue-ns-timing.C` | §4.1 | C, D | queue_injection(ns, ts) is queued, not immediate: nothing is injected until the consteval block finishes |
| `m3/queue-order.C` | §4.1 | C | queued sequences are injected in the order they were queued |
| `m3/queue-outside-consteval-block.C` | §4.1 | C, neg, D | queue_injection with no enclosing consteval block |
| `m3/queue-per-block.C` | §4.1 | C, D | the queue belongs to one consteval block's evaluation; each block injects into its own context |
| `m3/simple-example-queue-only.C` | §4.1 | R | introductory example with the one-argument queue_injection only (example from P3294R2 §4.4) |
| `m3/tuple-nontemplate.C` | §2 | C | the Tuple storage example, without the template (example from P3294R2 §4.7) |

### M4 — raw-token macros, `name!(...)` (project form) (37)

| File | Source | Kind | Checks |
|---|---|---|---|
| `m4/args-unsplit.C` | §3.6 (project form) | C, neg | the compiler never splits: empty contents, commas and braces all arrive in the one `args` sequence, and `receiver` is empty for name!(...) |
| `m4/assert-eq.C` | §3.6 (project form) | R | M4 exit: assert_eq!(a, b), a statement macro that splits its tokens at the top-level comma itself |
| `m4/exit-defer.C` | §3.11 (project form) | R, **exit** | M4 exit: defer!{ ... }; a statement macro that expands to a scope guard |
| `m4/exit-define-op.C` | §3.6 (project form) | C, **exit** | M4 exit: define_op!(left_shift, x << y); a declaration macro with two arguments |
| `m4/exit-fwd.C` | §3.1 (project form) | C, **exit** | M4 exit: `fwd`, forwarding without std::forward |
| `m4/exit-lambda.C` | §3.4 (project form) | R, **exit** | M4 exit: λ!(_1.y < _2.y), an abbreviated lambda whose arity is read from its tokens |
| `m4/exit-using.C` | §3.12 (project form) | C, **exit** | M4 exit: using_!(lib::{a, b}); grouped using-declarations, parsed by the macro itself |
| `m4/exit-vec.C` | §3.9 (project form) | R, **exit** | M4 exit: vec!{ a, b, }, a variable number of items split by the macro itself |
| `m4/immediate-block-scope.C` | milestones-r1.md M4 | R, D | std::meta::immediate_injection(ts) in a consteval block at block scope: statements and local declarations |
| `m4/immediate-class-scope.C` | milestones-r1.md M4 | C, D | std::meta::immediate_injection(ts) in a consteval block at class scope: the members exist before the call returns |
| `m4/immediate-declare-then-use.C` | milestones-r1.md M4 | C, D | a declaration injected with immediate_injection is usable later in the same consteval block: reflected, queried, and named by later injections |
| `m4/immediate-namespace-scope.C` | milestones-r1.md M4 | C, neg, D | std::meta::immediate_injection(ts) in a consteval block at namespace scope |
| `m4/immediate-neg.C` | milestones-r1.md M4 | C, neg, D | errors in tokens given to immediate_injection: reported at the literal with a note at the call; what the rest of the block does afterwards |
| `m4/immediate-vs-queue-order.C` | milestones-r1.md M4 | C, neg, D | immediate_injection against queue_injection in one consteval block: immediate tokens land at the call, queued ones when the block finishes |
| `m4/invoke-brackets.C` | §3.9 (project form) | C, neg | a macro can be invoked with ( ), [ ] or { }; the bracket kind makes no difference to what the macro receives |
| `m4/lambda-fun-arrow.C` | §3.4 (project form) | R | fun!(p => p.x) and fun!((l, r) => l.y < r.y): a lambda macro that parses its own tokens |
| `m4/macro-decl-position.C` | §3.6 (project form) | C | macro invocations in declaration position: namespace scope and class scope |
| `m4/macro-error.C` | §3.4 (project form) | C, neg | a macro reports failure by throwing or with std::constexpr_error_str; the invocation is then ill-formed |
| `m4/macro-expr-position.C` | §3 (project form) | C | macro invocations in assorted expression positions |
| `m4/macro-in-queued-tokens.C` | §3.6 (project form) | C | macro invocations inside tokens injected by queue_injection |
| `m4/macro-partial-build.C` | §2 (project form) | C | a macro that builds its expansion piecewise from sequences that are unbalanced in ( ) |
| `m4/macro-qualified-name.C` | §3 (project form) | C, neg, D | invoking a macro through a qualified name: ns::name!(...) |
| `m4/macro-raw-args.C` | §3 (project form) | C, neg | everything between the brackets reaches the function as one sequence of unparsed tokens |
| `m4/macro-rescan.C` | §3.2 (project form) | C | an expansion that itself contains macro invocations is processed for them |
| `m4/macro-scoping.C` | §3 (project form) | C, neg, D | the name before `!` is found by ordinary function-name lookup |
| `m4/macro-stmt-decl-visible.C` | §3.11 (project form) | R | declarations introduced by a statement macro are visible to the statements that follow |
| `m4/macro-stmt-position.C` | §3.11 (project form) | R | a macro invocation at the start of a statement, whatever it expands to |
| `m4/macro-unhygienic.C` | §3.4 (project form) | R | macros are unhygienic: names in the argument can bind to declarations the macro introduces |
| `m4/macro-whitespace.C` | §3 (project form) | C, neg, D | the invocation is the tokens name, `!`, opening bracket |
| `m4/neg-flag-off.C` | §3 (project form) | C, neg | the `name!(...)` syntax is only recognised with -fproc-macro |
| `m4/neg-incomplete-decl.C` | §3.6 (project form) | C, neg, D | an expansion in declaration position that does not form declarations |
| `m4/neg-incomplete-expr.C` | §3 (project form) | C, neg, D | an expansion in expression position that does not parse there |
| `m4/neg-incomplete-stmt.C` | §3.11 (project form) | C, neg, D | in statement position an expansion can neither leave a bracket open nor close one it did not open |
| `m4/neg-not-a-macro.C` | §3 (project form) | C, neg, D | what `name!(...)` rejects: names that are not functions with the macro signature (token_sequence receiver, token_sequence args) -> token_sequence |
| `m4/neg-unbalanced-args.C` | §3 (project form) | C, neg, D | delimiters in a macro argument must balance |
| `m4/not-a-macro-call.C` | §3 (project form) | C | existing uses of `!` followed by a bracket keep their meaning |
| `m4/precedence-pitfall.C` | §3 (project form) | C | arguments and expansions are raw tokens: id!(1 + 2) * 3 is 7 unless the macro parenthesizes |

### M5 — macro companion queries and `split_commas` (project form) (7)

| File | Source | Kind | Checks |
|---|---|---|---|
| `m5/check-token-walk.C` | §3.2 (project form) | R | check!(a == b) on raw tokens: reports the argument's text and location and decomposes a top-level comparison found in its tokens |
| `m5/exit-assert-text.C` | §3.2 (project form) | R, **exit** | M5 exit: an assertion macro that, on failure, reports source_text_of and source_location_of of its argument |
| `m5/macro-expansion-context.C` | §3.5 (project form) | C, neg, D | macro_expansion_context() reflects the function, class or namespace that a `name!(...)` expansion lands in |
| `m5/query-source-location.C` | §3.2 (project form) | C, neg, D | source_location_of(ts) is the location of a macro argument at the invocation; interpolating it yields a std::source_location value |
| `m5/query-source-text.C` | §3.2 (project form) | C, neg, D | source_text_of(ts) is the spelling of a macro argument as written at the invocation |
| `m5/raw-args-pitfalls.C` | §3.3 (project form) | R | what raw-token arguments do NOT guarantee: single evaluation, hygiene, precedence |
| `m5/split-commas.C` | §3.12 (project form) | C, neg, D | std::meta::split_commas(ts): the pieces of a sequence between its top-level commas |

### M6 — templates (15)

| File | Source | Kind | Checks |
|---|---|---|---|
| `m6/enable-if-entity-token.C` | §2 | C | enable_if with the type carried into the tokens as an interpolated reflection (example from P3294R2 §4.7) |
| `m6/enable-if.C` | §2.1 | C, D | enable_if whose injected tokens name the template parameter directly (example from P3294R2 §4.7) |
| `m6/exit-fwd-in-template.C` | §3.1 (project form) | C, neg, **exit** | M6 exit: `fwd!(x)` used inside templates; the expansion happens at the template definition and yields dependent code |
| `m6/exit-type-erasure.C` | §2.1 | R, **exit** | M6 exit: type erasure, DynRef<Interface> generated by consteval blocks in a class template |
| `m6/explicit-and-partial-spec.C` | §2.1 | C | each specialization runs its own consteval blocks: primary, partial and explicit |
| `m6/function-template-block-inject.C` | §2.3 | R, D | block-scope injection when a function template is instantiated |
| `m6/function-template-nondependent-block.C` | §2.3 | R, D | a consteval block inside a function template that depends on no template parameter |
| `m6/interp-dependent.C` | §2 | C | inside a template, interpolated expressions take part in substitution; plain tokens do not |
| `m6/literal-in-template.C` | §2 | C | token sequence literals written inside templates |
| `m6/macro-in-template.C` | §3 (project form) | C, neg, D | a macro invocation inside a template is expanded once, at the template definition |
| `m6/member-functions.C` | §2.1 | R | member function definitions, nested classes and member templates injected into a class template |
| `m6/property-template.C` | §2.1 | R | a property helper (member, getter, setter) used from a class template (example from P3294R2 §4.7) |
| `m6/template-late-name-lookup.C` | §2.1 | C, neg | names injected at instantiation are invisible to the template's own non-dependent code |
| `m6/tuple-late-instantiation.C` | §2.1 | R | a class template first instantiated after the translation unit has been parsed still gets its injection |
| `m6/tuple.C` | §2.1 | R | Tuple<Ts...>: storage injected into a class template (example from P3294R2 §4.7) |

### M7 — receiver form `expr.name!(...)` of raw-token macros (project form) (8)

| File | Source | Kind | Checks |
|---|---|---|---|
| `m7/arrow-form.C` | §3.10 (project form) | C, neg, D | expr->name!(...): the receiver is the tokens left of the arrow; the macro decides whether to dereference |
| `m7/exit-logger.C` | §3.10 (project form) | R, **exit** | M7 exit: Logger with one macro per LogLevel, log.debug!("x={}", x), also on a type-dependent object in a template |
| `m7/neg-flag-off.C` | §3.10 (project form) | C, neg | obj.name!(...) and ptr->name!(...) are recognised only with -fproc-macro |
| `m7/neg-forms.C` | §3.10 (project form) | C, neg | receiver-form errors: unknown name, not a macro, qualified name, a receiver that does not parse, a macro that needs a receiver invoked without one |
| `m7/receiver-basic.C` | §3.10 (project form) | C, D | expr.name!(...) and expr->name!(...): `receiver` is the tokens of the postfix-expression left of the dot or arrow, as written |
| `m7/receiver-evaluation.C` | §3.3 (project form) | R, neg, D | the receiver is tokens: it is evaluated as many times as the macro pastes it, zero, one or several |
| `m7/receiver-in-template.C` | §3.10 (project form) | C, neg | t.name!(...) inside a template, with a type-dependent t, is expanded when the template is parsed |
| `m7/receiver-lookup.C` | §3.10 (project form) | C, neg, D | in expr.name!(...) the name is found by ordinary name lookup from the point of use, never as a member of the receiver's type |

### M8 — `macro_expr`: macros selected by overload resolution, incl. operators (project form) (13)

| File | Source | Kind | Checks |
|---|---|---|---|
| `m8/basic.C` | §3 (project form) | C, neg, D | a function declaration annotated macro_expr: f!(args) and obj.f!(args) select the declaration like a call, then impl(receiver, args) is evaluated on the tokens and its result is parsed as one expression |
| `m8/dependent.C` | §3.10 (project form) | C, neg, D | a macro_expr call that depends on a template parameter: the declaration is selected, and the impl evaluated, at instantiation |
| `m8/exit-debug-overload.C` | §3.10 (project form) | R, D, **exit** | M8 exit: one name `debug`, several annotated declarations, the implementation chosen by argument type; Logger's `debug` declared in the class and outside it |
| `m8/exit-tuple-index.C` | §3.4 (project form) | C, neg, D, **exit** | macro_expr on operator[]: `elems[0]` on a tuple-like type expands to std::get<0>(elems) |
| `m8/neg-declaration.C` | §3 (project form) | C, neg, D | errors at an annotated declaration: return type other than decltype(auto), a body, an impl without the macro signature, the annotation on a non-function |
| `m8/neg-flag-off.C` | §3 (project form) | C, neg | without -fproc-macro there is no `!` call and no expansion through an annotated operator; an annotated declaration is an ordinary undefined function |
| `m8/neg-use.C` | §3 (project form) | C, neg, D | errors at a use: an annotated function called without `!`, `!` selecting an unannotated function, an expansion that is not one expression, an impl that throws |
| `m8/operator-binary.C` | §3.4 (project form) | R, neg, D | macro_expr on a binary operator declaration: short-circuiting `or` / `and` for a user type; the call site writes the operator, no `!` |
| `m8/operator-in-template.C` | §3.4 (project form) | R, D | an annotated operator used in a template: with dependent operands the selection and the expansion happen at instantiation |
| `m8/operator-overloads.C` | §3.4 (project form) | C, neg, D | annotated operators take part in ordinary operator overload resolution: selected by operand type, mixed with unannotated and built-in candidates, found by ADL |
| `m8/operator-unary.C` | §3.4 (project form) | C, neg, D | macro_expr on unary operator declarations (prefix, postfix, member and non-member) |
| `m8/overloads.C` | §3.1 (project form) | C, neg, D | selection among annotated declarations is ordinary overload resolution: argument types, templates and deduction, constraints, cv/ref-qualifiers, ADL |
| `m8/path-selection.C` | §3 (project form) | C, neg, D | which kind of macro an invocation is: macro_expr when the arguments parse as expressions and lookup finds an annotated declaration, otherwise a raw-token macro (M4 / M7) |

### M9 — annotation hooks (12)

| File | Source | Kind | Checks |
|---|---|---|---|
| `m9/exit-bitmask.C` | §2.10 | C, D, **exit** | M9 exit: an annotation on an enum whose on_complete hook generates the bitmask operators |
| `m9/exit-eq.C` | §2.6 | C, **exit** | M9 exit: Eq as a metaclass, inject_members generates operator== and operator!= |
| `m9/hook-annotation-data.C` | §2.2 | C | the annotation is a value: a hook can read data members of the annotation object it is called on |
| `m9/hook-class-template.C` | §2.6 | C, D | hooks on a class template: inject_members and on_complete run for each specialization as it is instantiated |
| `m9/hook-enum.C` | §2.10 | C, D | on_complete on an enumeration: the hook receives the completed enum and can generate code from its enumerators |
| `m9/hook-order.C` | §2.5 | C, neg, D | order of hooks: several annotations on one class, and the three kinds of hook relative to each other |
| `m9/hook-static-and-const.C` | §2.2 | C, D | hooks may be const member functions (§2.2, §2.5, §2.6) or static member functions (§2.10); an annotation type may define any subset of them |
| `m9/hook-timing.C` | §2.5 | C, D | when each hook runs: inject_members before the closing brace, on_complete at completion, on_template_defined at the template definition |
| `m9/inject-members-bindings.C` | §2.5 | R | inject_members returns the tokens to add to the class: structured bindings with a member get |
| `m9/neg-hook-signature.C` | §2.5 | C, neg, D | malformed hooks and ill-formed hook output are diagnosed at the annotated entity |
| `m9/on-complete-formatter.C` | §2.2 | R, D | on_complete hook injects an explicit std::formatter specialization into namespace std |
| `m9/on-template-defined-bindings.C` | §2.5 | R, D | on_template_defined hook injects tuple_size/tuple_element partial specializations into std and get into the template's namespace |

### M10 — declaration cloning (13)

| File | Source | Kind | Checks |
|---|---|---|---|
| `m10/argument-list-for.C` | §2.8 | C, neg, D | argument_list_for(d): the clone's parameter names as a call argument list, forwarding by default |
| `m10/bindings-clone-head.C` | §2.9 | R | push-based structured bindings for any template shape: on_template_defined clones the template head with declaration_of |
| `m10/clone-naming.C` | §2.7 | C, neg, D | clone_naming: replacement name, template parameter prefix and parameter prefix of a cloned declaration |
| `m10/declaration-of-basic.C` | §2.7 | C, D | declaration_of(fn) returns a reflection of a cloned declaration, interpolated as one token in declarator position: \(d) { body } |
| `m10/exit-logging-vector.C` | §2.7 | R, **exit** | M10 exit: LoggingVector<T> clones every named member function (template) of std::vector<T> with declaration_of and forwards with forwarding_call_for |
| `m10/exit-mocking.C` | §2.8 | R, **exit** | M10 exit: mock<I> overrides every virtual function of I from a cloned declaration (make_override, make_noexcept, argument_list_for) |
| `m10/forwarding-call-for.C` | §2.7 | R, D | forwarding_call_for(d, receiver): the complete call of the cloned member on a receiver, with cv/ref cast and explicit template arguments |
| `m10/is-declaration-spec.C` | §4.1 | C, neg, D | is_declaration_spec(r): true exactly for reflections produced by declaration_of and its transformations |
| `m10/make-noexcept.C` | §2.8 | C, neg, D | cloning a declaration strips noexcept; make_noexcept(d) declares the clone noexcept |
| `m10/make-override.C` | §2.8 | C, neg, D | make_override(d): a new declaration description that is declared `override`; not available for templates |
| `m10/neg-declaration-of.C` | §2.7 | C, neg, D | limits of declaration cloning: what declaration_of rejects, and where a declaration description may be interpolated |
| `m10/template-argument-list-for.C` | §2.9 | C, D | template_argument_list_for(d): the clone's template parameter names as an argument list; refused for a non-terminal pack |
| `m10/template-parameter-list-for.C` | §2.9 | C, neg, D | template_parameter_list_for(d): the template parameters of a cloned declaration as tokens, with or without default arguments |

### X1 — token reflection (project extension, plan §3.3) (15)

| File | Source | Kind | Checks |
|---|---|---|---|
| `x1/default-argument-neg.C` | plan §3.3 | C, neg | default_argument_of throws std::meta::exception when there is no default argument, and rejects non-parameters |
| `x1/default-argument-redecl.C` | plan §3.3 | C, D | default arguments added by a later redeclaration |
| `x1/default-argument.C` | plan §3.3 | C | default_argument_of(p): the tokens after `=`, without the `=` |
| `x1/default-initializer-neg.C` | plan §3.3 | C, neg, D | default_initializer_of throws when the member has no initializer or is not a non-static data member |
| `x1/default-initializer.C` | plan §3.3 | C | default_initializer_of(m): `= e` yields e; `{ ... }` yields the braces and all |
| `x1/exit-logging-wrapper.C` | plan §3.3 | R, **exit** | X1 exit: take a function's body with function_body_of, wrap it in logging, and inject the result as another function |
| `x1/exit-move-initializers.C` | plan §3.3 | R, **exit** | X1 exit: carry a class's default member initializers and its constructors' mem-initializer-lists over to another class |
| `x1/function-body-neg.C` | plan §3.3 | C, neg | function_body_of throws for functions without a written body (declared only, = default, = delete, implicit) and for non-functions |
| `x1/function-body-try-block.C` | plan §3.3 | C | function-try-block: function_body_of returns `try` through the last handler; for a constructor that includes the mem-initializer-list |
| `x1/function-body.C` | plan §3.3 | C | function_body_of(f): the function body including its outermost braces |
| `x1/headers-and-lambdas.C` | plan §3.3 | C, D | "only entities written in the current translation unit": #include'd text counts; lambdas; bodies that contain token sequence literals |
| `x1/member-initializers-neg.C` | plan §3.3 | C, neg, D | member_initializers_of: non-constructors and constructors without a written definition |
| `x1/member-initializers.C` | plan §3.3 | C | member_initializers_of(ctor): the mem-initializer-list after `:`, without the `:` and the body; empty when there is none |
| `x1/neg-flag-off.C` | plan §3.3 | C, neg | the four token-reflection functions exist only with -ftoken-reflections |
| `x1/templates.C` | plan §3.3 | C, neg, D | for a template specialization the tokens of the template definition are returned unsubstituted; reinjecting them is unhygienic |

### X2 — `class(metafn) Name { }` (project extension) (12)

| File | Source | Kind | Checks |
|---|---|---|---|
| `x2/basic.C` | milestones-r1.md X2 | R, D | class(metafn) Name { }: the written body is parsed as a hidden prototype class, metafn(^^prototype) returns tokens, and those tokens are parsed as the body of the real class Name |
| `x2/chain.C` | milestones-r1.md X2 | C, neg, D | class(a, b) Name { }: metafunctions chain left to right; the output of one is parsed as a new hidden prototype class that is passed to the next |
| `x2/class-head-extras.C` | milestones-r1.md X2 | C, neg, D | parts of a class-head the milestone does not mention: base-clause, `final`, attributes, declarators after `}` |
| `x2/exit-interface.C` | milestones-r1.md X2 | R, **exit** | X2 exit: P0707's `interface`: every member function becomes pure virtual and a virtual destructor is added |
| `x2/interface-rejects-data.C` | milestones-r1.md X2 | C, neg, D | a metafunction can reject a prototype (P0707 `interface` rule); the failure is reported at the class |
| `x2/neg-flag-off.C` | milestones-r1.md X2 | C, neg | class(metafn) is only recognised with -fmetaclass |
| `x2/neg-forms.C` | milestones-r1.md X2 | C, neg, D | `class(metafn) Name;` is an error (an ordinary forward declaration is the way); other shapes the milestone does not list |
| `x2/neg-metafn.C` | milestones-r1.md X2 | C, neg, D | the parentheses hold names of consteval functions from std::meta::info to std::meta::token_sequence; what the function returns must parse as a class body |
| `x2/proto-is-separate.C` | milestones-r1.md X2 | C, neg, D | the prototype is a type of its own: a reflection of it interpolated into the returned body still means the prototype; the final class is reached by writing its name, id(identifier_of(proto)) |
| `x2/proto-properties.C` | milestones-r1.md X2 | C, neg, D | the prototype is a complete class that no name lookup finds; the metafunction runs once, right after `}` |
| `x2/qualified-metafn.C` | milestones-r1.md X2 | C, neg | the name in parentheses may be qualified; ordinary lookup from the point of the class definition |
| `x2/scopes.C` | milestones-r1.md X2 | R, neg, D | class(metafn) definitions in scopes other than a namespace: nested and local classes |

### not-planned (11)

| File | Source | Kind | Checks |
|---|---|---|---|
| `not-planned/abandoned-variants.C` | §3 (project form) | skip | macro designs the project discussed and dropped: compiler-side argument splitting, token-per-argument expression macros with queries, member receiver macros, macro_receiver(), callable_by, t![0] |
| `not-planned/conditional-data-members.C` | §3.13 | skip | conditional data members: maybe!(B, int sometimes); and macro expansion inside a mem-initializer-list |
| `not-planned/do-expr-macros.C` | §3.2 | skip | the paper's macros whose expansion is a P2806 do expression, verbatim: check (§3.2), fun (§3.4), vec (§3.9) |
| `not-planned/member-macro-explicit-object.C` | §3.10 | skip | member macros declared with an explicit object parameter (this Logger& self), the paper's Logger exactly as written |
| `not-planned/metaclass-class-template.C` | X2, postponed | skip, D | template <...> class(metafn) Name { }: per instantiation, the prototype class is instantiated, metafn runs, and the returned tokens are parsed during that instantiation |
| `not-planned/metaclass-returns-reflection.C` | earlier X2 design | skip | class(metafn) where the metafunction returns a REFLECTION of a class and Name becomes an alias for it |
| `not-planned/operator-macro-ranges-begin.C` | §3.8 | skip | operator macro in the paper's form: ranges::begin as `template <class R> __macro operator()(this begin_fn, R&& r)` |
| `not-planned/operator-macro-short-circuit.C` | §3.7 | skip | operator macros in the paper's form: operator or / operator and with `this Bool self` and a typed `bool rhs` |
| `not-planned/operator-macro-tuple-index.C` | §3.7 | skip | operator macro in the paper's form: my_tuple::operator[] with `this Self&& self` and a typed `size_t idx` |
| `not-planned/paper-macro-forms.C` | §3 | skip | the paper's macro declarations as written: __macro id(int x), both fwd forms (§3.1), the double-evaluation error (§3.3), define_op (§3.6), vec (§3.9) |
| `not-planned/try-do-expr.C` | §3.5 | skip | try_!: a control-flow macro (P2561) built on a P2806 do expression and macro_expansion_context() |

## Paper examples: where they are

| P4380R1 | Test | Note |
|---|---|---|
| §2 intro `poem` | `m2/exit-poem.C` (also `m1/literal-not-parsed.C`) | as written |
| §2.1 type erasure `DynRef` | `m6/exit-type-erasure.C` | as written; no `[[clang::lifetimebound]]`, string stream instead of `cout` |
| §2.1 `list_builder` | `m2/list-builder.C` | |
| §2.2 formatting (`on_complete`) | `m9/on-complete-formatter.C` | |
| §2.3 literal testing | `m3/exit-literal-testing.C` | **deviates**: `ul` against `ull` instead of `__uwb` (the fork judged g++ has no `_BitInt` in C++), `lp64` only, counter instead of `std::print` |
| §2.4 iterator interface | `m3/exit-iterator-interface.C` | non-template classes; needs `members_of` on a class being defined (`m3/inject-members-of-incomplete.C`) |
| §2.5 structured bindings | `m9/on-template-defined-bindings.C`, `m9/inject-members-bindings.C` | both versions |
| §2.6 `Eq` | `m9/exit-eq.C` | as written |
| §2.7 logging vector | `m10/exit-logging-vector.C` | as written over `std::vector<T>`; asserts the paper's `calls[...]` indices, so it depends on the standard library's member list |
| §2.8 mocking | `m10/exit-mocking.C` | as written |
| §2.9 bindings with cloned head | `m10/bindings-clone-head.C` | needs M9 hooks |
| §2.10 bitmask | `m9/exit-bitmask.C` | `\(ty)` spelling; annotation type in a user namespace; the `$` shapes are compared as values in `m2/dollar-paper-forms.C` |
| §2.11 debugging | `m3/inject-diag-location.C`, `m2/print-stringize.C` | |
| §3 intro `id` | `m8/basic.C` (`macro_expr`), `m4/precedence-pitfall.C` (raw tokens); paper form in `not-planned/paper-macro-forms.C` | a `macro_expr` expansion is one expression (`id!(1 + 2) * 3` is 9) but arguments are not converted (`id!(2L)` is `long`); a raw-token macro gives 7 unless it parenthesizes |
| §3.1 `fwd` | `m4/exit-fwd.C`, `m6/exit-fwd-in-template.C` | the untyped body as a raw-token macro; typed form in `not-planned/paper-macro-forms.C` |
| §3.2 `check` | `m5/exit-assert-text.C` (M5 exit, prints `source_text_of`), `m5/check-token-walk.C` | project form: decomposition by walking tokens; paper form in `not-planned/do-expr-macros.C` |
| §3.3 double evaluation | `not-planned/paper-macro-forms.C`; `m5/raw-args-pitfalls.C` shows the project behaviour | the project has no such error: macros see tokens |
| §3.4 `λ`, `fun` | `m4/exit-lambda.C`, `m4/lambda-fun-arrow.C` | `fun` adapted (no do-expression); verbatim in `not-planned/do-expr-macros.C` |
| §3.5 `try_` | `not-planned/try-do-expr.C` | 不做 |
| §3.6 `define_op` | `m4/exit-define-op.C` | the macro splits its arguments itself |
| §3.7 tuple index, short circuit | `m8/exit-tuple-index.C`, `m8/operator-binary.C` | project form: `macro_expr` on an `operator` declaration; paper form in `not-planned/operator-macro-*.C` |
| §3.8 `ranges::begin` | `not-planned/operator-macro-ranges-begin.C` | no project draft for `operator()`; the paper's version needs expression queries (不做) |
| §3.9 `vec` | `m4/exit-vec.C` | raw-token macro, splits at commas itself; `emplace_back` instead of libc++'s `__emplace_back_assume_capacity` |
| §3.10 Logger | `m7/exit-logger.C` (receiver macro), `m8/exit-debug-overload.C` (`macro_expr`, overloads by argument type) | no compile-time `basic_format_string` check; paper form in `not-planned/member-macro-explicit-object.C` |
| §3.11 `defer` | `m4/exit-defer.C` | `\(body)` spelling |
| §3.12 `using_` | `m4/exit-using.C`, `m5/split-commas.C` | |
| §3.13 conditional data members | `not-planned/conditional-data-members.C` | 不做 |
| §4.2 `$` | `m2/interp-dollar-*.C`, `m2/dollar-paper-forms.C` | |

P3294R2 examples kept as regression tests in the new spelling: `m3/getter.C`, `m3/property-nontemplate.C`, `m3/tuple-nontemplate.C`, `m3/forwarding-members.C`, `m3/postfix-increment*.C`, `m3/simple-example-queue-only.C`, `m3/queue-ns-paper-example.C`, `m6/tuple*.C`, `m6/property-template.C`, `m6/enable-if*.C`.

## Paper ambiguities

Places where P4380R1 is silent, shows a behaviour only by example, or leaves a decision open. P4380R1 is an example paper without wording, so most rules below are inferred. Each entry names the tests that encode the choice made here. "R2 #n" is the entry's number in the P3294R2 version of this list; the status words come from section 6 of `recon/p4380r1-vs-plan.md`.

Dropped from the R2 list because P4380R1 settles them or the construct is gone: R2 #3 (literal inside a literal: the interpolation belongs to the innermost literal, §3.10; `m1/interp-nested-literal.C` was reversed accordingly), #7 (`+` / `+=` are members, `list_builder` is defined), #8 (`tok2` example), #13 (there is no immediate injection function any more), #14 (distinct type), #15 (`__report_tokens`), #19, #20, #21 (R2-only examples), #23 (`fwd2`).

### Carried over from P3294R2

1. **Token equality (R2 #1, partly resolved).** `==` exists for sequence/sequence and sequence/token (§2, §4.1). Not stated: the criterion (spelling or value: `1` vs `1u`, `and` vs `&&`, digraphs), whether an `id(...)` result equals the written identifier, how entity tokens and value tokens compare. Assumed: spelling-based; `id` results equal written identifiers; value tokens equal iff same type and value; an entity token differs from every written token (`m1/equality-basic.C`, `m1/interp-value.C`, `m1/interp-dispatch.C`, `m2/equality-seq-token.C`, `m3/inject-info-entity-not-keyword.C`).
2. **The introducer (R2 #2, resolved except whitespace).** `^^{`. Whether `^^` and `{` may be separated is unstated (a comment in §4.1 writes `^^ { }`); alternative tokens `<%` `%>` unstated (`m1/literal-whitespace-introducer.C`, `m2/token-punctuator.C`).
3. **What `\(e)` accepts and becomes (R2 #4, partly resolved).** Four-way dispatch on the type of `e` (§2). Not stated: which types the "anything else" case accepts, the type and value category of a value token after injection, what an interpolated string value is (`const char[N]`, `string_view`?), which conversions count for "is or converts to" (`m1/interp-value.C`, `m1/interp-value-bad-type.C`, `m2/interp-convertible.C`, `m3/inject-value-roundtrip.C`).
4. **`id` results (R2 #5, partly resolved).** Any mix of strings and integers; string literals work (§2.1). Not stated: which string types; a result that is not an identifier, is a keyword, or is reserved; `id()` with no arguments (`m1/id-invalid.C`, `m1/id-string-kinds.C`, `m2/id-token.C`).
5. **When interpolated expressions are parsed and evaluated (R2 #6, silent).** Only the nesting rule of §3.10 is given. Assumed as before: parsed and looked up at the literal, evaluated each time the literal is evaluated; in a template they take part in substitution (`m1/interp-parsed-eagerly.C`, `m1/interp-eval-time.C`, `m1/interp-value-not-constant.C`, `m6/interp-dependent.C`).
6. **When queued injections take effect (R2 #9, silent).** `queue_injection` is "into the current context" and nothing more. Assumed: when the enclosing consteval block finishes, in queue order, at the block's position; calling it with no enclosing block or hook is an error (`m3/queue-end-of-block.C`, `m3/queue-not-visible-in-block.C`, `m3/queue-per-block.C`, `m3/queue-outside-consteval-block.C`, `m3/queue-ns-outside-block.C`).
7. **What may be injected (R2 #10, by example).** Access specifiers, several declarations per sequence, block-scope statements, specializations and macros are all shown, so the old "one declaration at a time" question is gone. Still unstated: whether one injection may leave a construct open for the next one to close (assumed no: `m3/inject-partial-pieces.C` completes pieces before injecting).
8. **Nested injection (R2 #11, silent).** Injected tokens that contain a consteval block which queues more (`m3/inject-nested-consteval-block.C`).
9. **`queue_injection(ns, ts)` (R2 #12, changed).** Replaces `namespace_inject` and is queued. Lookup inside the tokens is from the target namespace by example. Not stated: how a bad target is reported, aliases, inline and anonymous namespaces, use while a class or function body is open outside a hook (`m3/queue-ns-targets.C`, `m3/queue-ns-neg.C`, `m3/queue-ns-from-class.C`).
10. **Template parameters in injected tokens (R2 #16, silent).** No paper example relies on it any more; types travel as entity tokens (`m6/enable-if.C` keeps the R2 form, `m6/enable-if-entity-token.C` the R1 idiom).
11. **Class-template injection (R2 #17, by example).** Injecting calls run at instantiation and the members appear in the specialization (§2.1). The reverse problem, non-dependent code in the template naming members injected later, is acknowledged and left open by the paper (`m6/template-late-name-lookup.C`, `m6/member-functions.C`, `m6/explicit-and-partial-spec.C`).
12. **Getting the injection context (R2 #18, partly resolved).** Hooks receive the entity; macros have `macro_expansion_context()`. Nothing for a plain consteval block (`m3/postfix-increment-context.C` uses `access_context::current().scope()`).
13. **Block-scope injection inside templates (R2 #22, silent).** (`m6/function-template-block-inject.C`, `m6/function-template-nondependent-block.C`).
14. **Tokens that are not phase-7 tokens (R2 #30, partly resolved).** `\(` is justified against UCNs, `token_kind::unknown` exists. Stray `\`, `#`, `##`, whitespace between `\` and `(`: silent (`m1/interp-parens-mandatory.C`, `m1/interp-outside-literal.C`, `m2/token-kind.C`).
15. **Source locations (R2 #31, partly resolved).** Diagnostics point into the literal (§2.11). `__LINE__`, `source_location::current()`, `__func__` inside injected code, and the location of a token that reached the injection through another sequence: silent (`m3/inject-diag-location.C`, `m3/inject-ill-formed.C`, `m3/inject-no-repreprocess.C`).

The R2 entries about macros (#24 position of an expansion, #25 argument splitting, #26 hygiene, #27 names and lookup, #28 macros in templates, #29 the trailing `!`) are no longer questions put to the paper: the project has its own macro design. What that design answers and what it leaves open is in the next section. For the record, P4380R1's own answers are: splitting is driven by parameter types with commas separating parameters (§3.6); typed macros are "partially hygienic", token macros unhygienic (§3.2, §3.4); three bracket kinds (§3.9).

### New in P4380R1

16. **When queued injections from hooks take effect, and where.** No statement. A one-argument `queue_injection` inside `on_complete` lands in the scope enclosing the annotated entity by example only (§2.10, an enum). The hard case is a hook that runs inside an implicit instantiation and queues a namespace-scope specialization. Assumed: injected when the hook call returns (`m9/exit-bitmask.C`, `m9/hook-timing.C`, `m9/hook-class-template.C`, `m9/on-complete-formatter.C`, `m9/on-template-defined-bindings.C`, `m9/hook-enum.C`).
17. **Relative order of the two `queue_injection` overloads.** Assumed: one queue, flushed in call order (`m3/queue-ns-timing.C`, `m3/queue-ns-paper-example.C`).
18. **"Current context" when `queue_injection(ts)` is called from a helper function.** Every paper example does this, so the context must be that of the consteval block or hook, not of the helper. Not stated.
19. **Hook ordering.** Several annotations on one class, the same annotation twice, the three hook kinds relative to each other, whether a later hook sees what an earlier one injected (`m9/hook-order.C`).
20. **How a hook is recognised, and on which entities.** By member name only? Static (§2.10) and const-member (§2.2) forms are both shown without comment. Wrong signature, non-consteval hook, inherited hook, hooks on functions or variables, `inject_members` on an enum, explicit and partial specializations, opaque enum declarations: all unstated (`m9/hook-static-and-const.C`, `m9/neg-hook-signature.C`, `m9/hook-enum.C`, `m9/hook-class-template.C`).
21. **Unevaluated inner interpolations as tokens.** Under the innermost-literal rule an outer sequence can hold an interpolation that has not been evaluated. How such a token compares, prints, and whether its expression is syntax-checked at the outer literal is unstated (`m1/interp-nested-literal.C`, `m2/interp-dollar-nested-and-pack.C`, `x1/headers-and-lambdas.C`).
22. **Entity tokens.** Getting the reflection back (`^^\(r)` is assumed to work, `m3/inject-value-roundtrip.C`); the grammar positions beyond those shown (namespace as nested-name-specifier head, member after `->`, function or variable as expression; `unsigned \(^^int)` assumed an error); aliases; `obj.\(base)` with a base-class subobject (§2.6) has no ordinary-syntax counterpart (`m3/inject-info-entity-positions.C`, `m3/inject-info-entity-not-keyword.C`).
23. **`token` as a value.** No `token == token` is declared; `token_kind::annotation` and `unknown` are listed without description (assumed: `annotation` is the kind of artificial entity/value tokens); there is no operator kind, the `punctuator` enumerator list is elided (eight names known from §3.12); the paper counts `or`, `bitor`, `and` among "15 keywords", so the kind of alternative tokens and their `operator_of` are unclear; operators with no single token (`op_parentheses`, `op_square_brackets`) cannot be interpolated as "that token" (`m2/equality-seq-token.C`, `m2/token-kind.C`, `m2/token-operator-of.C`, `m2/token-punctuator.C`, `m2/interp-token-operators-punctuator.C`).
24. **Failure modes of the library.** Out-of-range `[]`, `front`, `back`, `subseq`; `identifier_of` / `operator_of` / `punctuator_of` on the wrong kind ("must be …" comments only). Assumed: evaluation fails, catchably (`m2/seq-access.C`, `m2/seq-subseq.C`, `m2/token-queries-neg.C`).
25. **`stringize`, `tokenize`, `str_lit`.** `stringize` spacing follows no rule across the two printed examples (§2.3, §2.11) and is not shown for artificial tokens. `tokenize`: macro expansion in the text, text that does not lex or has unbalanced braces, zero arguments. `str_lit` versus an interpolated string value (§2.2 uses both side by side; its prose says "token sequence", its signature `token`) (`m2/stringize.C`, `m2/tokenize.C`, `m2/str-lit.C`).
26. **Pack interpolation.** Empty elements, the grammar of `;` inside `\( )`, how often `sep` is evaluated, an empty pack next to a written comma (`m2/interp-pack.C`, `m2/interp-pack-sep.C`, `m2/interp-pack-neg.C`).
27. **The `$` spelling (§4.2).** `$x` is one pp-identifier in GCC before any literal is recognised, so the "special case in the lexer" has to reach into preprocessing, and `#define $name` can hijack it. Also unstated: a lone `$`, `$` before a keyword, qualified name or digit (§3.4 suggests `$1` as a placeholder), `$$x`, `\$` not followed by an identifier, pack expansion in the `$` spelling, whether `$` is special in macro argument tokens or only inside `^^{ }` (`m2/interp-dollar-*.C`, `m2/dollar-paper-forms.C`).
28. **`members_of` on a class being defined (§2.4).** Only `members_of` is mentioned; whether the other member queries are relaxed too, and whether members injected by an earlier block count as "declared so far" (assumed yes), is unstated (`m3/inject-members-of-incomplete.C`, `m3/exit-iterator-interface.C`).
29. **Declaration cloning (§2.7–§2.9, §4.1).** What a declaration description is as an `info` (equality, other queries, what `declaration_of` accepts beyond functions and class templates, how refusals are reported); where `\(d)` may appear (only `\(d) { … }` as a member-declaration is shown); whether default arguments keep their original binding in another scope; prefix collisions; `forwarding_call_for` on a renamed clone, static members, free functions; `argument_list_for` with an explicit object parameter; whether fragments contain identifier or entity tokens. `noexcept` on clones is the paper's own open question (§2.8) (`m10/*.C`, in particular `m10/neg-declaration-of.C`, `m10/make-noexcept.C`).
30. **Open issues the paper names itself.** Forward-declaring names that a later injection will introduce (§2.1); `noexcept` on cloned declarations (§2.8); how constant macro arguments should be passed (§3.13); the macro keyword and the interpolator spelling are provisional (§3, §4.2).
31. **Paper macro model, for the record** (not implemented, so no test chooses): `type_of(e)` after a conversion (§3 says the expression has the parameter type, §4.1 says "decltype(arg as written)"); the scope of the double-evaluation check (unevaluated operands, exclusive branches); argument splitting when parameters are typed (`a<b, c>`); "top-level entry point" versus "where the expansion lands" for `macro_expansion_context()`; `constant_of` is used in §3.13 but not declared in §4.1; an empty function parameter pack in `for (info e : {args...})`; no syntax for explicit template arguments of a macro template; the `;` written after statement and declaration invocations whose expansion already ends in `;` or `}`; an empty expansion in a mem-initializer-list.

## Open points in the project's own design

These are not paper ambiguities. The macro part is a deviation from P4380R1 decided by the project owner on 2026-11-30; the authoritative text is rows M4, M5, M7, M8 and the 不做 list of `recon/milestones-r1.md`. X2 is a project extension decided the same day (row X2).

### The macro design as tested (M4, M5, M7, M8)

- **M4, raw-token macros.** There is no `__macro`. A macro is an ordinary consteval function with the fixed signature `consteval auto name(std::meta::token_sequence receiver, std::meta::token_sequence args) -> std::meta::token_sequence`. `name!(...)` (also `name![...]`, `name!{...}`) calls it with an empty `receiver` and with `args` = all tokens between the brackets, unsplit and unparsed; the brackets only have to pair up. `name` is found by ordinary lookup and may be qualified. The returned tokens are parsed in place, in statement, declaration and expression position. The compiler does not split at commas, strip braces, convert, or evaluate anything once; the macro splits and parses its tokens itself. In a template the expansion happens when the template is parsed.
- **M4, `std::meta::immediate_injection(ts)`** (project extension, flag `-ftoken-injection` only). The tokens are parsed at once at the place that triggered the evaluation and are in effect before the call returns, so later code in the same consteval block sees the declarations; usable where `queue_injection(ts)` is. "In effect before the call returns" is the coordinator's default reading of the name (`m4/immediate-*.C`).
- **M5.** `macro_expansion_context()`; `source_text_of` / `source_location_of` on a `token_sequence`; the library helper `split_commas(token_sequence) -> std::vector<token_sequence>`, which splits at top-level commas with `()`, `[]`, `{}` nesting. The paper's expression queries are not implemented.
- **M7, receiver form.** `expr.name!(...)` and `expr->name!(...)` call the same kind of function with `receiver` = the tokens of the postfix-expression left of the `.` / `->`, as written (`a + b.f!()` passes `b`; `a.b.f!()` passes `a.b`). The compiler parses the receiver once only to find where it ends and discards the tree. `name` is found by ordinary name lookup, never through the receiver's type, so the expansion happens at template parse time even for a type-dependent receiver. For `->` the receiver is still the tokens left of the arrow; the macro decides whether to dereference. No implicit `*this`.
- **M8, `macro_expr`.** A function declaration (free, member, template; no body) annotated `[[=std::meta::macro_expr(^^impl)]]`, whose return type must be written `decltype(auto)`. `f!(a, b)` / `obj.f!(a, b)`: the arguments are parsed as expressions and ordinary lookup and overload resolution (member lookup, ADL, deduction) select a declaration; nothing is converted. Then `impl(receiver, args)`, a function with the M4 signature, is evaluated on the tokens (`receiver` = tokens left of the dot, or empty; `args` = all tokens between the brackets, unsplit) and its result is parsed as **one expression**, whose type and value category are those of the invocation. Dependent calls are expanded at instantiation. An invocation takes this path when its arguments parse as expressions and lookup finds an annotated declaration; otherwise it is a raw-token macro invocation. Operator form: the annotation on an `operator` declaration; the use site writes the operator, no `!`; when overload resolution selects the annotated declaration, `impl` is called with an empty `receiver` and `args` = the operands' tokens joined by commas.
- **Not done (不做).** The paper's whole macro design (`__macro`, typed parameters, macro templates, explicit-object member macros, operator macros, expression queries such as `type_of` / `operands_of`); compiler-side argument splitting; raw-token macros found through the receiver's type; §3.5 `try_`; §3.13 conditional data members. The variants the project tried and dropped are recorded in `not-planned/abandoned-variants.C`.

### Open points of that design

**M4 raw-token macros**

1. How exact the fixed signature has to be: parameter names, `const` / reference parameters, a return type that converts to `token_sequence` (e.g. `list_builder`), default arguments, templates, overloads of one name (assumed: two macros of one name are ambiguous; a function of another shape is "not a macro") (`m4/neg-not-a-macro.C`, `m4/macro-scoping.C`).
2. Argument-dependent lookup: both arguments are `std::meta::token_sequence`, so if an invocation did ADL like a call it would look in `std::meta`; assumed no ADL for raw-token macros (`m4/macro-scoping.C`).
3. Qualified names beyond `ns::name` and `Class::name`; whitespace in `name ! (`; `name!=(x)` (`m4/macro-qualified-name.C`, `m4/macro-whitespace.C`, `m4/not-a-macro-call.C`).
4. The expansion is parsed in place, so it can be a fragment (`half!() 2` is `1 + 2`). Open: whether an expansion may leave brackets open or close the caller's (assumed forbidden), and which brackets must pair up inside the argument tokens (assumed all three kinds; `< >` never) (`m4/neg-incomplete-*.C`, `m4/neg-unbalanced-args.C`, `m4/args-unsplit.C`).
5. Consequences of "no splitting", by decision: an empty `m!()` and `m!(,)` are just token sequences; a preprocessor macro that expands to a comma only changes what the macro sees (`m4/args-unsplit.C`, `m4/macro-raw-args.C`, `m4/invoke-brackets.C`).

**M4 `immediate_injection`**

6. "Sees the declarations" can only mean reflection queries and later injected tokens: the block's own code was parsed before the block ran and cannot name them (`m4/immediate-block-scope.C`, `m4/immediate-declare-then-use.C`). Whether the block may call a function it injected a moment ago through a splice (assumed yes).
7. Order against the queue in one block: immediate tokens land at each call, queued ones when the block finishes, so queued tokens may use immediate declarations and not the reverse; an injected consteval block that queues is flushed inside the call (`m4/immediate-vs-queue-order.C`).
8. No two-argument form for another namespace (assumed); use from annotation hooks (assumed allowed, untested); each call must be complete on its own; after an error in the injected tokens the evaluation is assumed to go on, since a parse error is not an exception (`m4/immediate-namespace-scope.C`, `m4/immediate-neg.C`).

**M5 queries and `split_commas`**

9. `split_commas`: the result for an empty sequence (assumed no pieces), empty pieces (`a,,b`, trailing comma), unbalanced brackets in the input, and that `< >` do not nest, so `std::map<int, int>` splits in two unless the caller wraps it (`m5/split-commas.C`, `m4/assert-eq.C`).
10. `source_text_of` / `source_location_of` need a sequence to remember a source range. Unspecified: exact text (whitespace, comments, preprocessor macros), relation to `stringize`, a sequence that is not a macro argument (literal, concatenation), a piece cut out by `split_commas` or `subseq`, an argument containing a macro invocation, a token that came through another expansion (`m5/query-source-text.C`, `m5/query-source-location.C`).
11. `macro_expansion_context()` has no "macro body" to be restricted to: the function can be called without `!` (assumed error) and from helpers; the context inside a lambda and inside a template (`m5/macro-expansion-context.C`).
12. `check` on raw tokens is weaker than the paper's: it cannot decompose `<` / `>` (indistinguishable from template brackets), evaluates what it pastes twice unless it binds it first, and its locals can be captured by the argument (`m5/check-token-walk.C`, `m5/raw-args-pitfalls.C`).

**M6 templates**

13. A raw-token macro whose name is dependent, `T::m!(x)`: the expansion cannot happen at template parse time; assumed an error at the definition (`m6/macro-in-template.C`).

**M7 receiver form**

14. Whether a macro can tell `p->name!()` from `p.name!()`. Assumed not: it gets the tokens left of the operator either way, so one macro serves both only if its expansion sorts it out (an overloaded helper in `m7/exit-logger.C`) (`m7/arrow-form.C`).
15. The compiler's own parse of the receiver: its side effects (template instantiations, lambdas, errors) are kept although the tree is discarded, and the receiver is parsed again inside the expansion (`m7/receiver-evaluation.C`).
16. What counts as the receiver in edge cases: a literal (`3.twice!()` lexes as a pp-number), a macro invocation inside the receiver tokens, a parenthesized or `this->` receiver (`m7/receiver-lookup.C`, `m7/receiver-basic.C`, `m7/neg-forms.C`).
17. Known cost, by decision: any object can "dot" any visible macro, and a member of the receiver's class with the same name plays no role; a type mismatch shows only in the expanded code. No evaluate-once: a macro that pastes `receiver` twice evaluates it twice (`m7/receiver-lookup.C`, `m7/receiver-evaluation.C`).

**M8 `macro_expr`**

18. Path selection. Arguments parse as expressions and an annotated declaration is found but none is viable: error (assumed) or fall back to a raw-token macro of that name. Overload resolution selecting an unannotated function, or the raw-token function itself. `obj.name!(...)`: assumed that a visible raw-token macro `name` makes it the M7 form, otherwise member lookup decides; the same question for a type-dependent `t.name!()`, where member lookup is impossible at the definition. Unqualified `name!(args)` that only ADL would find (`m8/path-selection.C`, `m8/dependent.C`, `m8/overloads.C`).
19. `!` and annotation must agree: calling an annotated declaration without `!`, taking its address, `!` on an unannotated overload (all assumed errors) (`m8/neg-use.C`).
20. The declaration: only `decltype(auto)` (a constrained placeholder assumed rejected); a body (assumed an error); when the impl's signature is checked (assumed at the declaration); an annotation whose argument depends on the declaration's template parameters (`fwd_impl<T>`) (`m8/neg-declaration.C`, `m8/overloads.C`).
21. The impl gets tokens although the compiler parsed expressions: a comma inside `< >` in an argument is one argument for overload resolution but two pieces for `split_commas`; a braced-init-list argument; names in the pasted tokens are looked up again where the expansion is parsed (at instantiation for dependent calls) (`m8/basic.C`, `m8/neg-use.C`, `m8/dependent.C`).
22. `ptr->f!()` passes the tokens left of the arrow, as in M7, so an impl written for `.` does not serve `->` (`m8/basic.C`).
23. What "Logger's member `debug` declared outside the class" in the M8 exit means: assumed a free function declaration taking the logger, next to the member declarations (`m8/exit-debug-overload.C`).
24. **Operator form, operand passing** (coordinator's default, not an owner decision): `receiver` empty, `args` = the operands' tokens joined by commas, also for member operators. Follow-ups: the dummy `int` of postfix `++` / `--` (assumed absent); an operand whose tokens contain `>` pasted into `std::get< >`; `obj[i, j]` (`m8/operator-binary.C`, `m8/operator-unary.C`, `m8/exit-tuple-index.C`, `m8/operator-overloads.C`, `m8/operator-in-template.C`).
25. Operator form, selection: rewritten candidates (`!=` from an annotated `operator==`, reversed operands, `<=>`) assumed errors; the function-call spelling `operator or(a, b)` assumed an error (`m8/operator-overloads.C`, `m8/operator-binary.C`).
26. `std::meta::macro_expr`: spelling, kind, and whether it is declared without `-fproc-macro` (assumed yes, with the declaration then being an ordinary undefined function) (`m8/neg-flag-off.C`).

**Not in any milestone**

27. §3.5 `try_` and §3.13 conditional data members are on the 不做 list. Both need what the project does not have (do-expressions; typed parameters and `constant_of`; a macro in a mem-initializer-list). They stay in `not-planned/`.

### M1 notes

28. `m1/interp-value.C` accepts every structural type as a value token (the paper's examples interpolate `string_view`, `char const*`, `source_location`); if M1 restricts the set, the last block of that file fails. `m1/interp-dispatch.C` checks that the sequence case is tested before the reflection case, which matters while a sequence is still an `info` kind.

### X1 token reflection (plan §3.3)

29. Which declaration supplies a default argument added by a redeclaration (`x1/default-argument-redecl.C`).
30. `= {4}` and `{4}` both return `{4}`, so re-injection has to pick one form (`x1/default-initializer.C`, `x1/exit-move-initializers.C`).
31. Static data members and namespace-scope variables: assumed rejected by `default_initializer_of` (`x1/default-initializer-neg.C`).
32. Constructors: "empty when there is no list" and "throws without a written body" overlap. Assumed: no written body throws; written body without a list is empty. An empty list cannot be re-injected after a `:` (`x1/member-initializers-neg.C`, `x1/exit-move-initializers.C`).
33. Availability depends on the point of the query (`x1/function-body-neg.C`); querying the template itself; closure types' `operator()`; functions from included headers (`x1/templates.C`, `x1/headers-and-lambdas.C`).
34. A returned body can contain a literal with a pending inner interpolation (ambiguity 21); comparing such sequences (`x1/headers-and-lambdas.C`).
35. The function-try-block rule makes the mem-initializer-list appear in both `function_body_of` and `member_initializers_of` (`x1/function-body-try-block.C`). Module and PCH entities cannot be covered by single-file tests.
36. Passing a token sequence where a reflection is expected is now a type error, not a thrown exception (`x1/default-argument-neg.C`, `x1/function-body-neg.C`).

### X2 class transformation (milestones-r1.md X2)

Decided on 2026-11-30: `consteval auto metafn(std::meta::info proto) -> std::meta::token_sequence`. The written `{ ... }` is parsed into a hidden prototype class; its reflection is passed to `metafn`; the returned tokens are parsed as the body of the real class `Name`, which is always the same real class (`x2/basic.C`, `x2/exit-interface.C`). The prototype is a type of its own: a reflection of it interpolated into the returned body still means the prototype, nothing is substituted; the final class is reached by writing its name, and `identifier_of(proto)` is `Name` (`x2/proto-is-separate.C`). `class(a, b) Name` chains left to right, each output parsed into a new hidden prototype for the next (`x2/chain.C`). `class(metafn) Name;` is an error, ordinary forward declarations work (`x2/neg-forms.C`). Class templates are postponed (`not-planned/metaclass-class-template.C`). The earlier design, a metafunction returning a class reflection with `Name` as an alias, is recorded in `not-planned/metaclass-returns-reflection.C`.

37. Access and class-key: the returned body starts at the head's default access; the prototype's access specifiers are not carried over (`x2/basic.C`).
38. Class-head extras: base-clause, `final`, attributes, `alignas`, declarators after `}`. Assumed: they belong to `Name` and the prototype is parsed with the same head; the returned tokens cannot add bases (`x2/class-head-extras.C`).
39. The prototype as a separate type has visible consequences: a member copied through `type_of` / `return_type_of` that mentions the class (`Node* next`, `Shape* clone()`) points at the prototype, so a metafunction must map such types to the name itself; whether `declaration_of` on a prototype member re-resolves the name (assumed yes, per "declarations carried as tokens are resolved again by name"); whether the prototype may escape through an alias (`x2/proto-is-separate.C`). In a chain, a type naming an earlier prototype is seen by a later stage (`x2/chain.C`).
40. Side effects of parsing the prototype (`static_assert`, friend definitions, instantiations) happen once and belong to the prototype; `members_of` of the enclosing scope shows `Name` once and never the prototype (`x2/proto-properties.C`).
41. The metafunction name: a template-id (assumed accepted), constexpr-but-not-consteval (rejected), extra defaulted parameters and overload sets (accepted); an empty list or trailing comma in a chain (`x2/neg-metafn.C`, `x2/chain.C`, `x2/qualified-metafn.C`).
42. Shapes not listed by the milestone: unnamed classes, unions, enums, a qualified `Name` (assumed rejected); nested and local classes (assumed allowed); a member class of a class template or a local class in a function template (assumed rejected together with class templates) (`x2/neg-forms.C`, `x2/scopes.C`).
43. What `Name` is after a failed transformation (assumed declared, to avoid follow-on errors) (`x2/interface-rejects-data.C`).
## Token reflection in related proposals

Question from the plan: do the four functions of plan §3.3 (now extension X1) cover every "get the source tokens of an existing entity" facility that the related proposals mention? **No.** Function body, default argument and default member initializer have precedents; the mem-initializer-list has none; and at least a dozen other parts of a declaration are named in the papers below.

How this was established:

- **Read in full:** P3294R2 (for the first version of this list); P4380R1 (every line, for `recon/p4380r1-vs-plan.md` section 4, and again for the 2026-11-30 conversion of these tests). Direct reading confirms that P4380R1 has no function returning the tokens of a function body, default argument, default member initializer or mem-initializer-list.
- **Read by a research subagent in this session** (documents fetched and converted to text; I did not re-read them): everything else in the tables below. Section numbers and names are as that agent reported them.
- **Recalled only:** nothing below rests on recall alone. My own recollection before the check was that P3157R1 listed bodies, default arguments and `noexcept` as retrievable; the read showed that to be wrong (it clones declarations and exposes attributes as strings).
- **Could not be checked:** EDG's implementation has no fetchable documentation; the evidence is indirect (example sources). The Clang prototype cited by P4380 was not inspected.

Two documents postdate the plan's source list and matter here: **P4380R0/R1 "Token Sequence Injection"** (Revzin, Vandevoorde, Alexandrescu; R1 dated 2026-10-22), reported as the successor to P3294R2, and **P4395R0 "Reflecting Function Bodies"** (2026-10-23). The project switched its target to P4380R1 on 2026-11-30. The four functions of plan §3.3 have no counterpart there and stay as project extension X1 (`x1/`), now returning `std::meta::token_sequence`.

### What P3294R2 itself says

| § | Statement |
|---|---|
| 4.1 | Reflecting the body of a function template could only yield a token sequence. No API. |
| 4.5 | Some reflections "can only ever produce token sequences", example: the `noexcept` specifier of a function template. No API. |
| 4.9 | `make_decl_of(fun)` and `make_decl_of(fun, "p")` return the tokens of a declaration; undefined, "probably" for the standard library. Doing it properly needs reflection of `requires` clauses and `noexcept` specifiers. |
| 6 | Lists string-to-tokens, tokens-to-string, splitting and iteration. Nothing about tokens of existing entities. |

### Papers that return tokens of an existing entity

| Paper | § | Part | Name | Result |
|---|---|---|---|---|
| P3420R0 Reflection of Templates | 2.1.20 | function template body, without the outer braces | `body_of` | tokens |
| P3420R0 | 2.1.14 | noexcept clause | `noexcept_of` | tokens (empty if none) |
| P3420R0 | 2.1.15 | explicit-specifier | `explicit_specifier_of` | tokens |
| P3420R0 | 2.1.4 | template requires-clause | `requires_clause_of` | tokens |
| P3420R0 | 2.1.19 | trailing requires-clause | `trailing_requires_clause_of` | tokens |
| P3420R0 | 2.1.2 | template parameters with their defaults | `template_parameters_of` | tokens |
| P3420R0 | 2.1.18 | function parameters | `template_function_parameters_of` | tokens |
| P3420R0 | 2.1.17 | return type | `template_return_type_of` | tokens |
| P3420R0 | 2.1.7 | base-specifiers with access | `template_bases_of` | tokens |
| P3420R0 | 2.1.8 | type of a data member / variable template | `template_data_type` | tokens |
| P3420R0 | 2.1.9 | initializer of a data member / variable template | `template_data_initializer` | tokens (empty if none) |
| P3420R0 | 2.1.10 | alias template declarator | `alias_template_declarator` | tokens |
| P3420R0 | 2.1.6 | arguments of an explicit / partial specialization | `specialization_arguments_of` | tokens |
| P3420R1 | 3.1.4–3.1.5, 3.1.15–3.1.17 | parameter names and lists only | `template_parameters_of`, `template_parameter_list`, `parameters_of`, `parameter_list`, `forward_parameter_list` | tokens |
| P4380R1 | 4.1 | lists derived from a cloned declaration | `template_parameter_list_for`, `template_argument_list_for`, `argument_list_for`, `forwarding_call_for` | tokens |

P3420R0 §1.1 gives the only written semantics for per-part token getters: returned tokens must behave the same when injected back, so template parameter names are normalised (`_T0`), function parameter names too (`_p0`), and non-dependent names are fully qualified. That is the opposite of plan §3.3, which returns the tokens as written and accepts unhygienic results. Also note that P3420R0's `body_of` excludes the outer braces and returns an empty sequence where the plan throws.

**P3420R1 withdrew all of R0's per-part getters** (`body_of`, `noexcept_of`, `explicit_specifier_of`, both requires-clause getters, `template_bases_of`, `template_data_type`, `template_data_initializer`, `alias_template_declarator`, `specialization_arguments_of`, `template_return_type_of`). Reported reason (§2): extracting such token sequences was hard for some implementations and name lookup after re-injection was hard to define. The replacement is an opaque whole-declaration reflection, `declaration_of`, edited with `replace`, `set_name`, `set_noexcept_clause`, `set_requires_clause` and similar setters. P4380R1 follows the same route (`declaration_of(fn, clone_naming)`, `make_override`, `make_noexcept`; tests in `m10/`) and has no body, default-argument or initializer getter. Its stated reason (§2.7): a low-level interface that walks individual parameters cannot be got right (new template parameters needing collision-free names, names private to the source class, default arguments that can contain anything, explicit versus deduced template arguments on the forwarding call), so the compiler does the cloning. Consequence for X1: the exit example `x1/exit-logging-wrapper.C` (copy a function body, wrap it, inject it as another function) cannot be written with P4380R1's API; the paper's logging example (§2.7, `m10/exit-logging-vector.C`) wraps by forwarding to the original instead.

### Papers that expose the same parts in another form

| Paper | § | Part | Name | Result |
|---|---|---|---|---|
| P4395R0 Reflecting Function Bodies | 3.1 | function body | `has_body`, `body_of` | statement reflection (AST), after instantiation |
| P4395R0 | 3.3 | initializers of local variables | `initializers_of` | expression reflections |
| P3435R0 fragment-based design | 3.2 | variable initializer, default member initializer, default argument (one function for all three) | `initializer(decl)`, with `has_initializer` used in §5.11 | `expr` reflection |
| P3435R0 | 3.2 | enumerator value | `underlying_value` | `expr` |
| P2237R0 Metaprogramming | 6.3 | variable initializer | `meta::initializer_of` | expression reflection |
| P2237R0 | 6.2 | definition of an entity (example: an alias) | `meta::definition_of`, `meta::is_defined` | reflection; reflecting a function's definition is called an open question (§6.2.2) |
| P2237R0 | 6.2.2.1 | bit-field width | `meta::width_specifier_of` | reflection of the literal |
| P1240R2 | synopsis | definition | `definition_of` | listed without description |
| P0707R4 | 3.8 | enumerator / variable default value | `has_default_value`, `get_default_value`, `default_value` | value |
| P3385R8 | — | attributes | `attributes_of`, `has_attribute` | attribute reflections; token-form arguments polled without consensus |
| P3157R1 | synopsis | attributes | `attributes`, `add_attribute`, `remove_attribute` | strings |

### Whole-declaration cloning (the alternative to per-part getters)

| Paper | Name |
|---|---|
| P3294R0 §3.4 | `decl_of(fun)`, `decl_of(fun, "p")`, with a `declare [: :]` splicer (dropped in R1) |
| P3294R1/R2 §4.9 | `make_decl_of(fun)`, `make_decl_of(fun, "p")` (tokens, undefined) |
| P3157R1 §2 | `decl_of`, `inject_function`, `declare_function`, `set_name`, and `is_`/`set_` pairs for specifiers |
| P3420R1 §3.1 | `declaration_of`, `replace`, `project_parameters`, `set_*_clause`, `add_*_clause_conjunction` / `_disjunction` |
| P4380R1 §4.1 | `declaration_of(fn, clone_naming)`, `is_declaration_spec`, `make_override`, `make_noexcept` |
| P1717R0, P2237R0 §7.2.5 | `-> reflexpr(S::f);`, `frag << m`, with `meta::make_public`, `make_pure_virtual`, `make_constexpr`, `set_new_name` |
| P0707R4 §1.3, §2.4 | `-> f;` echoes a member; `f.parameters()`, `f.return_type()` |

### Checked and found to have nothing on this

P0712R0, P2050R0, P2320R0, P1306R5, P3273R0, P2040R0, P3394R4 (annotation values only), P3437R1 (a principle only). P3096R12 proposes `has_default_argument` and states that the authors needed to know whether a default exists "but not necessarily what the argument is"; its §5.2 notes that default arguments are merged across declarations. P2996R13 has `has_default_member_initializer` and defers expression reflection to a future paper. P3068R6 is about exceptions in constant evaluation and is unrelated. bloomberg/clang-p2996 (`libcxx/include/meta`, branch `p2996`) and its PR #359 for token injection expose no function returning the tokens of an existing entity.

### Candidates the plan does not cover

Precedent for the plan's four: body (P3420R0 tokens, withdrawn; P4395R0 AST), default argument and default member initializer (P3435R0 `initializer`, as `expr`; P3420R0 `template_data_initializer` for the member case). **`member_initializers_of` has no precedent in any paper read**; P3435R0 §6 lists constructor initialisers as unsupported.

Parts that some paper exposes and plan §3.3 does not:

1. noexcept-specifier — `noexcept_of` (P3420R0 §2.1.14); named in P3294R2 §4.5 itself.
2. explicit-specifier — `explicit_specifier_of` (P3420R0 §2.1.15).
3. requires-clause on the template — `requires_clause_of` (P3420R0 §2.1.4).
4. trailing requires-clause — `trailing_requires_clause_of` (P3420R0 §2.1.19).
5. template parameters with default template arguments — `template_parameters_of` (P3420R0 §2.1.2), `template_parameter_list_for` (P4380R1).
6. initializer of a variable, static data member or variable template — `template_data_initializer` (P3420R0 §2.1.9), `initializer` (P3435R0), `initializer_of` (P2237R0).
7. base-specifiers — `template_bases_of` (P3420R0 §2.1.7).
8. attributes — `attributes_of` (P3385R8, P3420R0/R1), `attributes` (P3157R1).
9. enumerator value — `underlying_value` (P3435R0), `get_default_value` (P0707R4). Values only; no paper returns enumerator initializer tokens.
10. return type, data-member type, alias declarator, specialization arguments as tokens (P3420R0 §2.1.17, §2.1.8, §2.1.10, §2.1.6).
11. parameter list, argument list and forwarding list as tokens (P3420R0/R1, P4380R1).
12. whole-declaration cloning with edits (table above). This is what `make_decl_of` in P3294R2 §4.9 asks for and what the P3294 authors moved to.
13. bit-field width — `width_specifier_of` (P2237R0 §6.2.2.1).
14. structure of a body as statements and expressions (P4395R0); not tokens.

Not found in any document read: contracts (`pre` / `post`), lambda bodies as such, enumerator initializer tokens.
