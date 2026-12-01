# Recon: injection points for M2 / M3 / M4 / M5 / M7

Tree: WSL `Ubuntu-24.04:/opt/p3294/gcc`, branch `token-injection`, HEAD `11bd34f69fc`.
All paths are relative to that tree; `parser.cc` means `gcc/cp/parser.cc`, and so on for `pt.cc`, `constexpr.cc`, `reflect.cc`, `semantics.cc`, `error.cc`, `decl2.cc` (all under `gcc/cp/`).
Read-only work: nothing was built or run, so every behavioural statement comes from reading the source. Line numbers written with `≈` were counted from a printed range and may be off by one or two. "(inferred)" marks conclusions that were not read directly.

## Summary of what changes the plan

1. A consteval block is a `static_assert` of an immediately-invoked `static consteval` lambda. It is evaluated by one call, `cxx_constant_value (condition)` in `finish_static_assert` (`semantics.cc:13795`), with the parser already past the closing `}`.
2. In any template context the block is never evaluated at parse time, because a `LAMBDA_EXPR` in a template is always type-dependent (`pt.cc:30464`). It is evaluated only from `tsubst_stmt` (`pt.cc:20499`). So "non-template" in M2 has to mean "not lexically inside any template".
3. A block-scope consteval block is parsed inside the tentative declaration-statement parse of `cp_parser_statement` (`parser.cc:14637`). The drain must commit that tentative parse first.
4. All three declaration loops stop on `CPP_EOF`, so a pushed lexer cannot feed the same loop instance. The drain has to run a nested instance of the loop, which adds to the same scope.
5. Injected token buffers must be separate, GC-rooted and never freed. In-class member function bodies, default arguments and NSDMIs keep raw `cp_token *` ranges into the buffer until the outermost class closes.
6. Parsing mutates tokens (purge, retype to `CPP_TEMPLATE_ID` / `CPP_DECLTYPE` / `CPP_PREPARSED_EXPR`, EOF sentinel overwrite). Every injection needs a fresh copy of the tokens.
7. The main token buffer is freed at the end of `cp_parser_translation_unit` (`parser.cc:5711`), before the end-of-TU instantiations run.
8. No existing code parses tokens during instantiation. M5 has no precedent to copy.

---

## 1. consteval blocks (P3289)

**Detection and parsing**

| Item | Location |
|---|---|
| `cp_parser_next_tokens_are_consteval_block_p`: `cxx_dialect >= cxx26`, next token `RID_CONSTEVAL`, 2nd token `CPP_OPEN_BRACE` | `parser.cc:17935` |
| `cp_parser_consteval_block (cp_parser *, bool member_p)` | `parser.cc:17950` |
| Class member: called from `cp_parser_member_declaration` with `member_p=true`, not inside a tentative parse started by that function | `parser.cc:31332-31334` |
| Namespace scope and block scope: called from `cp_parser_block_declaration` with `member_p=false` | `parser.cc:18067-18068` |
| Namespace-scope route: `cp_parser_declaration_seq_opt` → `cp_parser_toplevel_declaration` (`17906`) → `cp_parser_declaration` (`17662`) → final `else` → `cp_parser_block_declaration (parser, false)`. No tentative parse on this route | `parser.cc:≈17896` |
| Block-scope route: `cp_parser_statement` → `cp_parser_parse_tentatively` → `cp_parser_declaration_statement` (`17125`) → `cp_parser_block_declaration (parser, true)` | `parser.cc:14637-14642` |

**Representation.** There is no dedicated tree code.

- `cp_parser_consteval_block` consumes `consteval`, then calls `cp_parser_lambda_expression (parser, /*consteval_block_p=*/true)` (`parser.cc:17957`). That sets `LAMBDA_EXPR_CONSTEVAL_BLOCK_P` (`parser.cc:12905`, macro at `cp-tree.h:1591`) and skips the lambda-introducer (`parser.cc:12937`).
- `cp_parser_lambda_declarator_opt` forces `[] -> void static consteval` (`parser.cc:13536-13541`).
- The parser then builds `finish_call_expr (lam, &args, ...)` and calls `finish_static_assert (call, build_empty_string (), loc, member_p, /*show_expr_p=*/false, /*consteval_block_p=*/true)` (`parser.cc:17962-17967`).
- In a template the result is a `STATIC_ASSERT` node with `CONSTEVAL_BLOCK_P` set (`cp-tree.h:1473`, set at `semantics.cc:13780`).

**Evaluation**

- `finish_static_assert` (`semantics.cc:13750`): if the condition is instantiation-dependent it builds the `STATIC_ASSERT` and stores it (`semantics.cc:13773-13788`). A member goes to `maybe_add_class_template_decl_list (current_class_type, assertion, 0)`, anything else to `add_stmt (assertion)`.
- Otherwise: `if (consteval_block_p) { cxx_constant_value (condition); return; }` (`semantics.cc:13793-13797`), commented "This must be done only once".
- `cxx_constant_value` (`constexpr.cc:12041`) calls `cxx_eval_outermost_constant_expr (t, sfinae, true, mce_true, false, decl)`.

**Parser position at that moment.** The lambda body's `}` is consumed inside `cp_parser_lambda_expression`. The lambda scope is closed (`pop_bindings_and_leave_scope ()`, `finish_struct (type, ...)` at `parser.cc:≈13048-13049`) and the lambda's own firewall is ended (`parser.cc:13084`) before the function returns. So when `finish_static_assert` runs:

- `parser->lexer->next_token` is the token right after `}`. The grammar has no trailing `;`.
- The current scope is the enclosing class, namespace or block.

This is the drain hook for parse-time blocks: `cp_parser_consteval_block`, immediately after `finish_static_assert` returns (`parser.cc:17967`).

**Templates.** `type_dependent_expression_p` returns true for every `LAMBDA_EXPR` in template context (`pt.cc:30461-30465`), so the call is instantiation-dependent and the block is deferred. This applies to class templates, function templates, and non-template members of class templates. Deferred blocks are evaluated in two places:

- `tsubst_stmt`, `case STATIC_ASSERT` (`pt.cc:20484-20503`), which calls `finish_static_assert (..., /*member_p=*/false, /*show_expr_p=*/true, CONSTEVAL_BLOCK_P (t))`.
- `instantiate_class_template`, in the member loop: `if (TREE_CODE (t) == STATIC_ASSERT) tsubst_stmt (t, args, tf_warning_or_error, NULL_TREE);` (`pt.cc:13183-13184`).

Existing tests: `gcc/testsuite/g++.dg/cpp26/consteval-block{1..8}.C`.

---

## 2. Side-effecting metafunctions (`define_aggregate`)

**Dispatch.** `cxx_eval_call_expression` has an `if (metafunction_p (fun))` branch (`constexpr.cc:4602-4628`):

- It refuses to evaluate when `uid_sensitive_constexpr_evaluation_p ()` or `ctx->manifestly_const_eval == mce_unknown` (`constexpr.cc:4609-4614`); it sets `*non_constant_p` and returns.
- It sets `ctx->global->state_dependent = true` (`constexpr.cc:4615`), then calls `process_metafunction (ctx, fun, t, non_constant_p, overflow_p, jump_target)` (`reflect.cc:8057`).
- The table entry is `define_aggregate, METAFN_DEFINE_AGGREGATE, METAFN_KIND_INFO_INFO_REFLECTION_RANGE` (`gcc/cp/metafns.gperf:593`).

