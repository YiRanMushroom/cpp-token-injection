# Spike D: undoing a half-parsed statement and dropping its diagnostics (rest-of-block deferral)

Worker w5, 2026-12-03. Ticket SPIKE-D (follow-up: T3-DEPMAC; machinery shared with INJ-SPLICE).

Trees:
- Clang: `ti/main` = `376f8cc0f92e` (= verified tag `ti-t025`). File:line references are at that commit unless marked "patch".
- Experiment: branch `w5`, commits `3b5fadbca63b`, `b5fdce31861c`, `d12bd74a6576` on top of the rebased SPIKE-A/B experiments (`85f09faa7199`, `7541faeba576`, `c9a341ba61fd`). Not for landing.
- GCC fork: `/opt/p3294/gcc` `token-injection` = `1bee0a5a67f`. Compiler used: the mainline build tree `/opt/p3294/build` (xg++, 2026-12-03 09:34), which has round 3 of macros in templates. `install-rel6` does **not** (it still expands calls in templates at the definition) and must not be used as the reference for this topic.

Markers: **[V]** = checked in source or measured by the experiment. **[U]** = inference, not tested.

Status: the design and the experiment are done; two measurements are open (§3.4: cost; journal undo of a real effect). Marked TODO.

---

## 0. Answer

**Yes, with one probe site and one hit hook, and no per-site special cases.** Every block-level statement of a templated block is parsed inside an *unannotated* tentative parse (the "probe"). A waiting macro call met anywhere in it "hits" the innermost probe. The hit puts an end-of-file sentinel in front of the call, so every production unwinds to the probe. The probe then:

1. drops what the unwinding reported (a `DiagnosticCheckpoint` opened at the hit);
2. takes back what the statement did in Sema: declarations (scope, identifier chains, DeclContext), label definitions, case labels, evaluation effects (an effect-journal frame);
3. reverts its tentative parse, which yields the statement's **raw tokens as written**;
4. stores the raw tokens to the `}` of the block (`ConsumeAndStoreUntil`, nothing expanded), which is the region.

The statement result is a value in Clang (`StmtResult`), so "taking back the statement" is dropping it; GCC has to unlink it from `cur_stmt_list`.

Measured on 34 probe files [V]: the region is exactly the tokens of the source from the statement start to the block's `}` in every case. That includes nested blocks, if/else (inner region first, then the whole `if`), switch/case, labels, lambdas, a generic lambda in a non-template function, init-captures inside a reverted tentative parse, `decltype` in the declaration/expression disambiguation, a call met first by the scanner (`m!(int) x`), `[[assume]]`, statement expressions, expansion statements, and local classes with inline member functions. Probes forced into every templated block of the upstream suites without any macro: **0 differences** over 3,708 test files [V].

Three pieces of infrastructure are needed besides the probe. Each is general, not per site:
- **(a)** the SPIKE-A window change (the tentative parse includes its first token; INJ-SPLICE, already decided unconditional);
- **(b)** class-end late parsing isolated from the token cache while backtracking is active (one site; without it a local class with inline member functions corrupts the region, §3.3 u2/u3);
- **(c)** unannotated backtracking copies only the tokens from the backtrack position (today it copies the whole cache, which makes nested probes quadratic in the size of the outer statement; §5 risk 1; not implemented in the experiment).

---

## 1. GCC: behaviour and mechanism

### 1.1 Behaviour [V]

Probes: `/opt/clang-ti/scratch/w5/gccD/` (`mk.sh`; macro `consteval seq id(seq, seq a)` that prints its argument; `-std=c++26 -freflection -ftoken-injection -fproc-macro`).

| probe | source (in `template<class T> constexpr ... f`) | GCC |
|---|---|---|
| d1 | `int x = nosuch + id!(1);` never instantiated | error `nosuch` **at the definition** (the part before the call is diagnosed), no evaluation |
| d1i | same, instantiated | error `nosuch` at the definition **and again** at the instantiation; the call evaluates once |
| d2 | `nosuch2; int x = id!(1);` | error at the definition (statement before the region) |
| d10 | `int x = id!(1); return nosuch3;` never instantiated | no error, no evaluation (the rest of the block waits) |
| d3, d4, d6, d7, d9, d11, d14 | declaration before the call in the same statement; nested block; switch with `case 1: return id!(8);`; local class; label then call; call in an `if` condition; implicit capture `[&]` | accepted, value correct, one evaluation |
| d5 | `if (c) { s = id!(1); } else s = id!(2);` | accepted, 2 evaluations at instantiation (both calls in the region of the whole `if`) |
| d12 | generic lambda in a non-template function | accepted, 1 evaluation |
| l1, l2 | `if (c) goto l; s = id!(1); l: return s;` (label in the region) | accepted at the definition and at the instantiation |
| l3 | `goto m;` with no label `m` anywhere, template not instantiated | **accepted** (label checks wait for the instantiation) |
| d15 vs d16 | `auto a = []{..}; int p = []{..}() + id!(0); auto d = []{..}; return d;` | the lambda `d` mangles as `f<int>()::{lambda()#7}`; the same code without the call gives `#3` (lexical order). See §6. |

