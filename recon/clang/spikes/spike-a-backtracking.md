# Spike A: splicing a macro expansion into the token stream under backtracking

Worker w5, 2026-12-03. Ticket SPIKE-A (follow-up: INJ-SPLICE).

Trees:
- Clang: `ti/main` = `94a570ff4b2c` (worktree `/opt/clang-ti/wt-w5/llvm-project`). File:line references are at that commit unless marked "patch".
- The experiment patch is on branch `w5` (commit listed in §7). It is not for landing. It was relinked privately against the verified tag `ti-t023`, and again against `ti-t024` after the rebase (§3.5 rerun and probe rerun: same results).
- GCC fork: `/opt/p3294/gcc` `token-injection` = `6d89382266b`. The compiler used for comparison is `/opt/p3294/install-rel6/opt/gcc-token-injection`.

Markers: **[V]** = checked in source or measured by the experiment. **[U]** = inference, not tested.

---

## 0. Answer

**Yes. A spliced expansion can survive a revert and be re-parsed, with the macro evaluated exactly once, as in GCC ("a splice is permanent", KNOWN_ISSUES 179).**

It needs three things:

1. **A rewrite of the token cache.** The splice must replace the call's tokens in the preprocessor's token cache. A plain `EnterTokenStream` is not enough.
2. **A rewrite of every unannotated-backtrack copy.** The same replacement must be made in each copy of the cache that unannotated tentative parses keep.
3. **A wider tentative-parse window.** A tentative parse must keep its own first token inside the backtrack window, instead of restoring a saved copy of that token.

**Where the pieces sit.** All three are lexer-stack operations:
- (1) and (2) are one new `Preprocessor` function, `SpliceTokens(NumCallTokens, Expansion)`, of about 70 lines.
- (3) is a 10-line change to `TentativeParsingAction` plus one `Preprocessor` function.
- The parser side is one helper, `TokenInjectionParser::trySpliceMacroCall()`. It recognizes, evaluates and consumes the call up to its last token, then calls `SpliceTokens`. Each call site is one line: "if a call was spliced, restart this production".

**Where the helper must be called.** At every point where the parser dispatches on the kind of the current token to choose a production. This includes the **tentative twin** of a dispatch, `isCXXDeclarationSpecifier`. Clang decides declaration versus expression there, usually *before* any tentative parse starts. Without a splice in that scanner, `m!(int) x = 1;`, `for (m!(int) i = 0; …)` and `if (m!(int) k = 2)` are classified as expressions **[V]**.

**Template-id annotation.** It needs nothing extra. Annotations that start in, end in, or span an expansion work. This includes a template-id whose `>` comes from the expansion, and a nested-name-specifier completed by an expansion. The template-id's own tentative parses do not re-evaluate the call **[V]**.

**What fails without the design.** Measured on 33 probe files, all accepted by GCC with every call evaluated once:
- **Naive splice** (`EnterTokenStream` at the call): after an unannotated revert it evaluates the macro twice and produces a garbled stream. Examples are `template<> int R<m!(1)>::m = 5;` and `R<m!(m!(2))>`.
- **Cache rewrite without the window change:** it breaks the stream when the tentative parse starts at the call's first token and reverts (`[[assume(m!(k) = 1)]]`).
- **Full design:** matches GCC on every probe **[V]**.

---

## 1. GCC: behaviour and mechanism

**Behaviour.**
- A macro call met during a tentative parse is expanded there, once. The expansion stays in the token stream whatever the tentative parse decides (KNOWN_ISSUES 179). This is "the macro is evaluated once, at the first parse that reaches it; if that parse is abandoned the expansion stays".
- Calls are recognized at fixed grammar positions (KNOWN_ISSUES 178): the start of a statement, a declaration, a member-declaration, a decl-specifier-seq, a type-specifier-seq, and a cast-, unary- and postfix-expression; and after an operand of a binary expression. They are not recognized after a declarator or in a template argument that is not parsed as an expression. In practice GCC accepts `sz<id!(int)>()`, because the type-id path reaches a type-specifier-seq.
- Probes (§3): GCC accepts all 33 probe files that are valid C++ after expansion, and evaluates each call exactly once. The probes covered: statement and for-init declarations, a decltype operand, a lambda init-capture, `[[assume]]`, template arguments (value and type), nested calls, an expansion that closes a template-id, a member declaration, a default argument, a condition declaration, and a cast. `constexpr_print_str` in the macro counts the evaluations.

