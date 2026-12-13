# Clang port: live tickets

Live tickets of `/opt/clang-ti/tickets/tree.json` (edit only with `/opt/clang-ti/tickets/tk`; `tk show ID` has the history). Exported 2026-12-12 16:27. All tickets: blocked 3, done 416, dropped 31, open 9.

| Ticket | Status | Parent | Title | Last note |
|---|---|---|---|---|
| T | open |  | Token injection features (T1-T4, T6, T7) on T0 + R |  |
| TST | open |  | Tests and validation |  |
| DOC | open |  | Documentation |  |
| DOC-TI | blocked | DOC | clang/docs/TokenInjection.rst per feature, ReleaseNotes-style summary | 2026-12-12 00:12 ?: status blocked: postponed; 2026-12-12 main (user order) |
| TOOL-PRINT | blocked | TST | Tooling for ^^, splices, macros and decorators (printing, importer, clangd) | 2026-12-12 00:12 ?: old title: Tooling hardening for ^^, splices, ^^{ }, name!(...), decorators: AST printing/dumping, ASTImporter, matchers, libclang, clang-fo |
| FIX-BC-PRE17-TEMPLATE-ARG | open | T2-STMTEXPR | ByteCode: temp.arg.nontype/p1.cpp fails at C++11/14 | 2026-12-12 00:12 ?: old title: Upstream clang/test/CXX/temp/temp.arg/temp.arg.nontype/p1.cpp fails at -std=c++11/14 with the bytecode evaluator (line 184: not a |
| SPEC | open | T | Implement recon/spec/behavior.md | 2026-12-05 15:28 w8: added |
| FIX-BC-POTENTIAL-CONST | open | TST | ByteCode misses "never produces a constant expression" cases | 2026-12-12 00:12 ?: old title: ByteCode default interpreter: the C++11-20 'constexpr function/constructor never produces a constant expression' check misses a n |
| FIX-BC-FAILED-INIT-REUSED | open | TST | ByteCode reads a rejected constexpr initializer as constant | 2026-12-12 00:12 ?: old title: ByteCode default interpreter accepts non-constant code: a constexpr variable whose initializer was rejected is later read as if c |
| FIX-BC-PSEUDO-DTOR-LIFETIME | open | TST | ByteCode misses destruction after a pseudo-destructor call | 2026-12-12 00:12 ?: old title: ByteCode default interpreter accepts non-constant code: a pseudo-destructor call ends a parameter's lifetime and the object is de |
| FIX-BC-NEW-FOLDING-NOTES | open | TST | ByteCode drops notes when folding a read of a new-expression | 2026-12-12 00:12 ?: old title: ByteCode default interpreter loses notes when folding a read of a new-expression: static_assert(__enable_constant_folding(true ?  |
| UPSTREAM-SEMA-24 | blocked | TST | Upstream Sema/SemaCXX/SemaTemplate: 24 expected failures on ti/main | 2026-12-12 02:30 ?: w4 2026-12-12, sorted at ti/main d2bb47c4e9e9: all 24 pass with the classic evaluator (-fno-experimental-new-constant-interpreter added to % |
