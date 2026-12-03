# Spike B: a statement-position receiver call whose expansion is a declaration

Worker w5, 2026-12-03. Ticket SPIKE-B (follow-up: T2-RECV).

Trees:
- Clang: `ti/main` = `03d7808fe508` (= verified tag `ti-t024` `d1cdd4256ef9` plus test and AST TokenSequence changes that do not touch Lex or Parse). File:line references are at `ti-t024` unless marked "patch".
- The experiment patch is on branch `w5` (commits in §6), on top of the SPIKE-A experiment. It is not for landing. It was relinked privately against the verified objects of `ti-t024`.
- GCC fork: `/opt/p3294/gcc` `token-injection` = `6d89382266b`. The compiler used for comparison is `/opt/p3294/install-rel6/opt/gcc-token-injection`.

Markers: **[V]** = checked in source or measured. **[U]** = inference, not tested.

The question: in `s.decl!(k);` the macro call `decl!(k)` has the receiver `s`, and the expansion `int k = s.v;` is a declaration. The parser only learns that it is looking at a macro call after it has parsed the receiver as an expression, inside an expression statement. How does Clang get from there to a declaration statement, without parsing anything twice and without a special case per position?

---

## 0. Answer

**Let Clang's own declaration/expression disambiguation run first. Hook the start of `ParseExprStatement`. If a cheap lexical scan finds a candidate call (`.` or `->`, then a name, `!`, an opening bracket, at bracket depth 0 before the end of the statement), parse the leftmost cast-expression once. The postfix loop stops at that `.` if its object starts the statement.**

- **Stopped there:** the receiver is complete. Consume the call and evaluate the macro. Splice the expansion over the whole run from the statement start to the call's closing bracket, then restart the statement with `ParseStatementOrDeclaration`. The expansion re-dispatches, so a declaration, a statement, or a declaration that begins with a type all work.
- **Not stopped:** the parsed operand is the left operand of the full expression. Parsing continues with `ParseRHSOfBinaryExpression(LHS, prec::Comma)`, which is the upstream `ParseExpressionWithLeadingExtension` pattern (ParseExpr.cpp:60).

No tentative parse is needed, and nothing is parsed twice. The receiver goes into the expansion as one `annot_primary_expr` token that holds the Expr already parsed (a parse cache). Its diagnostics and side effects therefore happen once. GCC parses the receiver twice and reports its errors twice (KNOWN_ISSUES 64).

**One helper serves two hook sites:**
- the start of `ParseExprStatement` (block scope);
- the first decl-specifier in `ParseDeclarationSpecifiers` when the token cannot start a decl-specifier (namespace scope, member declarations, type-ids).

These cover GCC's three call sites: statement (kind 0), namespace declaration (kind 1) and type-specifier (kind −3). They also cover the member position, which GCC rejects (KNOWN_ISSUES 65).

[V] for the GCC behaviour (§1). [V] for the experiment at block scope (§3). [U] for the decl-specifier site (not in the experiment).

---

## 1. GCC

### Behaviour [V]

Probes: `/opt/clang-ti/scratch/w5/gccB/b*.C`, built with `-std=c++26 -freflection -ftoken-injection -fproc-macro`. The macros are `consteval seq name(seq receiver, seq args)`:
- `decl` → `int \(a) = \(r).v;`
- `ty` → `decltype(\(r).v)`
- `decl2` → `int \(a)`
- `stmt` → `if (\(r).v) return 1;`

| probe | source | GCC |
|---|---|---|
| b1 | `s.decl!(k);` | accepted, one evaluation |
| b2 | `s.ty!() x = 3;` | accepted (the expansion begins a declaration) |
| b4 | `s.inner.decl!(k);` | accepted |
| b5 | `a[0].decl!(k);` | accepted |
| b6 | `s.get().decl!(k);` | accepted |
| b8 | `(s).decl!(k);` | accepted |
| b15 | `s.decl2!(k) = 7;` | accepted (the expansion is only the front of the declaration) |
| b17 | `m.decl!(k);` (data member through implicit `this`) | accepted |
| b18 | `s.stmt!() return 0;` | accepted (the expansion is a statement) |
| b11 | namespace scope `gs.decl!(gk);` | accepted |
| b12 | `using X = gs.ty!();` | accepted (type-specifier position) |
| b7 | `S{4}.decl!(k);` | error "expected primary-expression before 'int'" (KNOWN_ISSUES 62: gives up at `{`) |
| b9 | `x + s.decl!(k);` | error: the call is in expression position, so the expansion is an expression (correct) |
| b13 | `s.nosuch.decl!(k);` | "no member named 'nosuch'" reported **twice** (KNOWN_ISSUES 64) |
| b19 | `for (s.decl!(k); ...)` | error: no for-init position |
| b20 | member declaration `cs.decl!(mk);` | error "'cs' does not name a type" (KNOWN_ISSUES 65) |