**Mechanism** (`gcc/cp/parser.cc`; the comment at `parser.cc:779–788`, `cp_parser_splice_macro` at `parser.cc:10006`, `cp_parser_splice` at `parser.cc:9909`) **[V]**:
- GCC lexes the whole translation unit into one token buffer. A tentative parse is only a saved position in that buffer: `cp_lexer_save_tokens` / `cp_lexer_rollback_tokens`.
- A splice turns the first token of the call into a `CPP_SPLICE_JUMP`, which leads to a new buffer `[jump back][expansion][jump to the token after the call]`. The remaining call tokens are purged.
- Every buffer walker follows jumps: consume, peek, rollback, purge, bracket scans. That is about 10 patched lexer primitives (`injection-mechanism.md` §1).
- Because a rollback only moves the position back inside the same rewritten buffer, it reads the expansion. The splice is permanent without any extra bookkeeping.

---

## 2. Clang: the code paths that matter

### 2.1 The token cache and backtracking (Lex)

| What | Where | Relevance |
|---|---|---|
| `EnableBacktrackAtThisPos(Unannotated)`: pushes `CachedLexPos` as the backtrack position; in unannotated mode also pushes a **copy** of `CachedTokens` and the number of tokens in the copy's snapshot part | `PPCaching.cpp:65` | the backtrack position is *after* the parser's current token (already lexed) |
| `Backtrack()`: `CachedLexPos` = position; unannotated: `CachedTokens` = the copy | `PPCaching.cpp:97` | an unannotated revert throws away every change made to the main cache, splices included |
| `CachingLex`: replays the cache; at its end lexes from below and appends to the cache **and to the innermost unannotated copy only** | `PPCaching.cpp:107–141` | outer copies receive the inner level's tokens only when it ends (`PopUnannotatedBacktrackTokens`, `:73`) |
| `PeekAhead` (`NextToken`, `GetLookAheadToken`) | `PPCaching.cpp:164` | lookahead appends to the cache and the innermost copy as well |
| `AnnotatePreviousCachedTokens`: finds the annotation's first token **by location**, searching backwards, and replaces the range | `PPCaching.cpp:177–198` | silently does nothing if no cached token has that location (§2.4) |
| `EnterTokenStream` in caching mode: in the middle of the cache it **inserts** into `CachedTokens`; at its end it pushes the token lexer **below** the caching lexer | `PPLexerChange.cpp:176–195` | the naive splice (§3.3) |
| `EnterToken` (inserts at `CachedLexPos`, main cache only) | `Preprocessor.h:2021` | the copies do not see it (§5) |
| `IsolatedTokenStreamRAII`: sets the cache aside for a nested parse (ours) | `PPCaching.cpp:17–46` | a macro evaluation that runs a nested parse during a tentative parse is already isolated |

### 2.2 Tentative parsing (Parse)

`TentativeParsingAction` is at `Parser.h:8634`. Its constructor saves `PrevTok = P.Tok` and enables backtracking. Its `Revert()` backtracks and then sets `P.Tok = PrevTok`.

So **the parser's current token at the start of a tentative parse is outside the backtrack window**. A splice whose call starts at that token cannot rewrite it: after the revert the parser holds the raw first token of the call, followed by whatever the cache now holds (§3.3, f1).

The tentative parses that run *real* parse functions, and so can reach a splice site (from all 60 `TentativeParsingAction` uses in `clang/lib/Parse`):

