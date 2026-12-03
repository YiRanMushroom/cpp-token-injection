# Splice representation: replace, or keep a wrapper node? (w2, 2026-12-03)

Today (R2A, landed): a non-dependent `[: r :]` is replaced at parse time by the expression it designates. A
declaration becomes a DeclRefExpr (with a class qualifier for class members); a function template becomes a
UnresolvedLookupExpr without ADL; a variable or concept template-id goes through CheckVarTemplateId /
CheckConceptTemplateId; a value or object becomes ConstantExpr(OpaqueValueExpr) (prvalue / lvalue). `obj.[:m:]`
becomes a MemberExpr. Only dependent splices get nodes: CXXSpliceExpr and CXXDependentMemberSpliceExpr.
clang-p2996 keeps CXXSpliceExpr(model) for every `[: r :]` primary expression, but builds plain MemberExprs for
`obj.[:m:]`, as we do.
Facts checked in source **[V]**; estimates **[U]**.

## (a) Where "this was a splice" matters

| place | no-wrapper today | status |
|---|---|---|
| decltype of an unparenthesized splice (R2A-DECLTYPE) | Declaration: a DRE gives the declared type, correct. Value: a prvalue gives T, correct. **Object: a ConstantExpr lvalue gives T& (should be T)** | needs a marker. Cheapest: recognise our own ConstantExpr(OpaqueValueExpr without a source expression), which only splices build, or one ConstantExpr bit (Stmt.h, header batch) |
| Itanium mangling | dependent splices mangle as GCC (`DS <expr> [args] E`, R2A-MANGLE) **[V]**. **Non-dependent splice inside a dependent signature differs from GCC: `decltype([:^^g:](t))` gives ours `clL_Z1giEfp_E`, GCC `cl1gfp_E` (the same as `g(t)`)**; `t + [:^^k:]` agrees **[V]** | needs a marker on the callee (or a "spliced" bit on DeclRefExpr) so that the mangler emits the unresolved name. Clang's DRE bits have room **[U]** |
| access checking suppressed | done when the splice is built: AS_public in the found set; no lookup, so no access check **[V]** | handled. Watch: TreeTransform must not redo a lookup by name on such a ULE |
| diagnostics, source ranges | the replacement carries the `[:` location only; ranges do not cover `r :]` | cosmetic. Fixing it fully needs the operand or end location kept somewhere |
| template arguments | `C<([:r:])>` is an ordinary expression; dependent ones are CXXSpliceExpr; an unparenthesized splice is an error as in GCC **[V]** | handled |
| R2B type splices | ReflectionSpliceType is **type sugar** (a wrapper that costs nothing: everything canonicalises through it) | a "wrapper" by design |
| R2B NNS / namespaces | resolved to the Namespace or Type NNS; a dependent one is a Type NNS over the dependent splice type; namespace alias / using-directive name the namespace directly | handled, no wrapper needed |
| P3293 base splices | ImplicitCastExpr UncheckedDerivedToBase with the base-specifier path (R2B-BASE) | handled; clang-p2996 also builds no wrapper for member access |
| AST printing / tooling | `-ast-print` prints `x`, not `[: ^^x :]`; clangd and AST matchers see a DRE at the `[:` location | lossy but harmless. Faithful printing needs a wrapper or a side record |
| re-parsing injected tokens; re-instantiation | tokens are re-parsed from the token sequence, independent of AST form. A non-dependent splice in a template is bound at definition, which is correct ([temp.res]), and TreeTransform re-transforms the DRE | handled |
| P4101 consteval-only walk (R11) | the info-typed operand is gone from the AST after evaluation, so the walk never sees it. With a wrapper the walk must skip the operand child | the no-wrapper design is simpler here |
| constant evaluator, CodeGen | see plain DRE / MemberExpr / ConstantExpr: **zero code** | handled |

So two semantic gaps exist, decltype(object) and the mangling of a spliced callee in dependent signatures, plus
fidelity gaps (ranges, printing). The evaluator never needs to know: splice semantics are resolved before any
evaluation.

## (b) Cost of a transparent wrapper for non-dependent splices too

Node: CXXSpliceExpr gains a `Model` child (ExprCXX.h; serialization; StmtPrinter/Profile; ComputeDependence;
ExprClassification by model). This is a header-batch change, but no new node kind.