### Mechanism (high level, from reading; no code copied)

`cp_parser_receiver_macro_in_place` (parser.cc:10462) runs at a statement start (kind 0, parser.cc:28196) and at a namespace-scope declaration start (kind 1, :31564):
1. A lexical find: `.` or `->` followed by a name and `!`.
2. On a hit, a **tentative** `cp_parser_postfix_expression` from the statement start, which must end exactly at that `.`.
3. On success, roll back, splice the expansion over the run from the statement start (`CPP_SPLICE_JUMP`, permanent), and restart the statement.

The receiver is therefore parsed twice: once tentatively, once inside the expansion. Errors are reported twice (KNOWN_ISSUES 64). The tentative parse also gives up on keywords other than `this` and on `{` (KNOWN_ISSUES 62).

At type-specifier position (kind −3, :42411) there is only a 4-token lexical check `NAME (.|->) NAME !`, with no parse. There is no member-declaration position (KNOWN_ISSUES 65).

---

## 2. Clang code paths

| what | where | note |
|---|---|---|
| statement dispatch | ParseStmt.cpp:135/149, default branch | `TryAnnotateName` at statement start (:181) may annotate the first token |
| declaration or expression? | ParseStmt.cpp:216 `isDeclarationStatement()` → `isCXXSimpleDeclaration` (ParseTentative.cpp:121) | fast path `isCXXDeclarationSpecifier` (ParseTentative.cpp:1077) says False for a non-type name, so no TPA. Other cases run a scanner TPA (`Try*` functions, no real parse, no macro evaluation: SPIKE-A) [V] |
| expression statement | ParseStmt.cpp:573 `ParseExprStatement`, `ParseExpression()` at :580 | **hook site 1** |
| postfix `.`/`->` | ParseExpr.cpp:1722 `ParsePostfixExpressionSuffix`, case at :1989 | the stop test |
| leftmost operand, then the rest | ParseExpr.cpp:60–73 `ParseExpressionWithLeadingExtension`: `ParseCastExpression(AnyCastExpr)` then `ParseRHSOfBinaryExpression(LHS, prec::Comma)` | the upstream pattern reused for the not-stopped case [V] |
| an Expr as a token | ParseExprCXX.cpp:1040–1059 (lambda init-capture annotates a parsed expression back into the cache); ParseExpr.cpp:849 consumes `annot_primary_expr` | the parse-cache carrier [V] |
| decl-specifiers | ParseDecl.cpp:3462 `ParseDeclarationSpecifiers`, loop top (SPIKE-A hook at :3491, patch) | **hook site 2** (namespace scope, members, type-ids) |
| hook contract | TokenInjectionParser.h:50–56: "a hook that returns false has not consumed any token" | site 1 breaks this rule (see §4.5) |

Paths checked that reach `ParseExprStatement` at block scope: a leading identifier, `this`, `(`, `::`. A label `name :` is dispatched before :216 and is not affected. [V] (reading)

---

## 3. Experiment

The patch is on branch `w5` (§6). It hard-codes two receiver macros so the parser can be tested without T2-CALL:
- `__w5_decl!(id)` expands to `int id = <recv>.v`; the statement's own `;` follows.
- `__w5_ty!()` expands to `decltype(<recv>.v)`.

`<recv>` is one `annot_primary_expr` token holding the parsed receiver Expr. `->` is kept when the call used it. Each statement-position call prints `W5-RECV line:col name`.

What the patch does:
- **ParseStmt.cpp** (`ParseExprStatement`): calls `onExpressionStatementStart(StmtCtx, Restarted, Leading)`. It then uses `ParseRHSOfBinaryExpression(*Leading, prec::Comma)` when the hook has already parsed the leading operand.
- **ParseExpr.cpp** (postfix case `.`/`->`): `if (TokenInjection->stopAtReceiverDot(LHS)) return LHS;`.
- **ParseTokenInjection.cpp:**
  - Scan with `GetLookAheadToken` up to `;` or an unbalanced closing bracket at depth 0. Braces count as brackets.
  - Then `ParseCastExpression(AnyCastExpr)` with the stop armed. The stop fires when the object's begin location is the statement start, or when the object is invalid.
  - If invalid: skip to `;`, return `StmtError()`.
  - Otherwise consume the call, build the expansion, `PP.SpliceTokens(1, Exp)` (no backtracking is active at these probes), consume `)`, and `ParseStatementOrDeclaration`.