| Site | Real parse inside | Ends with |
|---|---|---|
| `isCXXDeclarationStatement` identifier case, `ParseTentative.cpp:47` (**unannotated**) | `ParseOptionalCXXScopeSpecifier` → template arguments → `isCXXTypeId` → scanner | revert |
| `isCXXDeclarationStatement` default case, `ParseTentative.cpp:104` (**unannotated**) | `isCXXSimpleDeclaration` → scanner, `TryAnnotate…` (decltype operands) | revert if declaration |
| `ParseDirectDeclarator` scope specifier, `ParseDecl.cpp:6676` (**unannotated**) | `ParseOptionalCXXScopeSpecifier` (template arguments, decltype) | revert/commit |
| default argument / NSDMI comma heuristic, `ParseCXXInlineMethods.cpp:1270` (**unannotated**, under `Sema::TentativeAnalysisScope` `:1271`) | `TryParseParameterDeclarationClause` / `TryParseInitDeclaratorList` | revert |
| lambda introducer, `ParseExprCXX.cpp:798`; designator check `ParseInit.cpp:70`; attribute check `ParseTentative.cpp:674` | init-capture initializer (`ParseExprCXX.cpp:1040–1059`: parsed, then **annotated back** as `annot_primary_expr`) | commit / revert |
| `[[assume(e)]]`, `ParseDeclCXX.cpp:4637` | `ParseConditionalExpression` from the **first token of `e`** | commit; revert if `e` is not a conditional-expression |
| template template argument, `ParseTemplate.cpp:1395` | `ParseTemplateTemplateArgument` | revert on failure |
| `isConstructorDeclarator`, `ParseDecl.cpp:6270` | scope specifier | revert |

Pure scanners (`TryParse*`, `isCXXTypeId`, `isCXXSimpleDeclaration` after its fast path) do not parse expressions. The only one that reaches a grammar position GCC treats as a splice site is `isCXXDeclarationSpecifier` (`ParseTentative.cpp:1077`, switch at `:1109`). It is the per-specifier dispatch shared by every disambiguation: statements, for-init, conditions, `isCXXTypeId` (template arguments, `sizeof`, casts) and parameter clauses.

### 2.3 Where Clang decides before any tentative parse

`isCXXSimpleDeclaration` (`ParseTentative.cpp:121`) first classifies the first token with `isCXXDeclarationSpecifier`, *without* a tentative parse. It starts a `RevertingTentativeParsingAction` only when the answer is `Ambiguous`.

So the common case `m!(int) x = 1;` meets the call in the scanner with no backtracking active (§3.4, backtraces). The splice is then an ordinary `EnterTokenStream`. Backtracking matters only in the rarer paths of the table above, but there it decides correctness.

### 2.4 Annotations

- **Template-id annotation** (`AnnotateTemplateIdToken`, `ParseTemplate.cpp:1106`, `PP.AnnotateCachedTokens` at `:1191`, `:1226`). It locates its first token, the template name, by location. If the name is an expansion token, it is in the cache and is found. The `>` may come from the source or from an expansion. Both work **[V]** (c9, g3, g4).
- **Annotations whose recorded start is the call's first token.** The lambda init-capture records `StartLoc = Tok.getLocation()` before parsing (`ParseExprCXX.cpp:1040`). If the parse splices at that very token, the token with that location is gone from the cache, and `AnnotatePreviousCachedTokens` finds nothing and silently skips the annotation (`PPCaching.cpp:185–197` has no "not found" check). The effect is only a re-parse of the *expansion* tokens; nothing is re-evaluated **[V]** (c5: one evaluation, correct value). This is a missed optimization, not an error. With the naive splice the same annotation happens to *hide* the double evaluation, because it swallows call and expansion tokens alike.

---

## 3. Experiment

### 3.1 The patch (branch `w5`, see §7)

- **A test-only identity macro.** `__w5_id!(tokens)` expands to its argument tokens. Each evaluation prints `W5-EXPAND line:col #n` (n counts per call location) and whether backtracking was active.
- **The helper.** `TokenInjectionParser::spliceTestMacroCall()` (patch, `ParseTokenInjection.cpp`) recognizes `__w5_id ! (`, consumes the call up to its `)` (the current token is then `)`), "evaluates", calls `PP.SpliceTokens(N, Args)` (N = number of tokens consumed for the call), then consumes the `)`, so the next token read is the first token of the expansion.
- **Hook calls (3 one-liners):**
  - `ParseCastExpression` start: restart;
  - the `ParseDeclarationSpecifiers` loop: `continue`;
  - `isCXXDeclarationSpecifier` before its switch: restart.