### 1.2 Mechanism (from reading; no code copied)

`gcc/cp/parser.cc`:
- **Probe.** `cp_parser_statement_or_defer` (:10147), called from the statement-seq loop (:29065). It probes when processing a template inside a function and not parsing a region at the instantiation (:10155). `cp_defer_parser` marks the parser of the innermost probed statement (:8640). Nested statements override it; an inner block's statements are their own probes.
- **Waiting.** `cp_macro_waits_in_block_p` (:8668) is true when a probe is active and a non-empty template parameter level is in scope (`cp_templated_context_p` :8651 excludes the empty level of an expansion statement in a non-template).
- **Hit.** `cp_parser_skip_waiting_macro_call` (:8679) consumes the call without lookup. `cp_splice_defer_hit` (:10080), on the first hit:
  - switches diagnostics to a buffer;
  - takes the R2 lookup mark;
  - raises `errorcount` (callers get `error_mark_node`, and code that receives one asserts an error was reported).
  
  The statement is then **parsed to its end** with the call as an error.
- **Take back** (:10208–10235):
  - discard the buffer and lower `errorcount`;
  - unlink the statements added to `cur_stmt_list` since the probe;
  - pop the local bindings added to the current binding level.
  
  Nothing else is taken back: evaluation effects, lambda counters and instantiations stay.
- **Region.**
  - `cp_pristine_tokens(start, close)`: GCC has the whole translation unit as one token buffer, so the raw tokens are still there.
  - `close` is the `}` found by brace counting.
  - Missing `}` → error.
  - `cp_region_note_captures` approximates the lambda captures from the tokens (KNOWN_ISSUES 505).
  - A `MACRO_EXPR_CALL` statement holds the entry.
  - `block_deferred` tells the function that "whether it returns" is known only at instantiation.

Note on d1/d1i: buffering starts at the hit, so diagnostics of the statement's part before the call are given at the definition and again when the region is parsed at the instantiation. That contradicts the letter of round-3 deviation 4 ("diagnostics of code in the region are given at each instantiation and not at the definition"). It has a reason, though: dropping them would also drop diagnostics of permanent effects such as an implicit instantiation made before the call. Clang follows GCC here (§4.4).

---

## 2. Clang: the code paths