Probes: `/opt/clang-ti/scratch/w5/runB.sh` (generates `/opt/clang-ti/scratch/w5/probesB/b*.cpp`; `-cc1 -std=c++26 -ftoken-injection -fexperimental-new-constant-interpreter`).

Results [V] (relinked against `ti-t024`):

| probe | source | GCC | Clang experiment |
|---|---|---|---|
| b1 | `s.__w5_decl!(k);` | ok | ok, one call |
| b2 | `s.__w5_ty!() x = 3;` | ok | ok (restart re-dispatches to a declaration) |
| b3 | `this->__w5_decl!(k);` | (macro used `.`) | ok, `->` kept |
| b4 | `s.inner.__w5_decl!(k);` | ok | ok |
| b5 | `a[0].__w5_decl!(k);` | ok | ok |
| b6 | `s.get().__w5_decl!(k);` | ok | ok (prvalue receiver reused as parsed) |
| b7 | `S{4}.__w5_decl!(k);` | error (KI 62) | **ok** (divergence, §6) |
| b8 | `(s).__w5_decl!(k);` | ok | ok |
| b9 | `x + s.__w5_decl!(k);` | error | error (expression position; the experiment has no in-place expansion for these test macros, so "no member named `__w5_decl`") |
| b10 | `nv(s.__w5_decl!(k));` | — | error, no candidate at depth 0 (as intended) |
| b13 | `s.nosuch.__w5_decl!(k);` | error twice (KI 64) | **error once** |
| b16 | `p->__w5_decl!(k);` | (macro used `.`) | ok |
| b17 | `m.__w5_decl!(k);` (implicit `this->m`) | ok | ok (the MemberExpr begins at `m`) |
| b19 | for-init | error | error (same) |
| b21 | `s.__w5_decl!(k);` in a function template, `s` type-dependent | — | ok, one call at definition time, instantiation fine |
| b22 | ordinary member-access statements (no candidate) | — | ok, unchanged |

Notes:
- **b13:** Clang's member-access recovery gives a usable `RecoveryExpr`, so the call is spliced (`int k = <RecoveryExpr>.v;`) and no further error follows. The "invalid object" branch is still needed for receivers without recovery. [V]
- **Regression check:** the SPIKE-A probes (`c*`, `d*`, `e*`, `f1`, `g*`) rerun on the same libraries give the same results as SPIKE-A `cache1`: at most one evaluation per call, 0 outside-window, 0 copy mismatches. [V]

---

## 4. Recommended design

### 4.1 One helper, two sites

The helper is `TokenInjectionParser::tryReceiverCall(ReceiverSite, ...)`.

1. **Candidate scan (lexical, cheap).** From the current token, walk `GetLookAheadToken` at depth 0 until `;`, an unbalanced closing bracket, or EOF. Look for `.`/`->`, optional `template`, optional nested-name-specifier, name, `!`, opening bracket. Braces count as brackets, so a braced initializer (`S{4}`) or a lambda body inside the receiver is skipped. No candidate means the hook returns false having consumed nothing. This is the only cost on ordinary code. It is bounded by the statement and is paid only in `-ftoken-injection` mode. Its cost is [U] (it turns on the caching lexer for every expression statement; the stress run of §4.6 measures it).
2. **Receiver parse, once.** Remember the statement start and the candidate's `.`. Then call `ParseCastExpression(AnyCastExpr)`. `ParsePostfixExpressionSuffix` stops at that `.` when the object begins at the statement start (`-s.f!()` does not stop: the object `s` does not begin at the statement start, so the call is an operand of unary minus, i.e. expression position) or when the object is invalid.
3. **Stopped, valid object:**
   - Consume the call and evaluate the macro (T2-CALL). The receiver token sequence the macro sees is the raw tokens (§4.3).
   - Build the expansion. Where the receiver is interpolated, put one `annot_primary_expr` token carrying the parsed Expr.
   - Splice over the run from the statement start to the closing bracket (INJ-SPLICE, with a begin mark: §4.4).
   - Restart: `ParseStatementOrDeclaration` at site 1, or `continue` the decl-specifier loop from a clean `DeclSpec` at site 2.
