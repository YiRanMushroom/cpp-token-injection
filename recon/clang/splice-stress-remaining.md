# w2 hand-over: SPLICE-WRAP-3 (look-through of resolved splices), 2026-12-03

## Landed / state
- 8a9e5f9b34a8 (in t017): FIX-REFLECT-UNQUAL-MEMBER + WRAP-3 round 1 (deduction, NTTP argument checks,
  odr-use potential results).
- Stack on branch w2 (rebased on t018), landing at the end of this run: round 2, round 3,
  FIX-CRASH-SPLICE-TYPE-CLEANUPS, FIX-SPLICE-BASE-TYPENAME, FIX-SPLICE-USING-ENUM, header batch
  err_splice_anon_union_member + FIX-SPLICE-ANON-NS-MEMBER / FIX-CRASH-SPLICE-ANON-MEMBER.
  Landed as a69d3a724824 (in t019).

## Stress counts (stress-only failures, AST dump/print tests excluded; 6410 tests)
| state | count |
|---|---|
| t015, start of WRAP-3 | 289 |
| round 1 + 2 (t016) | 96 |
| round 1-3 (t018) | 83 |

## Central mechanisms (use these, do not add per-site code where they suffice)
- `IgnoreParens` family and `IgnoreImplicit` strip resolved splices (WRAP-1); round 2 adds
  `Expr::IgnoreImpCasts` and `Expr::IgnoreCasts`. Only `IgnoreUnlessSpelledInSource` keeps the node.
- `IgnoreSplices(E)` (IgnoreExpr.h): strip splices and nothing else, for code that inspects an operand as
  written (`dyn_cast<DeclRefExpr>(BO->getLHS())`) and must not skip parentheses.
- Switches over statement classes that treat ParenExpr as transparent need a CXXSpliceExpr /
  CXXMemberSpliceExpr case (done: odr-use rebuild, getPrimaryDecl, thread-safety translate, CFG
  temporaries, requiresParensToAddCast, DeclExtractor). Find more with
  `grep -rn "case .*ParenExprClass" clang/lib`.
- "E != E->IgnoreParens()" meaning "parenthesized" must use `IgnoreSplices(E) != E->IgnoreParens()`
  (CheckUseOfCXXMethodAsAddressOfOperand, isParenthesizedADLCallee).

## Tools (all in /opt/clang-ti/scratch/w2/r2bt, wrap3)
- `r2bt/priv-all.sh`: farm = verified tag + every AST/Analysis/Sema/Parse/CodeGen .cpp that differs between
  the tag and the worktree; changed headers under clang/include go into the overlay inc/. The branch must
  contain the verified tag (rebase on ti/main first), or the farm silently reverts other workers' changes.
  Not usable for .td changes (diagnostic IDs come from the verifier build).
- `wrap3/farms.sh`: real farm, stress farm (STRESS=1), then `r2bt/stress.sh` (verified vs real vs stress;
  writes stress-out/{wrap1-regress.txt = real-mode regressions, diff.txt = stress-only failures}).
  Never relink while a tag builds; refresh vfarm/bin/clang after each verified tag (farms.sh caller does).
- `wrap3/clus.py LOG`: first differing diagnostic / crash per failing test of a `llvm-lit -v` log.
- Two very slow tests are filtered out of stress.sh (cxx11-initializer-aggregate, vcall-visibility-metadata).

## Remaining stress-only failures (not blocking): cluster table
| cluster | count | site (where the look-through is missing) | example test |
|---|---|---|---|
| C-only checks (splices cannot occur in C) | 33 | counted_by/sized_by late-parsed attribute checks, __builtin_preserve_enum_value, register-variable checks, other C-only Sema paths | Sema/vector-ops.c |
| GNU attribute arguments naming a function | 17 | handleCleanupAttr, malloc(deallocator), diagnose_as_builtin (SemaDeclAttr.cpp): GCC requires an identifier and rejects a splice too | Sema/type-dependent-attrs.c |
| -Wunsafe-buffer-usage fix-its | 16 | UnsafeBufferUsage.cpp gadget matchers take direct DeclRefExpr operands (dyn_cast<DeclRefExpr>(UO->getSubExpr()), BO->getLHS()); a fix-it would rewrite the splice's source range, so claiming spliced uses needs range work first | SemaCXX/warn-unsafe-buffer-usage-multi-decl-uuc.cpp |
| template instantiation of implicit member references | 5 | TreeTransform of a (synthetic) splice around an implicit member reference / unqualified &member in a template (SemaTemplateInstantiate, BuildPossibleImplicitMemberExpr) | SemaTemplate/instantiate-using-decl.cpp |
| bytecode compiler | 5 | Compiler.cpp direct isa/dyn_cast<DeclRefExpr|MemberExpr> on operands (union/lifetime checks in constructors, builtins) | AST/ByteCode/records.cpp |
| other Sema/CodeGen warnings | 7 | single sites: -Wself-move (template form), -Wloop-analysis (increment in both), field-uninitialized visitor, __unknown_anytype, ubsan type-check suppression | SemaCXX/warn-self-move.cpp |
| total | 83 | | |

