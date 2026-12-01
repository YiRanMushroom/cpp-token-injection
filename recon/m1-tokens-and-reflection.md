# M1 recon: tokens and reflection values in the GCC tree

Tree: WSL `Ubuntu-24.04:/opt/p3294/gcc`, branch `token-injection`, HEAD `11bd34f69fc`
(trunk snapshot gcc-17-20261122 + 2 reflection patches). Read-only survey, 2026-11-30.
All paths are relative to the GCC source root. Line numbers are for this HEAD.
"(inferred)" marks conclusions drawn from surrounding code rather than read directly.

File sizes for orientation: `gcc/cp/parser.cc` 58528 lines, `gcc/cp/reflect.cc` 9741,
`gcc/cp/constexpr.cc` 14061, `gcc/cp/metafns.gperf` 709, `libstdc++-v3/include/std/meta` 694.

---

## 1. Lexing and the token buffer

### 1.1 `cp_token` (`gcc/cp/parser.h:42-73`, `GTY(())`)

| Field | Line | Notes |
|---|---|---|
| `enum cpp_ttype type : 8` | 44 | libcpp kinds plus the C++-only kinds of §5 |
| `enum rid keyword : 8` | 47 | `RID_MAX` unless `type == CPP_KEYWORD` |
| `unsigned char flags` | 49 | libcpp token flags, e.g. `PREV_WHITE` (`libcpp/include/cpplib.h:200`) |
| `implicit_extern_c`, `error_reported`, `purged_p`, `tree_check_p`, `main_source_p` (1 bit each) | 51-61 | 3 bits spare |
| `location_t location` | 65 | |
| `union cp_token_value u` | 67-72 | `u.value` (a `tree`) or `u.tree_check_value` (a `struct tree_check *`, `parser.h:30-38`), discriminated by `tree_check_p` |

`typedef struct cp_token *cp_token_position` (`parser.h:77`).

What `u.value` holds is decided in `c_lex_with_flags` (`gcc/c-family/c-lex.cc:587`):

- `CPP_NAME`: the `IDENTIFIER_NODE` (`c-lex.cc:606-607`).
- `CPP_NUMBER`, char literals: already converted to `INTEGER_CST`/`REAL_CST`/... The source
  spelling is gone (`0x10` and `16` are the same token value).
- String literals: because the C++ lexer passes `C_LEX_STRING_NO_JOIN`
  (`parser.cc:773`, `901`; flag defined `c-family/c-pragma.h:293`), each string token is kept
  separate and holds a `STRING_CST` of the **raw, untranslated source spelling**
  (`c-lex.cc:792-799`). Joining and charset translation happen later in
  `cp_parser_string_literal_common` (`parser.cc:4955`), which reads
  `TREE_STRING_POINTER (tok->u.value)` as source text (`parser.cc:5005-5006`).
- Keywords: `cp_lexer_get_preprocessor_token` (`parser.cc:1128`) turns a `CPP_NAME` whose
  identifier satisfies `IDENTIFIER_KEYWORD_P` into `CPP_KEYWORD` and sets `keyword`
  (`parser.cc:1151-1160`). This is done once, at lex time.

### 1.2 Whole-TU lexing

- `cp_lexer` (`parser.h:84-128`, `GTY(())`): `vec<cp_token, va_gc> *buffer` (87),
  `last_token` / `next_token` (91, 95, both `GTY((skip))`), `saved_tokens` (101, `GTY((skip))`,
  the tentative-parse stack), `saved_type` / `saved_keyword` (104-105), `struct cp_lexer *next` (108).
- `cp_lexer_new_main` (`parser.cc:766`) reads **every** token of the TU into `lexer->buffer`
  before parsing starts: loop at `parser.cc:797-902`, `vec_safe_push` + 
  `cp_lexer_get_preprocessor_token` at 900-901. Initial capacity `CP_LEXER_BUFFER_SIZE`
  (`parser.cc:284`), allocated in `cp_lexer_alloc` (`parser.cc:683`).
- The parser is the GC root: `static GTY (()) cp_parser *the_parser;` (`parser.cc:760`),
  `cp_parser::lexer` (`parser.h:247`).
- **The buffer does not live forever.** `cp_parser_translation_unit` ends with
  `cp_lexer_destroy (parser->lexer); parser->lexer = NULL;` (`parser.cc:5710-5712`), which
  `vec_free`s the buffer (`parser.cc:984-996`). `c_parse_file` then sets `the_parser = NULL`
  (`parser.cc:58237`) **before** `finish_translation_unit ()` (`parser.cc:58239`), i.e. before
  end-of-TU template instantiation.

### 1.3 `cp_token_cache` and replay

- `cp_token_cache` (`parser.h:137-143`): just `cp_token *first, *last`, both `GTY((skip))`.
  The comment at `parser.h:131-135` says outright that the GC does not walk it because
  "everything in here is referenced through a lexer". Created by `cp_token_cache_new`
  (`parser.cc:1773`, a plain `ggc_alloc`).
- Replay: `cp_parser_push_lexer_for_tokens (parser, cache)` (`parser.cc:4889`) calls
  `cp_lexer_new_from_tokens` (`parser.cc:953`), which makes a non-owning lexer
  (`buffer = NULL`) and **overwrites `cache->last` in place with `CPP_EOF`**, remembering the
  old type/keyword in `saved_type`/`saved_keyword` (`parser.cc:962-967`). `cp_parser_pop_lexer`
  (`parser.cc:4903`) calls `cp_lexer_destroy`, which restores that token (`parser.cc:988-992`).
  Consequence: `last` must point at a writable token slot one past the range.
- Capturing a range: `cp_parser_cache_group (parser, end, depth)` (`parser.cc:39177`) consumes
  tokens to a matching `}`/`)`. It is **not** directly usable for `^^{ }`: it also nests on
  `(` (39211), nests on `CPP_PRAGMA` (39217), and aborts on `;` at depth 0 or when
  `end == CPP_CLOSE_PAREN` (39187-39189).

Model user (member function bodies):

1. `cp_parser_save_member_function_body` (`parser.cc:37073`): records `first`, runs
   `cp_parser_cache_group (parser, CPP_CLOSE_BRACE, 0)` (37155), stores
   `DECL_PENDING_INLINE_INFO (fn) = cp_token_cache_new (first, last)` (37164).
2. `cp_parser_late_parsing_for_member` (`parser.cc:37331`): 
   `cp_parser_push_lexer_for_tokens (parser, tokens)` (37373), parse, 
   `cp_parser_pop_lexer (parser)` (37396).