- **`Preprocessor::SpliceTokens`** (patch, `PPCaching.cpp`):
  - Without backtracking it calls `EnterTokenStream`.
  - With backtracking it replaces the last N cache entries by the expansion and sets `CachedLexPos` to their start. Then it rewrites the same run in each unannotated copy, innermost first. The innermost copy ends like the main cache (unread tokens are never annotated), so the run is `FromEnd` tokens before its end. If the run lies in that copy's snapshot part, it is also in the next outer copy at the same distance from that copy's end, and the snapshot size is adjusted. Every rewritten run is compared token by token with the call (kind, location, length); a mismatch is reported.
- **`Preprocessor::EnableBacktrackAtCurrentToken`** (patch): the backtrack position is the parser's current token. If that token is the last cached one, the position is one earlier. If it came from below the cache, which is only possible when no backtracking is active, it is inserted in front of the unread cache. `TentativeParsingAction` (patch, `Parser.h`) uses it and, on `Revert()`, re-lexes the current token instead of restoring `PrevTok`.
- **Variants, selected by environment:**
  - `naive`: `EnterTokenStream` at the call;
  - `cache0`: `SpliceTokens`, upstream window;
  - `cache1`: `SpliceTokens` plus the window change (the design).
- **Stress mode** (`W5_STRESS`): every identifier met at a splice site is spliced by itself, once per location. Meaning does not change, but every splice site goes through the cache and copy rewriting.

### 3.2 Probes

The files are in `/opt/clang-ti/scratch/w5/probesA` (`c1`–`c18`, `d19`–`d26`, `e1`–`e8`, `f1`, `g1`–`g4`). The GCC versions with a real raw-token macro are in `/opt/clang-ti/scratch/w5/gcc`, `gcc2`.

### 3.3 Results (evaluations per call; acceptance)

| Probe | What it exercises | GCC | naive | cache0 | cache1 |
|---|---|---|---|---|---|
| c1, c8, c12, c14, c16, c17 | expressions, nested calls, no backtracking | ok, 1 | ok, 1 | ok, 1 | ok, 1 |
| c2, c15, c18 | `decltype(m!(x)) y` in a block, a template, a for-init (the statement parser annotates `decltype` before disambiguation) | ok, 1 | ok, 1 | ok, 1 | ok, 1 |
| c3, c4, c9, c11, g1 | `m!(int) x`, for-init, condition, an expansion that opens a template-id (`m!(S<1)> s`), an empty expansion — spliced **in the scanner** `isCXXDeclarationSpecifier` | ok, 1 | ok, 1 | ok, 1 | ok, 1 |
| c7, c7b, c13 | template arguments `S<m!(3)>`, `sz<m!(int)>()`, cast `(m!(int))x` (`isCXXTypeId` → scanner) | ok, 1 | ok, 1 | ok, 1 | ok, 1 |
| c10 | member declaration `m!(int) m;` | ok, 1 | ok, 1 | ok, 1 | ok, 1 |
| c5 | lambda init-capture inside the designator check (tentative, reverted; annotated back) | ok, 1 | ok, 1 | ok, 1 | ok, 1 |
| d19–d26 | `T(m!(x));` (expression on both compilers), default arguments in a class, `(T)(m!(x))` | same as GCC | same, 1 | same, 1 | same, 1 |
| **e6, e7, g2, g3** | `template<> int R<m!(1)>::m = 5;`, nested, empty expansion, `R<m!(1>::m) = 5` — splice **inside an unannotated tentative parse that reverts** (`ParseDecl.cpp:6676`) | ok, 1 | **2 evaluations; parse errors** | ok, 1 | ok, 1 |
| e3, e8 | `int decltype(m!(Q{}))::m` (rejected by upstream Clang without a macro as well) | — | 2 evaluations, extra error | 1, same error as without macro | same as cache0 |
| **f1** | `[[assume(m!(k) = 1)]]`: a tentative parse that **starts at the call** and reverts | — | 2 evaluations, extra `expected ')'` | **stream broken** ("undeclared identifier `__w5_id`") | 1, exactly the diagnostic of the macro-free line |