**No memoisation.** In the constexpr call cache, `if (ctx->global->state_dependent) cacheable = false;` (`constexpr.cc:5158-5160`, flag saved at `5084`, cleared at `5116`). A consteval helper that calls any metafunction is therefore re-evaluated on every call. `queue_injection` gets this for free.

**Where the state lives.** `class constexpr_global_ctx` (`constexpr.cc:≈1182`) has one instance per `cxx_eval_outermost_constant_expr` call, as a stack local (`constexpr.cc:≈11622`).

- Field `tree consteval_block;` (`constexpr.cc:1211`): "If cxx_eval_outermost_constant_expr is called on the consteval block operator (), this is the FUNCTION_DECL of that operator ()."
- It is set at `constexpr.cc:11652-11656`, only when all of these hold: the outermost expression has void type; its callee is `DECL_IMMEDIATE_FUNCTION_P`; `manifestly_const_eval == mce_true`; `LAMBDA_FUNCTION_P (fndecl)`; and `LAMBDA_EXPR_CONSTEVAL_BLOCK_P (CLASSTYPE_LAMBDA_EXPR (CP_DECL_CONTEXT (fndecl)))`.
- The accessor for `reflect.cc` is `cxx_constexpr_consteval_block (const constexpr_ctx *)` (`constexpr.cc:1413`, declared at `cp-tree.h:9512`). Related accessors: `cxx_constexpr_quiet_p` (`1385`), `cxx_constexpr_manifestly_const_eval` (`1393`), `cxx_constexpr_caller` (`≈1402`).

**How `define_aggregate` rejects a call outside a consteval block.** `eval_define_aggregate` (`reflect.cc:6336`):

```
tree consteval_block = cxx_constexpr_consteval_block (ctx);
if (consteval_block == NULL_TREE)
  { if (!cxx_constexpr_quiet_p (ctx)) error_at (loc, "%<define_aggregate%> not evaluated from %<consteval%> block");
    *non_constant_p = true; return call; }
```

(`reflect.cc:6421-6429`). The test is "the outermost evaluation is the block's `operator()`". There is no separate "plainly constant-evaluated" predicate in this tree; a grep for `plainly` in `gcc/cp/*.cc` finds nothing.

Consequence: a nested outermost evaluation inside the block body gets its own `constexpr_global_ctx` with `consteval_block == NULL_TREE`. For example, the initializer of a local `constexpr` variable is evaluated while the body is being parsed, and a `define_aggregate` call there is rejected. `queue_injection` will behave the same way if it copies the check.

**Scope check.** `eval_define_aggregate` walks `TYPE_CONTEXT (CP_DECL_CONTEXT (consteval_block))` with `get_containing_scope` to find the enclosing class or function, and compares it with the target type's scope (`reflect.cc:6434-6534`). `queue_injection` needs none of this, because the target is by definition the block's own context. `namespace_inject` (M6) needs a different check.

**How the side effect is performed.** It happens directly inside the evaluator: `pushclass (type); TYPE_BEING_DEFINED (type) = 1; build_self_reference ();`, then the `FIELD_DECL`s are built, then `finish_struct (type, NULL_TREE)` (`reflect.cc:≈6547-6602`).

- For an implicit instantiation it first calls `maybe_process_partial_specialization (type)` (`reflect.cc:≈6536-6538`), which turns the type into an explicit specialization.
- Nothing is undone if the evaluation later turns out to be non-constant.

**Other consteval-block-aware code**

- `reflect.cc:3131-3135` and `6699-6702` skip consteval-block lambdas when computing the parent or current scope.
- `current_nonlambda_function (bool only_skip_consteval_block_p)` (`gcc/cp/lambda.cc:1069`), used at `semantics.cc:4095`.

**Implications for `queue_injection`**

- The queue belongs in `constexpr_global_ctx`, next to `consteval_block`. It is per evaluation and is destroyed automatically.
- `cxx_constant_value` returns only the value, so a hand-off is needed. `cxx_eval_outermost_constant_expr` knows `non_constant_p` at its end (`constexpr.cc:≈11975-11982`) and can drop the queue on failure.
- The only re-evaluation in that function is the contract case (`constexpr.cc:≈11946-11965`), which a consteval block does not hit. (inferred)

---

## 3. Replaying tokens into the parser

**Core mechanism**

| Function | Location | Behaviour |
|---|---|---|
| `cp_token_cache_new (first, last)` | `parser.cc:1773` | Range `[first, last)`. Both fields are `GTY((skip))` raw pointers (`parser.h:137-`), with the comment "everything in here is referenced through a lexer" |
| `cp_lexer_new_from_tokens (cache)` | `parser.cc:953` | Non-owning lexer (`lexer->buffer = NULL`). Overwrites `*last` with `CPP_EOF` / `RID_MAX`, saving the old type and keyword in `lexer->saved_type` / `saved_keyword` (`parser.cc:962-966`). `*last` must therefore be a writable token that is not part of the range |
| `cp_parser_push_lexer_for_tokens (parser, cache)` | `parser.cc:4889` | `lexer->next = parser->lexer; parser->lexer = lexer;`, then sets `input_location` from the first token |
| `cp_parser_pop_lexer (parser)` | `parser.cc:4903` | `cp_lexer_destroy`, then restores the source position |
| `cp_lexer_destroy` | `parser.cc:984` | Non-owning lexer: restores the overwritten token. Owning lexer: `vec_free (lexer->buffer)` |

**State saved and restored.** The push/pop pair saves only the lexer chain and `input_location`. Callers save what they need:

- `cp_parser_late_parsing_for_member` (`parser.cc:37331`): `push_unparsed_function_queues`, `maybe_begin_member_template_processing`, `push_function_context ()` for local classes, `start_preparsed_function`.
- `cp_parser_late_parse_one_default_arg` (`parser.cc:37443`): `start_lambda_scope (decl)`. It checks `cp_lexer_next_token_is (parser->lexer, CPP_EOF)` afterwards to diagnose leftover tokens (`parser.cc:≈37483-37489`).
- `cp_parser_late_parsing_nsdmi` (`37503`), `cp_parser_late_noexcept_specifier` (`32402`), `cp_parser_late_contract_condition` (`33925`), `cp_parser_late_parsing_omp_declare_simd` (`54604`), `cp_parser_late_parsing_oacc_routine` (`57075`), and one more at `parser.cc:56174`.

**Nesting.** It nests; it is a linked list through `cp_lexer::next` (`parser.h:≈109`). Nesting already happens: a member function body is parsed from a pushed lexer and may contain a local class whose members are late-parsed from further pushed lexers. A block-scope consteval block inside an in-class member function body is therefore already parsed with a non-owning lexer as `parser->lexer`.

**Second precedent: an owning pushed lexer.** `cp_parser_handle_statement_omp_attributes` (`parser.cc:≈14155-14194`) builds a fresh lexer with `cp_lexer_alloc ()`, copies tokens into `lexer->buffer` with `quick_push`, appends a synthetic `CPP_EOF`, sets `next_token` / `last_token`, and pushes it. It is popped when its EOF is reached:

- in `cp_parser_skip_to_pragma_eol` / `cp_parser_require_pragma_eol` (`parser.cc:4663-4686`);
- in `cp_parser_statement` (`parser.cc:14576-14614`), which has to fix up its `saved_token_sentinel` by hand because the lexer changed underneath it (`parser.cc:≈14598-14605`).

That fix-up shows what it costs to change `parser->lexer` across a function that holds lexer-relative state.

**The three loops**