| what | where | relevance |
|---|---|---|
| statement-seq loop | `ParseStmt.cpp:1167` `ParseCompoundStatementBody`; the statement call at `:1288`; `Stmts.push_back` at `:1330` | **the probe site** (one); also the `__if_exists` body loop `:2954` (MS) if wanted |
| statement results are values | `:1288–1333` | dropping the result is the whole "statement" part of the undo [V] |
| label | `ParseStmt.cpp:760` `LookupOrCreateLabel`; `ActOnLabelStmt` at `:820` *after* the sub-statement (an invalid sub-statement becomes a null statement, `:797`) | a label before the call gets its `LabelStmt` even when the statement unwinds; it must be reset [V: l2 asserted in `JumpDiagnostics.cpp:1001` until reset] |
| case | `ParseStmt.cpp:930` `ActOnCaseStmt` before the sub-statement → `SemaStmt.cpp:625` `addSwitchCase` (prepends; `Stmt.h:2653` `setSwitchCaseList`) | restore the list head [V: d6 `cases=1`] |
| local declarations | `SemaDecl.cpp` `PushOnScopeChains` (→ `CurContext->addDecl`, `Scope::AddDecl` `Scope.h:351`, `IdResolver`) | remove from scope (`Scope.h:359`), identifier chain (`IdentifierResolver.h:167`, asserts presence), context (`DeclBase.h:2602`) |
| last declaration of a context | `DeclBase.h:2082` `LastDecl` is private | the watermark needs an accessor (header batch) or an amortized cursor (experiment) |
| unused-variable and label checks at scope pop | `SemaDecl.cpp:2312` `CheckPoppedLabel` (`err_undeclared_label_use`), `ActOnPopScope` → `DiagnoseUnusedDecl` | undone declarations must leave the scope, or they warn; labels need a "checked at instantiation" rule (§4.5) |
| flow warnings | `AnalysisBasedWarnings.cpp:3006` skips dependent contexts | no `block_deferred` analogue needed for `-Wreturn-type` [V reading] |
| lambda numbering | `SemaLambda.cpp:493`; at instantiation `TreeTransform.h:16963–16973` renumbers (the pattern's numbering is kept only when `ReplacingOriginal()`) | numbers spent by an undone statement at the definition do not reach instantiated names [V reading, U behaviour] |
| backtracking | `PPCaching.cpp:65` `EnableBacktrackAtThisPos`: unannotated mode copies **the whole cache**; `:97` `Backtrack` restores it | raw tokens after revert (good); copy cost per nested probe (§5) |
| sentinel in the cache | `PPCaching.cpp:218` `ReplacePreviousCachedToken`, `RevertCachedTokens` | keeps "the current token is the last cached one", which annotation code relies on (`ParseDeclCXX.cpp:1210`, `Parser.cpp:1672`) [V: s3 asserted at `PPCaching.cpp:183` with `EnterToken`] |
| re-entered token streams | `ParseCXXInlineMethods.cpp:573–590` (method body + eof + the current token, `IsReinject`); class end `ParseDeclCXX.cpp:3939–3950` | under an active backtrack position these tokens are *cached* as if they followed the class; a revert replays them (§3.3 u2/u3) |
| diagnostics checkpoint | `clang/Sema/DiagnosticCheckpoint.h` (held/release/drop; drop restores the error state, so scope error traps stay consistent) | dropping the unwinding noise |
| effect journal | `EffectJournal.h` `openFrame/closeFrame`; effects need an `EvalProxy` frame (`SemaProxy.cpp:26–42`) | a probe frame collects committed effects without enabling effects anywhere; `closeFrame(undo)` takes them back |
| waiting predicate | expansion statements push `TemplateParamScope \| ExpansionStmtScope` (`ParseStmt.cpp:2117`); generic lambdas have no template parameter scope (`SemaTemplate.cpp:62–90`) | walk the scopes, skip expansion-statement scopes, and look at `LambdaScopeInfo` template parameters [V: s10 waits, s11 expands at once, as GCC] |

---

## 3. Experiment

### 3.1 The patch (branch `w5`; `/opt/clang-ti/scratch/w5/patch_d.py`, `patch_d2.py`, `patch_d3.py`)

- **Probe** (`ParseStmt.cpp`, the statement call of the loop): `TokenInjectionParser::spikeParseBlockStatement`. It is active with `W5_DEFER=1` under `-ftoken-injection`, or `W5_DEFER=force` in any mode, and only where calls wait. It:
  - records `Stmts.size()`, the context's last declaration (amortized cursor per context) and the current switch's case-list head;
  - opens an effect-journal frame;
  - starts `TentativeParsingAction(P, /*Unannotated=*/true)` with the SPIKE-A window change, then parses the statement.
  - No hit: commit the parse, commit the frame.
- **Hit** (`spikeDeferHit`, first thing in the `__w5_id` helper of SPIKE-A, i.e. at every splice site including the scanner):
  - on the first hit, open a `DiagnosticCheckpoint`;
  - replace the current token in the cache by `[eof, current]` (`ReplacePreviousCachedToken` + `RevertCachedTokens(1)`); the eof carries the probe as its EofData, at `PrevTokLocation`, like late-parse end tokens;
  - the parser's current token becomes that eof.
- **Finish after a hit:**
  - drop the checkpoint;
  - close the frame without commit;
  - truncate `Stmts`;
  - remove every declaration added to the context after the watermark: from the scope chain, the identifier chain if present, and the context;
  - reset label statements the statement defined;
  - restore the case-list head;
  - revert;
  - `ConsumeAndStoreUntil(r_brace, …, ConsumeFinalToken=false)`;
  - print `W5-REGION start hit sentinel=… decls= inscope= cases= labels= | tokens |`;
  - return a null statement (the experiment has no instantiation side).
- **Isolation** (`ParseDeclCXX.cpp:3939`): `Preprocessor::IsolatedTokenStreamRAII` around class-end late parsing while backtracking is active (`W5_ISOLATE=0` turns it off).

### 3.2 Probes

`/opt/clang-ti/scratch/w5/runD.sh` generates `/opt/clang-ti/scratch/w5/probesD/*.cpp` and runs them with the verified clang and the private libraries `libD` (or `libD2` with the journal frame). The probe files are the GCC cases of §1.1 with `__w5_id`, plus:
- `s1`–`s13`: scanner hit, for-init, decltype under disambiguation, `T(m!(k));`, `[[assume]]`, init-capture under the designator check, nested class template member, plain function, expansion statement in a template and in a non-template, statement expression, call after a nested block;
- `u1`–`u3`: local classes with inline member functions, separate from and inside the deferred statement;
- `e1`, `e2`: effects.

### 3.3 Results [V]

- **Region capture exact in all 31 deferring probes.** Examples:
  - d3: `int a = 2 , b = __w5_id ! ( a ) + 1 ; return a + b ;`, with both declarations removed (`decls=2 inscope=2`);
  - d5: two regions, first `s = __w5_id ! ( 1 ) ;` (inner block), then the whole `if (c) {…} else …; return s;` with the inner tokens raw again;
  - d6: `case 1 : return … ; default : return 9 ;` with `cases=1` restored;
  - d15: the closure class is removed from the context too (`decls=2 inscope=1`);
  - s1/s13: the scanner `isCXXDeclarationSpecifier` hits first;
  - s6: the hit is inside the designator-check tentative parse, and the sentinel still reaches the probe.
- **Not deferred where GCC does not defer:** s9 (non-template) and s11 (expansion statement in a non-template) expand at once.
- **Diagnostics:**
  - d1/d2 report the pre-call error once at the definition, as GCC;
  - d10's `nosuch3` (in the region) is not reported;
  - no probe has an error from the unwinding.
- **Labels:** l1/l2 give `use of undeclared label 'l'` at the definition. GCC accepts both, so the rule of §4.5 is needed (expected; not in the experiment).
- **Local classes in the deferred statement** (u2: `struct Q { int g() { return 3; } int v; } q{__w5_id!(1)};`; u3: a lambda containing such a class):
  - with isolation the region is exact;
  - with `W5_ISOLATE=0` the region contains the re-entered body (`… q { return 3 ; }`), is undelimited, and gives a parse error.
- **Two bugs found and fixed in the experiment:**
  - `EnterToken` for the sentinel broke the cache invariant (s3 asserted in `AnnotatePreviousCachedTokens`);
  - a sentinel at the call's location broke decltype's error-recovery annotation (`ParseDeclCXX.cpp:1162` ends the annotation at the unconsumed current token). Hence the location at the previous token.
- **Suites:**
  - Method: `W5_DEFER=force W5_TPAWIN=force` (a probe in every templated block-level statement, no macros) against the plain verified clang, over Parser, SemaCXX, SemaTemplate, CXX, Reflection and TokenInjection (3,708 files).
  - Result: 4,394 passing RUN lines in both, 440 unrunnable lines in both, **PASS/FAIL diff empty**, no assertions. Output: `/opt/clang-ti/scratch/w5/verD/`.
- **Effects:**
  - e1: `bump()` evaluations in a template body run **at the definition**, including in the prefix of a deferred statement. `int b = bump(2) + __w5_id!(0);` advanced the counter before the hit, so without an undo the effect would apply again at the instantiation.
  - The test counter is not journaled by design (it counts evaluations), and the add-member test effect is refused on a complete class (e2). So the undo of a journaled effect through the probe frame is wired but **not demonstrated**. TODO: a test with an effect on a class being defined inside the deferred statement.

### 3.4 Cost — TODO

- The benchmark is a `-fsyntax-only` run of a 110k-line libstdc++ TU (`<regex> <format> <ranges> <map>` …), `/opt/clang-ti/scratch/w5/bench/`.
- Result: user-time minimum 2.00 s (base) against 1.97 s (probes in every templated block), 10 interleaved runs each. The machine was shared (load 13–56); medians varied threefold.
- Conclusion: no measurable cost at this noise level, but **not a valid measurement**. It also did not confirm that force mode reached the probes in that TU.
- TODO: rerun on a quiet machine, with a probe counter.

---

## 4. Recommended design (T3-DEPMAC capture side)

### 4.1 Parser: one probe, one hit

- **Probe:** `StmtResult TokenInjectionParser::parseBlockStatement(StmtVector &, ParsedStmtContext)`. It replaces the statement call of the statement-seq loop (`ParseStmt.cpp:1288`). It probes only when (i) `-ftoken-injection`, (ii) calls wait here, and (iii) no region is being parsed at an instantiation. Otherwise it is the plain call. The hook lives in `TokenInjectionParser.h`, not `Parser.h`.
- **Waiting predicate:** `callsWait()`, owned by Sema (`SemaTokenInjection`) so that operator macros (T2-OPER) can ask it after overload resolution. It is true when a template parameter scope that is not an expansion-statement scope encloses the parse, or a generic lambda's or abbreviated template's parameters do.
- **Hit:** `TokenInjectionParser::deferHit()`. Callers:
  - the splice helper `trySpliceMacroCall` (INJ-SPLICE), at all its sites including the scanner;
  - the receiver helper (T2-RECV): its lexical scan finds the call, so it hits before parsing the receiver;
  - token-sequence variables;
  - the operator-macro path (T2-OPER, Sema → Parser signal).
  
  No other site. It returns "restart", and the production then sees the sentinel.
- **Why a sentinel and not GCC's parse-to-end:**
  - after the hit nothing more is parsed, so there are no further Sema effects, instantiations or evaluations to undo or lose;
  - every Clang production stops at end of file (the late-parse convention, `ParseCXXInlineMethods.cpp:578`);
  - the probe's unannotated revert discards whatever the unwinding left in the cache;
  - inner reverts that drop the sentinel just meet the call again and re-hit (idempotent; s1, s3, s13).

### 4.2 Tokens

The probe's unannotated tentative parse provides the raw tokens. That needs:
- the SPIKE-A window change (the statement's first token inside the window; part of INJ-SPLICE);
- isolation of class-end late parsing under backtracking (`ParseDeclCXX.cpp:3939`, one site). This also protects SPIKE-A's real-parse tentative parses that contain a local class.
- The sentinel is inserted with `ReplacePreviousCachedToken({eof, Tok})` + `RevertCachedTokens(1)`. It could become one `Preprocessor` operation next to `SpliceTokens` (INJ-SPLICE).
- The region is `ConsumeAndStoreUntil(r_brace)` after the revert; an undelimited region is an error (R5).

Alternatives rejected (with reasons) [U]:
- A raw token log at `Preprocessor::Lex`: positions cannot be mapped exactly, because `EnterToken` re-inserts the current token (`AnnotateScopeToken`) and late parsing re-enters streams.
- Storing every templated body first and parsing it from the stored tokens: the same mapping problem, and every body would be parsed differently.

### 4.3 Sema: `sema::StatementUndo` (owned by `SemaTokenInjection`)

**Snapshot at probe start:**
- the context watermark (a public last-declaration accessor in `DeclBase.h`, which goes in the header batch, or the amortized cursor of the experiment);
- the head of the current switch's case list;
- an effect-journal frame.

**`undo()`** does the following:
- remove every declaration added to the context after the watermark: from its scope on the chain, from the identifier chain if present, and from the context;
- reset `LabelDecl::getStmt()` for labels the statement defined;
- restore the case-list head;
- close the frame without commit.

**`commit()`** closes the frame with commit.

**Diagnostics:** a checkpoint owned by the probe and opened at the hit (GCC's buffer start), always dropped. Diagnostics before the hit are reported as in GCC (§1.2).

**Not undone, as in GCC:**
- implicit instantiations (their diagnostics are kept, because the checkpoint opens at the hit);
- lambda mangling counters (instantiation renumbers);
- odr-use marks in a dependent context.

### 4.4 Diagnostics policy

Hold from the hit, drop at the probe. Holding from the statement start would also drop diagnostics of permanent effects made before the call: an implicit instantiation with an error would become silently invalid (`EffectJournal.cpp` `closeFrame` keeps diagnostics of frames without entries for the same reason). So, as GCC, a pre-call error in the deferred statement is reported at the definition and again at the instantiation (d1i).

### 4.5 Function-level consequences (T3-DEPMAC)

A `FunctionScopeInfo` flag "has a deferred region" makes the definition skip `CheckPoppedLabel` and jump-scope checking. GCC accepts l1–l3 at the definition; the instantiated body is checked in full.

The instantiation side builds the region statement (`InjectedTokensStmt`, `ParseInjected(StatementSeq, …)`), the R2 mark, and the binding of gotos and labels across the region boundary. It is not part of this spike.

### 4.6 Mechanical check

A **defer stress mode**, a hidden cc1 option next to INJ-SPLICE-STRESS:
- in every templated block, treat the first identifier at a splice site of each block-level statement as a waiting call;
- then parse the captured region **in place at once** with `ParseInjected(StatementSeq)`.

The program must be unchanged. Any difference from a normal run (redefinitions, lost cases or labels, changed diagnostics) is a missing undo or a capture error. It runs over the farm suites like the splice stress mode. That is the "check that finds missing sites" for this mechanism.

---

## 5. Risks

1. **Copy cost of nested unannotated probes** (`PPCaching.cpp:65` copies the whole cache).
   - A probe inside a large outer statement copies every token cached since the outer statement began, which is quadratic in the outer statement's size.
   - Fix (infrastructure, upstream-quality, about 15 lines): copy only `CachedTokens[BacktrackPos..]` and restore with `resize(BacktrackPos)` + append. This is valid because nothing inside a level changes cache entries before its backtrack position: annotations assert it (`PPCaching.cpp:183`); with the window change, `ReplacePreviousCachedToken` and `SpliceTokens` also stay inside. Not implemented; cost not measured (§3.4). [U]
2. **Error recovery at the sentinel.**
   - One upstream recovery path (decltype) needed the sentinel at the previous token.
   - Other productions may build annotations or locations from an unconsumed eof.
   - The defer stress mode (§4.6) is the wide check. [U]
3. **Pre-call diagnostics reported twice** (definition + instantiation), as GCC. [V GCC]
4. **Effects before the call:** they run at the definition [V]. The probe frame undoes journaled effects [U, §3.3]. Effects outside the journal (none known) would apply twice, as in GCC.
5. **Re-entered streams other than class-end late parsing** inside a probed statement, under backtracking. Pragma token streams are entered once at their position and are fine. Any new re-entry must be isolated or have its own probe. [U]
6. **Watermark by context:** declarations that a statement adds to *another* context (e.g. a friend function declared in a local class into the enclosing namespace) are not removed. GCC does not either. [U]
7. **Regions inside lambda bodies:** captures come from the region parse at the instantiation, inside the lambda's scope (Clang re-derives implicit captures when transforming a lambda), so no token approximation is needed. [U until T3]

---

## 6. Divergences from GCC to record (candidates; confirm when T3-DEPMAC lands)

| case | GCC | Clang design | reason |
|---|---|---|---|
| lambda discriminators after a deferred region (d15 vs d16) | `f<int>()::{lambda()#7}`: the definition's discarded parses and the region's re-parse are counted | lexical order (`#3`) [U: instantiation renumbers, `TreeTransform.h:16968`] | the Itanium ABI numbers lambdas in lexical order; GCC's number depends on how often the region was parsed |
| effects of evaluations before the call in a deferred statement | applied at the definition and again at the instantiation (take-back covers statements and bindings only; from reading) | undone at the hit by the probe's journal frame [U] | an effect of code that waits must be applied once |
| implicit lambda captures in a region | approximated from the tokens (KNOWN_ISSUES 505: a re-declared name is captured needlessly) | exact, from the parse at the instantiation [U] | GCC limitation |

---

## 7. Reproduce

- Patch: branch `w5` in `/opt/clang-ti/wt-w5/llvm-project`, commits `3b5fadbca63b` `b5fdce31861c` `d12bd74a6576` (scripts `/opt/clang-ti/scratch/w5/patch_d*.py`).
- Relink (only while no tag build runs):

  ```
  J=8 python3 /opt/clang-ti/scratch/w5/relink5.py /opt/clang-ti/scratch/w5/libD /opt/clang-ti/wt-w5/llvm-project \
    clangLex:clang/lib/Lex/PPCaching.cpp "clangParse:clang/lib/Parse/*.cpp"
  ```

  `relink6.py` with `ONLY=File.cpp` recompiles only that file and reuses the other objects already in the output directory. `libD2` = `libD` plus the journal frame.
- Probes: `LIB=/opt/clang-ti/scratch/w5/libD2 /opt/clang-ti/scratch/w5/runD.sh`. GCC: `/opt/clang-ti/scratch/w5/gccD/mk.sh`, which uses the `/opt/p3294/build` tree.
- Suites: `LIB=/opt/clang-ti/scratch/w5/libD OUT=/opt/clang-ti/scratch/w5/verD /opt/clang-ti/scratch/w5/verify-d.sh`.
