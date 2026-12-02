# Clang port: ticket tree

Mirror of `/opt/clang-ti/tickets/tree.json` (source of truth; edit only with `/opt/clang-ti/tickets/tk`). Exported 2026-12-02 15:07.

Tickets: claimed 12, done 4, open 65.

## Workers

| Name | Agent | Tree | Ticket |
|---|---|---|---|
| w1 | a2d99906805d6bf45 | `/opt/clang-ti/wt-w1` | NAT-HDR |
| w2 | a743fd93319ca2829 | `/opt/clang-ti/wt-w2` | INF-SKEL |
| w3 | abf20ae1522718b56 | `/opt/clang-ti/wt-w3` | R1 |
| w4 | a9121a00df647593a | `/opt/clang-ti/wt-w4` | R0 |
| coordinator | main | `` |  |

## Tree

- P0  [epic] Phase 0: setup, measurements, spikes (coordinator)
  - P0-SETUP  [done @coordinator] Trees, base commit, dev configuration, ccache, p2996 reference
  - P0-MEASURE  [claimed @coordinator] Measure incremental rebuilds (Parse/Sema .cpp, Sema.h), link, check-clang, targeted lit
  - P0-S2  [claimed @spike-s2] Spike S2: Sema->Parser callback at instantiation
  - P0-EFF  [claimed @spike-effects] Spike: evaluator effects through SemaProxy with a journal; S8 re-evaluation counts
  - P0-S6  [claimed @spike-s6] Spike S6: source-location budget and expansion wording
  - P0-MUT  [claimed @spike-mut] Spike: recomputeDefinitionData() for add_base / self-removal, test patch built and run
  - P0-S4T  [claimed @coordinator] Spike S4 on trunk clang (both evaluators)
  - P0-ARCH  [claimed @coordinator] recon/clang/architecture.md (incl. 2026-12-02 decisions 续十二-续二十, Windows host)
- INF  [epic] Infrastructure: T0 hook layer, tooling, tests
  - INF-OPTS  [done @coordinator] Options, diagnostic component, test directory (ti/t0-base)
  - INF-DG2LIT  [done @coordinator] dg2lit.py and the 466 converted GCC tests (ti/tests-gcc)
  - INF-TK  [done @coordinator] Ticket tree tooling (tk) and worker workflow
  - INF-SKEL  [claimed @w2] T0 skeleton: SemaTokenInjection (SemaBase part, S.TokenInjection()), TokenInjectionParser (friend of Parser, no-op hook entry points), BuiltinsTokenInjection.td wired like BuiltinsMeta.td (language TOKEN_INJECTION_LANG), test-only builtins __builtin_ti_test_* behind -fti-test-hooks, CMake entries
  - INF-SEQ  [open] READY TokenSequence value (AST): persistent rope of clang::Token, flatten-on-demand, Profile/isIdentical/print, TokenSequenceContext owned by ASTContext; unit tests
  - INF-PARSER  [open] waits:INF-SKEL,P0-S2 ExternalTokenParser (H7): abstract class in Sema implemented by TokenInjectionParser; parse saved tokens as statements / member declarations / namespace-scope declarations / an expression, with parser state save/restore and backtracking guard; test client via -fti-test-hooks
  - INF-EFFECTS  [open] waits:INF-SKEL,P0-EFF TokenInjectionSema on SemaProxy (H4) and the effect journal per outermost evaluation; effects refused without a proxy / in speculative modes; test builtins in both evaluators
  - INF-LOC  [open] waits:P0-S6,INF-SKEL Injection expansion locations: kind byte in SrcMgr::ExpansionInfo, our wording in DiagnosticRenderer, serialized in SM_SLOC_EXPANSION_ENTRY; Preprocessor helper to enter tokens with per-run expansion entries
  - INF-MUT  [open] waits:P0-MUT CXXRecordDecl::recomputeDefinitionData() (AST) for add_base and self-removal while the class is being defined; Sema cache invalidation helper; test driver #pragma clang __debug class_add_base/class_remove
  - INF-INTEG  [open] READY Integration script: rebuild branch token-injection from the series in dependency order; milestone test script (check-clang + TokenInjection + converted tests) running in the background