| Context | Function | End condition |
|---|---|---|
| Class member-specification | `cp_parser_member_specification_opt` (`parser.cc:31152`), called from `cp_parser_class_specifier` (`parser.cc:≈30070`) | `CPP_CLOSE_BRACE`, `CPP_EOF` or `CPP_PRAGMA_EOL` → `break` (`parser.cc:≈31162-31165`) |
| Namespace body | `cp_parser_declaration_seq_opt` (`parser.cc:17603`), reached through `cp_parser_namespace_body` (`24689`) | `CPP_CLOSE_BRACE` or `CPP_EOF` → `break` (`parser.cc:≈17619-17621`) |
| File scope | The `for (;;)` in `cp_parser_translation_unit` (`parser.cc:5581`) | `CPP_EOF` → `break` (`parser.cc:≈5623`). A stray `}` gives "expected declaration" |
| Compound statement | `cp_parser_statement_seq_opt` (`parser.cc:15129`), called from `cp_parser_compound_statement` (`15037`) | `CPP_CLOSE_BRACE`, `CPP_EOF`, `CPP_PRAGMA_EOL` or `RID_AT_END` → `break` (`parser.cc:≈15141-15148`) |

**When the pushed lexer reaches its own EOF.** Every loop breaks. Nothing pops the lexer automatically: `cp_lexer_consume_token` asserts `token->type != CPP_EOF` (`parser.cc:1526`) and `cp_lexer_peek_nth_token` stops at EOF (`parser.cc:1502`). If tokens were pushed and control simply returned to the enclosing loop instance, that loop would see EOF, break, and its caller would fail on the missing `}`.

**Can the pushed tokens be consumed by the same loop?** Not by the same loop instance, but the effect is the same. From the drain point, with the lexer pushed, call a nested instance of the matching loop (`cp_parser_member_specification_opt`, `cp_parser_declaration_seq_opt` or `cp_parser_statement_seq_opt`). Then require `CPP_EOF`, pop, and return to the outer instance.

- The loops hold no per-instance semantic state. Declarations go to `current_class_type` through `finish_member_declaration`, to `current_namespace`, or to the current statement list.
- Injected members therefore become members of the class being defined.
- Leaking state to watch: `current_access_specifier` (set at `parser.cc:≈31176`; an injected `private:` stays in effect after the injection), and `parser->in_unbraced_linkage_specification_p` / `in_unbraced_export_declaration_p` (saved and restored by `cp_parser_declaration_seq_opt`, `parser.cc:17605-17638`).

**The buffer outlives the pop.** During a class-scope injection `parser->num_classes_being_defined > 0`, so:

- `cp_parser_save_member_function_body` (`parser.cc:37073`) stores `DECL_PENDING_INLINE_INFO (fn) = cp_token_cache_new (first, last)` (`parser.cc:≈37160`) and pushes `fn` onto `unparsed_funs_with_definitions`.
- Default arguments, NSDMIs and noexcept-specifiers become `DEFERRED_PARSE` nodes holding `DEFPARSE_TOKENS` (`cp-tree.h:1429-1431`).
- All of these point into the injected buffer and are parsed only when the outermost class closes (`parser.cc:30234-30430`, `if (--parser->num_classes_being_defined == 0)`).

So the injected buffer must not be owned by the pushed lexer, since `cp_lexer_destroy` would free it. It must be reachable from a GC root, because `cp_token_cache::first` / `last` are `GTY((skip))` and the tokens' `u.value` trees are marked only through an owning `vec<cp_token, va_gc>`. It also needs one spare sentinel slot after the last real token for the EOF overwrite.

---

## 4. Tentative parsing

**Mechanics**

| Function | Location | Behaviour |
|---|---|---|
| `cp_parser_parse_tentatively` | `parser.cc:39443` | New `cp_parser_context`; `cp_lexer_save_tokens (parser->lexer)`; `push_deferring_access_checks (dk_deferred)` |
| `cp_lexer_save_tokens` / `cp_lexer_commit_tokens` / `cp_lexer_rollback_tokens` | `parser.cc:1589` / `1601` / `1614` | Push `next_token` on `lexer->saved_tokens`; pop; `next_token = saved_tokens.pop ()` |
| `cp_parser_parse_definitely` | `parser.cc:39521` | Pops the context. On success, `cp_lexer_commit_tokens (parser->lexer)` unless the status is `CP_PARSER_STATUS_KIND_COMMITTED`. On error, `cp_lexer_rollback_tokens (parser->lexer)`. Both use `parser->lexer` directly |
| `cp_parser_abort_tentative_parse` | `parser.cc:39506` | `cp_parser_simulate_error`, then `cp_parser_parse_definitely` |
| `cp_parser_commit_to_tentative_parse` | `parser.cc:39458` | Marks every uncommitted context up to the first committed one. For each it pops one saved position, walking `lexer = lexer->next` while `!cp_lexer_saving_tokens (lexer)` (`parser.cc:39464-39472`) |
| `cp_parser_commit_to_topmost_tentative_parse` | `parser.cc:39485` | Same, topmost context only |
| `cp_parser_uncommitted_to_tentative_parse_p` | `parser.cc:39560` | True when parsing tentatively and the top context is not committed |
| `cp_parser_simulate_error` | `parser.cc:3691` | Sets `CP_PARSER_STATUS_KIND_ERROR` only when uncommitted. A committed context never rolls back |
| `saved_token_sentinel` | `parser.cc:1641-1667` | RAII save on a remembered `cp_lexer *`; the destructor asserts `lexer->saved_tokens.length () == len` |

**Rollback with a pushed lexer.** Rollback is per lexer: it only resets `next_token` of the lexer that holds the saved position. It restores no semantic state and no token mutations.

**A lexer pushed inside an uncommitted tentative parse that outlives it.** `cp_parser_parse_definitely` would call `cp_lexer_commit_tokens` or `cp_lexer_rollback_tokens` on the pushed lexer, whose `saved_tokens` is empty. That is a `vec::pop` on an empty vector (a checking failure, or a garbage `next_token`), and the real saved position on the outer lexer leaks, which later trips the `saved_token_sentinel` length assert. Only `cp_parser_commit_to_tentative_parse` knows how to walk the lexer chain.

**A lexer pushed and popped entirely inside the tentative parse.** Rollback then does not crash, but the expansion's effects (declarations, evaluation side effects) stay, and the re-scan re-evaluates and re-expands: double side effects and redefinitions. Also, a `cp_parser_commit_to_tentative_parse` executed while parsing the expansion would commit the outer contexts by walking `lexer->next`.

**Firewalls (existing solution to both problems)**

- `cp_parser_start_tentative_firewall` (`parser.cc:5739`): when uncommitted, opens a new tentative level and commits it immediately, so inner commits stop there.
- `cp_parser_end_tentative_firewall (parser, start, expr)` (`parser.cc:5753`): `cp_parser_parse_definitely`, then rewrites the first token in place: `token->type = CPP_PREPARSED_EXPR; token->u.value = expr; token->keyword = RID_MAX; cp_lexer_purge_tokens_after (parser->lexer, start);` (`parser.cc:5761-5765`). A re-scan sees one token.
- `cp_parser_primary_expression` returns that token's tree through the literal path: `case CPP_PREPARSED_EXPR:` (`parser.cc:6686`), returning `cp_expr (token->u.value, token->location, ...)` (`parser.cc:≈6741`).
- Users: lambdas (`parser.cc:13019`, `13084`) and statement-expressions (`parser.cc:5898`, `5916`).
- `struct tentative_firewall` (`parser.cc:5774`) is the RAII variant used by `cp_parser_decltype` (`19643`), `cp_parser_template_id` (`21380`) and requires-expressions (`35137`). Those retype tokens to `CPP_DECLTYPE` / `CPP_TEMPLATE_ID`.

