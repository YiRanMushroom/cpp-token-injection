# Clang port: live tickets

Live tickets of `/opt/clang-ti/tickets/tree.json` (edit only with `/opt/clang-ti/tickets/tk`; `tk show ID` has the history). Exported 2026-12-12 00:17. All tickets: blocked 3, done 397, dropped 29, open 14.

| Ticket | Status | Parent | Title | Last note |
|---|---|---|---|---|
| T | open |  | Token injection features (T1-T4, T6, T7) on T0 + R |  |
| T2-OPER | open | T | T2 expression and operator macros (only T2-OPER-TMPL open) | 2026-12-12 00:12 ?: old title: T2 expression and operator macros, macro rounds, namespace macros, packs, mangling |
| T3-DEPMAC | open | T | T3 dependent macro calls and rest-of-block deferral | 2026-12-12 00:08 ?: w4 2026-12-12: spec 3.7 probes (all examples compiled and run): function-body and class-body waits, declarations of templates, step 1/2, ope |
| TST | open |  | Tests and validation |  |
| DOC | open |  | Documentation |  |
| DOC-TI | blocked | DOC | clang/docs/TokenInjection.rst per feature, ReleaseNotes-style summary | 2026-12-12 00:12 ?: status blocked: postponed; 2026-12-12 main (user order) |
| TOOL-PRINT | blocked | TST | Tooling for ^^, splices, macros and decorators (printing, importer, clangd) | 2026-12-12 00:12 ?: old title: Tooling hardening for ^^, splices, ^^{ }, name!(...), decorators: AST printing/dumping, ASTImporter, matchers, libclang, clang-fo |
| T2-OPER-TMPL | open | T2-OPER | Expression and operator macros in templates, where the spec requires | 2026-12-12 00:12 ?: old title: Expression and operator macros in templates: selection at instantiation, template-ids name<args>!, packs, mangling of waiting cal |
| FIX-BC-PRE17-TEMPLATE-ARG | open | T2-STMTEXPR | ByteCode: temp.arg.nontype/p1.cpp fails at C++11/14 | 2026-12-12 00:12 ?: old title: Upstream clang/test/CXX/temp/temp.arg/temp.arg.nontype/p1.cpp fails at -std=c++11/14 with the bytecode evaluator (line 184: not a |
| REF | open | T | Refusal audit: remove invented Clang refusals | 2026-12-12 00:12 ?: old title: Refusal audit (user rulings, milestones P3294 4020df4): remove INVENTED Clang refusals, make I2/I6-I9 forms work |
| REF-I13 | open | REF | I13: header units in reflect_module (GAP, later work) | 2026-12-11 21:01 ?: w4: spec 5.2 says reflect_module! of a header unit is later work; left open as later work, not in this queue. |
| SPEC | open | T | Implement recon/spec/behavior.md | 2026-12-05 15:28 w8: added |
| FIX-BC-POTENTIAL-CONST | open | TST | ByteCode misses "never produces a constant expression" cases | 2026-12-12 00:12 ?: old title: ByteCode default interpreter: the C++11-20 'constexpr function/constructor never produces a constant expression' check misses a n |
| FIX-BC-FAILED-INIT-REUSED | open | TST | ByteCode reads a rejected constexpr initializer as constant | 2026-12-12 00:12 ?: old title: ByteCode default interpreter accepts non-constant code: a constexpr variable whose initializer was rejected is later read as if c |
| FIX-BC-PSEUDO-DTOR-LIFETIME | open | TST | ByteCode misses destruction after a pseudo-destructor call | 2026-12-12 00:12 ?: old title: ByteCode default interpreter accepts non-constant code: a pseudo-destructor call ends a parameter's lifetime and the object is de |
| FIX-BC-NEW-FOLDING-NOTES | open | TST | ByteCode drops notes when folding a read of a new-expression | 2026-12-12 00:12 ?: old title: ByteCode default interpreter loses notes when folding a read of a new-expression: static_assert(__enable_constant_folding(true ?  |
| UPSTREAM-SEMA-24 | blocked | TST | Upstream Sema/SemaCXX/SemaTemplate: 24 expected failures on ti/main | 2026-12-12 00:12 ?: status blocked: expected failures, wait (2026-12-12 main (user order)) |