The trace shows:
- the copy rewrite ran in e3, e6, e7, e8, g2 and g3;
- the run in the copy matched the call every time (0 mismatches);
- `OUTSIDE-WINDOW` occurred only with the upstream window (c6, f1).

### 3.4 Backtraces (gdb on `Preprocessor::SpliceTokens`)

- c3 (`m!(int) x = 1;` in a block): `isCXXDeclarationSpecifier ← isCXXSimpleDeclaration ← isCXXDeclarationStatement ← isDeclarationStatement ← ParseStatementOrDeclarationAfterAttributes`. There is no backtracking: the fast path.
- c4 (for-init): `isCXXDeclarationSpecifier ← isCXXSimpleDeclaration ← ParseForStatement`.
- c13 (cast): `isCXXDeclarationSpecifier ← isCXXTypeId ← isTypeIdInParens ← ParseParenExpression`.
- c2 (decltype): `ParseCastExpression ← … ← ParseDecltypeSpecifier ← ParseOptionalCXXScopeSpecifier`.
- c5: `ParseCastExpression ← ParseLambdaIntroducer ← MayBeDesignationStart` (under a reverting tentative parse).

### 3.5 The window change on upstream tests

**0 differences [V]** (rerun on `ti-t024`, 2026-12-03).

The run compares the verified clang (base) with the relinked libraries under `W5_TPAWIN=force`, which turns the window change on in every language mode, `-ftoken-injection` or not. It covered 3,706 test files of Parser, SemaCXX, SemaTemplate, CXX, Reflection and TokenInjection:
- passing RUN lines: 4,392 in base, 4,392 with the change;
- failing lines: 456 in both. These are lines the simple runner cannot run;
- the PASS/FAIL diff is empty, and there are no assertions in either run.

Output: `/opt/clang-ti/scratch/w5/verA2/`.

History: the first run (on `ti-t023`) showed 554 new failures. The cause was a bug in the experiment's token comparison: `sameToken` called `Token::getLength()` on annotation tokens, which asserts. The window change compares the parser's current token with the last cached one, and that token is often an annotation. The fix compares annotation end and value instead.

The same libraries also carry the SPIKE-B experiment; it has no effect without its test macro names.

---

## 4. Recommended design (INJ-SPLICE)

### 4.1 Lexer: one operation, no macro knowledge

```
/// The last NumCallToks tokens lexed, the last of which is the parser's
/// current token, are replaced by Expansion in the token stream, permanently:
/// a later Backtrack() of any active tentative parse, annotated or not, reads
/// the expansion.
void Preprocessor::SpliceTokens(unsigned NumCallToks, ArrayRef<Token> Expansion);
```

- **Without backtracking:** `EnterTokenStream` with an owned copy, `DisableMacroExpansion`, `IsReinject`.
- **With backtracking:**
  - rewrite the main cache;
  - rewrite every unannotated copy, located by distance from the end and checked token by token;
  - adjust the snapshot sizes of copies whose snapshot part contained the run.
- **Precondition:** the run starts at or after the innermost backtrack position. Assert it; §4.2 makes it always true.
- **N is counted in cache slots.** It is the number of parser tokens consumed for the call, annotation tokens counting one. A qualified name already annotated as `annot_cxxscope` therefore counts correctly.

The operation is generic ("replace what was just lexed"), sits beside `AnnotatePreviousCachedTokens` and `ReplacePreviousCachedToken`, and could be offered upstream with the window change.

### 4.2 Tentative parsing: the window includes the current token

`EnableBacktrackAtCurrentToken(Current, Unannotated)`:
- the backtrack position is the slot of the parser's current token;
- if that token came from below the cache, it is inserted in front of the unread cache (possible only with no backtracking active, so no copy or outer window sees it).

`TentativeParsingAction::Revert()` re-lexes `Tok` instead of restoring `PrevTok`. With this, every splice inside a tentative parse is inside its window.