**Where statements and expressions are reached tentatively**

| Site | Location | Notes |
|---|---|---|
| Declaration-statement vs expression-statement | `cp_parser_statement`, `parser.cc:14637-14642` | Every statement that does not start with a statement keyword, `{`, `;`, a label or a pragma is first parsed as a declaration. Block-scope `consteval { }` and `static_assert` go this way |
| Initializers in a declaration-statement | `cp_parser_init_declarator`, `parser.cc:26480` | Committed before the initializer is parsed ("start_decl has side-effects"). `T x = <expr>;` initializers are not tentative |
| Declaration commit after decl-specifiers | `cp_parser_maybe_commit_to_declaration`, `parser.cc:15622-15632` | |
| Functional cast vs primary-expression | `cp_parser_postfix_expression`, `parser.cc:8936-8957` | In `T(args)` the argument expressions are parsed inside the tentative level. A `{` commits (`8952`) |
| Compound literal | `cp_parser_postfix_expression`, `parser.cc:≈8967` | |
| C-style cast | `cp_parser_cast_expression`, `parser.cc:≈11620-11670` | Pre-scans with `cp_parser_skip_to_closing_parenthesis` under `cp_lexer_save_tokens`. The operand is parsed inside the tentative level unless committed at `11659` |
| Pseudo-destructor after `.` / `->` | `cp_parser_postfix_dot_deref_expression`, `parser.cc:≈9786` | |
| Template arguments | `cp_parser_template_id`, `parser.cc:21380` | Firewalled; the result is cached as `CPP_TEMPLATE_ID` |
| Parameter-declaration-clause vs initializer | `cp_parser_parameter_declaration_list` (`28644`), `cp_parser_parameter_declaration` (`28812`) | Default arguments at block scope can be parsed tentatively |

There are 88 `cp_parser_parse_tentatively (parser)` call sites in `parser.cc`. Enumerating them is not a sound basis for a design.

**Is a statement start ever inside an uncommitted tentative parse?** Not on the paths read:

- lambda bodies and statement-expressions are behind firewalls (`13019`, `5898`);
- class bodies commit at the class head (`cp_parser_class_head`, `parser.cc:30725`);
- function bodies are reached after `cp_parser_init_declarator` commits, or are late-parsed outside any tentative level.

(inferred: not proven for every path; add `gcc_checking_assert (!cp_parser_uncommitted_to_tentative_parse_p (parser))` and see whether it fires.)

**Recommendation for `__immediately_inject` in expression position (plan §11)**

Use the lambda mechanism: parse once behind a firewall, then collapse the construct in place into a single `CPP_PREPARSED_EXPR` token.

1. On seeing `__immediately_inject (` in `cp_parser_primary_expression`, call `cp_parser_start_tentative_firewall (parser)` and keep the returned position (0 means not tentative).
2. Parse and evaluate `e` once. Consume through the closing `)`.
3. Push a lexer over a fresh copy of the expansion. Parse one `cp_parser_expression`. Require `CPP_EOF`. Pop. The push and pop are balanced and happen inside the committed firewall level, so `cp_parser_parse_definitely` never sees the pushed lexer, and commits inside the expansion stop at the firewall.
4. Call `cp_parser_end_tentative_firewall (parser, start, expr)`. If an outer tentative parse rolls back, the re-scan sees one `CPP_PREPARSED_EXPR` token: no re-evaluation, no re-expansion, identical result.

Why not the alternatives:

- **Splicing the expansion into the main buffer**: unsafe; see section 5.
- **A side table keyed by token position**: this is the same idea with an extra data structure. The token already is the slot.

This works because the plan requires the expansion in expression position to be one complete expression. The restrictions it brings (they also apply to lambdas today):

- the expansion cannot supply part of an expression, such as an operator plus an operand;
- errors inside the expansion are hard errors even if the enclosing tentative parse is later abandoned;
- the tree is built once in the context of the first scan.

Statement and declaration positions need no memoisation if they are intercepted before any tentative parse starts (section 6); there a pushed lexer plus a nested loop is enough.

---

## 5. Is the main token buffer mutable?

**Layout.** `cp_lexer::buffer` is a `vec<cp_token, va_gc> *` (`parser.h:84-88`). `cp_lexer_new_main` (`parser.cc:766`) lexes the whole TU with `vec_safe_push` (`parser.cc:≈899`), then fixes `lexer->next_token = lexer->buffer->address ()` and `lexer->last_token` (`parser.cc:≈905-908`). The comment on the struct says "Tokens are never added to the cp_lexer after it is created" (`parser.h:≈81`). A token position is a raw pointer: `typedef struct cp_token *cp_token_position;` (`parser.h:77`).

**What holds raw pointers into the buffer.** Every item below would be invalidated by a reallocation. Every item that points past the insertion point would be invalidated by an in-place shift.

- `cp_lexer::next_token`, `last_token` and the `saved_tokens` stack (`parser.h:91-101`, all `GTY((skip))`), for the main lexer and for every non-owning lexer currently pushed over a sub-range.
- `cp_token_cache::first` / `last` (`parser.h:137-`), stored in:
  - `DECL_PENDING_INLINE_INFO` (`cp-tree.h:3297`);
  - `DEFERRED_PARSE` nodes (`struct tree_deferred_parse`, `cp-tree.h:1429-1431`): default arguments, NSDMIs, noexcept-specifiers, attribute arguments;
  - `parser->omp_declare_simd`, `parser->oacc_routine`, and deferred contracts.
- Positions on the C stack of active parser frames:
  - `saved_token_sentinel` (holds the lexer; the positions are in `saved_tokens`);
  - `statement_token` in `cp_parser_statement`, used later by `cp_lexer_set_token_position` (`parser.cc:≈14647`);
  - firewall `start` positions (`parser.cc:5747`, `13020`);
  - `first` / `last` in `cp_parser_save_member_function_body`, `decl_spec_token_start` (`parser.cc:≈31346`), and dozens of plain `cp_token *token` locals.
- `cp_lexer_previous_token` walks backwards from `next_token` (`parser.cc:1042`).

Locations are not affected: `location_t` values are copied out of tokens, and location wrappers do not point at tokens.

**What is allowed today.** Size-preserving in-place mutation only:

- `cp_lexer_purge_token` / `cp_lexer_purge_tokens_after` (`parser.cc:1549`, `1570`) set `purged_p` and wipe `location`, `u.value` and `keyword`. This is destructive: the original tokens cannot be recovered.
- Retyping one token to `CPP_TEMPLATE_ID`, `CPP_NESTED_NAME_SPECIFIER`, `CPP_DECLTYPE` or `CPP_PREPARSED_EXPR`.
- The EOF sentinel overwrite in `cp_lexer_new_from_tokens`.

**Conclusion.** Inserting an expansion into `lexer->buffer` is not viable. The supported pattern is a separate buffer with a pushed lexer, plus, for re-scans, a size-preserving collapse to one token.

**Corollary for M1 and M7.** Tokens read back out of the main buffer after they have been parsed are no longer the original tokens. M7's receiver range will contain purged slots and `CPP_TEMPLATE_ID` / `CPP_NESTED_NAME_SPECIFIER` / `CPP_DECLTYPE` / `CPP_PREPARSED_EXPR` tokens that carry already-resolved trees.