Sites that must look through it (measured in clang-p2996 **[V]**, which has *no* bytecode support):
- Sema: 5 `IgnoreSplices()` in SemaExpr.cpp (call callee, CheckAddressOfOperand x3, CheckUseOfCXXMethodAsAddressOfOperand),
  1 in SemaOverload.cpp (FixOverloadedFunctionReference), getPrimaryDecl, SemaExprMember x2, ExprClassification x2.
- Classic evaluator: VisitCXXSpliceExpr in the ExprEvaluatorBase (1), MemberPointer VisitUnaryAddrOf (1), the ICE checker
  switch (1).
- CodeGen: EmitLValue (1), ScalarExprEmitter (1), AggExprEmitter (1), getMemberPointerConstant (1), CodeGenModule x2. Plus
  for us: ComplexExprEmitter and ConstExprEmitter **[U]**.
- Bytecode (ours only): Compiler::VisitCXXSpliceExpr delegate (1), plus an audit of the 14
  `isa/dyn_cast<DeclRefExpr|MemberExpr>` in Compiler.cpp (the member-pointer `&` path at least) **[V count]**.
- Total about 25–30 sites in ~15 files, 2–3 build/test cycles **[U]**.

The real cost is the long tail: Sema has 420 DeclRefExpr/MemberExpr pattern matches in 49 files, CodeGen 284 in 20,
Analysis 89 in 12 **[V]**. Every match that does not look through the wrapper silently changes behaviour for spliced
names: warnings (-Wunused, self-assign, thread safety, lifetime), builtin-call detection, OpenMP, the static
analyzer. clang-p2996 patched about 25 of them. The no-wrapper design gets all of them right for free.

## (c) Evaluator infrastructure worth doing now

1. **One mandated-evaluation entry.** Sema calls EvaluateAsMandatedConstantExpr at 8 sites in 6 files (immediate
   invocations x2, converted constant expressions, consteval blocks, initializers x2, concept atoms, splice
   operands), each with its own EvalProxy + commitEffects + note forwarding **[V]**. One helper would make effects, diagnostics and
   "not a constant" wording uniform, and is the place for a cache. Cheap, no header cost beyond SemaReflection.h.
2. **Reflection-valued ConstantExpr as the uniform result form.** Store the evaluated operand of every
   splice / reflect site as a ConstantExpr with an APValue reflection result. Re-evaluation in TreeTransform, the
   mangler and tooling can then read the value instead of re-running the operand. The bytecode compiler already
   emits a ConstantExpr's APValue directly (Compiler::VisitConstantExpr) **[V]**.
3. **Caching dependent splice operands per instantiation.** Low value now: a non-dependent splice is evaluated
   exactly once, because the replacement *is* the cache. A dependent one is evaluated once per instantiation,
   which is inherent.

## Recommendation

Keep replacement as the semantic form: evaluator and CodeGen see ordinary nodes, the tail stays correct, and
R11 is simpler. Close the two semantic gaps with **markers, not a node**: a "written as a splice" bit on
DeclRefExpr / UnresolvedLookupExpr / ConstantExpr, set by SemaSplice, read by decltype and by the mangler. This is
one header-batch edit (Stmt.h bitfields) plus about 5 sites. If faithful printing or tooling becomes a requirement,
add the wrapper then, as pure sugar: only Sema/printing look at it, and an IgnoreParens-family step strips it
before the evaluators and CodeGen. That is the ~25-site cost above, unchanged by waiting.

**Switching now vs after R2B: the same cost.** R2B adds no new non-dependent expression-splice forms. Types use
sugar anyway; NNS and namespaces resolve to existing forms; base and member splices are MemberExpr/casts in
clang-p2996 too. So R2B is not blocked by this decision. Only R2A-DECLTYPE should wait for the marker choice.

## Decision (user, 2026-12-03)

Accepted: keep replacement of non-dependent splices and add a "written as a splice" bit on DeclRefExpr,
UnresolvedLookupExpr and ConstantExpr (serialized; kept by TreeTransform). Uses: decltype of an unparenthesized
splice (R2A-DECLTYPE), mangling of a spliced callee in a dependent signature (match GCC: `cl1gfp_E`), and access-check
suppression where the splice rules need it. Done now as well: one mandated-evaluation helper replacing the 8 ad-hoc
call sites, and reflection-valued ConstantExpr as the one uniform result form. A display-only sugar wrapper stays
possible later (faithful `-ast-print`, source ranges, tooling). A from-scratch design would use a sugar node with a
canonical-expression discipline (as Clang has for types: sugared vs canonical); Clang has no such discipline for
expressions, which is why the bit is the cheaper and safer choice here.