Same shape for default arguments / NSDMI: `cp_parser_cache_defarg` (`parser.cc:39233`) builds
a `DEFERRED_PARSE` node with `DEFPARSE_TOKENS` (`parser.cc:39421`; node defined
`cp-tree.def:217`, struct `tree_deferred_parse` at `cp-tree.h:1429-1433`), replayed by
`cp_parser_late_parse_one_default_arg` (`parser.cc:37443`, push 37455, pop 37494).

A second, more relevant model — **a lexer that owns a synthesized buffer**: the OpenMP
attribute code builds a fresh `cp_lexer_alloc ()`, `quick_push`es copied and fabricated tokens
plus an explicit `CPP_EOF`, and links it in with `lexer->next = parser->lexer`
(`parser.cc:14155-14194`; again at 54719-54746, 54844-54871, 55711-55728).

### 1.4 GC status

| Object | GTY | Rooted how | What dangles |
|---|---|---|---|
| `cp_token` | `GTY(())`, union with `desc` | only as an element of a `vec<cp_token, va_gc>` | — |
| `cp_lexer::buffer` | walked | `the_parser->lexer` | freed explicitly at `parser.cc:5711` |
| `cp_lexer::next_token/last_token/saved_tokens` | `skip` | — | raw pointers into the buffer |
| `cp_token_cache::first/last` | `skip` | the cache object itself is GC-allocated and reachable from `DECL_PENDING_INLINE_INFO` / `DEFPARSE_TOKENS`, but the tokens are not marked through it | both pointers dangle once the main buffer is freed; trees in `u.value` are kept alive only by the buffer |

So a token sequence value must **copy** its tokens into its own `vec<cp_token, va_gc>` that is
reachable from a tree. Pointing into the main buffer is unsafe after `parser.cc:5711` even with
GC disabled, because `vec_free` is an explicit `ggc_free`.

Also: tokens in the main buffer are **mutated in place** by normal parsing (§5:
`CPP_TEMPLATE_ID`, `CPP_NESTED_NAME_SPECIFIER`, `CPP_DECLTYPE`, `CPP_PREPARSED_EXPR`,
`purged_p`). A range that has already been parsed once is no longer the original token run.
This does not affect `^^{ }` (its body is skipped, never parsed) but it does affect the M7
"take back the receiver's token range" plan.

---

## 2. How `^^` is parsed today

- Token: `CPP_REFLECT_OP` (`libcpp/include/cpplib.h:116`). libcpp produces it for `^^` whenever
  the language is C++26 or later — `CPP_OPTION (pfile, lang) >= CLK_GNUCXX26`
  (`libcpp/lex.cc:4378-4385`) — **independent of `-freflection`**.
  `[:` / `:]` are `CPP_OPEN_SPLICE` / `CPP_CLOSE_SPLICE` (`cpplib.h:104-105`, `lex.cc:4365`, `4408`).
- The only consumer of `CPP_REFLECT_OP` in the parser: `cp_parser_unary_expression`
  (`parser.cc:10414`) at `parser.cc:10655-10656` calls `cp_parser_reflect_expression`.
- `cp_parser_reflect_expression` (`parser.cc:10265`):
  - 10267-10272: error "reflection is only available with -freflection" if `!flag_reflection`.
  - 10274-10275: consumes `^^`.
  - 10278: `loc` = location of the operand.
  - 10281 onward: three tentative attempts — `cp_parser_reflection_name` (10282),
    `cp_parser_type_id_1` (10301), `cp_parser_id_expression` (10330) — then `^^::` (10365-10371),
    then `error_at (loc, "%<^^%> cannot be applied to this operand")` (10374).
  - Every success path returns `get_reflection (loc, t)` (`reflect.cc:141`).
- **Branch point for `^^{`**: between line 10275 (after consuming `^^`) and line 10281
  (before the first `cp_parser_parse_tentatively`). At that point
  `cp_lexer_next_token_is (parser->lexer, CPP_OPEN_BRACE)` is the test.
- `^^{` today: all three tentative parses fail on `{`, it is not `::`, so it reaches the hard
  error at 10374. No existing grammar accepts `^^` followed by `{` (the only use of
  `CPP_REFLECT_OP` is the one above; GCC has no blocks extension). The syntax is free.
- Caveat: `cp_parser_unary_expression` is frequently reached inside a tentative parse, so the
  `^^{` handler (and any interpolator expression inside it) can run more than once for the same
  tokens. The handler must not mutate the main buffer.

---

## 3. Backslash in the preprocessor