---

## 6. `name ! (` and `. name ! (`

**Statement start (M4).** In `cp_parser_statement` (`parser.cc:14337`), after the attribute parse, `token = cp_lexer_peek_token (parser->lexer)` is taken at `≈14374`, and the dispatch has an `else if (token->type == CPP_NAME)` branch (`≈14535`) that already peeks the 2nd token to detect a label.

- Add the check at the top of that branch: `cp_lexer_nth_token_is (parser->lexer, 2, CPP_NOT) && cp_lexer_nth_token_is (parser->lexer, 3, CPP_OPEN_PAREN)`. `!=` is a separate token (`CPP_NOT_EQ`), so `name != (` does not match.
- This is before the tentative declaration-statement parse at `14637`.
- It is inside the function's own `saved_token_sentinel saved_tokens (parser->lexer)` (`≈14355`). That is harmless as long as `parser->lexer` is the same object again when the function returns.
- A statement-start `__immediately_inject` goes in the `switch (keyword)` at `≈14440` if it is made a RID, or in the same `CPP_NAME` branch if it stays an identifier.

**Declaration positions (M3, M4)**

- Namespace scope: `cp_parser_declaration` (`parser.cc:17662`), right after `token1` / `token2` are peeked (`≈17690-17692`) and before the attribute handling.
- Class scope: `cp_parser_member_declaration` (`parser.cc:31235`), next to the `static_assert` / consteval-block checks (`31326-31336`) and before `cp_parser_using_declaration` (`31341`).

Neither function has started a tentative parse at that point.

**Expression position (M4).** At the entry of `cp_parser_postfix_expression` (`parser.cc:8505`), `token` is peeked at `≈8518`, before `switch (keyword)`.

- A check there for `CPP_NAME`, `CPP_NOT`, `CPP_OPEN_PAREN` runs before the tentative functional-cast parse at `8936`, which would otherwise run `cp_parser_simple_type_specifier` on `name`.
- The alternative is `case CPP_NAME:` in `cp_parser_primary_expression` (`parser.cc:7079`), but that is reached only after the tentative level at `8936` has been opened and closed.
- Either way the handler must use the firewall and `CPP_PREPARSED_EXPR` route of section 4, because the postfix-expression itself may be inside an outer tentative parse.

**`. name ! (` (M7).** The loop `while (true)` in `cp_parser_postfix_expression` (`parser.cc:≈9036`) has `case CPP_DOT: case CPP_DEREF:` at `≈9291`. It consumes the operator (`≈9301`) and calls `cp_parser_postfix_dot_deref_expression` (`parser.cc:9693`). Add the lookahead at the top of that case, before the consume: next is `CPP_DOT`, 2nd `CPP_NAME`, 3rd `CPP_NOT`, 4th `CPP_OPEN_PAREN`. This is before the pseudo-destructor tentative parse (`parser.cc:≈9786`) and before `complete_type (scope)` (`≈9738`).

**First token of the current postfix-expression.** It is cheap: `cp_parser_postfix_expression` already has it in `token` at entry (`≈8518`), but reuses the variable in the loop (`≈9046`). Add a local `cp_token *first_token = token;`. The receiver range is `[first_token, parser->lexer->next_token)`. The whole chain `a.b.f!()` is handled by one invocation's loop, so `first_token` stays valid; it is a pointer into whichever buffer the current lexer reads, and nothing moves it. Caveats:

- Copy the range skipping `purged_p` tokens.
- The range contains annotated tokens (section 5).
- If the postfix-expression was itself replayed from a `CPP_PREPARSED_EXPR`, the "range" is that single token.
- The receiver tree already built in `postfix_expression` has to be dropped. Its side effects stay, as the plan says.

**Raw-token scanners see the tokens first.** `name!(...)` and `^^{...}` are raw token soup, but they sit inside regions that GCC pre-scans by balancing brackets before parsing:

- `cp_parser_cache_group` (`parser.cc:39177`), used for in-class member function bodies (`parser.cc:≈37150`);
- `cp_parser_cache_defarg` (`39233`);
- `cp_parser_skip_to_closing_parenthesis_1` (`4214`), used for example by the cast pre-scan at `parser.cc:≈11627`;
- `cp_parser_skip_to_end_of_block_or_statement` (`4515`), `cp_parser_skip_to_end_of_statement` (`4334`), `cp_parser_skip_to_end_of_template_parameter_list` (`38325`).

A macro argument with unbalanced `{` or `[`, or a token sequence with unbalanced `(` or `[` (both allowed by plan §3), inside an in-class member function body or a default argument will be mis-cached before the statement parser ever sees it.

---

## 7. No active parser at instantiation

**Parser lifetime**

- `static GTY (()) cp_parser *the_parser;` (`parser.cc:760`), created in `cp_lexer_new_main` (`parser.cc:787`).
- `c_parse_file` (`parser.cc:58221`): `cp_lexer_new_main (); cp_parser_translation_unit (the_parser); ... the_parser = NULL; finish_translation_unit ();` (`58232-58239`).
- The token buffer dies earlier: `cp_parser_translation_unit` ends with `cp_lexer_destroy (parser->lexer); parser->lexer = NULL;` (`parser.cc:5711-5712`), which is `vec_free (lexer->buffer)`.
- Then `c_common_parse_file` calls `c_parse_final_cleanups ()` (`gcc/c-family/c-opts.cc:1460`; `decl2.cc:5812`). It sets `at_eof = 1` and loops `instantiate_pending_templates (retries); ggc_collect ();` (`decl2.cc:5889-5890`; `pt.cc:29364`).

Consequences:

- A token sequence value that points into the main buffer dangles after `parser.cc:5711`.
- Trees referenced only from tokens can be collected at `decl2.cc:5890`.

**What runs without a parser.** Function template bodies deferred to end of TU, plus every class template instantiation they trigger, and vtable or static-initializer driven instantiation. Most class template instantiations happen during parsing, on demand from `complete_type`, with `the_parser` alive but in an arbitrary state: possibly inside uncommitted tentative parses, with `parser->scope`, `in_declarator_p`, `num_template_parameter_lists`, the unparsed queues and so on set for something else.

**Existing parsing during instantiation: none.**

- `DEFERRED_PARSE` is never parsed outside `parser.cc`:
  - `tsubst_default_argument` returns it unchanged (`pt.cc:15074`);
  - `convert_default_arg` errors (`gcc/cp/call.cc:9804`);
  - `get_nsdmi` skips it (`gcc/cp/init.cc:609`);
  - instantiations made before the late parse are recorded in `DEFPARSE_INSTANTIATIONS` (`pt.cc:16742`, `16917`) and patched by the parser when the class closes (`parser.cc:≈30345-30348`).
- All `cp_parser_late_*` functions are static and are called only from `cp_parser_class_specifier` (`parser.cc:30234-30430`) or from other parser code.
- `cp_parser_new` (`parser.cc:4795`) is static and is called only for `the_parser` (`787`, `946`).

**How a consteval block in a class template is instantiated.** `instantiate_class_template` (`pt.cc:12908`):