## Decision revised (user, 2026-12-03, replaces the bit decision above)

Keep a wrapper node for non-dependent splices. The user's words (translated): "I think we should still go for the
wrapping node, but can we think of a better way, because in GCC we had all kinds of problems where a missed case made
behaviour differ; consider whether there is an improved method. I think keeping the node is valuable; one reason is
that Clang has surrounding tools, and keeping enough information is worth it." Direction (to be refined by w2 here
before coding):
1. Transparent sugar node: CXXSpliceExpr kept for non-dependent splices (operand expression, source range, the
   designated expression as its single semantic child; type, value kind, object kind, dependence copied from the
   child), modelled on ParenExpr / SubstNonTypeTemplateParmExpr / ConstantExpr.
2. Look-through in central places only: the Ignore*SingleStep helpers (IgnoreExpr.h, IgnoreParens,
   IgnoreParenImpCasts, IgnoreImplicit; IgnoreUnlessSpelledInSource keeps it as spelled), skipRValueSubobjectAdjustments;
   one forwarding Visit in the bytecode compiler, ExprConstant and each CodeGen emitter; constant-expression checks
   treat it like ParenExpr.
3. Missed sites found mechanically, not by review (the improvement over GCC): a hidden cc1 option
   `-fsplice-wrap-stress` wraps every DeclRefExpr / MemberExpr / UnresolvedLookupExpr the parser builds in the same
   node (flagged synthetic); run Sema, SemaCXX, CodeGenCXX, AST, Analysis with and without it; every non-dump
   difference is a site that fails to look through; fix centrally where possible; keep the option and a script.
   If the first run finds thousands, not dozens, come back with numbers.
4. Tooling sees the node (RecursiveASTVisitor, ASTMatchers, dumpers, libclang); `-ast-print` prints `[: operand :]`.
5. decltype of an unparenthesized object splice and the mangling of spliced callees come from the node. A bit already
   written may stay only as a fast query, never as the only record.
Evaluator helpers (mandated-evaluation helper, uniform reflection-valued ConstantExpr) stay decided.

## Refined design (w2, 2026-12-03)

**Model: Clang's semantic-form discipline**, as in CXXRewrittenBinaryOperator (one semantic child; `children()` returns
only that child; ExprCXX.h:311-366 **[V]**), not PseudoObjectExpr (several forms, every client must choose). The rule
for every client: a splice node *is* its semantic expression, plus spelling. Concretely:

1. **Nodes.** `CXXSpliceExpr` (`[: r :]`, `template [: r :]<args>`) and `CXXMemberSpliceExpr` (`obj.[: m :]`,
   `p->[: m :]`, P3293 bases; the current `CXXDependentMemberSpliceExpr` renamed, StmtNodes.td, header batch). Each
   holds the SpliceSpecifier (operand, `[:` `:]` locations, template arguments), the template-keyword location and
   **the semantic expression** (null while dependent: the dependent form stays as today). Type, value kind, object kind
   and dependence come from the semantic expression. `isSynthetic()` marks stress-mode wrappers (no SpliceSpecifier).
2. **The operand is not a child.** `children()` = the semantic expression only (dependent: the operand, as today).
   Generic child walkers (CFG, static analyzer, CodeGen, unexpanded-pack and side-effect queries, the R11
   consteval-only walk) never see the `std::meta::info` operand, which was evaluated in a manifestly
   constant-evaluated context. RecursiveASTVisitor traverses the operand explicitly (DEF_TRAVERSE_STMT), so tools and
   matchers see it. TextNodeDumper/JSON show the operand and the designated entity.
3. **Look-through in one place: IgnoreParensSingleStep strips splice nodes** (IgnoreExpr.h:157), and through it
   IgnoreParens, IgnoreParenImpCasts, IgnoreParenCasts and IgnoreImplicit. About 1000 calls of these in Sema, CodeGen,
   AST and Analysis then see through splices unchanged **[V count: 995]**. `isa<ParenExpr>` tests (decltype's
   parenthesized rule, `&(C::m)`) are unaffected, since a splice is not a ParenExpr. `IgnoreUnlessSpelledInSource`
   keeps the node. ExprClassification, `Expr::HasSideEffects`, `isConstantInitializer`, `skipRValueSubobjectAdjustments`
   and the ICE checker delegate as for ParenExpr.