- libcpp, `_cpp_lex_direct` default case (`libcpp/lex.cc:4420-4475`): a `\` is not a
  punctuator. It first tries `forms_identifier_p` (`lex.cc:2122`), which treats `\` as the start
  of an identifier **only** if the next char is `u`, `U` or `N` (UCN / named char,
  `lex.cc:2160-2181`); if `_cpp_valid_ucn` rejects it the cursor is restored (2179).
  Otherwise the single byte becomes `CPP_OTHER` via `create_literal (..., CPP_OTHER)`
  (`lex.cc:4473`). No diagnostic from libcpp.
  - `\(`  → `CPP_OTHER("\")`, `CPP_OPEN_PAREN`
  - `\id` → `CPP_OTHER("\")`, `CPP_NAME(id)`
  - `\tokens` → `CPP_OTHER("\")`, `CPP_NAME(tokens)`
  - Anything starting `\u`, `\U`, `\N` goes down the UCN path first; whether a malformed UCN
    there is diagnosed was not checked (inferred: not relevant to the three R2 spellings, but
    relevant to any future interpolator name starting with u/U/N).
- The front end never sees it. `c_lex_with_flags`, `case CPP_OTHER` (`c-lex.cc:728-743`):
  `error_at (*loc, "stray %qc in program", c)` then `goto retry` — **the token is dropped**.
  The C++ parser receives only `(`, or `id`, or `tokens`, plus one error. `parser.cc` contains
  no reference to `CPP_OTHER` at all.
- Side effects to know about:
  - The name after the backslash is an ordinary `CPP_NAME` at preprocessing time, so a macro
    called `id` or `tokens` would be expanded there (inferred from normal macro expansion rules).
  - Whitespace between `\` and the name is not visible in the token kinds; only via
    `PREV_WHITE` in `cp_token::flags`.
  - `cpp_avoid_paste` has a special case for `CPP_OTHER` `\` followed by `CPP_NAME`
    (`lex.cc:4810-4811`), relevant only to `-E` output spacing.
- Decision this forces: interpolators need a change in **`gcc/c-family/c-lex.cc`** (let a
  backslash through as a token), not only in the parser. Nothing in libcpp itself has to change.

---

## 4. Reflection values

### 4.1 Representation

- `std::meta::info` is `meta_info_type_node` (`cp-tree.h:271`), an `OPAQUE_TYPE` of pointer
  size created in `init_reflection` (`reflect.cc:59-82`), named `decltype(^^int)`.
  `REFLECTION_TYPE_P` at `cp-tree.h:1927`.
- A reflection constant is `REFLECT_EXPR` (`cp-tree.def:600`, `tcc_expression`, **1 operand**).
  `REFLECT_EXPR_HANDLE (NODE)` = operand 0 (`cp-tree.h:1934`). The kind is not an operand: it is
  stored in `base.u.bits.address_space` (`REFLECT_EXPR_KIND` / `SET_REFLECT_EXPR_KIND`,
  `cp-tree.h:1973-1978`), hence 8 bits.
- `enum reflect_kind : addr_space_t` (`cp-tree.h:1952-1970`), all existing kinds:
  `REFLECT_UNDEF` (derive the category from the handle), `REFLECT_OBJECT`, `REFLECT_VALUE`,
  `REFLECT_VAR`, `REFLECT_PARM`, `REFLECT_DATA_MEMBER_SPEC`, `REFLECT_BASE`,
  `REFLECT_ANNOTATION`. Eight values; plenty of room.
- Construction: `get_reflection_raw (loc, t, kind)` (`reflect.cc:99`, **static**) does
  `build1_loc (REFLECT_EXPR, meta_info_type_node, t)`, sets kind, `TREE_CONSTANT`,
  `TREE_READONLY`. The public `get_reflection` (`reflect.cc:141`, declared `cp-tree.h:9569`)
  adds entity-specific checks (pack index, `resolve_nondeduced_context_or_error`,
  `mark_exp_read`, ...) that make no sense for tokens — use the raw one.
- Null reflection: handle `unknown_type_node` (`reflect.cc:282-303`).
- In the constant evaluator `REFLECT_EXPR` is a leaf: `cxx_eval_constant_expression` returns it
  unchanged (`constexpr.cc:10030-10031`); `potential_constant_expression_1` says true
  (`constexpr.cc:12739`); `reduced_constant_expression_p`-style check at `constexpr.cc:5325`.
  It never reaches the middle end: `cp_genericize_r` replaces it by 0 after
  `check_out_of_consteval_use` (`cp-gimplify.cc:2636-2640`).

### 4.2 Equality

- `compare_reflections (lhs, rhs)` (`reflect.cc:9150`): null handling, then kinds must match
  (9160-9167), then `resolve_nondeduced_context` and `maybe_get_first_fn` on both handles
  (9169-9179), then per-kind rules (`REFLECT_PARM`, `REFLECT_DATA_MEMBER_SPEC`,
  `REFLECT_ANNOTATION`, `REFLECT_BASE`, types), falling back to `cp_tree_equal` (9221).
- Callers: `cxx_eval_binary_expression` (`constexpr.cc:5848-5852`) for `==`/`!=`;
  `cp_tree_equal`, `case REFLECT_EXPR` (`tree.cc:4546-4547`).
- Type checking of `==` on two `info`: `cp_build_binary_op` (`typeck.cc:5483`),
  `typeck.cc:6400-6401`.

### 4.3 Printing

- Diagnostics: `dump_expr`, `case REFLECT_EXPR` (`error.cc:3347-3520`): special forms for
  `REFLECT_ANNOTATION` and `REFLECT_DATA_MEMBER_SPEC`, otherwise `^^` followed by
  `dump_decl` / `dump_type` / `dump_expr (h)` (3497-3518). An unknown handle goes to
  `dump_expr (pp, h, flags)`.
- `cxx_pretty_printer::unary_expression`, `case REFLECT_EXPR` (`cxx-pretty-print.cc:902-913`).
- `std::meta::display_string_of`: `eval_display_string_of` (`reflect.cc:3790`); unknown things
  end at `pp_string (&pp, "<unsupported reflection>")` (`reflect.cc:3848`) — no ICE.

### 4.4 Mangling — would ICE

`write_reflection` (`mangle.cc:4250`) calls `reflection_mangle_prefix` (`reflect.cc:9583`),
which tries every category via the `eval_is_*` predicates and ends in `gcc_unreachable ()`
(`reflect.cc:9728`). A token-sequence reflection used as a template argument of something that
gets mangled is an **ICE, not a sorry**. One early `sorry` + return in
`reflection_mangle_prefix` fixes that.

### 4.5 Modules — silently wrong or ICE, no sorry

- `module.cc` has no `REFLECT_EXPR` case; it is streamed as a generic expression. `module.cc`
  contains no mention of `address_space` (grep), so (inferred) the reflect kind is not streamed
  for any reflection today.
- For a new `tcc_exceptional` handle node: `trees_out::core_vals` (`module.cc:6411`) has
  `default: break;` (6583), so an unknown code is written with no payload (inferred: the token
  vector would be dropped silently). The existing list of "must never be streamed" codes
  (`DEFERRED_PARSE` etc., `module.cc:6586-6596` and `7175-7180`) ends in `gcc_unreachable ()`.
  Adding the new code to that list gives a clean ICE; a `sorry` has to be written by hand.

### 4.6 Other places that look inside a `REFLECT_EXPR` handle

All of these need a "token sequence → nothing to do" early-out, or they will hand an unknown
node to generic code:

| Where | Line | What it does with the handle |
|---|---|---|
| `tsubst_expr`, `case REFLECT_EXPR` | `pt.cc:23677-23702` | default branch `RECUR (h)` then `get_reflection` |
| `iterative_hash_template_arg` | `pt.cc:1968-1978` | hashes kind, then "operands as usual" |
| `value_dependent_expression_p` | `pt.cc:30371-30387` | `uses_template_parms (handle)` |
| `min_vis_expr_r` | `decl2.cc:3123-3160` | visibility from the handle |
| `strip_typedefs_expr`-style walker | `tree.cc:2170` | returns `t` (fine) |
| `find_immediate_fndecl` | `constexpr.cc:11510` | stops walking (fine) |
| `process_metafunction` arg loop | `reflect.cc:8101-8121` | passes the handle to every `eval_*`; they test `TREE_CODE`, so most return false / throw (inferred) |

---

## 5. Tokens that carry trees

Defined in `gcc/c-family/c-common.h:414-433`, numbered after `CPP_KEYWORD`:
`CPP_TEMPLATE_ID` (417), `CPP_NESTED_NAME_SPECIFIER` (424), `CPP_DECLTYPE` (427),
`CPP_PREPARSED_EXPR` (430), `N_CP_TTYPES` (433, sizes `binops_by_token[]` at `parser.cc:2458`).
The libcpp table has about 90 entries, so new kinds still fit `type : 8`.

| Kind | Payload | Created | Consumed |
|---|---|---|---|
| `CPP_NESTED_NAME_SPECIFIER` | `u.tree_check_value` (`value` = scope, `checks`, `qualifying_scope`) | `parser.cc:8267-8279` | `parser.cc:39165-39170` via `saved_checks_value` (`parser.cc:1461`) |
| `CPP_TEMPLATE_ID` | `u.tree_check_value->value` = template-id | `parser.cc:21573-21585` | `parser.cc:21331-21334` |
| `CPP_DECLTYPE` | `u.tree_check_value->value` = expr | `parser.cc:19755-19766` | `parser.cc:19626-19630` |
| `CPP_PREPARSED_EXPR` | plain `u.value` = an already-built expression | `cp_parser_end_tentative_firewall`, `parser.cc:5753-5767` | `cp_parser_primary_expression`, `parser.cc:6686`, in the same `case` list as `CPP_NUMBER` and the char literals: consumes the token and uses `token->u.value` as the expression |
| `CPP_PRAGMA` | `u.value` = `INTEGER_CST` pragma id | e.g. `parser.cc:14166-14169` | pragma dispatch |
| `CPP_EMBED` | `u.value` = `RAW_DATA_CST` | `parser.cc:881-882` | initializer parsing |

The pattern in all the first four: overwrite the **first** token of the range in place, then
`cp_lexer_purge_tokens_after (lexer, start)` (`parser.cc:1570`) marks the rest `purged_p`.

**`CPP_PREPARSED_EXPR` is the model for the `\(e)` pseudo-literal**: plain `u.value`,
`tree_check_p == false`, `keyword = RID_MAX`, and the primary-expression parser already accepts
it wherever a literal is accepted. For an integer or a `meta::info` value the evaluated constant
can be stored as-is. A `string_view` value has no ready consumer: string tokens are expected to
carry source spelling (§1.1), so either re-spell the value as a quoted, escaped `CPP_STRING`
token, or use `CPP_PREPARSED_EXPR` holding a `STRING_CST`/class constant and accept that it does
not take part in adjacent-literal concatenation (design choice for IMPLEMENTATION_NOTES).

`cp_lexer_print_token` (`parser.cc:1674`) is the existing token printer: identifiers and
keywords by `IDENTIFIER_POINTER`, strings as the raw spelling, numbers with
`print_generic_expr`, everything else by **kind name** (`"OPEN_PAREN"`, not `(`), and its name
table stops at `NESTED_NAME_SPECIFIER`. For readable `__report_tokens` output use
`cpp_type2name` for punctuators instead (inferred: declared in `cpplib.h`, not checked for
C++-only kinds).

---

## 6. Metafunction plumbing

### 6.1 The pieces

1. **`gcc/cp/metafns.gperf`**
   - `enum metafn_code` (line 24 onward): one `METAFN_*` per function.
   - Signature encoding: `METAFN_KIND_SHIFT = 5` (266); `enum metafn_kind_ret` (271);
     `enum metafn_kind_arg` (≈293-307: `VOID`, `INFO`, `TINFO`, `REFLECTION_RANGE`,
     `REFLECTION_RANGET`, `INPUT_RANGE`, `SIZE_T`, `UNSIGNED`, `OPERATORS`, `ACCESS_CONTEXT`,
     `DATA_MEMBER_OPTIONS`, `TEMPLATE_PARM`, `TEMPLATE_PARM_REF`); `enum metafn_kind_args`
     (0-3 args); `enum metafn_kind` = return kind | args, e.g. `METAFN_KIND_BOOL_INFO`.
   - `struct metafn_info { const char *name; metafn_code code; metafn_kind kind; }` (461-471).
   - After `%%` (472), one line per function: `name, METAFN_CODE, METAFN_KIND_xxx,`
     e.g. line 476 `has_identifier, METAFN_HAS_IDENTIFIER, METAFN_KIND_BOOL_INFO,`.
     Lookup is by unqualified name only.
2. **`gcc/cp/metafns.h`** — generated, **checked in**. Rule in `gcc/cp/Make-lang.in:192-204`:
   regenerated only with `--enable-maintainer-mode` or after deleting the file by hand; command
   `gperf -o -C -E -k '1,4,5,11,14,$' -D -N find -L C++ metafns.gperf --output-file metafns.h`.
   **`gperf` is not installed in the WSL distro** (`which gperf` prints nothing).
   Included at `reflect.cc:33`.
3. **Recognition**: `metafunction_p (fndecl)` (`reflect.cc:398-421`): `flag_reflection`,
   consteval (`DECL_IMMEDIATE_FUNCTION_P`), declared in namespace `std::meta`
   (`decl_in_std_meta_p`, `reflect.cc:373`), user-provided, **no body** (`!DECL_INITIAL`).
   `decl2.cc:5413` suppresses the "used but never defined" diagnostic for these.
4. **Call site in the evaluator**: `cxx_eval_call_expression` (`constexpr.cc:4525`) at
   `constexpr.cc:4602-4625`: bails out (non-constant) if `mce_unknown`, sets
   `ctx->global->state_dependent`, calls `process_metafunction`, then evaluates the returned
   tree with `cxx_eval_constant_expression`.
5. **Dispatch**: `process_metafunction` (`reflect.cc:8057`):
   `metafn_lookup::find (ident, len)` (8065-8066); "unknown metafunction" error (8070);
   `check_metafn_return_type` (8082, defined 7983); argument loop driven by
   `METAFN_KIND_ARG (minfo, argno)` (8093-8163) filling `h`/`kind` (arg 0 `info`), `h1`
   (arg 1 `info`), `hvec`, `expr`, `type`; then `switch (minfo->code)` (8172 onward) calling
   `eval_*`.
6. **Library declaration**: `libstdc++-v3/include/std/meta`, inside
   `#if __glibcxx_reflection >= 202603L` (line 40), namespace `std::meta` (85). Bodiless
   consteval declarations, e.g. line 199 `consteval bool has_identifier(info);`.
7. **Std module export list**: `libstdc++-v3/src/c++23/std.cc.in` (`using std::meta::has_identifier;`
   at 2129). Only matters for `import std;`.
8. **Feature-test macro**: `libstdc++-v3/include/bits/version.def:2443-2451`
   (`name = reflection`, `extra_cond = "__cpp_impl_reflection >= 202603L"`).

There is no separate `.def` list; the gperf file is the single table.

### 6.2 Walk-through A: `has_identifier` (`info` → `bool`)

- `metafns.gperf:28` `METAFN_HAS_IDENTIFIER`; `metafns.gperf:476` table line with
  `METAFN_KIND_BOOL_INFO`.
- `<meta>:199` `consteval bool has_identifier(info);`; `std.cc.in:2129`.
- `process_metafunction`: arg loop `case METAFN_KIND_ARG_INFO` (`reflect.cc:8101-8121`) calls
  `get_info` (`reflect.cc:426`), which checks the argument type, runs
  `cxx_eval_constant_expression`, requires `REFLECT_EXPR_P`, and yields `h` + `kind`.
- `reflect.cc:8191-8192`: `case METAFN_HAS_IDENTIFIER: return eval_has_identifier (h, kind);`
- `eval_has_identifier` (`reflect.cc:3580`) returns `boolean_true_node` / `boolean_false_node`.

(`is_type`: `metafns.gperf:517`, `reflect.cc:8281`, `eval_is_type` at `reflect.cc:1286` — same shape.)

### 6.3 Walk-through B: a string argument

**No metafunction takes `std::string_view` by value.** Strings come in as a forwarding
reference to an input range: `METAFN_KIND_ARG_INPUT_RANGE`.

- `reflect_constant_string`: `metafns.gperf:589`
  `reflect_constant_string, METAFN_REFLECT_CONSTANT_STRING, METAFN_KIND_INFO_INPUT_RANGE,`;
  `<meta>:402-403` `template<ranges::input_range _Rg> consteval info reflect_constant_string(_Rg&&);`
- Arg loop does nothing for it (`reflect.cc:8134-8137`, "Handled in eval_reflect_constant_*").
- `reflect.cc:8460-8462` → `eval_reflect_constant_string` (`reflect.cc:6617`), which calls
  `get_range_elts (loc, ctx, call, 0, ..., REFLECT_CONSTANT_STRING, fun)` (`reflect.cc:519`,
  kinds enum at 503-507) and gets back a `STRING_CST`.
- Closest to "takes a `string_view`": `exception::_S_exception_cvt_to_utf8`
  (`metafns.gperf` last lines, `<meta>:140-143`, `reflect.cc:8764`,
  `eval_exception__S_exception_cvt_tofrom_utf8` at `reflect.cc:7609`), called with a
  `string_view` from the exception constructors (`<meta>:101`, `107`).
- **Returning** a `string_view`: `get_string_literal (name, elt_type)` (`reflect.cc:2529`) +
  `build_special_member_call (..., complete_ctor_identifier, ...)` + `build_cplus_new`
  (`reflect.cc:3754-3758`).
- **Reading** a string-like object without the range machinery: `class cexpr_str`
  (`cp-tree.h:9740`, `type_check` at `semantics.cc:13420`, `extract` at `semantics.cc:13490`
  and `13504`) — it accepts anything with `data()`/`size()`; used by `static_assert` messages
  and by `cxx_eval_constexpr_diag` (`constexpr.cc:2490`). This is the easy way to read the
  `string_view` operands of `\id(...)`.

### 6.4 Adding a metafunction (`queue_injection (info)` returning `void` in M2)

There is no `METAFN_KIND_RET_VOID` today; adding one touches `enum metafn_kind_ret`
(`metafns.gperf:271`), `check_metafn_return_type` (`reflect.cc:7983`), a new
`METAFN_KIND_VOID_INFO`, the table line, the `METAFN_` enum, the dispatch `case`, the `<meta>`
declaration, optionally `std.cc.in`, and a `gperf` run. Returning `info` or `bool` avoids the
new return kind.

### 6.5 Alternative: compiler builtins

Two existing styles:

- **Front-end builtin function** (recommended for `__report_tokens`). Model:
  `__builtin_constexpr_diag`, which already prints during constant evaluation.
  - enum `CP_BUILT_IN_CONSTEXPR_DIAG` in `enum cp_built_in_function` (`cp-tree.h:7260-7270`)
  - declared in `cxx_init_decl_processing` (`decl.cc:5619`) with
    `add_builtin_function ("__builtin_constexpr_diag", void_vaintftype, CP_BUILT_IN_CONSTEXPR_DIAG, BUILT_IN_FRONTEND, NULL, NULL_TREE)`
    (`decl.cc:5734-5741`). Note `init_reflection ()` runs **after** this (`decl.cc:5886-5887`),
    so `meta_info_type_node` does not exist yet at that point — use a varargs type as the
    neighbours do, or declare the new builtin after line 5887.
    `SET_DECL_IMMEDIATE_FUNCTION_P (decl)` makes a builtin consteval (`decl.cc:5747`).
  - evaluated in `cxx_eval_builtin_function_call` (`constexpr.cc:2920`), switch case at
    `constexpr.cc:2984-2986` → `cxx_eval_constexpr_diag` (`constexpr.cc:2449`), which also
    shows the "do nothing when `mce_unknown`" guard (`constexpr.cc:2536-2540`).
  - whitelisted in `builtin_valid_in_constant_expr_p` (`tree.cc:561`, list at 572-582)
  - dropped at gimplification: `cp-gimplify.cc:1053-1055` (`*expr_p = void_node`)
  - `__builtin_is_string_literal` is the same pattern (`decl.cc:5727-5732`,
    `constexpr.cc:3153-3167`, `semantics.cc:14575`, used from `<meta>:55-83`).
- **Keyword (`RID_*`) with custom parsing**. Model: `__builtin_bit_cast` —
  `RID_BUILTIN_BIT_CAST` in `c-family/c-common.h:172`, reserved-word table entry
  `c-family/c-common.cc:437` (`D_CXXONLY`), parsed by a `case RID_BUILTIN_BIT_CAST:` at
  `parser.cc:8903` (enclosing function not checked; inferred `cp_parser_postfix_expression`). This is the right style for `__immediately_inject` (M3), which the plan
  wants to be a parser construct, not for `__report_tokens`.

---

## 7. Command-line flags

- Definition, `gcc/c-family/c.opt:2372-2374`:
  ```
  freflection
  C++ ObjC++ Var(flag_reflection) Init(0)
  Enable experimental C++26 Reflection.
  ```
  The `Var()` creates the global `flag_reflection`; no handler code is needed.
- Dialect check: `c_common_post_options` (`c-family/c-opts.cc:848`), lines 1284-1286:
  error unless `cxx_dialect >= cxx26`. This is where "`-ftoken-injection` requires
  `-freflection`" and "`-fproc-macro` requires `-ftoken-injection`" belong.
- Feature macro: `c_cpp_builtins` (`c-family/c-cppbuiltin.cc:911`), lines 1130-1133:
  `__cpp_impl_reflection=202603L` if `flag_reflection`, else `cpp_warn` on the name.
- What else the flag gates: `init_reflection ()` (`decl.cc:5886`), `metafunction_p`
  (`reflect.cc:401`), `cp_parser_reflect_expression` (`parser.cc:10267`), plus scattered checks
  in `decl.cc`, `decl2.cc`, `name-lookup.cc`, `module.cc` (17310 puts `/reflection` in the CMI
  dialect string), `pt.cc`, `semantics.cc`, `typeck2.cc`, `cp-gimplify.cc`.
- Not gated by it: lexing of `^^`, `[:`, `:]` (language level only, §2).
- Documentation: `gcc/doc/invoke.texi:253` (option summary) and 3745-3746.

---

## 8. Operators on `info` in constant evaluation

- `==` / `!=`: typed in `cp_build_binary_op` (`typeck.cc:6400-6401`); evaluated in
  `cxx_eval_binary_expression` (`constexpr.cc:5755`) at `constexpr.cc:5848-5852` by
  `compare_reflections`. Template-argument equivalence goes through `cp_tree_equal`
  (`tree.cc:4546`) to the same function. So token-sequence equality is one new branch in
  `compare_reflections`, placed right after the kind loop (`reflect.cc:9167`) and before
  `resolve_nondeduced_context` (9169).
- Concatenation — paper wording (P3294R2, checked against the published HTML):
  - §4.2: "Given that we need `\tokens` anyway, additionally adding concatenation with `+` and
    `+=` doesn't seem as necessary"; §4.5 calls `+` not essential. **R2 has no built-in `+` or
    `+=` on `info`.** Concatenation is `^^{ \tokens(a) \tokens(b) }`.
  - §4.3: "two tokens concatenated together preserve their identity, they are not pasted
    together into a single token."
  - §4.3 on `==`: "It is unclear if we want to support `==` for token sequences ... this paper
    will use `==` at least for exposition purposes."
  - §4.2: interpolated expressions are evaluated "when the token sequence is evaluated".
  - The plan's M1 item "拼接" is therefore satisfied by `\tokens`; no operator is needed.
- If `+` were wanted anyway: `cp_build_binary_op` has no branch accepting two `OPAQUE_TYPE`
  operands for `PLUS_EXPR` (`case PLUS_EXPR` at `typeck.cc:5784`, not read in detail), so it is
  rejected as invalid operands before constant evaluation. It would need (a) an
  `info + info → info` branch there, like the `EQ_EXPR` one at 6400, and (b) a `PLUS_EXPR`
  branch in `cxx_eval_binary_expression` next to `constexpr.cc:5848`. A user-written
  `operator+` is impossible because `info` is not a class or enumeration type.

---

## 9. Tests

- `gcc/testsuite/g++.dg/reflect/`: 665 `.C` files and one `test.json` (a small JSON data
  file used by some test). **No `.exp` file in the directory.**
- Driver: `gcc/testsuite/g++.dg/dg.exp`. `find-cxx-tests` (lines 33-41) recurses into every
  subdirectory that has no `.exp` of its own; `g++-dg-runtest $tests "" $DEFAULT_CXXFLAGS`
  (line 46) with `DEFAULT_CXXFLAGS = " -pedantic-errors -Wno-long-long"` (line 26).
  So a new sibling directory is picked up automatically, and
  `make check-c++ RUNTESTFLAGS="dg.exp=reflect/*"` is the right filter form.
- Header lines used (counts over the directory):
  - `// { dg-do compile { target c++26 } }` — 647 files
  - `// { dg-additional-options "-freflection" }` — 619 files
  - `// { dg-do run { target c++26 } }` — 16
  - variants: `"-freflection -fmodules"` (4), `"-freflection -g"` (4), `"-freflection -O0"` (4),
    `dg-options "-freflection"` (6)
- Typical file (`is_type1.C`): the two header lines, a one-line comment, `#include <meta>`,
  `using namespace std::meta;`, then `static_assert`s.
- Naming: `<topic><N>.C` (`annotations12.C`, `alias3.C`, `p2996-17.C`).
- Note `-pedantic-errors` is on by default: any pedwarn the new syntax triggers becomes an
  error unless the test sets its own `dg-options`.

Suggested sibling: `gcc/testsuite/g++.dg/token-injection/`, header
```
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }
```
`__report_tokens` output can be matched with `dg-message` if it is emitted as a note through
the diagnostic machinery (as `__builtin_constexpr_diag` does), which is a reason to print with
`inform` rather than `fprintf (stderr, ...)`.

---

## Proposed M1 implementation sketch

Ordered so that each step compiles and has something to test.

**Step 1 — flag.** `gcc/c-family/c.opt`, after `freflection` (2372): add
`ftoken-injection` / `C++ ObjC++ Var(flag_token_injection) Init(0)` and likewise `fproc-macro`
(`flag_proc_macro`). `c-family/c-opts.cc` after line 1286: error if `flag_token_injection &&
!flag_reflection`, and if `flag_proc_macro && !flag_token_injection`. Optional:
`c-cppbuiltin.cc` near 1130, define a private macro (e.g. `__cpp_impl_token_injection`) so
`<meta>` can guard new declarations.

**Step 2 — storage node.** New `tcc_exceptional` code modelled on `DEFERRED_PARSE`:
- `cp-tree.def` (near 217 or 600): `DEFTREECODE (TOKEN_SEQ, "token_seq", tcc_exceptional, 0)`.
- `cp-tree.h`: `struct GTY(()) tree_token_seq { struct tree_base base; vec<cp_token, va_gc> *tokens; };`
  with accessor `TOKEN_SEQ_TOKENS`, next to `tree_deferred_parse` (1429); new
  `TS_CP_TOKEN_SEQ` in the enum (≈2046) and a union member in `lang_tree_node` (≈2070).
  `cp_token` is only forward-declared in `cp-tree.h`; the GC marker for
  `vec<cp_token, va_gc>` already exists because of `cp_lexer::buffer` (inferred: no extra
  gengtype work; `parser.h` is in `gtfiles`, `cp/config-lang.in:38`).
- `decl.cc` `cp_tree_node_structure` (21455): `case TOKEN_SEQ: return TS_CP_TOKEN_SEQ;`
- `cp-objcp-common.cc` `cp_tree_size` (≈207): `case TOKEN_SEQ: return sizeof (tree_token_seq);`
- `tree.cc` `cp_walk_subtrees` (6409): add to the no-children list.
- `module.cc` 6587 and 7175: add to the never-streamed lists (or `sorry`).
- `cp-tree.h` `enum reflect_kind` (1969): add `REFLECT_TOKENS`.

**Step 3 — capture `^^{ ... }` without interpolators.** `parser.cc`,
`cp_parser_reflect_expression`, between 10275 and 10281:
`if (flag_token_injection && cp_lexer_next_token_is (parser->lexer, CPP_OPEN_BRACE)) return cp_parser_token_sequence (parser, loc);`
New `cp_parser_token_sequence`: consume `{`; loop with a brace depth counter
(`CPP_OPEN_BRACE` ++, `CPP_CLOSE_BRACE` --, stop at depth 0; error on `CPP_EOF`, and decide
what to do with `CPP_PRAGMA`/`CPP_PRAGMA_EOL`); **copy** each token into a fresh
`vec<cp_token, va_gc>` (skip `purged_p` tokens); consume the closing `}`. Do not use
`cp_parser_cache_group`. Build the result through a new exported function in `reflect.cc`,
e.g. `tree get_token_sequence_reflection (location_t, vec<cp_token, va_gc> *)`, which makes the
`TOKEN_SEQ` node and calls `get_reflection_raw (loc, node, REFLECT_TOKENS)`.
Test: `constexpr std::meta::info t = ^^{ int x = 1; };` compiles; unbalanced `}` / EOF errors.

**Step 4 — keep the generic reflection code away from the new handle.**
- `reflect.cc` `compare_reflections`, after 9167: `if (lkind == REFLECT_TOKENS)` → token-wise
  compare: same length; per token same `type`, `keyword`, and `u.value` equal (pointer equality
  for identifiers, `cp_tree_equal` for literal constants and for `CPP_PREPARSED_EXPR`).
  Ignore `location` and `flags`.
- `reflect.cc` `reflection_mangle_prefix` (9583), at the top: `sorry` for `REFLECT_TOKENS`.
- `pt.cc` 23677 (`tsubst_expr`): return `t` unchanged for `REFLECT_TOKENS`;
  `pt.cc` 30371 (`value_dependent_expression_p`): return false;
  `pt.cc` 1968 (`iterative_hash_template_arg`): hash kind + token count, then return.
- `decl2.cc` 3126 (`min_vis_expr_r`): `case REFLECT_TOKENS:` → `VISIBILITY_ANON`, no walk.
- `error.cc` 3351 (`dump_expr`): `case REFLECT_TOKENS:` print `^^{ ... }` using the printer of step 6.
- `reflect.cc` `eval_display_string_of` (3790): optional branch printing the tokens.
Test: `static_assert (^^{ a b } == ^^{ a b });`, `!=` on different sequences, sequence vs `^^int`.

**Step 5 — let the backslash reach the parser.** `c-family/c-lex.cc`, `case CPP_OTHER`
(728-743): when `c == '\\'`, C++ and `flag_token_injection`, do not error and do not `retry`;
return the token (type `CPP_OTHER`, `*value = NULL_TREE`). `parser.cc`: because nothing in the
parser expects `CPP_OTHER`, diagnose a backslash that is **outside** a token sequence at a
single point — simplest is `cp_parser_token_sequence` being the only place that accepts it and
`cp_parser_error`-style "stray '\\' in program" wherever else a `CPP_OTHER` is consumed
(inferred: an unexpected token kind yields an ordinary syntax error, so the minimum is to make
that message readable). Alternative: track `^^{` depth in `cp_lexer_new_main`'s loop
(`parser.cc:797`) and emit the old error there for backslashes outside a literal.

**Step 6 — interpolators at the literal.** In the capture loop of step 3, on `CPP_OTHER('\')`:
- next is `CPP_OPEN_PAREN` → `\(e)`: consume `(`, `cp_parser_assignment_expression`
  (`parser.cc:12146`) or `cp_parser_expression` (12319), require `)`.
- next is `CPP_NAME` `id` + `(` → `\id(...)`: `cp_parser_parenthesized_expression_list`
  (`parser.cc:9959`).
- next is `CPP_NAME` `tokens` + `(` → `\tokens(e)`: one expression.
- Push one placeholder token into the vector: a new kind added after `CPP_PREPARSED_EXPR` in
  `c-family/c-common.h:430-433` (e.g. `CPP_INTERPOLATION`, bump `N_CP_TTYPES`), with `u.value` =
  `TREE_LIST`/`TREE_VEC` of (interpolator kind as `INTEGER_CST`, parsed operand expressions).
- If any placeholder was pushed, the literal is no longer a constant: return a new expression
  code instead of a `REFLECT_EXPR`: `DEFTREECODE (TOKEN_SEQ_EXPR, "token_seq_expr",
  tcc_expression, 1)` with operand 0 = the `TOKEN_SEQ` node, type `meta_info_type_node`,
  `TREE_CONSTANT` unset. Register with `MARK_TS_EXP` (`cp-objcp-common.cc:704`).
- Nested literal inside a literal (`^^{ ... ^^{ \(x) } ... }`): decide and record which level
  owns the interpolator (R2 is silent as far as this survey found).

**Step 7 — evaluate.** 
- `constexpr.cc` `cxx_eval_constant_expression` (9838), next to `case REFLECT_EXPR` (10030):
  `case TOKEN_SEQ_EXPR:` → call a new `eval_token_sequence (ctx, t, non_constant_p, overflow_p,
  jump_target)` living in `reflect.cc` (so it can use `get_reflection_raw`). It walks the
  vector, and for each placeholder evaluates the operands with `cxx_eval_constant_expression
  (ctx, e, vc_prvalue, ...)`:
  - `\(e)`: integer or `info` constant → `CPP_PREPARSED_EXPR` token with `u.value` = the
    constant; `string_view` → see the choice in §5.
  - `\id(...)`: read strings with `cexpr_str` (`cp-tree.h:9740`), integers with `tree_to_shwi`;
    concatenate; `get_identifier`; emit `CPP_NAME` — or `CPP_KEYWORD` with
    `C_RID_CODE` if `IDENTIFIER_KEYWORD_P` (mirror `parser.cc:1151-1160`), or reject keywords.
  - `\tokens(e)`: must evaluate to a `REFLECT_EXPR` of kind `REFLECT_TOKENS`; append its tokens.
  Result: new `TOKEN_SEQ` → `get_reflection_raw (loc, seq, REFLECT_TOKENS)`.
- `constexpr.cc` `potential_constant_expression_1` (12662), near 12739: `case TOKEN_SEQ_EXPR:`
  recurse into the placeholder operands (or just return true for M1).
- `pt.cc` `tsubst_expr`: `case TOKEN_SEQ_EXPR:` → `sorry` (templates are M5).
- `error.cc` `dump_expr`: print it.
Test: `\tokens` concatenation equals the hand-written sequence; `\id("get_"sv, name)`; `\(42)`.

**Step 8 — `__report_tokens`.** Front-end builtin, copying `CP_BUILT_IN_CONSTEXPR_DIAG`:
- `cp-tree.h` 7268: `CP_BUILT_IN_REPORT_TOKENS`.
- `decl.cc`, after `init_reflection ()` (5887) or with a varargs type near 5737:
  `add_builtin_function ("__report_tokens", ..., CP_BUILT_IN_REPORT_TOKENS, BUILT_IN_FRONTEND, NULL, NULL_TREE)`,
  `SET_DECL_IMMEDIATE_FUNCTION_P`.
- `constexpr.cc` 2984: `case CP_BUILT_IN_REPORT_TOKENS:` → evaluate arg 0, require
  `REFLECT_TOKENS`, print with `inform (loc, ...)`; return `void_node`. Keep the
  `mce_unknown` guard (2536).
- `tree.cc` 578 (`builtin_valid_in_constant_expr_p`) and `cp-gimplify.cc` 1053: add the case.
- Printer: one function `print_token_sequence (pretty_printer *, vec<cp_token, va_gc> *)` shared
  with step 4; `cp_lexer_print_token` (`parser.cc:1674`) is the starting point but prints kind
  names for punctuators.
Test: `consteval { __report_tokens (^^{ int x = 1; }); }` with a `dg-message`.

**Step 9 — tests.** `gcc/testsuite/g++.dg/token-injection/*.C`, no `.exp` needed (§9).

Nothing in M1 needs `metafns.gperf`, `<meta>` or `gperf`. They are first needed for
`queue_injection` in M2: install `gperf` in the WSL distro before then.

---

## Corrections to plan §7 (and to §3.1 where the code contradicts it)

1. **"GCC lexes the whole TU into a buffer and keeps it" — only until the end of parsing.**
   The buffer is freed at `parser.cc:5711`, and `the_parser` is cleared at `parser.cc:58237`
   before `finish_translation_unit`. `cp_token_cache` is two unrooted raw pointers
   (`parser.h:137-143`). Token sequences must copy their tokens; this is a correctness issue,
   not a GC-timing issue that disabling collection hides.
2. **Buffer tokens are rewritten in place by parsing** (`CPP_TEMPLATE_ID`,
   `CPP_NESTED_NAME_SPECIFIER`, `CPP_DECLTYPE`, `CPP_PREPARSED_EXPR`, `purged_p`; §5). The M7
   idea of re-reading the receiver's token range after it has been parsed as an expression gets
   those rewritten tokens, not the source tokens.
3. **Interpolators need `gcc/c-family/c-lex.cc`**, which §7 does not list. Today a `\` outside
   a literal is diagnosed and discarded there (`c-lex.cc:728-743`); the parser never sees it.
   libcpp needs no change.
4. **§3.1 "string concatenation is already done" does not hold in this front end.** Adjacent
   string literals stay separate tokens holding raw spelling (`C_LEX_STRING_NO_JOIN`,
   `parser.cc:773`); joining happens when a string-literal is parsed (`parser.cc:4955`).
   Consequence: a sequence ending in a string followed by a sequence starting with one **will**
   be joined when the result is eventually parsed, unless the injection code prevents it.
5. **Numeric and character literal tokens have lost their spelling** (converted to constants
   at `c-lex.cc`), so `__report_tokens` prints values, and `0x10` equals `16` under any
   token-wise `==`.
6. **Keywords are fixed at lex time** (`parser.cc:1151-1160`); an identifier manufactured by
   `\id` is not automatically a keyword token.
7. **`metafns.gperf` is not the whole dispatch table story**: `metafns.h` is a checked-in
   generated file, regenerated only by deleting it or with maintainer mode
   (`Make-lang.in:192-204`), and `gperf` is not installed in the WSL distro. There is no
   `void` return kind and no by-value `string_view` argument kind.
8. **Extra files for library-visible functions**: `libstdc++-v3/src/c++23/std.cc.in` (std module
   export list) and `libstdc++-v3/include/bits/version.def` (feature macros), besides `<meta>`.
9. **`__report_tokens` belongs with the front-end builtins** (`decl.cc:5734`, `cp-tree.h:7260`,
   `constexpr.cc:2984`, `tree.cc:561`, `cp-gimplify.cc:1053`), none of which §7 lists.
   `__builtin_constexpr_diag` already does "print during constant evaluation".
10. **The reflect kind is not a tree operand**: `REFLECT_EXPR` has one operand (the handle) and
    the kind sits in the 8 `address_space` bits (`cp-tree.h:1973`). "A new reflection kind
    holding a token array" is therefore two things: a new `reflect_kind` value and a new tree
    node type for the handle.
11. **"consteval block evaluation context in `constexpr.cc`"**: a consteval block is parsed as
    a `static consteval` lambda that is called inside a `static_assert`
    (`cp_parser_consteval_block`, `parser.cc:17950-17968`; `parser.cc:13532-13541`). The place
    where "the block has just been evaluated and the parser stands right after it" is that
    function, in `parser.cc` — relevant to M2's queue.
12. **Mangling and modules do not `sorry` on an unknown reflection**: mangling hits
    `gcc_unreachable` (`reflect.cc:9728`); module streaming has no case and would drop the
    payload (inferred). Both exclusions need an explicit `sorry`.
13. **`^^` is lexed in any C++26 mode, with or without `-freflection`** (`lex.cc:4381-4384`);
    `-freflection` itself requires `-std=c++26` (`c-opts.cc:1284`).
14. Confirmed as guessed: `gcc/cp/parser.cc`, `reflect.cc`, `constexpr.cc`, `pt.cc`,
    `cp-tree.h`, `cp-tree.def`, `c-family/c.opt`, `libstdc++-v3/include/std/meta`,
    `gcc/testsuite/g++.dg/reflect/`; the names `cp_token_cache`, `REFLECT_EXPR`,
    `cp_parser_push_lexer_for_tokens`, `cp_parser_pop_lexer` exist as spelled.

Housekeeping: `gcc/cp/reflect.cc.orig` is an ignored leftover of a patch application in the
tree (shown by `git status --ignored`); harmless.