| Step | Location |
|---|---|
| `push_tinst_level (type)` | `pt.cc:≈12972` |
| `maybe_push_to_top_level (TYPE_MAIN_DECL (type))` | `pt.cc:≈12977`; function at `gcc/cp/name-lookup.cc:9178` (`push_to_top_level` at `8999`) |
| `start_lambda_scope (TYPE_NAME (type))` | `pt.cc:≈13022` |
| `push_scope (CP_TYPE_CONTEXT (type))` | `pt.cc:≈13030` |
| `xref_basetypes` | `pt.cc:≈13098` |
| `pushclass (type)` | `pt.cc:13108` |
| Member loop over `CLASSTYPE_DECL_LIST (pattern)`; a `STATIC_ASSERT` goes to `tsubst_stmt` | `pt.cc:13117-`; `13183-13184` |
| `tsubst_stmt` substitutes the lambda (`tsubst_lambda_expr`, flag copied at `pt.cc:21308`) and calls `finish_static_assert`, which calls `cxx_constant_value` | `pt.cc:20484-20503` |
| `unreverse_member_declarations (type); finish_struct_1 (type); TYPE_BEING_DEFINED (type) = 0;` | `pt.cc:13393-13396` |
| `popclass (); pop_scope (pushed_scope); maybe_pop_from_top_level (push_to_top); pop_tinst_level ();` | `pt.cc:≈13420-13424` |

**Where to drain.** `pt.cc:13184`, immediately after `tsubst_stmt` returns in the member loop. The state there is what member-declaration parsing needs:

- `current_class_type == type`, `TYPE_BEING_DEFINED`;
- the class binding level is pushed, and the enclosing namespace scope is pushed;
- `processing_template_decl == 0` (`saved_scope::x_processing_template_decl`, `cp-tree.h:2132`);
- the "in instantiation of" context is on the tinst stack;
- earlier members are already in `TYPE_FIELDS` (in reverse order; this is harmless);
- `finish_struct_1` has not run yet.

**What a re-created parser needs**

1. **A fresh `cp_parser`.** Do not push onto `the_parser`. A fresh parser has an empty context stack (no tentative state to corrupt), its own unparsed queues (`push_unparsed_function_queues` in `cp_parser_new`, `parser.cc:≈4853`), and default flags. Root it in a `GTY` variable for its lifetime.
2. **The global parser statics.** `declarator_obstack`, `cp_error_declarator` and `no_parameters` are initialised in `cp_parser_translation_unit` (`parser.cc:5586-5593`) and are not torn down afterwards (only an assert at `parser.cc:≈5718`). They are usable after end of TU. (inferred: nothing frees the obstack.)
3. **Member parsing set-up.** `parser->num_classes_being_defined = 1` so nested classes defer correctly, then `cp_parser_member_specification_opt`. In-class function definitions are always saved, not parsed: `cp_parser_save_member_function_body` at `parser.cc:31862` pushes onto `unparsed_funs_with_definitions`.
4. **The late passes.** The second half of `cp_parser_class_specifier` (`parser.cc:30234-30430`: default arguments → noexcept → NSDMI → contracts → bodies) must run for the injected members, and only after `finish_struct_1` (`pt.cc:13394`), since bodies need the complete class. The injection parser therefore has to stay alive from the first drain until after `pt.cc:13396`. Factor that block out into a helper (proposed name `cp_parser_late_parse_unparsed (parser)`).
5. **Scope state.** Nothing extra for class scope beyond what `instantiate_class_template` already set up. For bodies, `cp_parser_late_parsing_for_member` does `start_preparsed_function` itself.
6. **Template parameters are not in scope.** `push_to_top_level` cleared `current_template_parms`, and the class is a specialization. This confirms the plan's "known pitfall": `T` in injected tokens will not resolve, and types must arrive through `\(^^T)` or a splice.
7. **`the_parser` is consulted globally.** `pragma_lex` (`parser.cc:58183`) and `parser.cc:54843` use it. A `CPP_PRAGMA` inside injected tokens at instantiation time would dereference the wrong (or a null) parser.

---

## 8. Diagnostics location chain

**Macro expansion notes.** `maybe_unwind_expanded_macro_loc` (`gcc/diagnostics/macro-unwinding.cc:78`) prints "in expansion of macro %qs" (`:201`). It is called from `virt_loc_aware_text_finalizer` (`:220`), installed at `gcc/c-family/c-opts.cc:187`. It works on virtual locations: each macro expansion has a `line_map_macro` created by `linemap_enter_macro (line_maps *, cpp_hashnode *, ...)` (`libcpp/include/line-map.h:1128`, `libcpp/line-map.cc:849`), and each token gets a location from `linemap_add_macro_token` (`libcpp/internal.h:1000`). Reusing this needs a `cpp_hashnode` macro and a map per injection, and the unwinder is in the finalizer, after the caret.

**Template and constexpr context notes.** These are printed by the C++ text starter. `cp_diagnostic_text_starter` (`error.cc:4004`, installed at `error.cc:309` in `cxx_initialize_diagnostics`) calls, in order:

- `cp_print_error_function` (`error.cc:4021`);
- `maybe_print_instantiation_context` (`error.cc:4458`), which calls `print_instantiation_full_context` (`4211`) and walks `current_instantiation ()` (`struct tinst_level`, `cp-tree.h:7168`), gated by `problematic_instantiation_changed ()` (`pt.cc:29703`) so each context prints once;
- `maybe_print_constexpr_context` (`error.cc:4470`), which walks `cx_error_context ()` (`constexpr.cc:3514`) over the static `call_stack` vector (`constexpr.cc:2432`, pushed by `push_cx_call_context` at `3494`) and prints "in %<constexpr%> expansion of %qs" using `auto_context_line` (`error.cc:4271`);
- `maybe_print_constraint_context` (`error.cc:4609`).

**Cheapest route for "in token sequence injected here".** Copy `maybe_print_constexpr_context`:

- a global stack of injection sites, each a `location_t` of the `queue_injection` call or `__immediately_inject` / `name!` site, optionally with the consteval block location;
- pushed and popped (RAII) around the nested-loop parse of the expansion;
- printed by a new `maybe_print_injection_context` called from `cp_diagnostic_text_starter`, with `auto_context_line sentinel (text_output, loc)`.

Injected tokens keep the `location_t` they had in the `^^{ }` literal, so the caret points into the literal and the note points at the injection site.

Limits of this route:

- **Late-parsed members.** Injected in-class function bodies are parsed after the injection frame has been popped. Fix: the buffer registry of the M2 design also maps a buffer address range to its injection site; `cp_parser_push_lexer_for_tokens` re-pushes the site when `cache->first` lies in a registered buffer, and `cp_parser_pop_lexer` pops it.
- **Non-text sinks.** SARIF and JSON output do not go through the text starter. (inferred)
- **Printed every time.** The stack is printed for every diagnostic while it is non-empty, like the constexpr context, with no "changed" gating.

---

## Proposed design: M2 (`queue_injection`, parse-time contexts)