4. **Evaluators and CodeGen: one forwarding visit each.** Bytecode `Compiler::VisitCXXSpliceExpr` and
   `VisitCXXMemberSpliceExpr` delegate to the semantic expression. The classic ExprEvaluatorBase does the same (still
   used by the ICE checks). CodeGen: EmitLValue, the scalar, complex and aggregate emitters, and ConstExprEmitter.
   Nothing else in these layers learns about splices.
5. **Semantics read from the node, not the semantic child:** decltype (unparenthesized splice: entity type; an object
   splice gives T, fixing R2A-DECLTYPE), mangling (a spliced callee in a dependent call mangles as its unresolved name,
   GCC `cl1gfp_E`; anything else mangles its semantic expression, which already matches GCC for `t + [:^^k:]`),
   no ADL / no access check (decided when the node is built, as today), `-ast-print` prints `[: operand :]`.
6. **TreeTransform:** a non-dependent node is rebuilt around the transformed semantic expression, keeping the
   specifier, so a splice of a local variable in a function template still maps to the instantiated variable. A
   value/object semantic child (ConstantExpr(OpaqueValueExpr)) is kept as is. This also fixes today's crash: a
   non-dependent object splice in a template body loses its ConstantExpr in TransformConstantExpr and CodeGen
   asserts (t011 **[V]**). A dependent node evaluates and builds the non-dependent node.
7. **Stress mode `-fsplice-wrap-stress`** (hidden cc1): Sema wraps every DeclRefExpr, MemberExpr and
   UnresolvedLookupExpr built from an id-expression or member access (ActOnIdExpression, ActOnMemberAccessExpr paths)
   in a synthetic node. Synthetic wrappers are semantically identical to the bare expression (same lookup, ADL and
   access), so any difference is a missed look-through. Runner: a private relink with the option on by default, and the
   same lit directories (Sema, SemaCXX, CodeGenCXX, AST, Analysis) run against both farms. Report: tests whose
   result differs, grouped by the site that fails to look through (from the first wrong diagnostic or IR line).
   AST-dump tests are excluded.
8. **Order:** WRAP-1 header batch (StmtNodes.td rename, ExprCXX.h node fields, IgnoreExpr.h) together with R2B-HDR at
   one cycle start; then WRAP-1 Sema/evaluator/CodeGen, the stress option (WRAP-2, own cc1 flag in Options.td: same
   batch), the first count to the coordinator, and fixes (WRAP-3).

## Stress counts (SPLICE-WRAP-3)

| Round | Build measured | Stress-only failures (excluding AST dump/print tests) | Real mode |
|---|---|---|---|
| WRAP-2 first run | t014 farm | 242 | 0 regressions over 6405 tests |
| start of WRAP-3 | t015 farm | 289 (same script) | — |
| after round 2 | t016 + rounds 1–2 | 96 | 0 regressions over 6410 tests |
| after round 3 | t018 + rounds 1–3 | 83 | 0 regressions over 6410 tests |
| after round 4 | t019 + rounds 1–4 | 81 | 0 regressions over 6410 tests |
| STRESS-* (user: clear before injection) | **ti-t024** (verified) | **0** (AST-dump class: 71 tests, incl. `-debug-only=SafeBuffers`) | 0 regressions over 6435 tests |

The last 81 went in one cycle (2026-12-03): the stress mode wraps only where a splice with the same meaning can be
written (C++; not an overload set or implicit member reference under `&`), a splice in an attribute argument that
names a declaration is ill-formed (as GCC's `cleanup`), and the remaining real look-through gaps were fixed at the
shared helpers (bytecode direct loads, union active member, `-Wuninitialized`, `-Wthread-safety`, ubsan,
`-Wunsafe-buffer-usage` fix-its). From now on w2 runs the farm on every verified tag.

Central change of round 2: `Expr::IgnoreImpCasts` / `IgnoreCasts` look through resolved splices (as `IgnoreImplicit` /
`IgnoreParens` already did), an `IgnoreSplices()` helper in IgnoreExpr.h, about 15 direct sites. Found on the way:
a real-mode crash (`++s.[:^^S::bf:]` on a bit-field in the bytecode compiler), fixed.