4. **Stopped, invalid object:** drop the statement through `;` and return `StmtError`. There is exactly one diagnostic, from the receiver parse.
5. **Not stopped:** hand the operand back. Site 1 continues with `ParseRHSOfBinaryExpression(LHS, prec::Comma)`. A call in expression position inside the rest of the expression is the ordinary in-place splice of the postfix hook (T2-CALL/T2-RECV), and its expansion is an expression, as in GCC (b9).

**Site 1:** start of `ParseExprStatement` (after `isDeclarationStatement` has said "expression").
- Why after the disambiguation rather than at `onStatementStart`: Clang's classification already handles every leading form (types, `this`, parentheses, nested names). The receiver form only ever needs the expression branch. A hook before it would have to repeat that decision.
- The scanner fast path classifies a non-type name as an expression without a TPA, so no macro is evaluated under backtracking in the common case.

**Site 2:** `ParseDeclarationSpecifiers`, at the first specifier (`DS` still empty), when the token cannot start a decl-specifier (a name that is not a type, `this`, `(`).
- These are exactly the places where Clang would otherwise diagnose "unknown type name" or "expected unqualified-id". The valid path pays nothing beyond one token test.
- This covers namespace scope (GCC kind 1, b11), type-ids (`using X = gs.ty!();`, kind −3, b12) and member declarations (b20: GCC rejects, KNOWN_ISSUES 65).
- GCC's type-specifier site is a 4-token lexical check. Ours parses a general postfix receiver there (`gs.inner.ty!()`), which is a superset (divergence row, §5).

Not covered, same as GCC: for-init (b19), and the condition of `if`/`while`/`switch`. Those statements are classified by `isCXXConditionDeclarationOrInitStatement` and go to `ParseExpression` directly. Adding them would mean a third site with the same helper, if the language wants it (not asked).

### 4.2 Why not GCC's tentative parse

A TPA from the statement start followed by a revert is what GCC does. Its costs:
- the receiver is parsed twice (KNOWN_ISSUES 64: duplicate diagnostics, duplicate odr-use and instantiation);
- a revert across a real parse (the TPA window issues of SPIKE-A);
- a second disambiguation.

The stop-at-dot parse with the upstream "leading operand" continuation does the same job in one pass. It needs no TPA and no `TentativeAnalysisScope`.

### 4.3 What the macro receives, what the expansion contains

- **To the macro:** the raw receiver tokens (`display_string_of(r)` must print the source). The scan already walked them with `GetLookAheadToken`. The exception is the first token: `TryAnnotateName` may already have turned it into an annotation (`annot_non_type`, `annot_cxxscope`, and so on). Its raw tokens come back from the annotation's source range only when the range lies in one buffer. **Decision for T2-RECV:** record the raw tokens of the statement start with the token recorder of T7-REC rather than re-lexing ranges. [U]
- **In the expansion:**
  - the **first** interpolation of the receiver becomes the cached Expr;
  - any further interpolation is the raw tokens, parsed again. A Clang AST must not share an Expr node between two parents (cleanups, `OpaqueValueExpr`, temporaries).

  The receiver token sequence carries a marker that the splice layer recognises. No textual matching is involved. [U]
- **Under active backtracking** (a statement inside a lambda inside one of the real-parse TPAs listed in SPIKE-A §2), the expansion gets the raw receiver tokens instead of the cached Expr. After a revert, the re-parse happens in new declaration contexts (a re-parsed lambda has new parameters), and a cached Expr would point at the discarded ones. One condition in the helper, `PP.isBacktrackEnabled()`. [U]

### 4.4 Splice from the statement start (INJ-SPLICE amendment)

The run to replace starts at the statement start, not at the call. Its length in cache slots is not a token count: the receiver parse may have annotated tokens (`TryAnnotateName`, `annot_cxxscope`).

`SpliceTokens` should therefore take a **begin mark**, recorded before the receiver parse, instead of a count:
- `auto M = PP.markTokenPosition();` ... `PP.SpliceTokens(M, Expansion)`.
- With no backtracking the mark is unused: the consumed tokens are gone and the expansion is entered in front of the next token.
- With backtracking it is the cache index, and the copy rewrite of SPIKE-A §4.1 uses `(mark, current)` as the run.

The experiment only exercises the no-backtracking path (it reports "under backtracking: not handled"). [V for the no-backtracking path, U for the other]

### 4.5 Hook shape