1. **`constexpr.cc`, `class constexpr_global_ctx`** (`≈1182`). Add `vec<tree> injection_queue;` (or `tree` as a `TREE_LIST`) next to `consteval_block` (`1211`). Add an accessor `cxx_constexpr_queue_injection (const constexpr_ctx *, tree tokseq)` next to `cxx_constexpr_consteval_block` (`1413`), and declare it at `cp-tree.h:≈9512`.
2. **`constexpr.cc`, `cxx_eval_outermost_constant_expr`** (`11603`). When `global_ctx.consteval_block` is set and `!non_constant_p`, move the queue just before the function returns into a file-scope `static GTY(()) vec<tree, va_gc> *pending_consteval_injections`. On a non-constant result, drop it. Export `tree cxx_take_pending_injections (void)`, which returns the queue and clears it. Take-and-clear makes nesting safe: an inner consteval block evaluated during the outer one (through an instantiation) drains its own queue before the outer evaluation finishes. (inferred)
3. **`reflect.cc`**. Add `eval_queue_injection (location_t loc, const constexpr_ctx *ctx, tree call, bool *non_constant_p, ...)`, modelled on the top of `eval_define_aggregate`. Check that the argument is a token-sequence reflection. Copy the `consteval_block == NULL_TREE` rejection (`6421-6429`) with the message "%<queue_injection%> not evaluated from %<consteval%> block". Call `cxx_constexpr_queue_injection` with the sequence and `loc`. Add the `gcc/cp/metafns.gperf` entry (see `:593`) and the `<meta>` declaration; M1 owns that plumbing.
4. **`parser.cc`, new `cp_token_cache *cp_parser_materialize_injection (tree tokseq)`**. Allocate a `vec<cp_token, va_gc>` of length n + 1. Copy the tokens. Clear `purged_p`. Set the last slot to `CPP_EOF` at the last token's location. Push the vector onto `static GTY(()) vec<vec<cp_token, va_gc> *, va_gc> *injected_token_buffers`, and never free it. Return `cp_token_cache_new (buf->address (), buf->address () + n)`. This is the copy-per-injection and the GC root from section 3.
5. **`parser.cc`, new `static void cp_parser_drain_injections (cp_parser *parser, enum injection_ctx)`**. For each queued sequence, in order:
   - `cp_parser_commit_to_tentative_parse (parser)` if `cp_parser_parsing_tentatively (parser)`. This is needed for block scope and mirrors `cp_parser_static_assert` at `19393-19394`.
   - Push the injection site for diagnostics.
   - `cp_parser_push_lexer_for_tokens (parser, cache)`.
   - Run the nested loop: `cp_parser_member_specification_opt` if `at_class_scope_p ()`; `cp_parser_statement_seq_opt (parser, NULL_TREE)` if `at_function_scope_p ()`; otherwise `cp_parser_declaration_seq_opt`.
   - If the next token is not `CPP_EOF`, report "expected end of injected token sequence" and skip.
   - `cp_parser_pop_lexer (parser)`. Pop the site.
6. **`parser.cc`, `cp_parser_consteval_block`** (`17950`). After `finish_static_assert (...)` at `17966`, add `if (tree q = cxx_take_pending_injections ()) cp_parser_drain_injections (parser, ...);`. At this point `next_token` is past `}` and the lambda scope is closed.
7. **`pt.cc`** (M2 stop-gap). After the `finish_static_assert` call in `tsubst_stmt` (`20499-20502`), if `cxx_take_pending_injections ()` returns anything, emit `sorry ("token injection during template instantiation")` so the queue never leaks into an unrelated later parse.
8. **`error.cc`**. Add `maybe_print_injection_context` and call it from `cp_diagnostic_text_starter` (`4004`), plus the site stack (section 8).
9. **Tests**: class scope, namespace scope, block scope, block scope inside an in-class member function body (pushed lexer nested in a pushed lexer), an injected inline member function body (late parse from the injected buffer), an injected access specifier, two `queue_injection` calls in one block (ordering), and an injected nested `consteval { queue_injection (...) }`.

## Proposed design: M3 (`__immediately_inject`) and M4 / M7

Shared helper: `static cp_token_cache *cp_parser_eval_injection_operand (cp_parser *, location_t *)`. It consumes `__immediately_inject (`, parses `e` with `cp_parser_constant_expression`, errors if the result is `instantiation_dependent_expression_p` (plan: a dependent `e` is an error), evaluates with `cxx_constant_value`, consumes `)`, and returns `cp_parser_materialize_injection (value)`.

1. **Spelling.** Make it a RID keyword (`gcc/c-family/c-common.h` `enum rid`, `c_common_reswords` in `c-common.cc`, enabled by `-fproc-macro`), so every dispatch below is a keyword compare and the tentative declaration parse rejects it at once as a non-decl-specifier. (inferred: the RID plumbing was not read in this pass.)
2. **Statement position**: `cp_parser_statement` (`parser.cc:14337`), new `case RID_IMMEDIATELY_INJECT:` in the keyword switch (`≈14440`). Add `gcc_checking_assert (!cp_parser_uncommitted_to_tentative_parse_p (parser))`; if it ever fires, fall back to `cp_parser_commit_to_tentative_parse`. Then run the helper, push the lexer, call `cp_parser_statement_seq_opt`, require EOF, pop, and `return`. Do not `goto restart`: the function's `saved_token_sentinel` is bound to the lexer object. Decide whether a trailing `;` after `)` is consumed; recommended: do not require one, and let a following `;` parse as an empty statement.
3. **Declaration positions**: `cp_parser_declaration` (`17662`, after `token1` / `token2` are peeked) and `cp_parser_member_declaration` (`31235`, next to the checks at `31326-31336`). Same pattern, with `cp_parser_declaration_seq_opt` and `cp_parser_member_specification_opt` as the nested loops.
4. **Expression position**: `cp_parser_primary_expression` (`6656`), keyword case. Follow the recommendation of section 4:
   ```
   cp_token_position start = cp_parser_start_tentative_firewall (parser);   // 5739
   cache = cp_parser_eval_injection_operand (parser, &loc);
   cp_parser_push_lexer_for_tokens (parser, cache);
   cp_expr e = cp_parser_expression (parser);
   if (!cp_lexer_next_token_is (parser->lexer, CPP_EOF)) error "not a complete expression";
   cp_parser_pop_lexer (parser);
   cp_parser_end_tentative_firewall (parser, start, e);                     // 5753: CPP_PREPARSED_EXPR + purge
   return e;
   ```
   `start` must be the position of the `__immediately_inject` token itself; `cp_parser_start_tentative_firewall` returns the current position, so call it before consuming. Statement-level dispatch (edit 2) wins for an expression-statement that begins with the keyword, so the statement form is tried first, as the plan orders it.
5. **M4 `name!(...)`**. Three lookahead sites, all before any tentative parse begins in that function:
   - `cp_parser_statement`, `CPP_NAME` branch (`≈14535`);
   - `cp_parser_declaration` / `cp_parser_member_declaration` entry;
   - `cp_parser_postfix_expression` entry (`≈8518`).

   Handler: collect the argument tokens up to the matching `)`, counting parentheses only. Build the token-sequence value with the M1 constructor. Look up `name` with `cp_parser_lookup_name_simple`. Build `name (tokseq)` with `finish_call_expr`. Evaluate with `cxx_constant_value`. Continue exactly as edits 2 to 4.
6. **M7 `expr.func!(...)`**. In `cp_parser_postfix_expression`, add `cp_token *first_token = token;` at `≈8518`. In `case CPP_DOT:` (`≈9291`), before the consume, add the four-token lookahead. The receiver is `[first_token, next_token)`, copied skipping `purged_p`. Drop `postfix_expression`. Build `func (recv_tokseq, arg_tokseq)` and evaluate it. Push the expansion and parse a `cp_parser_expression` from it. Assign the result to `postfix_expression`, set `idk = CP_ID_KIND_NONE`, and continue the loop. For rollback safety, collapse `[first_token, ')']` into `CPP_PREPARSED_EXPR` at `first_token`, in the way `cp_parser_end_tentative_firewall` does.
7. **Raw scanners.** Either document that macro arguments and token sequences inside in-class member function bodies and default arguments must have balanced `()`, `[]` and `{}`, or teach `cp_parser_cache_group` (`39177`) and `cp_parser_skip_to_closing_parenthesis_1` (`4214`) to skip `^^{ ... }` and `name!( ... )` as units.