Side effect for standard C++:
- an *annotated* tentative parse that annotates its own first token now keeps that annotation after the revert (upstream re-reads the raw token);
- unannotated mode is unchanged, because the copy contains the raw token.

§3.5 measured this over the upstream suites with the change forced on: 0 differences. **Decision (implementation, w5): make the change unconditional.** There is one behaviour, and nothing in the backtracking code depends on the language mode. The milestone requirement "flags off: zero diff" is checked again by the tag's full run when INJ-SPLICE lands. [V for the measured suites]

### 4.3 Parser: one helper, called at every token dispatch

`bool TokenInjectionParser::trySpliceMacroCall()`:
- recognize the lexical shape (`name !` bracket, `ns::name !`, `[: M :] !`, bracketless);
- look up and select; evaluate through Sema;
- consume the call up to its last token, then `PP.SpliceTokens(N, Expansion)`;
- consume the last token, so the current token is the first token of the expansion, or what follows it if the expansion is empty;
- return true.

Every call site is the same line: `if (TI && TI->trySpliceMacroCall()) <restart this production>`.

**Rule for the sites:** a site is every place where the parser chooses a production from the kind of the current token, **and its tentative twin**. From GCC's position list (KNOWN_ISSUES 178) and §2.2–2.3:

| GCC position | Clang dispatch (real parse) | Tentative twin |
|---|---|---|
| statement | `ParseStatementOrDeclarationAfterAttributes` before the `switch` (`ParseStmt.cpp:149`) | — (the scanner covers the declaration/expression choice) |
| declaration | `ParseExternalDeclaration` | — |
| member-declaration | `ParseCXXClassMemberDeclaration` | — |
| decl-specifier-seq, type-specifier-seq | the `ParseDeclarationSpecifiers` loop (`ParseDecl.cpp:3465`; `ParseSpecifierQualifierList` goes through it) | **`isCXXDeclarationSpecifier`** (`ParseTentative.cpp:1109`); also `TryConsumeDeclarationSpecifier` (`:185`) if it can be reached at a call |
| cast-, unary-, postfix-expression start | `ParseCastExpression` (`ParseExpr.cpp:748`) | — (no expression scanner) |
| postfix receiver | `ParsePostfixExpressionSuffix` | SPIKE-B |
| after an operand | `ParseRHSOfBinaryExpression` | — |

That is 7 parse sites plus 1–2 scanner sites. The statement, declaration and member sites are needed even though the scanner splices too. They dispatch *before* the scanner runs: `m!(x);` expanding to `if (…) …` must restart the statement, not continue in the identifier branch **[U]** (not probed: the experiment had no statement-start hook).

### 4.4 Evaluation state