- NAT  [epic] Native interface (T5): native macro libraries, the C table, invoke, wire types
  - NAT-HDR  [claimed @w1] Native interface headers in the Clang tree: token_injection_native.h (C99, versioned append-only tin_api table, TIN_API_VERSION 3, TIN_VALUE_LIST), token_injection_native.hpp (C++17 layer), token_injection_wire.hpp; export macro for Windows DLLs (TIN_EXPORT); installed as resource headers
  - NAT-LOAD  [open] waits:INF-SKEL Native library loader: -fnative-macro-path=<dir> (repeatable, implies -fnative-call), name mapping per host (lib<name>.so / lib<name>.dylib / <name>.dll) via llvm::sys, llvm::sys::DynamicLibrary (never closed), load once per compilation, symbol lookup in command-line order (plain name for extern "C", mangled otherwise), diagnostics (not found + searched dirs, load error, missing symbol), loaded file added to dependency output (-MD); test client -fti-test-hooks
  - NAT-REQ  [open] waits:NAT-LOAD 'module requires a native library': recorded in the module file / PCH (new record), loaded when a module is imported (search -fnative-macro-path= then the module file's directory), turns -fnative-call on, diagnostics 'module 'm' requires the native macro library ...' with searched dirs; requirement entered through the test client until require_native_library exists
  - NAT-SESSION  [open] waits:NAT-HDR,NAT-LOAD,INF-SEQ Native session (Sema): handle table (sequences, tokens, reflections as opaque handles), strings owned for the call, last_error, the tin_api instance with the token-level and building functions over TokenSequence; reflection functions return failure until R lands; text and structured signatures recognised
  - NAT-CALL  [open] waits:NAT-SESSION,T1-VALUES,R1 std::meta::native_call(info fn, token_sequence) builtin (both interfaces), errors thrown as std::meta::exception (hard errors until R10c)
  - NAT-REFL  [open] waits:NAT-SESSION,G1,G3 Reflection functions of tin_api (identifier_of ... members_of, type_of, parent_of, dealias)
  - NAT-INVOKE  [open] waits:NAT-CALL,G6 invoke (by name), invoke_info (by reflection), std::meta::invoke<R>(fn, args...), tin_value kinds
  - NAT-WIRE  [open] waits:NAT-INVOKE,T4-DEC Wire types: TIN_VALUE_LIST, to_wire/from_wire, checksum of member names and types, @tin::wire decorator (TIN_WIRE macro fallback)
  - NAT-DIAG  [open] waits:NAT-SESSION,T1-VALUES Diagnostics at a token from native code (error_at/warning_at/note_at), depend_on_file(path)
  - NAT-CMAKE  [open] waits:NAT-LOAD,NAT-HDR CMake support (target_native_macros) and the example project for Clang
- R  [epic] C++26 reflection and companions on trunk (recon/clang/c++26-milestone.md)
  - R1  [claimed @w3] R1 representation and ^^ (cherry-pick #232074, #242722; typed ReflectionValue for all kinds; header contract frozen in the first commit)
  - R0  [claimed @w4] R0 builtin infrastructure: dispatch in both evaluators, evaluator-independent core, MetaSema on SemaProxy, per-group files, <meta> skeleton (cherry-pick #237637)
  - R6  [open] READY R6 consteval blocks (rebase #188665)
  - R9  [open] waits:R6 R9 iterating expansion statements (rebase #208877)
  - R10A  [open] overlap R10 stage A: throw in constant evaluation + 'uncaught exception: what()' diagnostic, both evaluators
  - R10B  [open] waits:R10A R10 stage B: catch in the classic evaluator (unwinding with destructors)
  - R10C  [open] waits:R10A R10 stage C: bytecode catch (adopt upstream PR #189410)
  - R10D  [open] waits:R10B,R0 R10 stage D: P3378 constexpr exception types (libc++), P3560 std::meta::exception from metafunctions
  - R2A  [open] waits:R1 R2a splice core and expression splices
  - R2B  [open] waits:R2A R2b type, namespace, template and scope splices
  - G1  [open] waits:R0,R1 G1 names and source locations
  - G2  [open] waits:R0,R1 G2 predicates
  - G3  [open] waits:R0,R1 G3 members, scopes, templates
  - G4  [open] waits:G2,G3 G4 access contexts
  - G5  [open] waits:G6 G5 types, traits, layout
  - G6  [open] waits:R0,R1 G6 substitute, extract, reflect_constant
  - R5  [open] waits:G6,R6 R5 define_aggregate, define_static_*, reflect_constant_array/string
  - R7  [open] waits:R1,G3,G6 R7 annotations (rebase #166287) + annotations_of(_with_type)
  - R8  [open] waits:G3 R8 parameters (P3096)
  - R11  [open] waits:R1 R11 P4101 consteval-only values
  - R12  [open] waits:R0 R12 __builtin_constexpr_diag (constexpr_print_str family)
  - R4  [open] waits:G1,G2,G3,G4,G5,G6,R5,R2B R4 <meta> consolidation and the fork's libc++ tests
  - R13  [open] waits:R4,R6,R7,R9,R11 R13 modules/PCH sweep for reflection
  - R-I1  [open] waits:R13,R10D C++26 integration and acceptance (library tests, GCC reflect tests out of tree, both evaluators)
- T  [epic] Token injection features (T1-T4, T6, T7) on T0 + R
  - T1-VALUES  [open] waits:INF-SEQ,INF-EFFECTS,R1,R0 T1 token_sequence values: ReflectionKind::TokenSequence, ^^{ } literals (CXXTokenSequenceExpr), interpolation \(e) $name ${e}, token/token_kind, +=, tokenize/id (TokenInjectionSema services)
  - T1-INJECT  [open] waits:T1-VALUES,INF-PARSER,INF-LOC,R6 T1 queue_injection and the drain after consteval blocks (class, block, namespace scope; define_outside), immediate_injection, injection notes
  - T1-MODDECL  [open] waits:T1-INJECT Reject module and import declarations in injected tokens (续八/续九)
  - T2-CALL  [open] waits:T1-INJECT T2 raw-token macro calls name!(...): recognition at statement/declaration/member/expression starts, expansion as an annotation token (parse cache), tentative-parse rule
  - T2-RECV  [open] waits:T2-CALL T2 receiver form expr.name!(...), -fmacro-lookup=
  - T2-OPER  [open] waits:T2-RECV T2 expression and operator macros, macro rounds, namespace macros, packs, mangling
  - T3-INST  [open] waits:T1-INJECT T3 injection at template instantiation (S2 design A), new placeholder Stmt kind
  - T3-DEPMAC  [open] waits:T3-INST,T2-CALL T3 dependent macro calls and rest-of-block deferral
  - T4-DEC  [open] waits:T1-INJECT T4 decorators: @ lexing (not ObjC), @name/@(expr)/@m{...}, runs on classes/functions/variables, decorator_result, order, multi-declarator error
  - T4-ADD  [open] waits:T4-DEC,INF-MUT,R7 T4 class-level additive work: add_members, add_base (INF-MUT), annotate, work queue (on_class_completing, on_derived), on_finalize (non-layout additions after completion)
  - T4-SELF  [open] waits:T4-DEC,INF-MUT T4 self-edits by an entity's own decorators during its own declaration: remove, set_body, set_initializer (incl. static data members, specializations, default arguments), is_open
  - T4-REPLACE  [open] waits:T4-SELF T4 replace(tokens): discard the declaration and parse tokens in its place; remaining decorators and queued hooks move to the new entity of the same name (续二十)
  - T4-QUERY  [open] waits:R0,R1 T4 queries has_definition (all entity kinds), is_inline (续十四)
  - T4-SPEC  [open] waits:T4-DEC,T3-INST T4 per-specialization decorators (MarkFunctionReferenced / class instantiation)
  - T4-RUNTIME  [open] waits:T4-DEC T4 at_runtime
  - T4-DUMP  [open] waits:T1-INJECT Expansion log / final class definition / compile-time printing of token sequences (续十)
  - T6-SEQ  [open] waits:T1-VALUES,R13 T6 token sequences and injected-token annotation tokens in PCH/modules
  - T6-DEC  [open] waits:T4-ADD,T6-SEQ T6 decorators, hooks and mutated classes across modules
  - T7-REC  [open] waits:T1-VALUES T7 token reflections: recording with Preprocessor::setTokenWatcher, body_tokens_of and friends
  - T7-X5  [open] waits:R2A X5 constructor/destructor splices (-fsplice-ctor-dtor)
  - T7-M10  [open] waits:T1-VALUES,R2B M10 declaration cloning
- TST  [epic] Tests and validation
  - TST-ENABLE-TI  [open] waits:T1-INJECT Enable converted gcc/token-injection tests feature by feature (XFAIL the rest)
  - TST-ENABLE-DEC  [open] waits:T4-DEC Enable converted gcc/decorators tests
  - TST-MILESTONE  [open] waits:INF-INTEG Milestone runs: check-clang (flags off: zero diff), libc++ with -freflection, converted tests; failures become tickets
  - TST-STAGE2  [open] waits:R-I1,T4-ADD Stage-2 clang built by our clang with all options; an external project
- WIN  [epic] Windows host (later; design now)
  - WIN-DESIGN  [claimed @coordinator] Windows-host section in architecture.md: DLL loading and naming, export of callbacks (C table, no interposition), build configuration (no BUILD_SHARED_LIBS with MSVC), paths, temp files, process spawning
  - WIN-BUILD  [open] waits:WIN-DESIGN Windows build configuration (clang-cl/lld-link static, or llvm-mingw cross) and CI recipe
  - WIN-NATIVE  [open] waits:WIN-BUILD,NAT-LOAD Native libraries on Windows: LoadLibraryEx search semantics, <name>.dll, TIN_EXPORT, tests
- DOC  [epic] Documentation
  - DOC-TI  [open] waits:T1-INJECT clang/docs/TokenInjection.rst per feature, ReleaseNotes-style summary

## Tickets

### P0 — Phase 0: setup, measurements, spikes (coordinator)

#### P0-SETUP — Trees, base commit, dev configuration, ccache, p2996 reference

- status: **done**, owner coordinator
- done when: see recon/clang/status.md

#### P0-MEASURE — Measure incremental rebuilds (Parse/Sema .cpp, Sema.h), link, check-clang, targeted lit

- status: **claimed**, owner coordinator
- done when: numbers in recon/clang/status.md

#### P0-S2 — Spike S2: Sema->Parser callback at instantiation

- status: **claimed**, owner spike-s2, branch `spike/s2`
- done when: recon/clang/spikes/s2-sema-parser-callback.md final

#### P0-EFF — Spike: evaluator effects through SemaProxy with a journal; S8 re-evaluation counts

- status: **claimed**, owner spike-effects, branch `spike/effects`
- done when: recon/clang/spikes/effects-and-reevaluation.md final

#### P0-S6 — Spike S6: source-location budget and expansion wording

- status: **claimed**, owner spike-s6
- done when: recon/clang/spikes/s6-source-locations.md final

#### P0-MUT — Spike: recomputeDefinitionData() for add_base / self-removal, test patch built and run

- status: **claimed**, owner spike-mut, branch `spike/class-mutation`
- done when: s3 write-up §6-7 with results

#### P0-S4T — Spike S4 on trunk clang (both evaluators)

- status: **claimed**, owner coordinator
- done when: s4 write-up updated with trunk numbers

#### P0-ARCH — recon/clang/architecture.md (incl. 2026-12-02 decisions 续十二-续二十, Windows host)

- status: **claimed**, owner coordinator

### INF — Infrastructure: T0 hook layer, tooling, tests

#### INF-OPTS — Options, diagnostic component, test directory (ti/t0-base)

- status: **done**, owner coordinator, branch `ti/t0-base`
- done when: clang/test/TokenInjection/options pass; build of ti/t0-base succeeds
  - 2026-12-02 15:03 coordinator: status done: merged into token-injection (ff to ti/tests-gcc 8ede502); full build verification still running

#### INF-DG2LIT — dg2lit.py and the 466 converted GCC tests (ti/tests-gcc)

- status: **done**, owner coordinator, branch `ti/tests-gcc`
- depends on: INF-OPTS
  - 2026-12-02 15:03 coordinator: status done: merged into token-injection

#### INF-TK — Ticket tree tooling (tk) and worker workflow

- status: **done**, owner coordinator

#### INF-SKEL — T0 skeleton: SemaTokenInjection (SemaBase part, S.TokenInjection()), TokenInjectionParser (friend of Parser, no-op hook entry points), BuiltinsTokenInjection.td wired like BuiltinsMeta.td (language TOKEN_INJECTION_LANG), test-only builtins __builtin_ti_test_* behind -fti-test-hooks, CMake entries

- status: **claimed**, owner w2, branch `ti/inf-skel`
- layer: T0
- depends on: INF-OPTS
- files: `clang/include/clang/Sema/Sema.h`, `clang/lib/Sema/Sema.cpp`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/Sema/SemaTokenInjection*.cpp`, `clang/include/clang/Parse/Parser.h`, `clang/lib/Parse/Parser.cpp`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/lib/Parse/ParseTokenInjection*.cpp`, `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/include/clang/Basic/Builtins.td`, `clang/include/clang/Basic/Builtins.h`, `clang/lib/Sema/CMakeLists.txt`, `clang/lib/Parse/CMakeLists.txt`, `clang/test/TokenInjection/infra/skeleton*`
- done when: Sema.h gains only the forward declaration, accessor and unique_ptr (pattern of SemaHLSL); Parser.h only the friend declaration and a unique_ptr; a test-only builtin is declared and rejected without -fti-test-hooks; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit on clang/test/TokenInjection/{options,infra}
  - 2026-12-02 15:04 w2: claimed

#### INF-SEQ — TokenSequence value (AST): persistent rope of clang::Token, flatten-on-demand, Profile/isIdentical/print, TokenSequenceContext owned by ASTContext; unit tests

- status: **open**
- layer: T0/T1
- depends on: INF-OPTS
- files: `clang/include/clang/AST/TokenSequence.h`, `clang/lib/AST/TokenSequence.cpp`, `clang/lib/AST/CMakeLists.txt`, `clang/include/clang/AST/ASTContext.h`, `clang/lib/AST/ASTContext.cpp`, `clang/unittests/AST/TokenSequenceTest.cpp`, `clang/unittests/AST/CMakeLists.txt`
- done when: architecture.md §6; unit tests for append O(1), flatten, equality, printing pass (ninja ASTTests or AllClangUnitTests)

#### INF-PARSER — ExternalTokenParser (H7): abstract class in Sema implemented by TokenInjectionParser; parse saved tokens as statements / member declarations / namespace-scope declarations / an expression, with parser state save/restore and backtracking guard; test client via -fti-test-hooks

- status: **open**
- layer: T0
- depends on: INF-SKEL, P0-S2
- files: `clang/include/clang/Sema/ExternalTokenParser.h`, `clang/lib/Parse/ParseTokenInjection*.cpp`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/test/TokenInjection/infra/parser*`
- done when: architecture.md §5; the S2 cases (a)-(l) that do not need instantiation-time injection pass as lit tests through the test client; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit

#### INF-EFFECTS — TokenInjectionSema on SemaProxy (H4) and the effect journal per outermost evaluation; effects refused without a proxy / in speculative modes; test builtins in both evaluators

- status: **open**
- layer: T0
- depends on: INF-SKEL, P0-EFF
- files: `clang/include/clang/AST/SemaProxy.h`, `clang/include/clang/AST/TokenInjectionSema.h`, `clang/include/clang/Sema/SemaProxy.h`, `clang/lib/Sema/SemaProxy.cpp`, `clang/lib/Sema/SemaTokenInjectionEffects.cpp`, `clang/lib/AST/ExprConstant.cpp`, `clang/lib/AST/ByteCode/Interp*.cpp`, `clang/test/TokenInjection/infra/effects*`
- done when: architecture.md §4; visible-immediately, rollback on failure (incl. SFINAE), no double application, nested invocations: lit tests in both evaluators; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit

#### INF-LOC — Injection expansion locations: kind byte in SrcMgr::ExpansionInfo, our wording in DiagnosticRenderer, serialized in SM_SLOC_EXPANSION_ENTRY; Preprocessor helper to enter tokens with per-run expansion entries

- status: **open**
- layer: T0
- depends on: P0-S6, INF-SKEL
- files: `clang/include/clang/Basic/SourceManager.h`, `clang/lib/Basic/SourceManager.cpp`, `clang/lib/Frontend/DiagnosticRenderer.cpp`, `clang/include/clang/Frontend/DiagnosticRenderer.h`, `clang/lib/Serialization/ASTWriter.cpp`, `clang/lib/Serialization/ASTReader.cpp`, `clang/include/clang/Lex/Preprocessor.h`, `clang/lib/Lex/PPTokenInjection*.cpp`, `clang/test/TokenInjection/infra/loc*`
- done when: architecture.md §7; notes 'in expansion of macro', 'in token sequence injected here' via test client; PCH round trip keeps the kind; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit

#### INF-MUT — CXXRecordDecl::recomputeDefinitionData() (AST) for add_base and self-removal while the class is being defined; Sema cache invalidation helper; test driver #pragma clang __debug class_add_base/class_remove

- status: **open**
- layer: T0
- depends on: P0-MUT, INF-OPTS
- files: `clang/include/clang/AST/DeclCXX.h`, `clang/lib/AST/DeclCXX.cpp`, `clang/lib/Sema/SemaClassMutation.cpp`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/Lex/Pragma.cpp`, `clang/test/SemaCXX/debug-class-mutation*`
- done when: the spike's 34 cases pass; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit

#### INF-INTEG — Integration script: rebuild branch token-injection from the series in dependency order; milestone test script (check-clang + TokenInjection + converted tests) running in the background

- status: **open**
- layer: tooling
- depends on: INF-OPTS
- files: `clang/utils/token-injection/integrate.sh`, `clang/utils/token-injection/milestone-tests.sh`
- done when: scripts committed on ti/t0-base follow-up; documented in status.md

### NAT — Native interface (T5): native macro libraries, the C table, invoke, wire types

Reference for behaviour: GCC IMPLEMENTATION_NOTES 'X4 native_call', 'Structured native interface', 'Version 3', modules-2 'require_native_library' (/opt/p3294/gcc-int). Never copy GCC code; the contrib/token-injection headers are this project's own and may be re-licensed into the Clang tree.

#### NAT-HDR — Native interface headers in the Clang tree: token_injection_native.h (C99, versioned append-only tin_api table, TIN_API_VERSION 3, TIN_VALUE_LIST), token_injection_native.hpp (C++17 layer), token_injection_wire.hpp; export macro for Windows DLLs (TIN_EXPORT); installed as resource headers

- status: **claimed**, owner w1, branch `ti/nat-hdr`
- layer: T5
- depends on: INF-OPTS
- files: `clang/lib/Headers/token_injection_native.h`, `clang/lib/Headers/token_injection_native.hpp`, `clang/lib/Headers/token_injection_wire.hpp`, `clang/lib/Headers/CMakeLists.txt`, `clang/lib/Headers/module.modulemap`, `clang/test/Headers/token-injection-native*`
- done when: headers compile as C99 and C++17 with the new clang (and with gcc-13 / clang-20 as plain compilers); static layout checks of tin_api offsets and TIN_VALUE_LIST == 9 match the GCC implementation; Apache-2.0 WITH LLVM-exception headers; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit
  - 2026-12-02 15:04 w1: claimed

#### NAT-LOAD — Native library loader: -fnative-macro-path=<dir> (repeatable, implies -fnative-call), name mapping per host (lib<name>.so / lib<name>.dylib / <name>.dll) via llvm::sys, llvm::sys::DynamicLibrary (never closed), load once per compilation, symbol lookup in command-line order (plain name for extern "C", mangled otherwise), diagnostics (not found + searched dirs, load error, missing symbol), loaded file added to dependency output (-MD); test client -fti-test-hooks

- status: **open**
- layer: T5
- depends on: INF-SKEL
- files: `clang/include/clang/Sema/NativeMacroLibraries.h`, `clang/lib/Sema/NativeMacroLibraries.cpp`, `clang/include/clang/Options/Options.td`, `clang/include/clang/Basic/LangOptions.h`, `clang/lib/Frontend/CompilerInvocation.cpp`, `clang/lib/Driver/ToolChains/Clang.cpp`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/lib/Frontend/DependencyFile.cpp`, `clang/include/clang/Frontend/Utils.h`, `clang/test/TokenInjection/native/load*`
- done when: lit tests build a shared library with %clang, load it by path and by name through -fnative-macro-path=, call a text-interface function (native_result fn(const char*)) through the test client, check the not-found / load-failure / missing-symbol diagnostics and the -MD output; no dlopen or '.so' literal outside the host mapping; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit

#### NAT-REQ — 'module requires a native library': recorded in the module file / PCH (new record), loaded when a module is imported (search -fnative-macro-path= then the module file's directory), turns -fnative-call on, diagnostics 'module 'm' requires the native macro library ...' with searched dirs; requirement entered through the test client until require_native_library exists

- status: **open**
- layer: T5/T6
- depends on: NAT-LOAD
- files: `clang/include/clang/Serialization/ASTBitCodes.h`, `clang/lib/Serialization/ASTWriter.cpp`, `clang/lib/Serialization/ASTReader.cpp`, `clang/include/clang/Serialization/ASTReader.h`, `clang/lib/Sema/NativeMacroLibraries.cpp`, `clang/test/TokenInjection/native/module*`
- done when: split-file lit tests: module interface requiring a library, importer loads it (direct and indirect import), missing library diagnosed at the import, -MD of the importer lists the library; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit

#### NAT-SESSION — Native session (Sema): handle table (sequences, tokens, reflections as opaque handles), strings owned for the call, last_error, the tin_api instance with the token-level and building functions over TokenSequence; reflection functions return failure until R lands; text and structured signatures recognised

- status: **open**
- layer: T5
- depends on: NAT-HDR, NAT-LOAD, INF-SEQ
- files: `clang/lib/Sema/SemaNativeMacro*.cpp`, `clang/include/clang/Sema/SemaNativeMacro.h`, `clang/test/TokenInjection/native/session*`
- done when: test client calls a structured native function on a sequence lexed from a string and prints the result tokens; seq_size/seq_at/token_kind/token_spelling/seq_new/seq_append_text/seq_append_seq/last_error covered; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit

#### NAT-CALL — std::meta::native_call(info fn, token_sequence) builtin (both interfaces), errors thrown as std::meta::exception (hard errors until R10c)

- status: **open**
- layer: T5
- depends on: NAT-SESSION, T1-VALUES, R1

#### NAT-REFL — Reflection functions of tin_api (identifier_of ... members_of, type_of, parent_of, dealias)

- status: **open**
- layer: T5
- depends on: NAT-SESSION, G1, G3

#### NAT-INVOKE — invoke (by name), invoke_info (by reflection), std::meta::invoke<R>(fn, args...), tin_value kinds

- status: **open**
- layer: T5
- depends on: NAT-CALL, G6

#### NAT-WIRE — Wire types: TIN_VALUE_LIST, to_wire/from_wire, checksum of member names and types, @tin::wire decorator (TIN_WIRE macro fallback)

- status: **open**
- layer: T5
- depends on: NAT-INVOKE, T4-DEC

#### NAT-DIAG — Diagnostics at a token from native code (error_at/warning_at/note_at), depend_on_file(path)

- status: **open**
- layer: T5
- depends on: NAT-SESSION, T1-VALUES

#### NAT-CMAKE — CMake support (target_native_macros) and the example project for Clang

- status: **open**
- layer: T5
- depends on: NAT-LOAD, NAT-HDR
- files: `clang/utils/token-injection/cmake/*`, `clang/utils/token-injection/example/*`

### R — C++26 reflection and companions on trunk (recon/clang/c++26-milestone.md)

Items, port sources, tests and acceptance as in c++26-milestone.md §4.1; file ownership §5.1.

#### R1 — R1 representation and ^^ (cherry-pick #232074, #242722; typed ReflectionValue for all kinds; header contract frozen in the first commit)

- status: **claimed**, owner w3, branch `r/r1`
- layer: R
- files: `clang/include/clang/AST/Reflection.h`, `clang/lib/AST/Reflection.cpp`, `clang/include/clang/AST/APValue.h`, `clang/lib/AST/APValue.cpp`, `clang/lib/AST/ByteCode/Reflect.h`, `clang/lib/Parse/ParseReflect.cpp`, `clang/include/clang/AST/PropertiesBase.td`, `clang/lib/AST/ItaniumMangle.cpp`, `clang/include/clang/Sema/SemaReflection.h`, `clang/lib/Sema/SemaReflect.cpp`, `clang/test/Reflection/core/*`
- done when: c++26-milestone.md R1 acceptance
  - 2026-12-02 15:05 w3: claimed

#### R0 — R0 builtin infrastructure: dispatch in both evaluators, evaluator-independent core, MetaSema on SemaProxy, per-group files, <meta> skeleton (cherry-pick #237637)

- status: **claimed**, owner w4, branch `r/r0`
- layer: R
- files: `clang/lib/AST/Meta/*`, `clang/lib/AST/ByteCode/InterpBuiltinMeta.cpp`, `clang/lib/AST/ByteCode/InterpBuiltin.cpp`, `clang/include/clang/AST/MetaSema.h`, `clang/lib/Sema/SemaMeta*.cpp`, `clang/include/clang/Basic/BuiltinsMeta*.td`, `clang/lib/Headers/cxx/*`, `clang/include/clang/Basic/DiagnosticMetaKinds.td`, `clang/test/Reflection/builtins/*`
- done when: c++26-milestone.md R0 acceptance
  - 2026-12-02 15:05 w4: claimed

#### R6 — R6 consteval blocks (rebase #188665)

- status: **open**
- layer: R
- files: `clang/include/clang/AST/DeclCXX.h`, `clang/lib/AST/DeclCXX.cpp`, `clang/include/clang/Basic/DeclNodes.td`, `clang/lib/Parse/ParseDecl*.cpp`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/test/Reflection/consteval-blocks/*`
- done when: c++26-milestone.md R6 acceptance

#### R9 — R9 iterating expansion statements (rebase #208877)

- status: **open**
- layer: R
- depends on: R6
- files: `clang/lib/Sema/SemaExpand.cpp`, `clang/lib/Parse/ParseStmt.cpp`, `clang/test/Reflection/expansion/*`

#### R10A — R10 stage A: throw in constant evaluation + 'uncaught exception: what()' diagnostic, both evaluators

- status: **open**
- layer: R
- files: `clang/lib/AST/ExprConstant.cpp`, `clang/lib/AST/ByteCode/*`, `clang/test/SemaCXX/constexpr-exceptions*`
- done when: spikes/constexpr-exceptions.md stage A

#### R10B — R10 stage B: catch in the classic evaluator (unwinding with destructors)

- status: **open**
- layer: R
- depends on: R10A
- files: `clang/lib/AST/ExprConstant.cpp`, `clang/test/SemaCXX/constexpr-exceptions*`

#### R10C — R10 stage C: bytecode catch (adopt upstream PR #189410)

- status: **open**
- layer: R
- depends on: R10A
- files: `clang/lib/AST/ByteCode/*`, `clang/test/AST/ByteCode/constexpr-exceptions*`

#### R10D — R10 stage D: P3378 constexpr exception types (libc++), P3560 std::meta::exception from metafunctions

- status: **open**
- layer: R
- depends on: R10B, R0

#### R2A — R2a splice core and expression splices

- status: **open**
- layer: R
- depends on: R1

#### R2B — R2b type, namespace, template and scope splices

- status: **open**
- layer: R
- depends on: R2A

#### G1 — G1 names and source locations

- status: **open**
- layer: R
- depends on: R0, R1

#### G2 — G2 predicates

- status: **open**
- layer: R
- depends on: R0, R1

#### G3 — G3 members, scopes, templates

- status: **open**
- layer: R
- depends on: R0, R1

#### G4 — G4 access contexts

- status: **open**
- layer: R
- depends on: G2, G3

#### G5 — G5 types, traits, layout

- status: **open**
- layer: R
- depends on: G6

#### G6 — G6 substitute, extract, reflect_constant

- status: **open**
- layer: R
- depends on: R0, R1

#### R5 — R5 define_aggregate, define_static_*, reflect_constant_array/string

- status: **open**
- layer: R
- depends on: G6, R6

#### R7 — R7 annotations (rebase #166287) + annotations_of(_with_type)

- status: **open**
- layer: R
- depends on: R1, G3, G6

#### R8 — R8 parameters (P3096)

- status: **open**
- layer: R
- depends on: G3

#### R11 — R11 P4101 consteval-only values

- status: **open**
- layer: R
- depends on: R1

#### R12 — R12 __builtin_constexpr_diag (constexpr_print_str family)

- status: **open**
- layer: R
- depends on: R0

#### R4 — R4 <meta> consolidation and the fork's libc++ tests

- status: **open**
- layer: R
- depends on: G1, G2, G3, G4, G5, G6, R5, R2B

#### R13 — R13 modules/PCH sweep for reflection

- status: **open**
- layer: R
- depends on: R4, R6, R7, R9, R11

#### R-I1 — C++26 integration and acceptance (library tests, GCC reflect tests out of tree, both evaluators)

- status: **open**
- layer: R
- depends on: R13, R10D

### T — Token injection features (T1-T4, T6, T7) on T0 + R

#### T1-VALUES — T1 token_sequence values: ReflectionKind::TokenSequence, ^^{ } literals (CXXTokenSequenceExpr), interpolation \(e) $name ${e}, token/token_kind, +=, tokenize/id (TokenInjectionSema services)

- status: **open**
- layer: T1
- depends on: INF-SEQ, INF-EFFECTS, R1, R0

#### T1-INJECT — T1 queue_injection and the drain after consteval blocks (class, block, namespace scope; define_outside), immediate_injection, injection notes

- status: **open**
- layer: T1
- depends on: T1-VALUES, INF-PARSER, INF-LOC, R6

#### T1-MODDECL — Reject module and import declarations in injected tokens (续八/续九)

- status: **open**
- layer: T1
- depends on: T1-INJECT

#### T2-CALL — T2 raw-token macro calls name!(...): recognition at statement/declaration/member/expression starts, expansion as an annotation token (parse cache), tentative-parse rule

- status: **open**
- layer: T2
- depends on: T1-INJECT

#### T2-RECV — T2 receiver form expr.name!(...), -fmacro-lookup=

- status: **open**
- layer: T2
- depends on: T2-CALL

#### T2-OPER — T2 expression and operator macros, macro rounds, namespace macros, packs, mangling

- status: **open**
- layer: T2
- depends on: T2-RECV

#### T3-INST — T3 injection at template instantiation (S2 design A), new placeholder Stmt kind

- status: **open**
- layer: T3
- depends on: T1-INJECT

#### T3-DEPMAC — T3 dependent macro calls and rest-of-block deferral

- status: **open**
- layer: T3
- depends on: T3-INST, T2-CALL

#### T4-DEC — T4 decorators: @ lexing (not ObjC), @name/@(expr)/@m{...}, runs on classes/functions/variables, decorator_result, order, multi-declarator error

- status: **open**
- layer: T4
- depends on: T1-INJECT

#### T4-ADD — T4 class-level additive work: add_members, add_base (INF-MUT), annotate, work queue (on_class_completing, on_derived), on_finalize (non-layout additions after completion)

- status: **open**
- layer: T4
- depends on: T4-DEC, INF-MUT, R7

#### T4-SELF — T4 self-edits by an entity's own decorators during its own declaration: remove, set_body, set_initializer (incl. static data members, specializations, default arguments), is_open

- status: **open**
- layer: T4
- depends on: T4-DEC, INF-MUT

#### T4-REPLACE — T4 replace(tokens): discard the declaration and parse tokens in its place; remaining decorators and queued hooks move to the new entity of the same name (续二十)

- status: **open**
- layer: T4
- depends on: T4-SELF

#### T4-QUERY — T4 queries has_definition (all entity kinds), is_inline (续十四)

- status: **open**
- layer: T4
- depends on: R0, R1

#### T4-SPEC — T4 per-specialization decorators (MarkFunctionReferenced / class instantiation)

- status: **open**
- layer: T4
- depends on: T4-DEC, T3-INST

#### T4-RUNTIME — T4 at_runtime

- status: **open**
- layer: T4
- depends on: T4-DEC

#### T4-DUMP — Expansion log / final class definition / compile-time printing of token sequences (续十)

- status: **open**
- layer: T4
- depends on: T1-INJECT

#### T6-SEQ — T6 token sequences and injected-token annotation tokens in PCH/modules

- status: **open**
- layer: T6
- depends on: T1-VALUES, R13

#### T6-DEC — T6 decorators, hooks and mutated classes across modules

- status: **open**
- layer: T6
- depends on: T4-ADD, T6-SEQ

#### T7-REC — T7 token reflections: recording with Preprocessor::setTokenWatcher, body_tokens_of and friends

- status: **open**
- layer: T7
- depends on: T1-VALUES

#### T7-X5 — X5 constructor/destructor splices (-fsplice-ctor-dtor)

- status: **open**
- layer: T7
- depends on: R2A

#### T7-M10 — M10 declaration cloning

- status: **open**
- layer: T7
- depends on: T1-VALUES, R2B

### TST — Tests and validation

#### TST-ENABLE-TI — Enable converted gcc/token-injection tests feature by feature (XFAIL the rest)

- status: **open**
- depends on: T1-INJECT

#### TST-ENABLE-DEC — Enable converted gcc/decorators tests

- status: **open**
- depends on: T4-DEC

#### TST-MILESTONE — Milestone runs: check-clang (flags off: zero diff), libc++ with -freflection, converted tests; failures become tickets

- status: **open**
- depends on: INF-INTEG

#### TST-STAGE2 — Stage-2 clang built by our clang with all options; an external project

- status: **open**
- depends on: R-I1, T4-ADD

### WIN — Windows host (later; design now)

#### WIN-DESIGN — Windows-host section in architecture.md: DLL loading and naming, export of callbacks (C table, no interposition), build configuration (no BUILD_SHARED_LIBS with MSVC), paths, temp files, process spawning

- status: **claimed**, owner coordinator

#### WIN-BUILD — Windows build configuration (clang-cl/lld-link static, or llvm-mingw cross) and CI recipe

- status: **open**
- depends on: WIN-DESIGN

#### WIN-NATIVE — Native libraries on Windows: LoadLibraryEx search semantics, <name>.dll, TIN_EXPORT, tests

- status: **open**
- depends on: WIN-BUILD, NAT-LOAD

### DOC — Documentation

#### DOC-TI — clang/docs/TokenInjection.rst per feature, ReleaseNotes-style summary

- status: **open**
- depends on: T1-INJECT