Site 1 is a hook that may consume tokens and still decline: it returns the leading operand. The current contract in TokenInjectionParser.h:50–56 says that a declining hook consumed nothing. Rather than bend that rule, give the site its own shape:

```cpp
/// The start of an expression statement. Returns Restarted (the call was
/// spliced and the statement re-parsed), Leading (the leftmost operand has
/// been parsed; the caller continues with ParseRHSOfBinaryExpression), or
/// None (nothing consumed).
ExprStmtHookResult onExpressionStatement(ParsedStmtContext, StmtResult &,
                                         ExprResult &Leading);
```

Site 2 restarts the specifier loop and needs no result.

### 4.6 Tests and stress

- **Tests:** the probes of §3 as `clang/test/TokenInjection/receiver-statement.cpp`, with GCC as the reference for each line. The divergence cases (b7, b13 single diagnostic, b20) are marked.
- **Stress:** `-fti-splice-stress` (INJ-SPLICE-STRESS) can also wrap each expression statement whose first postfix-expression has a member access in an identity receiver call. This tests the stop-at-dot path and the scan cost over the whole suite.

---

## 5. Risks

1. **Receiver parsed as potentially evaluated, then placed in an unevaluated operand.** With `s.ty!()` (expansion `decltype(s.v)`), the receiver was parsed in the statement's potentially-evaluated context. Inside a lambda, `s` is captured although `decltype` alone would not capture it. GCC's tentative first parse has the same effect ("the first parse may do anything"). The mitigation would be parsing the receiver in an unevaluated context and transforming it when the expansion needs it evaluated (`TransformExpr`, as for `decltype` re-entry), which is not worth it until a test needs it. Record it in the gcc-divergences review only if GCC differs. [U]
2. **Full-expression state.** The receiver Expr is built before the statement's full-expression ends and is reused inside the declaration's initializer. Temporaries and cleanups recorded in Sema's current `ExprEvaluationContext` carry over, because the restarted declaration is in the same context. This is fine for b6 (`s.get()`); a receiver with a non-trivially destructible temporary needs a test. [U]
3. **Attributes on the statement.** `[[a]] s.decl!(k);`: the attributes were parsed before `ParseExprStatement`, and the caller applies them to whatever is returned. If the restart produced a `DeclStmt`, statement attributes now land on a declaration statement. Pass the attributes to the restart instead (`ParseStatementOrDeclarationAfterAttributes`). [U]
4. **Scan cost.** One lookahead walk per expression statement in `-ftoken-injection` mode, with caching mode on. Bounded by the statement; measure with the stress run. [U]
5. **First-token annotations** (§4.3), for the receiver tokens shown to the macro. [U]
6. **Restart depth.** An expansion that starts with another receiver call restarts again. Bound it by the SLocEntry-chain depth limit of SPIKE-A §5. [U]

---

## 6. Divergences from GCC to record (gcc-divergences rows)

| case | GCC | Clang design | reason |
|---|---|---|---|
| b7 `S{4}.decl!(k);`, keyword receivers | error (KNOWN_ISSUES 62) | accepted | braces are skipped as brackets; the receiver is a real parse |
| b13 ill-formed receiver | error reported twice (KNOWN_ISSUES 64) | reported once | receiver parsed once |
| b20 member declaration | error (KNOWN_ISSUES 65) | accepted | site 2 covers members |
| type-specifier receiver | only `NAME (.\|->) NAME !` | any postfix receiver | site 2 parses the receiver |

All four are GCC limitations, not language decisions, so no design question is raised.

---

## 7. Reproduce

- Branch `w5` in `/opt/clang-ti/wt-w5/llvm-project`, on `ti/main` `03d7808fe508`:
  - `4157ac352f93` SPIKE-A;
  - `15c70a5691d2` SPIKE-B;
  - `f10f1bae02d8` SPIKE-B, ill-formed receiver.
- Relink: `python3 /opt/clang-ti/scratch/w5/relink5.py /opt/clang-ti/scratch/w5/libB /opt/clang-ti/wt-w5/llvm-project "clangLex:clang/lib/Lex/PPCaching.cpp" "clangParse:clang/lib/Parse/*.cpp"`.
- Run: `/opt/clang-ti/scratch/w5/runB.sh` (GCC side: `/opt/clang-ti/scratch/w5/mkprobesB.sh`).
- Syntax-only check of patched sources without linking: `/opt/clang-ti/scratch/w5/synchk.py WORKTREE FILES...`.