## Proposed design: M5 (class template instantiation)

1. **`parser.cc`: stop freeing the main buffer** when `flag_token_injection` is set. In `cp_parser_translation_unit` (`5711`), move the buffer to a GC root instead of calling `cp_lexer_destroy`. Alternatively, guarantee in M1 that token-sequence values own copies; then this edit is unnecessary. Decide together with the M1 owner.
2. **`parser.cc`: export three entry points** (declared in `cp-tree.h`):
   - `void *cp_begin_instantiation_injection (void)`: `cp_parser_new` with a dummy lexer. Allocate an empty owning lexer holding a single `CPP_EOF`, as `cp_lexer_alloc` does, so `parser->lexer` is never NULL. Set `num_classes_being_defined = 1`. Root the parser in a `static GTY(()) vec<cp_parser *, va_gc> *injection_parsers` stack.
   - `void cp_inject_members_at_instantiation (void *, tree queue)`: `cp_parser_drain_injections` with the member loop.
   - `void cp_finish_instantiation_injection (void *)`: run the late passes, then pop the parser.
3. **`parser.cc`: factor `cp_parser_class_specifier` lines `30234-30430`** (the block guarded by `--parser->num_classes_being_defined == 0`) into `static void cp_parser_late_parse_unparsed (cp_parser *)`, so edit 2's finish function can call it. Behaviour for ordinary classes is unchanged.
4. **`pt.cc`, `instantiate_class_template`**:
   - After `tsubst_stmt` at `13184`: `if (tree q = cxx_take_pending_injections ()) { if (!inj) inj = cp_begin_instantiation_injection (); cp_inject_members_at_instantiation (inj, q); }`. This replaces the `sorry` from M2 edit 7 for the class-member case.
   - After `finish_struct_1 (type); TYPE_BEING_DEFINED (type) = 0;` (`13394-13395`) and before `popclass ()` (`≈13420`): `if (inj) cp_finish_instantiation_injection (inj);`. The late passes need the class scope, and `cp_parser_late_parse_unparsed` does its own `push_scope (class_type)`.
5. **`tsubst_stmt` at block scope** (function template bodies, M6): keep the `sorry` (`pt.cc:20499`). If attempted later: create a parser as in edit 2 and run `cp_parser_statement_seq_opt`. `current_function_decl`, the statement list and the local binding level already exist in `instantiate_body` (`pt.cc:28956`), but local name lookup of the instantiated locals goes through `local_specializations`, not through binding levels, so injected tokens cannot see the function's locals by name. (inferred)
6. **Scope notes for the injected tokens.** At `13184` the template parameters are not in scope, the class is `S<args>` with `processing_template_decl == 0`, and name lookup sees the already-instantiated members. Nothing has to be pushed for class scope. Do not call `push_to_top_level` again.
7. **Tests**: the paper's `Tuple<Ts...>` example; instantiation triggered in the middle of parsing from a tentative context, to show the fresh parser isolates state; instantiation at end of TU (`the_parser == NULL`), triggered from a function template body; injected inline member functions whose bodies use the complete class.

---

## Risks the plan did not anticipate

1. **A block-scope consteval block is parsed inside a tentative parse** (`parser.cc:14637`). A drain there must first call `cp_parser_commit_to_tentative_parse`, or `cp_parser_parse_definitely` (`39521`) pops an empty `saved_tokens` of the pushed lexer.
2. **Every consteval block lexically inside any template is deferred** (`pt.cc:30464`), including non-dependent ones and those in non-template member functions of class templates. M2's "function body" target therefore excludes all of these; they are M5 / M6 work.
3. **The loops stop on `CPP_EOF`**. A single loop instance cannot continue across a pushed lexer. The nested-loop drain is required, and state that leaks from it (`current_access_specifier`, linkage and export flags) needs a decision.
4. **Lifetime of injected buffers.** `cp_token_cache` pointers (`GTY((skip))`) to injected in-class bodies, default arguments and NSDMIs are used after the injection lexer is popped, at the close of the outermost class. Buffers must be immortal and GC-rooted. Disabling the GC in the fast phase does not hide a `vec_free` from `cp_lexer_destroy` on an owning lexer.
5. **Parsing mutates tokens.** The same token-sequence value injected twice needs two copies. The M1 value storage must never be handed to a lexer directly; the EOF overwrite alone (`parser.cc:962-966`) would corrupt it.
6. **The main token buffer is freed before end-of-TU instantiation** (`parser.cc:5711`), and `ggc_collect` runs between instantiation rounds (`decl2.cc:5890`). The plan's GC-off parameters do not stop `vec_free`.
7. **M7 receiver tokens are post-parse tokens**: purged slots, `CPP_TEMPLATE_ID`, `CPP_NESTED_NAME_SPECIFIER`, `CPP_DECLTYPE` and `CPP_PREPARSED_EXPR` carrying bound trees and deferred access checks. The macro receives semantically pre-resolved tokens, not source tokens, and the originals cannot be recovered (`cp_lexer_purge_tokens_after` wipes them). `__report_tokens` on a receiver will look odd.
8. **Raw bracket-balancing scanners run before the parser sees macro calls** (`cp_parser_cache_group` and the others in section 6). They count `{}` and `[]` as well as `()`. Unbalanced braces or brackets inside `name!( ... )` or `^^{ ... }` within in-class member function bodies, default arguments or error-recovery skips are mis-scanned.
9. **`queue_injection` in a nested constant evaluation inside the block is rejected**, if the `define_aggregate` check is copied. One example is the initializer of a local `constexpr` variable; a call inside an immediate invocation that is folded separately is another (inferred). Each of those is its own outermost evaluation, with `consteval_block == NULL_TREE`.
10. **Side effects are not transactional.** `define_aggregate` commits its effect before the evaluation is known to be constant. `queue_injection` can do better by dropping the queue on failure, but `namespace_inject` (immediate) cannot.
11. **Members injected at instantiation have no template info.** They are plain members of an implicit instantiation. `define_aggregate` avoids this by converting the type to an explicit specialization (`reflect.cc:≈6536-6538`); injection cannot. Likely trouble: explicit instantiation of the class, `DECL_TEMPLATE_INFO` assumptions when iterating members, mangling, and modules. (inferred)
12. **Injected in-class member bodies at instantiation need a second phase after `finish_struct_1`**, which means factoring the tail of `cp_parser_class_specifier` out and keeping a parser alive across the rest of `instantiate_class_template`. The plan's "re-create a parser" line hides this.
13. **`the_parser` is a global used by pragma handling** (`parser.cc:58183`, `54843`). `CPP_PRAGMA` tokens inside an injected sequence parsed by a second parser, or after `the_parser = NULL`, will misbehave. Reject pragma tokens in token sequences.
14. **Hard errors in abandoned alternatives.** With the firewall approach, an `__immediately_inject` reached only inside a tentative parse that is later abandoned still evaluates and reports errors. Lambdas behave the same way today.
15. **`cp_parser_statement`'s `saved_token_sentinel` is bound to the lexer object** (`parser.cc:≈14355`, assert at `1665`). A handler in that function must leave `parser->lexer` identical on exit, or replicate the OpenMP fix-up at `parser.cc:≈14598-14605`.
16. **Diagnostics for late-parsed injected bodies** lose the "injected here" note unless the site is tied to the buffer and not to the dynamic extent of the drain.