C-only checks (splices cannot occur in C): Sema/vector-ops.c Sema/attr-counted-by-or-null-last-field.c Sema/attr-sized-by-or-null-last-field.c Sema/expr-address-of.c Sema/assign.c Sema/attr-sized-by-or-null-struct-ptrs.c Sema/bpf-attr-preserve-access-index-enum-switch.c Sema/scope-check.c Sema/attr-sized-by-late-parsed-struct-ptrs.c Sema/warn-int-in-bool-context.c Sema/attr-counted-by-struct-ptrs-completable-incomplete-pointee.c Sema/builtins-bpf.c Sema/attr-counted-by-or-null-struct-ptrs-completable-incomplete-pointee.c Sema/bpf-preserve-enum-value-parity.c Sema/attr-counted-by-bounds-safety-vlas.c Sema/warn-duplicate-enum.c Sema/attr-counted-by-late-parsed-struct-ptrs.c Sema/attr-counted-by-or-null-late-parsed-struct-ptrs.c Sema/attr-sized-by-or-null-late-parsed-struct-ptrs.c Sema/attr-sized-by-last-field.c Sema/PowerPC/aix-attr-align.c Sema/attr-counted-by-or-null-struct-ptrs.c Sema/attr-sized-by-struct-ptrs.c Sema/attr-counted-by-void-ptr-gnu.c Sema/attr-counted-by-late-parsed-struct-ptrs-anon.c Sema/attr-sized-by-late-parsed-off.c Sema/attr-sized-by-or-null-late-parsed-off.c Sema/attr-counted-by-vla.c Sema/attr-counted-by-struct-ptrs.c Sema/builtin-counted-by-ref.c Sema/nonnull.c Sema/attr-counted-by-late-parsed-off.c Sema/attr-counted-by-or-null-late-parsed-off.c

GNU attribute arguments naming a function: Sema/type-dependent-attrs.c Sema/warn-unused-but-set-variables.c SemaCXX/cxx11-gnu-attrs.cpp Sema/warn-unused-variables.c Sema/attr-args.c Sema/warn-thread-safety-analysis.c Sema/asm-goto.cpp Sema/warn-unused-function.c Sema/attr-cleanup-duplicate.c Sema/attr-cleanup.c CodeGenCXX/attr-cleanup.cpp SemaCXX/attr-cleanup.cpp Sema/LifetimeSafety/invalidations.cpp SemaCXX/attr-cleanup-gcc.cpp Sema/attr-diagnose-as-builtin.c SemaCXX/warn-thread-safety-analysis.cpp Sema/LifetimeSafety/safety.cpp

-Wunsafe-buffer-usage fix-its: SemaCXX/warn-unsafe-buffer-usage-multi-decl-uuc.cpp SemaCXX/warn-unsafe-buffer-usage-fixits-multi-parm-span.cpp SemaCXX/warn-unsafe-buffer-usage-multi-decl-ptr-init-fixits.cpp SemaCXX/warn-unsafe-buffer-usage-multi-decl-warnings.cpp SemaCXX/warn-unsafe-buffer-usage-pragma-fixit.cpp SemaCXX/warn-unsafe-buffer-usage-fixits-pre-increment.cpp SemaCXX/warn-unsafe-buffer-usage-multi-decl-fixits-test.cpp SemaCXX/warn-unsafe-buffer-usage-multi-decl-uuc-fixits.cpp SemaCXX/warn-unsafe-buffer-usage-fixits-pointer-arg-to-func-ptr-call.cpp SemaCXX/warn-unsafe-buffer-usage-fixits-array-assign-to-ptr.cpp SemaCXX/warn-unsafe-buffer-usage-fixits-parm-span.cpp SemaCXX/warn-unsafe-buffer-usage-multi-decl-ptr-init.cpp SemaCXX/warn-unsafe-buffer-usage-fixits-add-assign.cpp SemaCXX/warn-unsafe-buffer-usage-debug-unclaimed/warn-unsafe-buffer-usage-debug-unclaimed.cpp SemaCXX/warn-unsafe-buffer-usage-debug.cpp SemaCXX/warn-unsafe-buffer-usage-fixits-local-var-span.cpp

template instantiation of implicit member references: SemaTemplate/instantiate-using-decl.cpp SemaTemplate/instantiate-method.cpp SemaTemplate/ms-function-specialization-class-scope.cpp SemaCXX/member-pointer.cpp SemaTemplate/fun-template-def.cpp

bytecode compiler: AST/ByteCode/records.cpp AST/ByteCode/unions.cpp AST/ByteCode/literals.cpp AST/ByteCode/cxx20.cpp AST/ByteCode/builtin-functions.cpp

other Sema/CodeGen warnings: SemaCXX/warn-self-move.cpp SemaCXX/unknown-anytype.cpp CodeGenCXX/unknown-anytype.cpp SemaCXX/unknown-anytype-blocks.cpp SemaCXX/warn-loop-analysis.cpp CodeGenCXX/ubsan-suppress-checks.cpp SemaCXX/uninitialized.cpp

Lists per cluster: wrap3/table.md; per-test first diagnostic: wrap3/c3.tsv; full log wrap3/v3.log.