- **Diagnostics.** The macro is evaluated once, even when the parse that meets it is tentative or runs under `Sema::TentativeAnalysisScope` (`ParseCXXInlineMethods.cpp:1271`, `ParseExpr.cpp:2056`), which turns errors into SFINAE failures. The helper must evaluate outside any SFINAE trap, so that the evaluation's diagnostics are reported exactly once whatever the tentative parse decides. Otherwise an error inside the macro is swallowed and the splice is permanent **[U]**: not probed, because the test macro cannot fail.
- **Nested parses.** The evaluation may parse injected tokens (`immediate_injection`, an expression macro's implementation). `IsolatedTokenStreamRAII` already sets the cache and backtrack positions aside for them **[V]** (code). `SpliceTokens` runs after the evaluation, on the restored cache.

### 4.5 Mechanical check

The identity-splice stress mode becomes a cc1 option, like the splice stress option: `-fti-splice-stress` splices every identifier at every splice site by itself. Run it over Parser, SemaCXX, SemaTemplate and CXX in the farm. Any difference from a normal run is a splice-machinery bug. It does not find *missing* sites; acceptance against the ported GCC tests does that.

---

## 5. Risks

1. **Insertions into the unread cache under an unannotated level** (`EnterToken`, `EnterTokenStream` in the middle of the cache; `PPLexerChange.cpp:176`, `Preprocessor.h:2021`) do not reach the copies. A splice after such an insertion would locate its run in the copy at the wrong distance. The token-by-token check turns that into an assertion, not wrong code. It never fired in the probes. The stress run of §4.5 (INJ-SPLICE-STRESS) is the wide check and has not been run yet.

   If it ever fires, the robust alternative is to change unannotated backtracking from "restore a copy" to "undo the annotations made since the backtrack point" (a log of `(index, removed tokens)`), with splices not logged and log indices shifted by each splice. That is about 80 lines in `PPCaching.cpp`, the same semantics, and no copies **[U]**.
2. **The window change touches every tentative parse.** It is measured in §3.5. The cost is one vector insert when a tentative parse starts outside caching mode.
3. **A missed annotation when the recorded start is the spliced token** (§2.4). Harmless: a re-parse of expansion tokens. The only Sema-visible effect is that an init-capture expression containing a call is parsed twice, like any non-annotated replay upstream.
4. **Scanner splicing evaluates during a pure lookahead.** This matches GCC: the first parse that reaches the call. A call reached only by a scan that ends up not parsing it (for example a scanned-over declarator) is still spliced. GCC behaves the same, because its tentative parses are real parses.
5. **`PrevTok` users other than `Revert`.** None in upstream **[V]** (grep: `PrevTok` is private to `TentativeParsingAction`).
6. **Depth limit.** GCC stops at 256 nested expansions (chain of injected buffers). In Clang, rewritten cache entries carry no buffer identity. The depth must come from the expansion tokens' source locations: one `SLocEntry` per expansion, whose expansion location is the call (S6). That gives a chain to count, and the same chain the "in expansion of macro" notes need. This belongs to T2-CALL, not to the splice operation **[U]**.

---

## 6. Tickets suggested

- **INJ-SPLICE** (exists; w5): implement §4.1–4.3. Specifically:
  - `Preprocessor::SpliceTokens` + `EnableBacktrackAtCurrentToken` + the `TentativeParsingAction` change;
  - the helper with a test-hook macro;
  - the 7 + 2 call sites;
  - the stress option.

  The window change is unconditional (§3.5, §4.2). `SpliceTokens` takes a begin mark rather than a count (SPIKE-B §4.4), because a receiver call is spliced from the statement start.

  `Preprocessor.h` and `Parser.h` are header edits, so they go in the header batch.
- **INJ-SPLICE-STRESS** (new, child of INJ-SPLICE): `-fti-splice-stress` (identity splice at every site), run in the farm with the splice stress mode.
- **Optional upstream proposal:** the window change and `SpliceTokens`. The window change alone fixes the silent loss of an annotation of a tentative parse's first token.

---

## 7. Reproduce

- **Patch:** branch `w5` in `/opt/clang-ti/wt-w5/llvm-project`, commit `4157ac352f93` on `ti/main` `03d7808fe508`. Before the rebase it was `53f038976980` on `94a570ff4b2c`.
  - It is applied by `/opt/clang-ti/scratch/w5/patch_a.py`, plus the stress mode and the annotation-safe `sameToken`.
  - Current libraries: `/opt/clang-ti/scratch/w5/libB` (they include SPIKE-B). `libA` is stale.
- **Relink:**

  ```
  J=20 python3 /opt/clang-ti/scratch/w5/relink5.py /opt/clang-ti/scratch/w5/libB /opt/clang-ti/wt-w5/llvm-project \
    clangLex:clang/lib/Lex/PPCaching.cpp "clangParse:clang/lib/Parse/*.cpp"
  ```

  `relink5.py` is w4's `relink3.py`, extended to link each relinked library against the others.
- **Probes:** `LIB=/opt/clang-ti/scratch/w5/libB /opt/clang-ti/scratch/w5/runprobes.sh LABEL [W5_SPLICE=naive] [W5_TPAWIN=0|1|force] [W5_TRACE=1]`, with the verified clang.
- **Upstream comparison:** `LIB=/opt/clang-ti/scratch/w5/libB OUT=/opt/clang-ti/scratch/w5/verA2 /opt/clang-ti/scratch/w5/verify-a.sh` (base vs `W5_TPAWIN=force`).
