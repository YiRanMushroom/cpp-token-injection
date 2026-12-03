# Clang token-injection phase: roadmap (2026-12-03)

Decided by the user and the main session on 2026-12-03 (milestones-r1 Part 40). Order follows the GCC fork:
token sequences first, then evaluation (queued injection), then immediate evaluation; the rest builds on those.
Rules unchanged: GCC is the behavioural reference (deviations with a reason go to `gcc-divergences.md`), no hacks
(judge by whether the next feature needs another pile of per-site code), release-train cadence (workers develop in
parallel, land together, one build and test per tag), acceptance by ported GCC tests.

Staffing (user, 2026-12-03): one worker owns the splice stress remainder (STRESS-* tickets, target 0 stress-only
failures) and keeps it at 0 as injection code lands; all other workers move to this roadmap.

## Step 0: infrastructure (before any feature)

1. **Parsing injected tokens: two mechanisms** (`injection-mechanism.md`, adopted):
   - nested parse of a complete unit through one entry point `ParseInjected(Position, Tokens, InjectionContext)`;
     positions: Statement, MemberDeclaration, NamespaceDeclaration, Expression (existing) plus FunctionBody,
     Initializer, MemInitializer, ExpressionList; TypeId and TemplateArgumentList only when a feature asks;
   - macro calls spliced into the token stream through one helper on the preprocessor's lexer stack (no GCC-style
     splice-jump tables).
   - First turn the 4 existing `InjectedParseScope` methods into wrappers over `ParseInjected`, behaviour unchanged,
     existing tests as the check. Record the split in `architecture.md` §5.
   - `Point` (exact visibility at the template definition point) stays out of `InjectionContext` until T3 needs it.
2. **Open classes** (`spikes/class-openness.md`, approved by the user): one `OpenClass` Sema object per class being
   defined (parsed or instantiated), six entry points (add members, add base, remove member, swap cached member
   tokens, reset specialization for replace, add to a complete class with all post-completion guards), the field
   list for `ActOnFields`, late parts parsed after completion. Fixes the two instantiation bugs found by the study.
   Checks: freeze assertion on class-property bits after completion (always on in assertion builds); read-tracking
   mode as an internal cc1 flag run in the farm like the splice stress mode. Codegen-relevant properties
   (`isCLike()` etc.) keep their value from completion. `override`/`final` checks of open classes move to
   completion (accepts `override` before `add_base`, as GCC).
3. **Spikes** (about a day each): (a) annotation-token splice under backtracking and template-id annotation;
   (b) statement-position receiver whose expansion is a declaration; (c) late parts of members injected into a class
   template instantiation, including whether the `LateTemplateParser` path (`-fdelayed-template-parsing`) serves
   parser re-entry at instantiation; (d) undoing a half-parsed statement and dropping its diagnostics (deferral).

## Step 1: token sequences

T0-NODES, T1-HDR, T1-REPR, T1-OPS, T1-LIT, T1-VALUES: `^^{...}` literals, `\(e)` / `$name` / `${e}` interpolation,
`token` / `token_kind`, sequence operations, printing and equality, token sequences as consteval-only leaves
(the P4101 walk is the hook). Acceptance: GCC tokseq and token-reflections tests ported (dg2lit); the same source
prints the same tokens on both compilers.

## Step 2: evaluation (queued injection)

T1-INJECT, T1-MODDECL: `queue_injection`, drain after consteval blocks at namespace, class and block scope,
`define_outside`, rejection of module/import declarations. Everything through `ParseInjected`; class scope through
`OpenClass`.

## Step 3: immediate evaluation

`immediate_injection`, then T2-CALL (`name!(...)`) and T2-RECV (`expr.name!(...)`): the same mechanism.

## Step 4: the rest

T2-OPER (expression and operator macros), T2-STMTEXPR (`({...})`), T3-INST and T3-DEPMAC (templates: expected
easier than in GCC thanks to `TreeTransform`, the hard parts are rest-of-block deferral and `Point`), T4-* decorators
(6a–6c, replace, per-specialization), T4-HASH (spec `recon/gcc-notes/added-member-hash.md`), T6 modules/PCH,
T7 token reflections, NAT-* native macros.

Acceptance for the phase: GCC's token-injection, decorators, tokseq, modrefl and added-hash suites ported to lit,
GCC as the oracle; metalib and `support/tests` (injection part) on our Clang.
