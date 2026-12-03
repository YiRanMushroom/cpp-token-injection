# Clang port: ticket tree

Mirror of `/opt/clang-ti/tickets/tree.json` (source of truth; edit only with `/opt/clang-ti/tickets/tk`). Exported 2026-12-02 19:33.

Tickets: blocked 2, claimed 7, done 25, dropped 2, open 64, review 9.

## Workers

| Name | Agent | Tree | Ticket |
|---|---|---|---|
| w1 | ac278509b7e1e82b2 | `/opt/clang-ti/wt-w1` | FIX-T002-NAT |
| w2 | aa95aee662ff6c6aa | `/opt/clang-ti/wt-w2` | INF-LOC |
| w3 | ac08857b9ca2c231e | `/opt/clang-ti/wt-w3` | FIX-T002-BC |
| w4 | abc7a1ea38784318d | `/opt/clang-ti/wt-w4` | T0-NODES |
| coordinator | main | `` |  |

## Tree

- P0  [epic] Phase 0: setup, measurements, spikes (coordinator)
  - P0-SETUP  [done @coordinator] Trees, base commit, dev configuration, ccache, p2996 reference
  - P0-MEASURE  [claimed @coordinator] Measure incremental rebuilds (Parse/Sema .cpp, Sema.h), link, check-clang, targeted lit
  - P0-S2  [done @spike-s2] Spike S2: Sema->Parser callback at instantiation
  - P0-EFF  [done @spike-effects] Spike: evaluator effects through SemaProxy with a journal; S8 re-evaluation counts
  - P0-S6  [done @spike-s6] Spike S6: source-location budget and expansion wording
  - P0-MUT  [done @spike-mut] Spike: recomputeDefinitionData() for add_base / self-removal, test patch built and run
  - P0-S4T  [done @coordinator] Spike S4 on trunk clang (both evaluators)
  - P0-ARCH  [done @coordinator] recon/clang/architecture.md (incl. 2026-12-02 decisions 续十二-续二十, Windows host)
  - PRIOR-ART  [done] Prior-art survey: upstream PRs/RFCs per R/G item and per T0 interface; Clang forks with token injection (clang-p2996 branches and forks, lock3/Sutton metaprogramming, others); license, what works, what to port -> recon/clang/prior-art.md
- INF  [epic] Infrastructure: T0 hook layer, tooling, tests
  - INF-OPTS  [done @coordinator] Options, diagnostic component, test directory (ti/t0-base)
  - INF-DG2LIT  [done @coordinator] dg2lit.py and the 466 converted GCC tests (ti/tests-gcc)
  - INF-TK  [done @coordinator] Ticket tree tooling (tk) and worker workflow
  - INF-SKEL  [done @w2] T0 skeleton: SemaTokenInjection (SemaBase part, S.TokenInjection()), TokenInjectionParser (friend of Parser, no-op hook entry points), BuiltinsTokenInjection.td wired like BuiltinsMeta.td (language TOKEN_INJECTION_LANG), test-only builtins __builtin_ti_test_* behind -fti-test-hooks, CMake entries
  - INF-SEQ  [done @w1] TokenSequence value (AST): persistent rope of clang::Token, flatten-on-demand, Profile/isIdentical/print, TokenSequenceContext owned by ASTContext; unit tests
  - INF-PARSER  [review @w2] TokenInjectionHandler (H7): our virtuals on #208877-shaped sema::TokenInjectionHandler (statements, member decls, namespace decls, expression), shared InjectedParseScope RAII with the S2 save/restore list, Preprocessor caching RAII, instantiation notes after parser errors; test client via -fti-test-hooks
  - INF-EFFECTS  [review @w2] TokenInjectionSema on SemaProxy (H4) and the effect journal per outermost evaluation; effects refused without a proxy / in speculative modes; test builtins on the bytecode interpreter (the default)
  - INF-LOC  [claimed @w2] Injection expansion locations: kind byte in SrcMgr::ExpansionInfo, our wording in DiagnosticRenderer, serialized in SM_SLOC_EXPANSION_ENTRY; Preprocessor helper to enter tokens with per-run expansion entries
  - INF-MUT  [open] READY CXXRecordDecl::recomputeDefinitionData() (AST) for add_base and self-removal while the class is being defined; Sema cache invalidation helper; test driver #pragma clang __debug class_add_base/class_remove
  - INF-INTEG  [open] READY Integration script: rebuild branch token-injection from the series in dependency order; milestone test script (check-clang + TokenInjection + converted tests) running in the background
  - T0-NODES  [claimed @w4] T0 node kinds in one commit: InjectedTokensStmt (S2 4.3) and CXXTokenSequenceExpr skeleton; RecursiveASTVisitor, TreeTransform, StmtPrinter/TextNodeDumper/StmtProfile, serialization stubs
  - INF-DEPHOOK  [done @w1] PPCallbacks hook for files a compilation depends on that are not source files (a native macro library, a file read by depend_on_file): PPCallbacks::ExternalFileDependency, handled by DependencyCollector (-M/-MD/-MMD, also clang-scan-deps make output)
  - INF-OPTS-FIX  [dropped] options/errors.cpp fails: -fmetaclass with -std=c++23 reports -fmetaclass (A->getAsString prints the alias as typed), test expects -fdecorators
  - INF-PCH  [open] READY Measure precompiled headers for the hot libraries (clangSema, clangParse, clangAST): trunk CMake has PCH support (AddLLVM PRECOMPILE_HEADERS); dev trees now set CMAKE_DISABLE_PRECOMPILE_HEADERS=ON for cross-tree ccache hits. Measure touched Sema .cpp, Parse .cpp, and a header of ours included by ~20 files, with and without PCH (ccache sloppiness pch_defines,time_macros, -fno-pch-timestamp, per-tree PCH outside ccache), shared libs + split DWARF still work; adopt only if the gain is clear
  - INF-HDRBATCH-1  [done @w2] Header batch 1 (one series, merged first): reserved generic test builtins (__builtin_ti_test_generic0..7 taking/returning info, int, const char*, TokenSequence handles) and SemaProxy virtuals getTokenInjectionSema() and getConstevalBlock() (non-pure, null), so that later tickets need no clang-wide edits
  - INF-UTEST  [review @w1] Script: build and run a unit test of new pure code against a prebuilt tree (compile the test and the new .cpp with that tree flags, link against its libs, gtest), generalizing w1 INF-SEQ method
  - INF-DIAGCKPT  [claimed @w1] Diagnostics since a checkpoint: open a checkpoint, collect or withdraw the diagnostics emitted after it (undone parses in INF-EFFECTS journal frames, failed native calls whose error_at diagnostics become the failure message in NAT-DIAG)
  - INF-EFFECTS-UNDO2  [open] waits:INF-EFFECTS,INF-DIAGCKPT Journal undo gaps: unlink friend declarations; do not late-parse bodies of undone member functions (they are parsed at class end as invalid non-members); wire INF-DIAGCKPT into journal frames
- NAT  [epic] Native interface (T5): native macro libraries, the C table, invoke, wire types
  - NAT-HDR  [done @w1] Native interface headers in the Clang tree: token_injection_native.h (C99, versioned append-only tin_api table, TIN_API_VERSION 3, TIN_VALUE_LIST), token_injection_native.hpp (C++17 layer), token_injection_wire.hpp; export macro for Windows DLLs (TIN_EXPORT); installed as resource headers
  - NAT-LOAD  [review @w1] Native library loader: -fnative-macro-path=<dir> (repeatable, implies -fnative-call), name mapping per host (lib<name>.so / lib<name>.dylib / <name>.dll) via llvm::sys, llvm::sys::DynamicLibrary (never closed), load once per compilation, symbol lookup in command-line order (plain name for extern "C", mangled otherwise), diagnostics (not found + searched dirs, load error, missing symbol), loaded file added to dependency output (-MD); test client -fti-test-hooks
  - NAT-REQ  [review @w1] 'module requires a native library': recorded in the module file / PCH (new record), loaded when a module is imported (search -fnative-macro-path= then the module file's directory), turns -fnative-call on, diagnostics 'module 'm' requires the native macro library ...' with searched dirs; requirement entered through the test client until require_native_library exists
  - NAT-SESSION  [review @w1] Native session (Sema): handle table (sequences, tokens, reflections as opaque handles), strings owned for the call, last_error, the tin_api instance with the token-level and building functions over TokenSequence; reflection functions return failure until R lands; text and structured signatures recognised
  - NAT-CALL  [open] waits:NAT-SESSION,T1-VALUES,R1 std::meta::native_call(info fn, token_sequence) builtin (both native interfaces), errors thrown as std::meta::exception (hard errors until R10c)
  - NAT-REFL  [open] waits:NAT-SESSION,G1,G3 Reflection functions of tin_api (identifier_of ... members_of, type_of, parent_of, dealias)
  - NAT-INVOKE  [open] waits:NAT-CALL,G6,G6-NESTED invoke (by name), invoke_info (by reflection), std::meta::invoke<R>(fn, args...), tin_value kinds
  - NAT-WIRE  [open] waits:NAT-INVOKE,T4-DEC Wire types: TIN_VALUE_LIST, to_wire/from_wire, checksum of member names and types, @tin::wire decorator (TIN_WIRE macro fallback)
  - NAT-DIAG  [open] waits:NAT-SESSION,INF-DIAGCKPT Diagnostics at a token from native code (error_at/warning_at/note_at), depend_on_file(path)
  - NAT-CMAKE  [open] waits:NAT-LOAD CMake support: target_native_macros (the example project is NAT-EXAMPLE)
  - NAT-EXAMPLE  [open] waits:NAT-CMAKE,NAT-CALL Example project for Clang (clang/utils/token-injection/example): text and structured native macros through std::meta::native_call, CTest
  - NAT-DLOPEN  [done @w1] LLVM Support: open flags for DynamicLibrary (Unix RTLD_NOW|RTLD_LOCAL, optional DEEPBIND; Windows LoadLibraryExW with LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|DEFAULT_DIRS) so a broken macro library fails at load time and its symbols stay local
  - NAT-IMPORTFLAG  [open] waits:NAT-REQ Importer of a module that requires a native library needs no flag (GCC: loading for a module turns -fnative-call on): NativeCall is a NotCompatible LangOpt, so an importer without -fnative-call is rejected before NATIVE_MACRO_LIBRARIES is read; make NativeCall benign (LangOptions.def: header batch) and gate native calls on NativeCall || libraries loaded
- R  [epic] C++26 reflection and companions on trunk (recon/clang/c++26-milestone.md)
  - R1  [epic] R1 representation and ^^ (cherry-pick #232074, #242722; typed ReflectionValue for all kinds; header contract frozen in the first commit)
    - R1-CONTRACT  [done @w3] R1 frozen header contract: all ReflectionKinds (+TokenSequence ext), typed ReflectionValue, uniqued Value/Object/Base/DataMemberSpec nodes, APValue + interp::Reflect storage, Profile/==/print in Reflection.cpp, H3 helpers; users converted, types stored as QualType
    - R1-PARSE  [done @w3] R1 ^^ on every operand: ::, namespaces/aliases, templates, concepts, variables, functions, enumerators, fields, structured bindings, parameters; CXXReflectExpr operand kinds; SemaReflection (SemaBase part); dependent ^^ (TreeTransform); evaluation in both evaluators
    - R1-TEMPLARG  [done @w3] R1 info as template argument for all kinds + Itanium mangling of all kinds (itanium-cxx-abi#208 grammar)
    - R1-SER  [done @w3] R1 serialization: APValue reflection of all kinds (PropertiesBase.td), CXXReflectExpr operands (ASTReader/WriterStmt), ASTImporter
    - R1-TMPLKW  [done] ^^T::template X and ^^ns::template X without template arguments (ParseUnqualifiedId rejects the template keyword without <...> in the reflect operand); dependent template-name reflections through TreeTransform
    - R1-RAV  [open] overlap RecursiveASTVisitor must not traverse the declaration a CXXReflectExpr names (port XRay3D 62add60fc2a)
  - R0  [epic] R0 builtin infrastructure: dispatch on the bytecode interpreter (the default), evaluator-independent core, MetaSema on SemaProxy, per-group files, <meta> skeleton (cherry-pick #237637)
    - R0-CORE  [done @w4] R0 core: Meta diag component, MetaSema on SemaProxy, evaluator-independent dispatch + both adapters, per-group file skeleton, <meta> skeleton, test builtins for each argument shape
    - R0-HELPERS  [done @w4] R0 shared helpers: port fork ExprConstantMeta.cpp:1011-1960 into lib/AST/Meta/MetaCommon.cpp on R1 contract (makeDeclReflection/getDecl)
  - R6  [review @w4] R6 consteval blocks (rebase #188665)
  - R9  [open] waits:R6 R9 iterating expansion statements (rebase #208877)
  - R10A  [review @w3] R10 stage A: adopt upstream #189410 (with prerequisites #246812, #247165) early: throw/catch/unwinding in the bytecode interpreter; cherry-picks with authorship, rebased onto r/integration
  - R10B  [dropped] R10 stage B: catch in the classic evaluator (unwinding with destructors)
  - R10C  [claimed @w3] R10 stage C: our additions on the bytecode interpreter: uncaught-exception diagnostic with what(), metafunction failures thrown from the evaluator-independent core; classic evaluator reports a clear hard error (no exceptions there)
  - R10D  [open] waits:R10C R10 stage D: P3378 constexpr exception types (libc++), P3560 std::meta::exception from metafunctions
  - R2A  [open] waits:R1 R2a splice core and expression splices
  - R2B  [open] waits:R2A R2b type, namespace, template and scope splices
  - G1  [open] waits:R1 G1 names and source locations
  - G2  [open] waits:R1 G2 predicates
  - G3  [open] waits:R1 G3 members, scopes, templates
  - G4  [open] waits:G2,G3 G4 access contexts
  - G5  [open] waits:G6 G5 types, traits, layout
  - G6  [open] waits:R1 G6 substitute, extract, reflect_constant
  - R5  [open] waits:G6,R6 R5 define_aggregate, define_static_*, reflect_constant_array/string
  - R7  [open] waits:R1,G3,G6 R7 annotations (rebase #166287) + annotations_of(_with_type)
  - R8  [open] waits:G3 R8 parameters (P3096)
  - R11  [open] waits:R1 R11 P4101 consteval-only values
  - R12  [open] READY R12 __builtin_constexpr_diag (constexpr_print_str family)
  - R4  [open] waits:G1,G2,G3,G4,G5,G6,R5,R2B R4 <meta> consolidation and the fork's libc++ tests
  - R13  [open] waits:R4,R6,R7,R9,R11 R13 modules/PCH sweep for reflection
  - R-I1  [open] waits:R13,R10D C++26 integration and acceptance (library tests, GCC reflect tests out of tree on the bytecode interpreter (the default))
  - R-DRIVER  [review @w3] Driver forwards -freflection to cc1 (trunk: CC1-only; clang -freflection is accepted and dropped)
  - R-PROXY-AUDIT  [open] READY Audit every mandated constant-evaluation site for a SemaProxy (the upstream consteval-block PR evaluated without one; fixed in R6)
  - G6-NESTED  [open] READY Design: evaluate an expression from inside a running bytecode evaluation (MetaContext::evaluate(Expr)): needed by expression template arguments, invoke/invoke_info, reflect_invoke-like features
- T  [epic] Token injection features (T1-T4, T6, T7) on T0 + R
  - T1-VALUES  [open] waits:INF-EFFECTS,R1,T0-NODES T1 token_sequence values: ReflectionKind::TokenSequence, ^^{ } literals (CXXTokenSequenceExpr), interpolation \(e) $name ${e}, token/token_kind, +=, tokenize/id (TokenInjectionSema services)
  - T1-INJECT  [open] waits:T1-VALUES,INF-PARSER,INF-LOC,R6 T1 queue_injection and the drain after consteval blocks (class, block, namespace scope; define_outside), immediate_injection, injection notes
  - T1-MODDECL  [open] waits:T1-INJECT Reject module and import declarations in injected tokens (续八/续九)
  - T2-CALL  [open] waits:T1-INJECT T2 raw-token macro calls name!(...): recognition at statement/declaration/member/expression starts, expansion as an annotation token (parse cache), tentative-parse rule
  - T2-RECV  [open] waits:T2-CALL T2 receiver form expr.name!(...), -fmacro-lookup=
  - T2-OPER  [open] waits:T2-RECV T2 expression and operator macros, macro rounds, namespace macros, packs, mangling
  - T3-INST  [open] waits:T1-INJECT,T0-NODES T3 injection at template instantiation (S2 design A), new placeholder Stmt kind
  - T3-DEPMAC  [blocked] T3 dependent macro calls and rest-of-block deferral
  - T4-DEC  [open] waits:T1-INJECT T4 decorators: @ lexing (not ObjC), @name/@(expr)/@m{...}, runs on classes/functions/variables, decorator_result, order, multi-declarator error
  - T4-ADD  [open] waits:T4-DEC,INF-MUT,R7 T4 class-level additive work: add_members, add_base (INF-MUT), annotate, work queue (on_class_completing, on_derived), on_finalize (non-layout additions after completion)
  - T4-SELF  [open] waits:T4-DEC,INF-MUT T4 self-edits by an entity's own decorators during its own declaration: remove, set_body, set_initializer (incl. static data members, specializations, default arguments), is_open
  - T4-REPLACE  [open] waits:T4-SELF T4 replace(tokens): discard the declaration and parse tokens in its place; remaining decorators and queued hooks move to the new entity of the same name (续二十)
  - T4-QUERY  [open] waits:R1 T4 queries has_definition (all entity kinds), is_inline (续十四)
  - T4-SPEC  [open] waits:T4-DEC,T3-INST T4 per-specialization decorators (MarkFunctionReferenced / class instantiation)
  - T4-RUNTIME  [open] waits:T4-DEC T4 at_runtime
  - T4-DUMP  [open] waits:T1-INJECT Expansion log / final class definition / compile-time printing of token sequences (续十)
  - T6-SEQ  [open] waits:T1-VALUES,R13 T6 token sequences and injected-token annotation tokens in PCH/modules
  - T6-DEC  [open] waits:T4-ADD,T6-SEQ T6 decorators, hooks and mutated classes across modules
  - T7-REC  [open] waits:T1-VALUES T7 token reflections: recording with Preprocessor::setTokenWatcher, body_tokens_of and friends
  - T7-X5  [open] waits:R2A X5 constructor/destructor splices (-fsplice-ctor-dtor)
  - T7-M10  [open] waits:T1-VALUES,R2B M10 declaration cloning
  - T4-HASH  [blocked] Content hash in the symbol names of added members (milestones-r1 续二十三): Itanium abi_tag carrying a hash of the added declaration tokens; implement the GCC specification and pin its test vectors so Clang and GCC objects merge added members (Itanium only)
- TST  [epic] Tests and validation
  - TST-ENABLE-TI  [open] waits:T1-INJECT Enable converted gcc/token-injection tests feature by feature (XFAIL the rest)
  - TST-ENABLE-DEC  [open] waits:T4-DEC Enable converted gcc/decorators tests
  - TST-MILESTONE  [open] waits:INF-INTEG Milestone runs: check-clang (flags off: zero diff), libc++ with -freflection, converted tests; failures become tickets
  - TST-STAGE2  [open] waits:R-I1,T4-ADD Stage-2 clang built by our clang with all options; an external project
  - TOOL-PRINT  [open] waits:T1-VALUES,T2-CALL Tooling hardening for ^^, splices, ^^{ }, name!(...), decorators: AST printing/dumping, ASTImporter, matchers, libclang, clang-format, clangd (sources: Revzin 2b577e74 3ae1eaa2 47332dcb c12d2dd2; spwn02 cxx29-epic-close; XRay3D 62add60fc2a)
  - TST-ORACLE  [open] READY Oracle script: compile the same source with the GCC fork (/opt/p3294/install-rel*) and our clang, diff mangled symbols and diagnostics; one invocation per test group
  - FIX-T002-SKEL  [open] READY ti-t002: TokenInjection/infra/skeleton.cpp fails: nohooks run reports "cannot take address of consteval function __builtin_meta_test_int outside of an immediate invocation" (line 25) - interplay of INF-SKEL test with R0-CORE meta builtins
  - FIX-T002-R6  [open] READY ti-t002: Reflection/consteval-blocks/consteval-blocks.cpp and SemaCXX/cxx2c-consteval-blocks.cpp fail (-verify mismatches)
  - FIX-T002-NAT  [claimed @w1] ti-t002: TokenInjection/native/load.cpp, load-errors.cpp, session.cpp: clang -cc1 exits 70 with no output (crash?) at the first cc1 RUN line after building the .so
  - FIX-T002-BC  [claimed @w3] ti-t002: AST/ByteCode/cxx20.cpp, cxx23.cpp, invalid.cpp fail; check whether they are the bytecode-default baseline (our default flip) or need R10A (landed after t002); re-run on ti-t003
- WIN  [epic] Windows host (later; design now)
  - WIN-DESIGN  [done @coordinator] Windows-host section in architecture.md: DLL loading and naming, export of callbacks (C table, no interposition), build configuration (no BUILD_SHARED_LIBS with MSVC), paths, temp files, process spawning
  - WIN-BUILD  [open] READY Windows build configuration (clang-cl/lld-link static, or llvm-mingw cross) and CI recipe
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

- status: **done**, owner spike-s2, branch `spike/s2`
- done when: recon/clang/spikes/s2-sema-parser-callback.md final
  - 2026-12-02 15:26 coordinator: status done: final: spikes/s2-sema-parser-callback.md; design A; interface = extra virtuals on #208877 sema::TokenInjectionHandler; new InjectedTokensStmt; preprocessor caching RAII needed; patch spike/s2 016e78256a84

#### P0-EFF — Spike: evaluator effects through SemaProxy with a journal; S8 re-evaluation counts

- status: **done**, owner spike-effects, branch `spike/effects`
- done when: recon/clang/spikes/effects-and-reevaluation.md final
  - 2026-12-02 15:36 coordinator: status done: final: spikes/effects-and-reevaluation.md; journal (not sink); TokenInjectionSema via SemaProxy::getTokenInjectionSema(); refusal criteria; S8 table; patch spike/effects 32002e6e5adb

#### P0-S6 — Spike S6: source-location budget and expansion wording

- status: **done**, owner spike-s6
- done when: recon/clang/spikes/s6-source-locations.md final
  - 2026-12-02 17:06 coordinator: status done: final: spikes/s6-source-locations.md; per-run entries, reuse for re-injected tokens, batched scratch, kind byte in ExpansionInfo, guard at 1.5 GB

#### P0-MUT — Spike: recomputeDefinitionData() for add_base / self-removal, test patch built and run

- status: **done**, owner spike-mut, branch `spike/class-mutation`
- done when: s3 write-up §6-7 with results
  - 2026-12-02 16:42 coordinator: status done: built; 34 cases pass; negative control: 15 fail without recompute, 5 without overriders; 1932 SemaCXX/CXX/SemaTemplate tests no regression; spike/class-mutation 8134ee660a7e; write-up s3 §6-8

#### P0-S4T — Spike S4 on trunk clang (both evaluators)

- status: **done**, owner coordinator
- done when: s4 write-up updated with trunk numbers
  - 2026-12-02 16:13 coordinator: status done: trunk bytecode accepts std variant; 40M vs classic 99M instr/call (assert build); addendum in s4 write-up

#### P0-ARCH — recon/clang/architecture.md (incl. 2026-12-02 decisions 续十二-续二十, Windows host)

- status: **done**, owner coordinator
  - 2026-12-02 17:06 coordinator: status done: architecture.md complete for phase 0

#### PRIOR-ART — Prior-art survey: upstream PRs/RFCs per R/G item and per T0 interface; Clang forks with token injection (clang-p2996 branches and forks, lock3/Sutton metaprogramming, others); license, what works, what to port -> recon/clang/prior-art.md

- status: **done**
- layer: docs
- done when: recon/clang/prior-art.md; affected tickets updated
  - 2026-12-02 17:05 coordinator: added
  - 2026-12-02 17:32 coordinator: status done: recon/clang/prior-art.md; port notes applied to tickets

### INF — Infrastructure: T0 hook layer, tooling, tests

#### INF-OPTS — Options, diagnostic component, test directory (ti/t0-base)

- status: **done**, owner coordinator, branch `ti/t0-base`
- done when: clang/test/TokenInjection/options pass; build of ti/t0-base succeeds
  - 2026-12-02 15:03 coordinator: status done: merged into token-injection (ff to ti/tests-gcc 8ede502); full build verification still running
  - 2026-12-02 15:14 coordinator: verified: wt-infra build OK, options tests 3/3 pass, 466 converted tests unsupported as intended; quoting fix 1 commit (ti/inf-opts-fix) merged into token-injection
  - 2026-12-02 17:05 coordinator: user 2026-12-02: keep both; -fdecorators official, -fmetaclass alias

#### INF-DG2LIT — dg2lit.py and the 466 converted GCC tests (ti/tests-gcc)

- status: **done**, owner coordinator, branch `ti/tests-gcc`
- depends on: INF-OPTS
  - 2026-12-02 15:03 coordinator: status done: merged into token-injection

#### INF-TK — Ticket tree tooling (tk) and worker workflow

- status: **done**, owner coordinator

#### INF-SKEL — T0 skeleton: SemaTokenInjection (SemaBase part, S.TokenInjection()), TokenInjectionParser (friend of Parser, no-op hook entry points), BuiltinsTokenInjection.td wired like BuiltinsMeta.td (language TOKEN_INJECTION_LANG), test-only builtins __builtin_ti_test_* behind -fti-test-hooks, CMake entries

- status: **done**, owner w2, branch `ti/inf-skel`
- layer: T0
- depends on: INF-OPTS
- files: `clang/include/clang/Sema/Sema.h`, `clang/lib/Sema/Sema.cpp`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/Sema/SemaTokenInjection*.cpp`, `clang/include/clang/Parse/Parser.h`, `clang/lib/Parse/Parser.cpp`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/lib/Parse/ParseTokenInjection*.cpp`, `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/include/clang/Basic/Builtins.td`, `clang/include/clang/Basic/Builtins.h`, `clang/lib/Sema/CMakeLists.txt`, `clang/lib/Parse/CMakeLists.txt`, `clang/test/TokenInjection/infra/skeleton*`, `clang/lib/Basic/Builtins.cpp`, `clang/lib/Sema/SemaChecking.cpp`
- done when: Sema.h gains only the forward declaration, accessor and unique_ptr (pattern of SemaHLSL); Parser.h only the friend declaration and a unique_ptr; a test-only builtin is declared and rejected without -fti-test-hooks; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit on clang/test/TokenInjection/{options,infra}
  - 2026-12-02 15:04 w2: claimed
  - 2026-12-02 15:14 w2: Decisions: LanguageID widened uint16_t->uint32_t (all 16 bits were used; Builtin::Info grows 20->24 bytes); TOKEN_INJECTION_LANG=0x10000 (gated by LangOpts.TokenInjection), TI_TEST_HOOKS_LANG=0x20000 (gated by TokenInjectionTestHooks); Builtin::Context::isTokenInjectionBuiltin(ID). Real builtins spelled __builtin_ti_<name>, consteval (class TokenInjectionBuiltin); test builtins __builtin_ti_test_<name>, NoThrow+Constexpr like the effects spike: count(int), add_member(...), member_count(...) (declared only; evaluation is INF-EFFECTS). Parser member: std::unique_ptr<TokenInjectionParser> TokenInjection, created only when LangOpts.TokenInjection. H6 hooks declared as no-op stubs with provisional signatures (onStatementStart, onDeclarationStart, onMemberDeclarationStart, onPrimaryExpression, onPostfixSuffix, onAfterConstevalBlock, onMemberSpecificationEnd, onFunctionBodyStart, onInitializerStart, onDecoratorStart, onDeferrableClassEnd); features adjust signatures when they add the call. Sema: S.TokenInjection(), always constructed (like HLSL).
  - 2026-12-02 16:23 w2: Added a Sema hook (SemaChecking.cpp, file added to ticket): Sema::CheckBuiltinFunctionCall forwards isTokenInjectionBuiltin(ID) calls to SemaTokenInjection::CheckBuiltinFunctionCall(ID, CallExpr*), default returns the call unchanged. w1 (NAT-LOAD) will add its test builtin __builtin_ti_test_native_call_text and a case there.
  - 2026-12-02 16:23 w2: status review: commits d6eac1f5323e..5edc78ac8ca4 on ti/inf-skel (3 commits: builtins+lang bits, SemaTokenInjection, TokenInjectionParser); built ninja clang FileCheck not count split-file llvm-config; llvm-lit TokenInjection/{options,infra}: infra/skeleton.cpp pass, options/driver.cpp + feature-macros.cpp pass, options/errors.cpp FAILS pre-existing (not touched by this series; ticket INF-OPTS-FIX)
  - 2026-12-02 16:24 coordinator: status done: merged into token-injection; integration build + TokenInjection lit started

#### INF-SEQ — TokenSequence value (AST): persistent rope of clang::Token, flatten-on-demand, Profile/isIdentical/print, TokenSequenceContext owned by ASTContext; unit tests

- status: **done**, owner w1, branch `ti/inf-seq`
- layer: T0/T1
- depends on: INF-OPTS
- files: `clang/include/clang/AST/TokenSequence.h`, `clang/lib/AST/TokenSequence.cpp`, `clang/lib/AST/CMakeLists.txt`, `clang/unittests/AST/TokenSequenceTest.cpp`, `clang/unittests/AST/CMakeLists.txt`
- done when: architecture.md §6; unit tests for append O(1), flatten, equality, printing pass (ninja ASTTests or AllClangUnitTests)
  - 2026-12-02 16:09 w1: claimed
  - 2026-12-02 16:14 w1: w1: decision: no TokenSequenceContext member in ASTContext. Nodes and flat arrays are allocated with new (ASTContext) (its bump allocator): same lifetime and ownership as architecture 6.1 wants, but ASTContext.h stays untouched (no header-wide rebuild, no overlap with R1-CONTRACT). A context class can be added later if T1 needs interning or the S7 memory statistics. API: TokenSequence::createEmpty/create(Ctx, ArrayRef<Token>)/concat(Ctx, L, R) (O(1), returns an operand if the other is empty), size, tokens() (iterative flatten, cached; copies flat children), isFlat, isIdentical/Profile (kind + spelling, annotation value by pointer; locations and whitespace ignored as in GCC token_seqs_equal_p; digraphs equal their primary spelling since Token has no spelling without a SourceManager), print (GCC-style spaces: source LeadingSpace, plus where tokens would merge), static spelling(Token).
  - 2026-12-02 17:32 coordinator: DESIGN OPTION from brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): Reflection.cpp:76-118 AppendTokenSequenceData, Reflection.h:164-226 — append-in-place buffer with prefix views: amortized-linear +=, contiguous ArrayRef<Token> (no flatten), free copies. Owner of INF-SEQ decides rope vs buffer before review; record why.
  - 2026-12-02 18:04 w1: w1: representation changed rope -> append-in-place buffer with prefix views (after the coordinator pointed to brevzin/llvm-project). Why: tokens() is contiguous and O(1) with no flatten cache (the parser enters tokens with EnterTokenStream, token iteration/indexing in metaprograms reads intermediate sequences, and the rope made each such read of a fresh sequence O(n), quadratic in read-while-building loops); += loops stay amortized linear; persistence kept (earlier views never change). Cost: prepending in a loop is quadratic (rope was linear) - accepted, append is the common pattern in metalib/cppsyn generators. Design adapted from brevzin (attribution comment in TokenSequence.cpp; per-buffer used/capacity record instead of his global DenseMap; one node per sequence so the reflection value stays one pointer). Commit 149989229439 on ti/inf-seq. Syntax-checked TokenSequence.cpp and TokenSequenceTest.cpp with the tree compile flags; unit test NOT yet run: the machine (load 110-150) builds clangAST at ~1 file/min after the PCH switch. Detached script /opt/clang-ti/scratch/w1/inf-seq-test.sh builds only the test object + needed libs, links a small gtest binary by hand (not all of AllClangUnitTests) and writes /opt/clang-ti/scratch/w1/inf-seq-test.result. Dominating step: clangAST rebuild without ccache hits (no other tree has no-PCH objects yet).
  - 2026-12-02 18:15 w1: status review: commit 149989229439 on ti/inf-seq. TokenSequenceTest: 5/5 pass (CreateAndConcat, AppendInALoop, Persistence, Equality, Print). How: TokenSequence.cpp + TokenSequenceTest.cpp compiled against the upstream-base headers + build (/opt/clang-ti/build, 300a2bcecfda; the INF-SEQ files depend on no token-injection header) and linked with its shared libs (script /opt/clang-ti/scratch/w1/seqtest/run.sh), because the no-PCH clangAST rebuild in wt-w1 ran at ~1 file per 10 min under load 135. Not run: ninja AllClangUnitTests in a token-injection tree; libclangAST with TokenSequence.cpp not built in-tree (CMakeLists one-liners only).
  - 2026-12-02 18:16 coordinator: status done: merged into token-injection; unit test 5/5 by w1 (against upstream-base build); in-tree AllClangUnitTests at milestone

#### INF-PARSER — TokenInjectionHandler (H7): our virtuals on #208877-shaped sema::TokenInjectionHandler (statements, member decls, namespace decls, expression), shared InjectedParseScope RAII with the S2 save/restore list, Preprocessor caching RAII, instantiation notes after parser errors; test client via -fti-test-hooks

- status: **review**, owner w2, branch `ti/inf-parser`
- layer: T0
- depends on: INF-SKEL, P0-S2
- files: `clang/include/clang/Sema/ExternalTokenParser.h`, `clang/lib/Parse/ParseTokenInjection*.cpp`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/test/TokenInjection/infra/parser*`, `clang/include/clang/Sema/TokenInjectionHandler.h`, `clang/include/clang/Lex/Preprocessor.h`, `clang/lib/Lex/PPCaching.cpp`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/Sema/SemaTokenInjection*.cpp`, `clang/lib/Sema/CMakeLists.txt`, `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/include/clang/Sema/Sema.h`
- done when: architecture.md §5; the S2 cases (a)-(l) that do not need instantiation-time injection pass as lit tests through the test client; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit
  - 2026-12-02 18:43 w2: released: w2 run ends (context length); code committed on ti/inf-parser, only build+lit verification left, see the previous note
  - 2026-12-02 18:43 coordinator: coordinator on w2 open points: (1) namespace form: hand every injected declaration to the ASTConsumer individually (HandleTopLevelDecl / HandleInterestingDecl on the new decl, as Sema does for implicit members), not only TU-level ones, so additions to an already-emitted namespace are emitted; (2) injection into an enclosing class of the class being parsed: keep the diagnostic for now; the semantics come with T1-INJECT (check the GCC tests under clang/test/TokenInjection/gcc for what is expected).
  - 2026-12-02 18:48 w2: claimed (forced: series already committed; overlaps are small additive appends (SemaTokenInjection, our .td files agreed with w1; Sema.h +1 line on a different base branch than R6))
  - 2026-12-02 19:07 w2: w2 (new run): series moved onto branch w2 (on ti/main after HDRBATCH-1, which took the .td parts): c047219c5927..9447d2cd9c64. Added: namespace consumer hand-off (coordinator point 1): injected declaration groups go to ASTConsumer::HandleTopLevelDecl unless a namespace/linkage-spec/export block that is NS or lexically contains it is still being parsed (scopes of the real parse and of every outer injected parse, excluding scopes rebuilt for a site; TokenInjectionParser::isBeingParsed), test infra/parser-consumer.cpp (-emit-llvm). Tests now one RUN line with -fexperimental-new-constant-interpreter. Syntax-checked against the verifier flags with a regenerated .td overlay (verifier build is stale: /opt/clang-ti/scratch/w2/ovcheck.py --gen): ParseTokenInjection, SemaTokenInjection{,Handler,Test}, Sema.cpp, PPCaching, Parser.cpp ok. Never built or lit-run (per-worker builds retired); lands at the next wrap-up.
  - 2026-12-02 19:23 w2: status review: landed ae0076fdf5cc (Land w2: INF-PARSER, INF-EFFECTS); commits c047219c5927..9447d2cd9c64; syntax-checked (verifier flags + regenerated Basic .inc overlay); not built, not lit-run, not yet verified
  - 2026-12-02 19:24 coordinator: status review: landed ae0076fdf5cc with INF-EFFECTS

#### INF-EFFECTS — TokenInjectionSema on SemaProxy (H4) and the effect journal per outermost evaluation; effects refused without a proxy / in speculative modes; test builtins on the bytecode interpreter (the default)

- status: **review**, owner w2, branch `w2`
- layer: T0
- depends on: INF-SKEL, P0-EFF
- files: `clang/include/clang/AST/SemaProxy.h`, `clang/include/clang/AST/TokenInjectionSema.h`, `clang/include/clang/Sema/SemaProxy.h`, `clang/lib/Sema/SemaProxy.cpp`, `clang/lib/Sema/SemaTokenInjectionEffects.cpp`, `clang/lib/AST/ExprConstant.cpp`, `clang/lib/AST/ByteCode/Interp*.cpp`, `clang/test/TokenInjection/infra/effects*`, `clang/include/clang/AST/DeclCXX.h`, `clang/lib/AST/DeclCXX.cpp`, `clang/include/clang/Sema/CXXFieldCollector.h`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/Sema/SemaConcept.cpp`, `clang/lib/Sema/SemaDecl.cpp`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/lib/Sema/SemaExpr.cpp`, `clang/lib/Sema/SemaOverload.cpp`, `clang/include/clang/Sema/EffectJournal.h`, `clang/lib/Sema/SemaTokenInjection.cpp`, `clang/lib/Sema/SemaTokenInjectionTest.cpp`, `clang/lib/Sema/CMakeLists.txt`
- done when: architecture.md §4; visible-immediately, rollback on failure (incl. SFINAE), no double application, nested invocations: lit tests on the bytecode interpreter (the default); built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit
  - 2026-12-02 19:02 coordinator: INF-DIAGCKPT is an optional later hook for journal frames, not a prerequisite (w2)
  - 2026-12-02 19:08 w2: claimed (forced: additive SemaProxy/EvalProxy edits on top of own HDRBATCH-1/INF-PARSER; one-line commitEffects() at the 9 EvalProxy sites (SemaDeclCXX.cpp shared with R6, separate functions); DeclCXX.h snapshot is clang-wide: land at the start of a cycle)
  - 2026-12-02 19:20 w2: w2: committed on branch w2 (on top of INF-PARSER) 48ac72575759..277e45f7ae1c, not landed: (1) DeclCXX.h CXXRecordDecl::{save,restore}DefinitionData + DefinitionDataSnapshot (name chosen not to collide with INF-MUT recomputeDefinitionData), CXXFieldCollector::RemoveFromCurrent -- clang-wide, land at the start of a cycle; (2) clang/AST/TokenInjectionSema.h (abstract: testCount, testAddMembers), clang/Sema/EffectJournal.h + SemaTokenInjectionEffects.cpp (sema::EffectJournal: frames, polymorphic JournalEntry, AddedMembers undo), owned by SemaTokenInjection (getEffectJournal); EvalProxy opens a frame in its ctor when LangOpts.TokenInjection, closes in dtor: commit iff the site called commitEffects(), else undo; getTokenInjectionSema() returns the journal; (3) commitEffects() at all 9 EvalProxy sites (R6 consteval-block site must add  when both are in); (4) bytecode only: InterpBuiltin.cpp handles __builtin_ti_test_{count,add_member,member_count}; refusal (no proxy / potential-constant / UB check / SpeculationDepth) without a note. No ExprConstant.cpp change (no classic adapter). Tests infra/effects.cpp, infra/effects-reevaluation.cpp (one RUN, new interpreter). Syntax-checked (verifier flags + regenerated Basic .inc overlay): InterpBuiltin, DeclCXX, SemaProxy, SemaTokenInjection{,Effects,Test}, SemaDecl, SemaDeclCXX, SemaExpr, SemaOverload ok; SemaConcept fails only on the stale verifier DeclNodes.inc (ConstevalBlockDecl), unrelated. Never built or run: expect -verify adjustments (note counts) at the first verified tag. Known limits: undo does not unlink friend declarations; late-parsed bodies of undone members are still parsed (as invalid non-members).
  - 2026-12-02 19:20 w2: w2: correction to the previous note: the R6 consteval-block site (Sema::BuildConstevalBlockDeclaration, SemaDeclCXX.cpp) must add: else SProxy.commitEffects(); after its failure branch, when R6 and INF-EFFECTS are both on ti/main.
  - 2026-12-02 19:23 w2: status review: landed ae0076fdf5cc; commits 48ac72575759..277e45f7ae1c + 9dd9fba89463 (consteval-block site commitEffects, after merging ti/main with R6; EvalProxy ctor now (Sema&, Block) + frame); syntax-checked SemaDeclCXX, SemaProxy, SemaExpr, SemaTokenInjection{,Effects,Test}, ParseTokenInjection, InterpBuiltin ok; not built, not lit-run, not yet verified
  - 2026-12-02 19:24 coordinator: status review: landed ae0076fdf5cc; commitEffects at 9 EvalProxy sites + consteval block; bytecode-only builtins

#### INF-LOC — Injection expansion locations: kind byte in SrcMgr::ExpansionInfo, our wording in DiagnosticRenderer, serialized in SM_SLOC_EXPANSION_ENTRY; Preprocessor helper to enter tokens with per-run expansion entries

- status: **claimed**, owner w2, branch `w2`
- layer: T0
- depends on: P0-S6, INF-SKEL
- files: `clang/include/clang/Basic/SourceManager.h`, `clang/lib/Basic/SourceManager.cpp`, `clang/lib/Frontend/DiagnosticRenderer.cpp`, `clang/include/clang/Frontend/DiagnosticRenderer.h`, `clang/lib/Serialization/ASTWriter.cpp`, `clang/lib/Serialization/ASTReader.cpp`, `clang/include/clang/Lex/Preprocessor.h`, `clang/lib/Lex/PPTokenInjection*.cpp`, `clang/test/TokenInjection/infra/loc*`, `clang/lib/Lex/Lexer.cpp`, `clang/lib/Lex/CMakeLists.txt`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/lib/Sema/SemaTokenInjection.cpp`, `clang/lib/Sema/SemaTokenInjectionTest.cpp`, `clang/include/clang/Serialization/ASTBitCodes.h`
- done when: architecture.md §7; notes 'in expansion of macro', 'in token sequence injected here' via test client; PCH round trip keeps the kind; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit
  - 2026-12-02 17:06 coordinator: S6 final: kind byte + createExpansionLoc param (SourceManager.h/.cpp), DiagnosticRenderer::emitSingleMacroExpansion, Lexer::getImmediateMacroName* empty for our kinds, SM_SLOC_EXPANSION_ENTRY field; reuse locations of re-injected unchanged tokens; batched scratch; guard at 1.5 GB (warn once, stop creating entries)
  - 2026-12-02 17:32 coordinator: PORT FROM brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): ParseReflect.cpp:1403-1462 relocateExpansionTokens (one expansion per spelling buffer). Add our kind byte; split per run; batch synthesized tokens (Revzin: one per token). prior-art.md §4
  - 2026-12-02 19:30 w2: claimed

#### INF-MUT — CXXRecordDecl::recomputeDefinitionData() (AST) for add_base and self-removal while the class is being defined; Sema cache invalidation helper; test driver #pragma clang __debug class_add_base/class_remove

- status: **open**
- layer: T0
- depends on: P0-MUT, INF-OPTS
- files: `clang/include/clang/AST/DeclCXX.h`, `clang/lib/AST/DeclCXX.cpp`, `clang/lib/Sema/SemaClassMutation.cpp`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/Lex/Pragma.cpp`, `clang/test/SemaCXX/debug-class-mutation*`
- done when: the spike's 34 cases pass; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit
  - 2026-12-02 16:42 coordinator: start from spike/class-mutation 8134ee660a7e; keep recompute, FieldCollector/cached-field-index resets, late-parse skips, base re-attach + overrider dedup; narrow removal to the decorated decl itself (s3 write-up §8); T4 later adds RemovedAttr, delayed exception-spec purge, override/final checks at completion

#### INF-INTEG — Integration script: rebuild branch token-injection from the series in dependency order; milestone test script (check-clang + TokenInjection + converted tests) running in the background

- status: **open**
- layer: tooling
- depends on: INF-OPTS
- files: `clang/utils/token-injection/integrate.sh`, `clang/utils/token-injection/milestone-tests.sh`
- done when: scripts committed on ti/t0-base follow-up; documented in status.md

#### T0-NODES — T0 node kinds in one commit: InjectedTokensStmt (S2 4.3) and CXXTokenSequenceExpr skeleton; RecursiveASTVisitor, TreeTransform, StmtPrinter/TextNodeDumper/StmtProfile, serialization stubs

- status: **claimed**, owner w4, branch `w4`
- layer: T0
- depends on: INF-SKEL
- files: `clang/include/clang/Basic/StmtNodes.td`, `clang/include/clang/AST/StmtTokenInjection.h`, `clang/lib/AST/StmtTokenInjection.cpp`, `clang/include/clang/AST/RecursiveASTVisitor.h`, `clang/lib/Sema/TreeTransform.h`, `clang/lib/AST/StmtPrinter.cpp`, `clang/lib/AST/TextNodeDumper.cpp`, `clang/lib/AST/StmtProfile.cpp`, `clang/lib/Serialization/ASTReaderStmt.cpp`, `clang/lib/Serialization/ASTWriterStmt.cpp`, `clang/include/clang/Serialization/ASTBitCodes.h`, `clang/include/clang/AST/StmtVisitor.h`, `clang/lib/AST/Stmt.cpp`, `clang/lib/AST/CMakeLists.txt`, `clang/include/clang/AST/TextNodeDumper.h`, `clang/lib/AST/Expr.cpp`, `clang/lib/AST/ExprClassification.cpp`, `clang/lib/AST/ItaniumMangle.cpp`, `clang/lib/Sema/SemaExceptionSpec.cpp`, `clang/lib/StaticAnalyzer/Core/ExprEngine.cpp`, `clang/tools/libclang/CXCursor.cpp`, `clang/lib/CodeGen/CGStmt.cpp`, `clang/lib/CIR/CodeGen/CIRGenStmt.cpp`
- done when: nodes exist, dump and PCH round trip of an empty node; check that nothing else needs a case (-Wswitch clean)
  - 2026-12-02 15:26 coordinator: added
  - 2026-12-02 17:32 coordinator: PORT FROM brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): CXXTokenSequenceExpr (ExprCXX.h:5714-), ExprCXX.cpp part, StmtPrinter/StmtProfile cases, ASTWriterStmt.cpp:511, ASTReaderStmt.cpp:531. Drop p2996-only fields; InjectedTokensStmt stays ours.
  - 2026-12-02 19:16 w4: claimed (forced: node-kind boilerplate: one case per switch in shared files (R6/R1-SER landed; NAT-REQ ASTBitCodes.h append agreed with w1; ExprConstant.cpp/SemaTokenInjection.cpp one line each, agreed with w2); header batch, lands right after the next tag)

#### INF-DEPHOOK — PPCallbacks hook for files a compilation depends on that are not source files (a native macro library, a file read by depend_on_file): PPCallbacks::ExternalFileDependency, handled by DependencyCollector (-M/-MD/-MMD, also clang-scan-deps make output)

- status: **done**, owner w1, branch `ti/inf-dephook`
- layer: T0
- files: `clang/include/clang/Lex/PPCallbacks.h`, `clang/lib/Frontend/DependencyFile.cpp`, `clang/test/TokenInjection/infra/dephook*`
- done when: virtual with empty default in PPCallbacks and forwarding in PPChainedCallbacks; DepCollectorPPCallbacks adds the file (never missing, not system); exercised by NAT-LOAD tests (-MD lists the loaded library); header-wide edit (Preprocessor.h includes PPCallbacks.h): one commit
  - 2026-12-02 15:33 w1: added
  - 2026-12-02 15:33 w1: claimed
  - 2026-12-02 15:59 w1: status review: commit 45de26b7796b on ti/inf-dephook (on token-injection 0d8f436); built (ninja clang, 1486 s at load 100-150: header-wide); lit: Frontend/dependency-gen*.c, Preprocessor/embed_dependencies.c, TokenInjection/options pass (10 pass, 1 unsupported); no test of its own: the -MD test of NAT-LOAD exercises it. Note: clang-scan-deps does not run Sema, so it never sees these files (title said otherwise).
  - 2026-12-02 16:00 coordinator: status done: merged (ff) into token-injection 45de26b; integration rebuild deferred to the milestone run

#### INF-OPTS-FIX — options/errors.cpp fails: -fmetaclass with -std=c++23 reports -fmetaclass (A->getAsString prints the alias as typed), test expects -fdecorators

- status: **dropped**, branch `ti/inf-opts-fix`
- files: `clang/lib/Frontend/CompilerInvocation.cpp`, `clang/test/TokenInjection/options/errors.cpp`
- done when: options/errors.cpp passes (print the canonical option name, or change the CHECK line)
  - 2026-12-02 16:23 w2: added
  - 2026-12-02 16:24 w2: claimed
  - 2026-12-02 16:24 coordinator: status done: duplicate: already fixed by f576d0f on token-injection (quoting + alias spelling); merge token-injection into your branch
  - 2026-12-02 16:24 w2: released: already fixed: commit f576d0f7bbb0 on ti/inf-opts-fix (15:13, quotes + test expects -fmetaclass), made before this ticket existed; needs only merging
  - 2026-12-02 18:01 coordinator: status dropped: duplicate: fixed by f576d0f on token-injection

#### INF-PCH — Measure precompiled headers for the hot libraries (clangSema, clangParse, clangAST): trunk CMake has PCH support (AddLLVM PRECOMPILE_HEADERS); dev trees now set CMAKE_DISABLE_PRECOMPILE_HEADERS=ON for cross-tree ccache hits. Measure touched Sema .cpp, Parse .cpp, and a header of ours included by ~20 files, with and without PCH (ccache sloppiness pch_defines,time_macros, -fno-pch-timestamp, per-tree PCH outside ccache), shared libs + split DWARF still work; adopt only if the gain is clear

- status: **open**
- layer: tooling
- files: `clang/utils/token-injection/build-pch-eval*`
- done when: numbers in status.md and a decision
  - 2026-12-02 17:05 coordinator: added

#### INF-HDRBATCH-1 — Header batch 1 (one series, merged first): reserved generic test builtins (__builtin_ti_test_generic0..7 taking/returning info, int, const char*, TokenSequence handles) and SemaProxy virtuals getTokenInjectionSema() and getConstevalBlock() (non-pure, null), so that later tickets need no clang-wide edits

- status: **done**, owner w2, branch `ti/main`
- layer: T0
- files: `clang/include/clang/AST/SemaProxy.h`, `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`
- done when: merged into token-injection and r/integration-compatible; built once in the integration tree
  - 2026-12-02 18:50 coordinator: added
  - 2026-12-02 18:56 w2: claimed (forced: w2 does it as one commit; overlaps are the batch purpose (SemaProxy.h, BuiltinsTokenInjection.td))
  - 2026-12-02 19:02 w2: status review: landed 803895ab056e (commit fd50bf550f3c), w2 branch; SemaProxy::getTokenInjectionSema()+getConstevalBlock() (w4 aba17e1537c6 unchanged), parse test builtins + generic0..7, INF-PARSER diags (DiagnosticTokenInjectionKinds.td added to files). Checked: ti-check SemaProxy.cpp ok; clang-tblgen of Builtins.td and Diagnostic.td ok. ti-check of ExprConstant.cpp blocked: verifier build lacks DiagnosticMetaInterface.inc (verifier not yet built at ti/main). Not built.
  - 2026-12-02 19:02 coordinator: status review: landed ti/main 803895ab056e
  - 2026-12-02 19:33 coordinator: status done: verified in ti-t002 (build ok; R1 tests, PCH/reflection, mangling, meta header pass)

#### INF-UTEST — Script: build and run a unit test of new pure code against a prebuilt tree (compile the test and the new .cpp with that tree flags, link against its libs, gtest), generalizing w1 INF-SEQ method

- status: **review**, owner w1, branch `w1`
- layer: tooling
- files: `clang/utils/token-injection/unittest-against.sh`
- done when: script committed, used for one existing test
  - 2026-12-02 18:50 coordinator: added
  - 2026-12-02 19:19 w1: claimed
  - 2026-12-02 19:32 w1: status review: landed (script commit ef4061460be3); used: TokenSequenceTest (5 pass, 19 s warm, -x clangTooling) and DiagnosticCheckpointTest (6 pass, 4 s) against /opt/clang-ti/wt-infra/build

#### INF-DIAGCKPT — Diagnostics since a checkpoint: open a checkpoint, collect or withdraw the diagnostics emitted after it (undone parses in INF-EFFECTS journal frames, failed native calls whose error_at diagnostics become the failure message in NAT-DIAG)

- status: **claimed**, owner w1, branch `w1`
- depends on: INF-SKEL
- files: `clang/include/clang/Sema/DiagnosticCheckpoint.h`, `clang/lib/Sema/DiagnosticCheckpoint.cpp`
- done when: unit or lit test: diagnostics after a checkpoint can be held, released, or dropped; EffectJournal frame hook and NAT-DIAG use it
  - 2026-12-02 18:51 w1: added
  - 2026-12-02 19:32 w1: claimed

#### INF-EFFECTS-UNDO2 — Journal undo gaps: unlink friend declarations; do not late-parse bodies of undone member functions (they are parsed at class end as invalid non-members); wire INF-DIAGCKPT into journal frames

- status: **open**
- layer: T0
- depends on: INF-EFFECTS, INF-DIAGCKPT
  - 2026-12-02 19:24 coordinator: added

### NAT — Native interface (T5): native macro libraries, the C table, invoke, wire types

Reference for behaviour: GCC IMPLEMENTATION_NOTES 'X4 native_call', 'Structured native interface', 'Version 3', modules-2 'require_native_library' (/opt/p3294/gcc-int). Never copy GCC code; the contrib/token-injection headers are this project's own and may be re-licensed into the Clang tree.

#### NAT-HDR — Native interface headers in the Clang tree: token_injection_native.h (C99, versioned append-only tin_api table, TIN_API_VERSION 3, TIN_VALUE_LIST), token_injection_native.hpp (C++17 layer), token_injection_wire.hpp; export macro for Windows DLLs (TIN_EXPORT); installed as resource headers

- status: **done**, owner w1, branch `ti/nat-hdr`
- layer: T5
- depends on: INF-OPTS
- files: `clang/lib/Headers/token_injection_native.h`, `clang/lib/Headers/token_injection_native.hpp`, `clang/lib/Headers/token_injection_wire.hpp`, `clang/lib/Headers/CMakeLists.txt`, `clang/lib/Headers/module.modulemap`, `clang/test/Headers/token-injection-native*`
- done when: headers compile as C99 and C++17 with the new clang (and with gcc-13 / clang-20 as plain compilers); static layout checks of tin_api offsets and TIN_VALUE_LIST == 9 match the GCC implementation; Apache-2.0 WITH LLVM-exception headers; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit
  - 2026-12-02 15:04 w1: claimed
  - 2026-12-02 15:17 w1: w1: headers = the GCC fork contrib/token-injection/include copies (our code, byte-identical bodies) + LLVM banner + TIN_EXPORT (dllexport on _WIN32/__CYGWIN__, visibility default with __GNUC__, overridable). Installed as resource headers: new list token_injection_files, target token-injection-resource-headers, install component. modulemap: _Builtin_token_injection { native [extern_c] = the C header; cxx = the two C++ headers textual (wire depends on TOKEN_INJECTION_RUNTIME, both include the std library) }. Note for NAT-SESSION: the compiler side should include the same C header (lib/Headers/token_injection_native.h) by relative path, not add lib/Headers to the include path (would shadow host stdint.h etc.). GCC side lacks TIN_EXPORT: libraries using it need the GCC copy updated (outside this tree).
  - 2026-12-02 15:31 w1: w1: TIN_EXPORT uses __attribute__((dllexport)) for GCC/Clang/clang-cl on Windows (works without -fms-extensions), __declspec only for MSVC. Found: trunk -freflection is CC1-only (driver accepts and drops it); the driver test uses -Xclang -freflection. token-injection-native-cxx.cpp needs the host C++ library (REQUIRES: system-linux; Windows in WIN-NATIVE). Also checked outside lit: gcc-13/clang-20 compile the C test as C99 and the C++ tests as C++17/20 with -Wall -Wextra -pedantic -Werror; gcc-13 -fvisibility=hidden shared object exports my_macro.
  - 2026-12-02 15:31 w1: status review: commit 6a2e0daf75bb on ti/nat-hdr (one commit on token-injection 8ede50215710); built (ninja clang + lit tools); lit: clang/test/Headers/token-injection-native{.c,.cpp,-cxx.cpp} pass (3/3); not run: check-clang, Windows host
  - 2026-12-02 15:35 coordinator: status done: merged into token-injection (0d8f436); integration build + 6 lit tests pass
  - 2026-12-02 17:05 coordinator: user 2026-12-02: license Apache-2.0 WITH LLVM-exception confirmed

#### NAT-LOAD — Native library loader: -fnative-macro-path=<dir> (repeatable, implies -fnative-call), name mapping per host (lib<name>.so / lib<name>.dylib / <name>.dll) via llvm::sys, llvm::sys::DynamicLibrary (never closed), load once per compilation, symbol lookup in command-line order (plain name for extern "C", mangled otherwise), diagnostics (not found + searched dirs, load error, missing symbol), loaded file added to dependency output (-MD); test client -fti-test-hooks

- status: **review**, owner w1, branch `ti/nat-load`
- layer: T5
- depends on: INF-SKEL, INF-DEPHOOK
- files: `clang/include/clang/Sema/NativeMacroLibraries.h`, `clang/lib/Sema/NativeMacroLibraries.cpp`, `clang/include/clang/Options/Options.td`, `clang/include/clang/Basic/LangOptions.h`, `clang/lib/Frontend/CompilerInvocation.cpp`, `clang/lib/Driver/ToolChains/Clang.cpp`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/test/TokenInjection/native/load*`, `clang/include/clang/Lex/PreprocessorOptions.h`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/Sema/SemaTokenInjection.cpp`, `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/lib/Sema/CMakeLists.txt`
- done when: lit tests build a shared library with %clang, load it by path and by name through -fnative-macro-path=, call a text-interface function (native_result fn(const char*)) through the test client, check the not-found / load-failure / missing-symbol diagnostics and the -MD output; no dlopen or '.so' literal outside the host mapping; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit
  - 2026-12-02 18:15 w1: claimed (forced: DiagnosticTokenInjectionKinds.td shared with INF-PARSER by agreement with w2 (additive, separate sections; merge etiquette in NAT-LOAD notes))
  - 2026-12-02 18:21 w1: w1 (new run): decision: -fnative-macro-path= is stored in PreprocessorOptions::NativeMacroPaths (MarshallingInfoStringVector<PreprocessorOpts>), not LangOptions: LangOptions.h is included by ~all of clang and an edit there costs every tree a no-ccache full rebuild after merge; PreprocessorOptions.h is included by ~30 files and search paths are not language semantics. LangOptions.h stays untouched. Library names reject both / and \ on every host (GCC does too; a name means the same everywhere). Implication -fnative-macro-path => NativeCall only for C++ (the option has no ShouldParseIf, preprocessor marshalling).
  - 2026-12-02 18:50 coordinator: retro-1 (w1): no RTLD_DEEPBIND (breaks sanitizer builds): a library with its own C++ runtime may bind to the compiler libstdc++ symbols; document; revisit if it bites
  - 2026-12-02 18:52 w1: w1: retro-1: NAT-LOAD carries the only clang-wide edit of the native area, so it also declares the NAT-SESSION test builtin __builtin_ti_test_native_call_seq (diagnosed as not implemented until NAT-SESSION). NAT-SESSION, NAT-REQ and NAT-DIAG then need no new builtin. The builtins are already in this series because the tree was rebuilding from scratch anyway (no-PCH switch). Full build restarted with -j16 -l 28.
  - 2026-12-02 19:00 w1: status review: landed on ti/main as 058a9d3bc742 (commits 9e1dd7d95713 -fnative-macro-path=, a001a99100f7 loader + test builtins + diagnostics + tests). Syntax-checked (ti-check method) against the old wt-w1 build, whose generated headers include this series .td changes (Builtins/Options/diagnostics): NativeMacroLibraries.cpp, SemaTokenInjection.cpp, CompilerInvocation.cpp, Driver Clang.cpp, SemaChecking.cpp, InitPreprocessor.cpp all ok (on the token-injection base, before the merge). Not built, lit not run: native/load.cpp, load-errors.cpp, load-options.cpp wait for the next tag (REQUIRES system-linux; they build .so files with %clang -shared -nostdlib). The test libraries were built with host clang-20 and export the expected symbols. Not yet verified.
  - 2026-12-02 19:00 coordinator: status review: landed on ti/main 058a9d3bc742; syntax-checked; tests in the next tag (system-linux, build .so with %clang)

#### NAT-REQ — 'module requires a native library': recorded in the module file / PCH (new record), loaded when a module is imported (search -fnative-macro-path= then the module file's directory), turns -fnative-call on, diagnostics 'module 'm' requires the native macro library ...' with searched dirs; requirement entered through the test client until require_native_library exists

- status: **review**, owner w1, branch `w1`
- layer: T5/T6
- depends on: NAT-LOAD
- files: `clang/include/clang/Serialization/ASTBitCodes.h`, `clang/lib/Serialization/ASTWriter.cpp`, `clang/lib/Serialization/ASTReader.cpp`, `clang/include/clang/Serialization/ASTReader.h`, `clang/lib/Sema/NativeMacroLibraries.cpp`, `clang/test/TokenInjection/native/module*`, `clang/include/clang/Sema/NativeMacroLibraries.h`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`
- done when: split-file lit tests: module interface requiring a library, importer loads it (direct and indirect import), missing library diagnosed at the import, -MD of the importer lists the library; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit
  - 2026-12-02 19:06 w1: w1 design notes (not started): (1) Requirement list: NativeMacroLibraries gets RequiredByTU (names in order, deduplicated), filled by the TU own requirements only (today __builtin_ti_test_native_require, later std::meta::require_native_library), never by imports. (2) Record: new AST record NATIVE_MACRO_LIBRARIES = next free number after OMP_REQUIRES_DECLS=81 on ti/main (check R13 has not taken it), blob of NUL-separated names. Model: RISCV_VECTOR_INTRINSICS_PRAGMA (ASTWriter.cpp WriteRISCVIntrinsicPragmas, called around ASTWriter.cpp:6361; RECORD() name list near :999; ASTReader.cpp:4694). Writer reaches it as SemaPtr->TokenInjection().nativeLibraries(); write only when non-empty. (3) Reader: keep {names, module file dir, module name} pending per ModuleFile; after the load completes and SemaObj exists (end of ReadAST, or InitializeSema for PCH), call requireLibrary(name, ImportLoc, {dir}, ModuleName). Extend requireLibrary with an optional module name for the GCC texts: module %0 requires the native macro library %1 (%2), which was not found; and note: the library is required by module %0 on a load failure. GCC: cp/module.cc:17336-17383 write_native_libs/read_native_libs, cp/parser.cc:20747-20811. The directory of the module file: an empty dir means current directory (requireLibrary already maps empty to .). Indirect imports work because every transitively loaded module file record is read. (4) NativeCall cannot be switched on by an import (LangOptions is const by then): NAT-CALL gates on NativeCall or nativeLibraries().libraries() not empty. (5) New diagnostics are a .td change: header batch, or land right after a tag. Use /opt/clang-ti/scratch/w1/ti-check-td.py to syntax-check .td additions.
  - 2026-12-02 19:06 w1: released: w1 ends its run after INF-SEQ, NAT-LOAD, NAT-SESSION (context); design notes above
  - 2026-12-02 19:10 w1: claimed (forced: stacked on own landed NAT-LOAD/NAT-SESSION (review); R6 landed, disjoint enum/functions)
  - 2026-12-02 19:19 w1: w1: implemented as designed (19:06 notes). requireForTU records the TU own names; ASTWriter writes NATIVE_MACRO_LIBRARIES=82 (blob, NUL-terminated names) inline after the RISCV pragma record (no ASTWriter.h change); ASTReader queues {ModuleFile, name} in ReadASTBlock and loads in UpdateSema (runs after each load; InitializeSema for PCH), dirs = -fnative-macro-path= then parent_path(F.FileName), loc = F.ImportLoc (else DirectImportLoc). Importers still need -fnative-call (NotCompatible LangOpt): NAT-IMPORTFLAG. Tests use -fprebuilt-module-path.
  - 2026-12-02 19:19 w1: status review: landed e6a5fc64168e (commits 4967b78b8c00 header part, 2745a8342100 impl+tests); ti-check-td ok for NativeMacroLibraries.cpp ASTReader.cpp ASTWriter.cpp; not yet run: module-require.cpp, module-require-errors.cpp (first run: next tag)
  - 2026-12-02 19:19 coordinator: status review: landed ti/main e6a5fc64168e; tests module-require{,-errors}.cpp in the next tag

#### NAT-SESSION — Native session (Sema): handle table (sequences, tokens, reflections as opaque handles), strings owned for the call, last_error, the tin_api instance with the token-level and building functions over TokenSequence; reflection functions return failure until R lands; text and structured signatures recognised

- status: **review**, owner w1, branch `w1`
- layer: T5
- depends on: NAT-HDR, NAT-LOAD, INF-SEQ
- files: `clang/lib/Sema/SemaNativeMacro*.cpp`, `clang/include/clang/Sema/SemaNativeMacro.h`, `clang/test/TokenInjection/native/session*`, `clang/lib/Sema/NativeMacroLibraries.cpp`, `clang/lib/Sema/CMakeLists.txt`
- done when: test client calls a structured native function on a sequence lexed from a string and prints the result tokens; seq_size/seq_at/token_kind/token_spelling/seq_new/seq_append_text/seq_append_seq/last_error covered; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit
  - 2026-12-02 17:32 coordinator: IDEAS brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): ConstevalPlugin.cpp, CGConstevalPlugin.cpp (host-API version field, handle tables, 1431e359 'what crosses arrives intact or fails the call'). Our tin_api differs; read before starting.
  - 2026-12-02 19:00 w1: claimed (forced: stacked on own NAT-LOAD (review); NativeMacroLibraries.cpp is w1 own file from NAT-LOAD)
  - 2026-12-02 19:06 w1: status review: landed on ti/main as 62f776d5c878 (commit: [TokenInjection] Add the native session). Syntax-checked against ti/main with the verifier compile commands plus Builtins/diagnostic/Options .inc regenerated from the worktree .td (script /opt/clang-ti/scratch/w1/ti-check-td.py, an extension of ti-check that sees .td changes): NativeMacroLibraries.cpp, SemaNativeMacroSession.cpp (new; neighbour flags), SemaTokenInjection.cpp, CompilerInvocation.cpp, Driver Clang.cpp ok. Test library session.cpp/sess.c built with host clang-20 (11 exports). Not built, lit not run: native/session.cpp waits for the next tag; its print expectations follow TokenSequence::print spacing. Prior-art: ideas only (no code) from Revzin ConstevalPlugin.cpp, stated in the file and commit.
  - 2026-12-02 19:07 coordinator: status review: landed ti/main 62f776d5c878; syntax-checked; native/session.cpp waits for the tag

#### NAT-CALL — std::meta::native_call(info fn, token_sequence) builtin (both native interfaces), errors thrown as std::meta::exception (hard errors until R10c)

- status: **open**
- layer: T5
- depends on: NAT-SESSION, T1-VALUES, R1
  - 2026-12-02 18:50 coordinator: retro-1 (w1): a module import cannot set LangOptions.NativeCall (const by then): gate on NativeCall OR at least one native library loaded

#### NAT-REFL — Reflection functions of tin_api (identifier_of ... members_of, type_of, parent_of, dealias)

- status: **open**
- layer: T5
- depends on: NAT-SESSION, G1, G3

#### NAT-INVOKE — invoke (by name), invoke_info (by reflection), std::meta::invoke<R>(fn, args...), tin_value kinds

- status: **open**
- layer: T5
- depends on: NAT-CALL, G6, G6-NESTED
  - 2026-12-02 18:51 w1: w1: invoke/invoke_info run an evaluation nested inside a running bytecode evaluation (the native call happens inside one). That is the same problem as G6 (w4): one design should serve both. Agree it with the G6 owner first.

#### NAT-WIRE — Wire types: TIN_VALUE_LIST, to_wire/from_wire, checksum of member names and types, @tin::wire decorator (TIN_WIRE macro fallback)

- status: **open**
- layer: T5
- depends on: NAT-INVOKE, T4-DEC

#### NAT-DIAG — Diagnostics at a token from native code (error_at/warning_at/note_at), depend_on_file(path)

- status: **open**
- layer: T5
- depends on: NAT-SESSION, INF-DIAGCKPT
- files: `clang/lib/Sema/SemaNativeMacro*.cpp`, `clang/test/TokenInjection/native/diag*`
- done when: through the test client (no T1 needed: the argument is lexed from a string literal, so its tokens have locations): error_at/warning_at/note_at reported at the token (argument tokens where written, tokens made by seq_append_text at the call), the call failing after error_at, depend_on_file listed in -MD output; built with ninja clang (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit
  - 2026-12-02 15:17 w1: w1: T1-VALUES dep removed: the test client of NAT-SESSION gives tokens with source locations, enough for error_at/warning_at/note_at and depend_on_file; std::meta::native_call is not needed

#### NAT-CMAKE — CMake support: target_native_macros (the example project is NAT-EXAMPLE)

- status: **open**
- layer: T5
- depends on: NAT-LOAD, NAT-HDR
- files: `clang/utils/token-injection/cmake/*`
- done when: target_native_macros(<target> <scope> <lib>...) in clang/utils/token-injection/cmake: -fnative-macro-lib=$<TARGET_FILE:lib>, build order, relink stamp; checked with a small CMake project calling the library through the test client (-Xclang -fti-test-hooks), no native_call needed
  - 2026-12-02 15:17 w1: w1: example project split off as NAT-EXAMPLE (needs NAT-CALL); this ticket keeps only the CMake function, testable after NAT-LOAD

#### NAT-EXAMPLE — Example project for Clang (clang/utils/token-injection/example): text and structured native macros through std::meta::native_call, CTest

- status: **open**
- layer: T5
- depends on: NAT-CMAKE, NAT-CALL
- files: `clang/utils/token-injection/example/*`
- done when: the example configures with the built clang, builds the macro library and the app, CTest passes (text interface; structured interface where NAT-REFL is merged)
  - 2026-12-02 15:17 w1: added

#### NAT-DLOPEN — LLVM Support: open flags for DynamicLibrary (Unix RTLD_NOW|RTLD_LOCAL, optional DEEPBIND; Windows LoadLibraryExW with LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|DEFAULT_DIRS) so a broken macro library fails at load time and its symbols stay local

- status: **done**, owner w1, branch `ti/nat-dlopen`
- layer: T5
- files: `llvm/include/llvm/Support/DynamicLibrary.h`, `llvm/lib/Support/DynamicLibrary.cpp`, `llvm/lib/Support/Unix/DynamicLibrary.inc`, `llvm/lib/Support/Windows/DynamicLibrary.inc`, `llvm/unittests/Support/DynamicLibrary/*`
- done when: new optional flags parameter, default behaviour unchanged; unit test; NAT-LOAD uses it
  - 2026-12-02 15:35 coordinator: added
  - 2026-12-02 15:59 w1: claimed
  - 2026-12-02 16:05 w1: w1: LoadFlags enum in DynamicLibrary (LF_Now, LF_Local, LF_DeepBind, LF_SearchLibraryDir), extra defaulted unsigned Flags param of getPermanentLibrary (source compatible; getLibrary unchanged). Windows: LoadLibraryExW only for LF_SearchLibraryDir (needs an absolute path; NAT-LOAD passes real_path), fallback #defines for old SDKs; not compiled on Windows. NAT-LOAD will use LF_Now|LF_Local|LF_SearchLibraryDir, not LF_DeepBind (GCC impl used DEEPBIND; it breaks sanitizer builds of clang and the library shares the compiler process libstdc++ anyway).
  - 2026-12-02 16:05 w1: status review: commit b6e8e5513280 on ti/nat-dlopen (on token-injection 0d8f436); built DynamicLibraryTests; DynamicLibraryTests 2/2 pass (new LoadFlags + existing Overload); not built: clang on this branch (source-compatible change), Windows
  - 2026-12-02 16:06 coordinator: status done: merged into token-injection; DynamicLibraryTests 2/2 by w1

#### NAT-IMPORTFLAG — Importer of a module that requires a native library needs no flag (GCC: loading for a module turns -fnative-call on): NativeCall is a NotCompatible LangOpt, so an importer without -fnative-call is rejected before NATIVE_MACRO_LIBRARIES is read; make NativeCall benign (LangOptions.def: header batch) and gate native calls on NativeCall || libraries loaded

- status: **open**
- depends on: NAT-REQ
- files: `clang/include/clang/Basic/LangOptions.def`, `clang/test/TokenInjection/native/module-require.cpp`
- done when: module-require.cpp: importer RUN lines without -fnative-call pass; native_call gated on NativeCall or a loaded library
  - 2026-12-02 19:19 w1: added

### R — C++26 reflection and companions on trunk (recon/clang/c++26-milestone.md)

Items, port sources, tests and acceptance as in c++26-milestone.md §4.1; file ownership §5.1.

### R1 — R1 representation and ^^ (cherry-pick #232074, #242722; typed ReflectionValue for all kinds; header contract frozen in the first commit)

c++26-milestone.md R1 acceptance

#### R1-CONTRACT — R1 frozen header contract: all ReflectionKinds (+TokenSequence ext), typed ReflectionValue, uniqued Value/Object/Base/DataMemberSpec nodes, APValue + interp::Reflect storage, Profile/==/print in Reflection.cpp, H3 helpers; users converted, types stored as QualType

- status: **done**, owner w3, branch `r/r1`
- layer: R
- files: `clang/include/clang/AST/Reflection.h`, `clang/lib/AST/Reflection.cpp`, `clang/include/clang/AST/APValue.h`, `clang/lib/AST/APValue.cpp`, `clang/lib/AST/ByteCode/Reflect.h`, `clang/include/clang/AST/ASTContext.h`, `clang/lib/AST/CMakeLists.txt`, `clang/include/clang/AST/ExprCXX.h`, `clang/lib/AST/ExprCXX.cpp`, `clang/lib/AST/ExprConstant.cpp`, `clang/lib/AST/ByteCode/Compiler.cpp`, `clang/lib/AST/ItaniumMangle.cpp`, `clang/lib/AST/StmtProfile.cpp`, `clang/lib/AST/TextNodeDumper.cpp`, `clang/lib/AST/ASTImporter.cpp`, `clang/include/clang/AST/PropertiesBase.td`
- done when: builds; all existing trunk reflection tests pass in both evaluators; header reviewed with w4 (R0)
  - 2026-12-02 15:18 w3: added
  - 2026-12-02 15:19 w3: claimed
  - 2026-12-02 15:40 w3: design: ReflectionValue {const void*, uint8 kind}; types stored as QualType (CXXReflectExpr keeps TSI); Value/Object = ReflectedConstant {canonical type, APValue copy} uniqued in ASTContext (no ReflectionDepth on APValue); BaseSpecifier = uniqued {derived definition, index} (no CXXBaseSpecifier::getDerived, mangling can use derived+index); DataMemberSpec = uniqued DataMemberSpecInfo {type, IdentifierInfo* name, opt align, opt width, nua}; Annotation = const Attr*; TokenSequence reserved (H1) with pointer-identity placeholders in Reflection.cpp marked as the T0 hook points. All per-kind ops (==, Profile, print, getDecl, makeDeclReflection) in Reflection.cpp. FoldingSet API on trunk is lookup(ID, Token)/insert. Agreed with w4 (R0) 15:2x.
  - 2026-12-02 15:57 w3: status review: r/r1 = r/integration + cherry-picks b331afea12c9 3dbed890f2d5 (#232074) e4cd4666db3b (#242722) + cb89c5b7c38f (test adaptation) + e5de695298c4 (contract). Built clang; 14 existing reflection tests (AST/ast-dump-APValue-reflection, CodeGenCXX/reflection-*, Driver/reflection-requires-cxx26, Headers/meta, PCH/reflection, Parser/parsing-reflection*, Sema/reflection-meta-info.*, SemaCXX/builtin-metafunctions, SemaCXX/reflection-aarch64-types, class.compare.default/p4) pass, both evaluators where the tests have both RUN lines. Not run: check-clang. Expected -Wswitch warnings in Compiler.cpp/ItaniumMangle.cpp until R1-PARSE/R1-TEMPLARG.
  - 2026-12-02 15:58 coordinator: status done: merged: r/integration fast-forwarded to e5de695298c4 (w3 built, 14 reflection tests pass both evaluators); not yet merged into token-injection (done at the next milestone or when a T ticket needs R)

#### R1-PARSE — R1 ^^ on every operand: ::, namespaces/aliases, templates, concepts, variables, functions, enumerators, fields, structured bindings, parameters; CXXReflectExpr operand kinds; SemaReflection (SemaBase part); dependent ^^ (TreeTransform); evaluation in both evaluators

- status: **done**, owner w3, branch `r/r1`
- layer: R
- depends on: R1-CONTRACT
- files: `clang/lib/Parse/ParseReflect.cpp`, `clang/include/clang/Sema/SemaReflection.h`, `clang/lib/Sema/SemaReflect.cpp`, `clang/include/clang/AST/ExprCXX.h`, `clang/lib/AST/ExprCXX.cpp`, `clang/lib/Sema/TreeTransform.h`, `clang/lib/AST/ComputeDependence.cpp`, `clang/lib/AST/StmtPrinter.cpp`, `clang/lib/AST/ExprConstant.cpp`, `clang/lib/AST/ByteCode/Compiler.cpp`, `clang/lib/Sema/SemaExpr.cpp`, `clang/include/clang/Basic/DiagnosticSemaKinds.td`, `clang/include/clang/Basic/DiagnosticParseKinds.td`, `clang/lib/Sema/CMakeLists.txt`, `clang/test/Reflection/core/*`, `clang/include/clang/Sema/Sema.h`, `clang/lib/Sema/Sema.cpp`, `clang/lib/Sema/SemaLookup.cpp`, `clang/lib/AST/ASTImporter.cpp`, `clang/lib/AST/ItaniumMangle.cpp`, `clang/lib/AST/StmtProfile.cpp`, `clang/lib/Serialization/ASTReaderStmt.cpp`, `clang/lib/Serialization/ASTWriterStmt.cpp`, `clang/test/Headers/meta.cpp`, `clang/test/Parser/parsing-reflection.cpp`
- done when: every operand kind round-trips ^^ and == in both evaluators; dependent ^^ instantiates
  - 2026-12-02 15:18 w3: added
  - 2026-12-02 15:57 w3: w3 working this stacked on R1-CONTRACT (same branch r/r1) while R1-CONTRACT is in review; formal claim blocked by dep + overlaps. Overlap check: ExprConstant.cpp only ReflectionEvaluator::VisitCXXReflectExpr (R0 owns the builtin hook, agreed with w4); lib/Sema/CMakeLists.txt +1 line SemaReflect.cpp (w4 adds SemaMeta*.cpp; INF-SKEL is on the token-injection base). Also touches Sema.h (+SemaReflection part accessor, +LookupReflectOperandName), Sema.cpp, SemaLookup.cpp, ASTReaderStmt/WriterStmt (CXXReflectExpr operand forms), ASTImporter (CXXReflectExpr).
  - 2026-12-02 15:58 w3: claimed (forced: ExprConstant.cpp: R1 owns the ReflectionEvaluator section, R0 the hook/adapter block (c++26-milestone.md 5.1); stacked on merged R1-CONTRACT)
  - 2026-12-02 16:21 w3: status review: commit 1672c34c1c07 on r/r1 (on top of e5de695298c4 = r/integration). Built clang; tests pass (both evaluators): new Reflection/core/reflect-operands.cpp plus the 14 existing reflection tests (Parser/parsing-reflection.cpp and Headers/meta.cpp expectations updated: ^^::, ^^x, ^^B, ^^f, ^^A now valid). Not run: check-clang, PCH round trip of the new operand forms (expr serialization written, untested -> R1-SER). Known gap: ^^T::template X -> R1-TMPLKW. Mangling of a dependent-operand CXXReflectExpr uses a placeholder LDmdx...E (R1-TEMPLARG).
  - 2026-12-02 16:21 coordinator: status done: merged: r/integration ff to 1672c34c1c07

#### R1-TEMPLARG — R1 info as template argument for all kinds + Itanium mangling of all kinds (itanium-cxx-abi#208 grammar)

- status: **done**, owner w3, branch `r/r1-templarg`
- layer: R
- depends on: R1-PARSE
- files: `clang/lib/AST/ItaniumMangle.cpp`, `clang/lib/Sema/SemaTemplate.cpp`, `clang/lib/AST/StmtProfile.cpp`, `clang/test/CodeGenCXX/reflection-mangle-itanium.cpp`, `clang/test/Reflection/core/*`, `clang/lib/AST/APValue.cpp`
- done when: distinct mangling per kind; template identity follows reflection equality; on the bytecode interpreter (the default)
  - 2026-12-02 16:22 w3: claimed
  - 2026-12-02 16:26 w3: plan: mangling of every kind per the #208 grammar as GCC implements it (gs for ^^::, tt, de for dependent operands, da, pa 0-based index + encoding); trunk Null/Type/ta output kept unchanged (GCC now writes ta ... _ <type>; upstream owns that). StmtProfile: Template/Declaration/Parameter/Namespace through VisitTemplateName/VisitDecl (template template params by depth/index, no pointers in ODR hashes). APValue.cpp getLVForValue: reflections carry the linkage of the reflected entity (internal entity -> internal specialization); annotations internal (per-TU numbering).
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)
  - 2026-12-02 18:24 w3: findings: Sema already accepted every kind as an argument and identity held (ReflectionValue::Profile); gaps were mangling (all non-type kinds gave LDmE -> duplicate definitions), StmtProfile (TTP by pointer -> redeclarations with ^^TT did not match; pointers in ODR hashes) and linkage (getLVForValue ignored reflections: specializations over TU-local entities were linkonce_odr). Output checked against the installed GCC fork for every kind formable with ^^ (identical except: local-class/enum scopes as <local-name>, GCC collides there; anonymous-namespace variables use Clang own variable mangling; trunk ta kept). vl/ob/pa/ba/ds/an/da written to the grammar and GCC output format but untestable until metafunctions exist (G3/G6/R5/R7/R8 should add mangling CHECKs). No SemaTemplate.cpp change needed. Build note: the PCH-off/launcher reconfigure made the first build ~1h at load 100.
  - 2026-12-02 18:24 w3: status review: commit 15592f7ffb60 on r/r1-templarg (on r/integration 1672c34c1c07). Built clang (shared libs relinked); tests pass: CodeGenCXX/reflection-mangle-itanium.cpp (extended: every ^^-formable kind + linkage), new Reflection/core/template-arguments.cpp (both evaluators), plus the 14 existing reflection tests and Reflection/core/reflect-operands.cpp (16/16). Not run: check-clang. Files: ItaniumMangle.cpp, StmtProfile.cpp, APValue.cpp (added: linkage), tests. No code ported (grammar from itanium-cxx-abi#208; GCC output used as oracle only).
  - 2026-12-02 18:24 coordinator: status done: merged into r/integration (clean merge with R0-CORE); 16/16 tests by w3; mangling matches GCC fork output; reflections carry linkage

#### R1-SER — R1 serialization: APValue reflection of all kinds (PropertiesBase.td), CXXReflectExpr operands (ASTReader/WriterStmt), ASTImporter

- status: **done**, owner w3, branch `r/r1-ser`
- layer: R
- depends on: R1-PARSE
- files: `clang/include/clang/AST/PropertiesBase.td`, `clang/lib/Serialization/ASTReaderStmt.cpp`, `clang/lib/Serialization/ASTWriterStmt.cpp`, `clang/lib/AST/ASTImporter.cpp`, `clang/test/PCH/reflection.cpp`, `clang/test/PCH/reflection_include.h`, `clang/test/Reflection/core/*`
- done when: PCH round trip of every kind as a template argument and in constexpr variables
  - 2026-12-02 18:50 coordinator: retro-1 (w3): ReflectionValue::Profile hashes pointers: fine in one TU, needs a pointer-free form for ODR hashes across modules (R13)
  - 2026-12-02 19:02 w3: #236991 deserialization-bug note does not apply: types are QualType in both PropertiesBase and Profile. Importer: compiled; no importer lit test (done_when is PCH). PCH test written but not run (build dir retired mid-build); verifier tag should run PCH/reflection.cpp. Value/Object/Base/DataMemberSpec/Annotation serialization untestable until metafunctions create them.
  - 2026-12-02 19:02 w3: status review: landed 5b5ff77c9eda on ti/main (commits 538d88cbd334 PropertiesBase.td, 6141bd3c21dc ASTImporter + PCH test); syntax-checked: ASTImporter.cpp ok; ASTReader/ASTWriter fail in ti-check only because the verifier .inc predates R1-CONTRACT (getReflectionOperandKind) - the next tag regenerates them from the new .td. Not yet verified: PCH/reflection.cpp.
  - 2026-12-02 19:02 coordinator: status review: landed ti/main 5b5ff77c9eda (PropertiesBase.td change: next tag regenerates AbstractBasicReader/Writer.inc); tests: PCH/reflection.cpp extended
  - 2026-12-02 19:09 w3: ti-check-td (extended with AbstractBasicReader/Writer.inc from PropertiesBase.td) on ti/main a888a1eda213: ASTReader.cpp, ASTWriter.cpp, ASTReaderStmt.cpp, ASTImporter.cpp all ok, no warnings. Syntax-checked in full; PCH test still to run on the tag.
  - 2026-12-02 19:33 coordinator: status done: verified in ti-t002 (build ok; R1 tests, PCH/reflection, mangling, meta header pass)

#### R1-TMPLKW — ^^T::template X and ^^ns::template X without template arguments (ParseUnqualifiedId rejects the template keyword without <...> in the reflect operand); dependent template-name reflections through TreeTransform

- status: **done**
- layer: R
- depends on: R1-PARSE
- files: `clang/lib/Parse/ParseReflect.cpp`, `clang/lib/Parse/ParseExprCXX.cpp`, `clang/lib/Sema/SemaReflect.cpp`, `clang/test/Reflection/core/*`
- done when: ^^T::template Inner instantiates to the member template reflection on the bytecode interpreter (the default)
  - 2026-12-02 16:21 w3: added
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)
  - 2026-12-02 19:06 w3: Sema needed no change (ActOnCXXReflectExpr already routes TemplateKWLoc without args to ActOnTemplateName); ParseExprCXX.cpp untouched (ParseOptionalCXXScopeSpecifier already reverts on template X not followed by <). Error case (template keyword naming a non-template at instantiation) not in the test: no binary with this change to confirm the exact diagnostics; the verifier clang predates R1-PARSE.
  - 2026-12-02 19:06 w3: status review: landed a888a1eda213 on ti/main (commit fec25c071dad: ParseReflect.cpp, TreeTransform.h (added to files), new Reflection/core/template-keyword.cpp, bytecode RUN + mangling CHECK); syntax-checked (ParseReflect.cpp, SemaReflect.cpp, SemaTemplateInstantiate.cpp ok); not yet verified.
  - 2026-12-02 19:06 coordinator: status review: landed ti/main a888a1eda213; tests Reflection/core/template-keyword.cpp (covered by the tag lit run: whole Reflection dir)
  - 2026-12-02 19:33 coordinator: status done: verified in ti-t002 (build ok; R1 tests, PCH/reflection, mangling, meta header pass)

#### R1-RAV — RecursiveASTVisitor must not traverse the declaration a CXXReflectExpr names (port XRay3D 62add60fc2a)

- status: **open**
- layer: R
- files: `clang/include/clang/AST/RecursiveASTVisitor.h`
  - 2026-12-02 17:32 coordinator: added
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)

### R0 — R0 builtin infrastructure: dispatch on the bytecode interpreter (the default), evaluator-independent core, MetaSema on SemaProxy, per-group files, <meta> skeleton (cherry-pick #237637)

c++26-milestone.md R0 acceptance

#### R0-CORE — R0 core: Meta diag component, MetaSema on SemaProxy, evaluator-independent dispatch + both adapters, per-group file skeleton, <meta> skeleton, test builtins for each argument shape

- status: **done**, owner w4, branch `r/r0`
- files: `clang/lib/AST/Meta/*`, `clang/lib/AST/ByteCode/InterpBuiltinMeta.cpp`, `clang/lib/AST/ByteCode/InterpBuiltinMeta.h`, `clang/lib/AST/ByteCode/InterpBuiltin.cpp`, `clang/lib/AST/ExprConstant.cpp`, `clang/include/clang/AST/MetaSema.h`, `clang/include/clang/AST/MetaGroups.def`, `clang/include/clang/AST/SemaProxy.h`, `clang/include/clang/Sema/SemaProxy.h`, `clang/lib/Sema/SemaProxy.cpp`, `clang/lib/Sema/SemaMeta*`, `clang/lib/Sema/SemaChecking.cpp`, `clang/include/clang/Basic/BuiltinsMeta*.td`, `clang/include/clang/Basic/DiagnosticMeta*`, `clang/include/clang/Basic/DiagnosticIDs.h`, `clang/lib/Basic/DiagnosticIDs.cpp`, `clang/include/clang/Basic/AllDiagnostic*`, `clang/include/clang/Basic/Diagnostic.td`, `clang/include/clang/Basic/CMakeLists.txt`, `clang/lib/AST/CMakeLists.txt`, `clang/lib/Sema/CMakeLists.txt`, `clang/lib/Headers/CMakeLists.txt`, `clang/lib/Headers/cxx/*`, `clang/test/Reflection/builtins/*`
- done when: is_type through the new path in both evaluators; test builtins for info, integer, pointer+size, T* dummy, lvalue, string result round-trip in both evaluators; empty group stubs fillable without shared-file edits; trunk Headers/meta.cpp and SemaCXX/builtin-metafunctions.cpp pass
  - 2026-12-02 15:20 w4: added
  - 2026-12-02 15:59 w4: claimed (forced: w4 already working it; ExprConstant.cpp section-disjoint with R1-PARSE (hook vs ReflectionEvaluator); SemaChecking.cpp: separate builtin cases on separate base branches (r/ vs ti/), resolved at integration)
  - 2026-12-02 16:48 w4: Limits left for later tickets: bytecode adapter converts results of type bool/integer/enum/info/pointer (null, string literal, global var + one index) only; class, array and floating results fail with note_meta_unsupported_result (G6 owns the marked section in InterpBuiltinMeta.cpp). MetaContext has no evaluate(const Expr*) yet: nested evaluation inside a running bytecode State needs a design (G6). requireMetaSema() without a proxy is untested: every path reaching a consteval builtin today has an EvalProxy. Builtins.h Langs is uint16_t and REFLECTION_LANG is its last bit, so a TOKEN_INJECTION_LANG needs the field widened (T0); the hooks only call meta::isMetaBuiltin, so T extends that one function.
  - 2026-12-02 18:00 w4: status review: commits 1589415ced3a..72eefa7b3ae7 on r/r0 (base e5de695298c4 = R1 contract): #237637 cherry-pick, Meta diag component, metafunction builtin infrastructure, <meta> per-group headers. Built (before the ccache-launch/no-PCH change); targeted lit 23/23 pass incl. Reflection/builtins/shapes.cpp in both evaluators, Headers/meta.cpp, SemaCXX/builtin-metafunctions.cpp, Sema/reflection-meta-info.*, PCH/reflection.cpp, CodeGenCXX/reflection-*, AST dump, Driver header-search tests, SemaCXX/builtins.cpp, AST/ByteCode/builtin-functions.cpp; manual <meta> smoke with -fmodules and both evaluators. Since then only attribution comments changed. Not run: the no-PCH verification build (in progress in wt-w4 under load ~150, log /opt/clang-ti/scratch/w4/build7.log), check-clang. Build cycle dominated by load: a no-PCH clangAST rebuild ran at ~2 steps/min.
  - 2026-12-02 18:01 coordinator: status done: merged into r/integration 2cc38a392532 (clean merge with R1-PARSE); 23/23 targeted tests by w4 before the PCH change; integration rebuild at milestone. Interfaces: MetaGroups.def META_GROUP, evaluateMeta<Group>(ID, MetaContext&, ArrayRef<MetaArg>, APValue&, bool&), checkMeta<Group>Call, SemaProxy::getMetaSema(). Note: T side widened LanguageID to uint32 in INF-SKEL (TOKEN_INJECTION_LANG 0x10000) - reconcile when r/integration meets token-injection

#### R0-HELPERS — R0 shared helpers: port fork ExprConstantMeta.cpp:1011-1960 into lib/AST/Meta/MetaCommon.cpp on R1 contract (makeDeclReflection/getDecl)

- status: **done**, owner w4, branch `r/r0-helpers`
- depends on: R0-CORE, R1
- files: `clang/lib/AST/Meta/MetaCommon.cpp`, `clang/lib/AST/Meta/MetaEval.h`, `clang/test/Reflection/builtins/*`
- done when: helpers compile and are used by at least the is_type/test path; no group behaviour
  - 2026-12-02 17:07 w4: Prep (w4): fork helpers 1011-1960 assume the pre-2025 type AST (ElaboratedType, which trunk no longer has; findTypeDecl/findTemplateOfType/desugarType must be rewritten against trunk TagType/TypedefType/TemplateSpecializationType with qualifier-on-type). Use ReflectionValue::getDecl()/makeDeclReflection (R1) instead of the fork makeReflection overloads. Skip: P3385 attribute helpers (toSyntacticForm, collectCxx11Attrs, has_attribute_namespace), entity proxies (MaybeUnproxy), EnumeratorSpec. Location finders (find*Loc) belong to G1. Put helpers in MetaCommon.cpp R0 section, declarations in MetaEval.h shared-helpers section; MetaContext replaces the fork EvalFn/DiagFn callbacks (fail() for diagnostics).
  - 2026-12-02 18:03 w4: claimed (forced: coordinator assigned; R1-CONTRACT (the needed part of R1) is merged in r/integration)
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)
  - 2026-12-02 18:36 w4: commit c9b7056c96aa on r/r0-helpers (rebased on r/integration a1b8100147c7). MetaCommon.cpp compiles clean (standalone). No new test builtin: any BuiltinsMeta*.td change regenerates Builtins.inc, which Builtins.h includes, i.e. rebuilds most of clang in every R tree; verifying with a scratch clang plugin harness instead (/opt/clang-ti/scratch/w4/hp), lit coverage comes with the first group that uses the helpers. Decisions: template_arguments_of semantics per [meta.reflection.queries] (reference param -> object/function, class param -> template parameter object, else value; types de-aliased; CTSD gives converted args); Expression template args evaluated only in the classic evaluator (bytecode: nested evaluation is G6); desugarType keeps cv from inside aliases and canonicalizes elaborated tag types; findIterableMember skips out-of-line members (trunk has no fork MultDC chain; G3 decides); getOffsetOfBase takes the derived class (trunk CXXBaseSpecifier has no getDerived).
  - 2026-12-02 19:00 w4: status review: landed on ti/main d4a0ed9bcce4 (Land w4: R0-HELPERS; commits a40b8716d7b4 + lvalue-form fix), syntax-checked with ti-check against the wt-w4 build generated headers (the verifier build lacks R0-CORE .inc files: DiagnosticMetaInterface.inc missing); MetaCommon/Dispatch/Test/Predicates, ExprConstant, InterpBuiltinMeta ok. Not verified at runtime: the scratch plugin harness (/opt/clang-ti/scratch/w4/hp) never ran because no clang with the helpers was built; no lit test (no test builtin without a header batch: use the reserved generic test builtins later).
  - 2026-12-02 19:33 coordinator: status done: verified in ti-t002 (build ok; R1 tests, PCH/reflection, mangling, meta header pass)

#### R6 — R6 consteval blocks (rebase #188665)

- status: **review**, owner w4, branch `r/r6`
- layer: R
- files: `clang/include/clang/AST/DeclCXX.h`, `clang/lib/AST/DeclCXX.cpp`, `clang/include/clang/Basic/DeclNodes.td`, `clang/lib/Parse/ParseDecl*.cpp`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/test/Reflection/consteval-blocks/*`, `clang/docs/LanguageExtensions.md`, `clang/docs/ReleaseNotes.md`, `clang/include/clang/AST/ASTNodeTraverser.h`, `clang/include/clang/AST/Expr.h`, `clang/include/clang/AST/ODRDiagsEmitter.h`, `clang/include/clang/AST/RecursiveASTVisitor.h`, `clang/include/clang/AST/SemaProxy.h`, `clang/include/clang/Basic/DiagnosticASTKinds.td`, `clang/include/clang/Basic/DiagnosticParseKinds.td`, `clang/include/clang/Basic/DiagnosticSemaKinds.td`, `clang/include/clang/Parse/Parser.h`, `clang/include/clang/Sema/Sema.h`, `clang/include/clang/Sema/SemaProxy.h`, `clang/include/clang/Serialization/ASTBitCodes.h`, `clang/lib/AST/ASTImporter.cpp`, `clang/lib/AST/ByteCode/Compiler.cpp`, `clang/lib/AST/ByteCode/State.cpp`, `clang/lib/AST/DeclBase.cpp`, `clang/lib/AST/DeclPrinter.cpp`, `clang/lib/AST/ExprConstShared.h`, `clang/lib/AST/ODRDiagsEmitter.cpp`, `clang/lib/AST/ODRHash.cpp`, `clang/lib/AST/Randstruct.cpp`, `clang/lib/AST/StmtPrinter.cpp`, `clang/lib/CIR/CodeGen/CIRGenDecl.cpp`, `clang/lib/CIR/CodeGen/CIRGenModule.cpp`, `clang/lib/CodeGen/CGDecl.cpp`, `clang/lib/CodeGen/CodeGenModule.cpp`, `clang/lib/Index/IndexDecl.cpp`, `clang/lib/Parse/ParseDecl.cpp`, `clang/lib/Parse/ParseDeclCXX.cpp`, `clang/lib/Parse/ParseExprCXX.cpp`, `clang/lib/Parse/ParseTemplate.cpp`, `clang/lib/Parse/ParseTentative.cpp`, `clang/lib/Parse/Parser.cpp`, `clang/lib/Sema/SemaCodeComplete.cpp`, `clang/lib/Sema/SemaDecl.cpp`, `clang/lib/Sema/SemaExpr.cpp`, `clang/lib/Sema/SemaExprCXX.cpp`, `clang/lib/Sema/SemaLambda.cpp`, `clang/lib/Sema/SemaProxy.cpp`, `clang/lib/Sema/SemaStmt.cpp`, `clang/lib/Sema/SemaTemplateInstantiateDecl.cpp`, `clang/lib/Sema/TreeTransform.h`, `clang/lib/Serialization/ASTCommon.cpp`, `clang/lib/Serialization/ASTReaderDecl.cpp`, `clang/lib/Serialization/ASTWriter.cpp`, `clang/lib/Serialization/ASTWriterDecl.cpp`, `clang/lib/StaticAnalyzer/Checkers/WebKit/PtrTypesSemantics.cpp`, `clang/test/AST/cxx2c-consteval-blocks-ast-print.cpp`, `clang/test/Parser/cxx2c-consteval-blocks.cpp`, `clang/test/SemaCXX/cxx2c-consteval-blocks-compat.cpp`, `clang/test/SemaCXX/cxx2c-consteval-blocks.cpp`, `clang/tools/libclang/CIndex.cpp`, `clang/test/AST/cxx2c-consteval-blocks*`
- done when: c++26-milestone.md R6 acceptance
  - 2026-12-02 18:29 w4: claimed
  - 2026-12-02 18:36 w4: r/r6 = r/integration a1b8100147c7 + cherry-pick -x of PR #188665 (387f3898f51b, 2da74db4a22a, author Sirraide) + 16de1263faed (EvalProxy for consteval blocks; SemaProxy::getConstevalBlock() hook for R5/G4). 21 conflicts, all trunk-drift: kept both sides; ConstevalBlock cases moved to ExprConstShared.h; err_return_block_has_expr 3-way select; docs .rst->.md. Building (full rebuild: DeclNodes.td/Sema.h/Expr.h). Not ported: libc++ p3289 test (needs define_aggregate/annotate).
  - 2026-12-02 18:53 w4: Split: aba17e1537c6 = the AST/SemaProxy.h getConstevalBlock() virtual alone (for INF-HDRBATCH-1 to take unchanged); 3ecfd0c32b99 = EvalProxy for consteval blocks + tests. Build of r/r6 running (log /opt/clang-ti/scratch/w4/build8.log).
  - 2026-12-02 19:08 w4: On local branch w4 (wt-w4): b269a05876b9 + 4fef21b23d90 (PR #188665 cherry-picks) + df8d3b41d22a (EvalProxy for consteval blocks; PR test adapted: trunk diagnoses return {...} in void lambdas). getConstevalBlock() itself came via INF-HDRBATCH-1 (copy dropped). Syntax-checked: all 36 changed .cpp ok against generated headers containing ConstevalBlock (wt-w4/build tablegen of r/r6). Must land right after a tag (DeclNodes.td, Diagnostic*.td). Follow-up for INF-EFFECTS (w2): add SProxy.commitEffects() on success in Sema::BuildConstevalBlockDeclaration. R1-RAV overlaps RecursiveASTVisitor.h (R6 adds DEF_TRAVERSE_DECL(ConstevalBlockDecl)); coordinate after R6 lands.
  - 2026-12-02 19:09 coordinator: status review: landed by coordinator from w4 branch (w4 run ended); syntax-checked by w4 (36 files); tests in tag-tests.txt
  - 2026-12-02 19:09 w4: status review: landed on ti/main e2b025d0a805 (Land w4: R6), merge was clean over INF-HDRBATCH-1; syntax-checked (36 .cpp ok against generated headers with ConstevalBlock); not yet verified (tests in tag-tests.txt for ti-t002).

#### R9 — R9 iterating expansion statements (rebase #208877)

- status: **open**
- layer: R
- depends on: R6
- files: `clang/lib/Sema/SemaExpand.cpp`, `clang/lib/Parse/ParseStmt.cpp`, `clang/test/Reflection/expansion/*`

#### R10A — R10 stage A: adopt upstream #189410 (with prerequisites #246812, #247165) early: throw/catch/unwinding in the bytecode interpreter; cherry-picks with authorship, rebased onto r/integration

- status: **review**, owner w3, branch `w3`
- layer: R
- files: `clang/lib/AST/ByteCode/*`, `clang/test/AST/ByteCode/constexpr-exceptions*`, `clang/include/clang/AST/Decl.h`, `clang/lib/AST/Decl.cpp`, `clang/lib/Sema/AnalysisBasedWarnings.cpp`, `clang/lib/Sema/SemaFunctionEffects.cpp`, `clang/include/clang/Basic/DiagnosticASTKinds.td`, `clang/lib/AST/CMakeLists.txt`, `clang/test/AST/ByteCode/exceptions.cpp`, `clang/test/AST/ByteCode/cxx20.cpp`, `clang/test/AST/ByteCode/cxx23.cpp`, `clang/test/AST/ByteCode/invalid.cpp`
- done when: spikes/constexpr-exceptions.md stage A
  - 2026-12-02 17:05 coordinator: user 2026-12-02: staged; classic evaluator first (throw + uncaught-exception diagnostic)
  - 2026-12-02 19:10 w3: claimed (forced: cherry-pick of upstream #189410/#246812/#247165; ByteCode overlap with R6 (5 lines in Compiler.cpp/State.cpp) and INF-EFFECTS (Interp*.cpp) is upstream code in other functions; owners w4, w2 told)
  - 2026-12-02 19:21 w3: status review: landed ti/main 0e76f41d9524 (w3: e83270884315 #246812, f7faa372ae76 #247165, 976d6e69f9b5 + 3b73e4b93094 #189410 1/2+2/2; cherry-pick -x, author Timm Baeder). Conflicts all trunk drift: Compiler.cpp blockEndsInReturn next to RegisterLocalScope, compileDestructorBody keeps trunk DtorEpilogLabel with PR Body param; Reflect.h toDiagnosticString next to toAPValue. PR drops LocalScope::ExplicitlyDestroyed (#220253, redundant-Destroy optimisation) on purpose: kept. ti-check-td with Opcodes.inc+DiagnosticASTKinds.inc regenerated (scratch copy /opt/clang-ti/scratch/w3/ti-check-td-w3): all 29 ByteCode .cpp + Exceptions.cpp + Decl.cpp, AnalysisBasedWarnings.cpp, SemaFunctionEffects.cpp, ExprConstant.cpp, ASTContext.cpp, ASTReaderDecl.cpp, MetaDispatch.cpp, 2 ByteCode unittests ok, 0 warnings. Clang-wide: Decl.h, DiagnosticASTKinds.td (landed right after ti-t002). Not yet verified: test/AST/ByteCode/exceptions.cpp, cxx20.cpp, cxx23.cpp, invalid.cpp (PR gates on C++26 && -fcxx-exceptions).
  - 2026-12-02 19:22 coordinator: status review: landed ti/main 0e76f41d9524 (upstream #246812, #247165, #189410 cherry-picked, author kept); tests AST/ByteCode/exceptions,cxx20,cxx23,invalid in t003

#### R10B — R10 stage B: catch in the classic evaluator (unwinding with destructors)

- status: **dropped**
- layer: R
- depends on: R10A
- files: `clang/lib/AST/ExprConstant.cpp`, `clang/test/SemaCXX/constexpr-exceptions*`
  - 2026-12-02 17:35 coordinator: status dropped: user 2026-12-02: no constexpr exceptions in the classic evaluator (upstream will not take them there); bytecode only

#### R10C — R10 stage C: our additions on the bytecode interpreter: uncaught-exception diagnostic with what(), metafunction failures thrown from the evaluator-independent core; classic evaluator reports a clear hard error (no exceptions there)

- status: **claimed**, owner w3, branch `w3`
- layer: R
- depends on: R10A
- files: `clang/lib/AST/ByteCode/*`, `clang/test/AST/ByteCode/constexpr-exceptions*`, `clang/lib/AST/Meta/MetaEval.h`, `clang/lib/AST/Meta/MetaDispatch.cpp`, `clang/lib/AST/Meta/MetaTest.cpp`
  - 2026-12-02 17:05 coordinator: user 2026-12-02: bytecode exception support follows upstream: adopt open PR #189410 when it helps; no parallel implementation
  - 2026-12-02 17:32 coordinator: prior-art: adopt upstream #189410 together with its prerequisites #246812 and #247165.
  - 2026-12-02 19:30 w3: claimed

#### R10D — R10 stage D: P3378 constexpr exception types (libc++), P3560 std::meta::exception from metafunctions

- status: **open**
- layer: R
- depends on: R0, R10C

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
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)

#### G2 — G2 predicates

- status: **open**
- layer: R
- depends on: R0, R1
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)

#### G3 — G3 members, scopes, templates

- status: **open**
- layer: R
- depends on: R0, R1
  - 2026-12-02 17:32 coordinator: PORT FROM brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): 43fcdbff, ab125a55, 3fd186d6, 96d0fc0d, a80384de (has_parent, member queries); clang-p2996 fixes #297 #305 #307 #324 #353.
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)
  - 2026-12-02 18:50 coordinator: retro-1 (w4): follow the standard where the fork disagrees (template_arguments_of yields values/objects for non-type arguments); members_of needs a DeclContext chain for out-of-line members that trunk lacks

#### G4 — G4 access contexts

- status: **open**
- layer: R
- depends on: G2, G3
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)

#### G5 — G5 types, traits, layout

- status: **open**
- layer: R
- depends on: G6
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)

#### G6 — G6 substitute, extract, reflect_constant

- status: **open**
- layer: R
- depends on: R0, R1
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)

#### R5 — R5 define_aggregate, define_static_*, reflect_constant_array/string

- status: **open**
- layer: R
- depends on: G6, R6
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)

#### R7 — R7 annotations (rebase #166287) + annotations_of(_with_type)

- status: **open**
- layer: R
- depends on: R1, G3, G6
  - 2026-12-02 17:32 coordinator: PORT FROM brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): 954c3dae (annotations_of_with_type), on top of upstream #166287.
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)

#### R8 — R8 parameters (P3096)

- status: **open**
- layer: R
- depends on: G3
  - 2026-12-02 17:32 coordinator: PORT FROM brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): parameter-query commits (see prior-art.md §4 G3/G5/R8 row).
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)

#### R11 — R11 P4101 consteval-only values

- status: **open**
- layer: R
- depends on: R1
  - 2026-12-02 17:32 coordinator: REFERENCE brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): 25fef1b0 (consteval variable mark, escalation, odr-use, CodeGen of null info); map the p2996 type bit to our P4101 walk.
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)

#### R12 — R12 __builtin_constexpr_diag (constexpr_print_str family)

- status: **open**
- layer: R
- depends on: R0
  - 2026-12-02 17:32 coordinator: PORT FROM brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): 386ef2ef + b451ec14 + f5231523 (__builtin_constexpr_diag, libc++ <debugging>, tests); add GCC kind|16 and data()/size() arguments. 0.5 -> 0.25 d
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)

#### R4 — R4 <meta> consolidation and the fork's libc++ tests

- status: **open**
- layer: R
- depends on: G1, G2, G3, G4, G5, G6, R5, R2B

#### R13 — R13 modules/PCH sweep for reflection

- status: **open**
- layer: R
- depends on: R4, R6, R7, R9, R11

#### R-I1 — C++26 integration and acceptance (library tests, GCC reflect tests out of tree on the bytecode interpreter (the default))

- status: **open**
- layer: R
- depends on: R13, R10D
  - 2026-12-02 17:05 coordinator: user 2026-12-02: GCC g++.dg/reflect tests out of tree only; 90% is a reference value: classify each failure (missing feature / different valid diagnostic / bug), do not gate on the number

#### R-DRIVER — Driver forwards -freflection to cc1 (trunk: CC1-only; clang -freflection is accepted and dropped)

- status: **review**, owner w3, branch `w3`
- layer: R
- files: `clang/include/clang/Options/Options.td`, `clang/lib/Driver/ToolChains/Clang.cpp`, `clang/test/Driver/reflection*`, `clang/test/Driver/reflection.cpp`
- done when: clang -std=c++26 -freflection -### shows -freflection in cc1; test
  - 2026-12-02 15:35 coordinator: added
  - 2026-12-02 19:23 w3: claimed (forced: NAT-LOAD is landed (review); one added line in Clang.cpp away from the token-injection block; Options.td unchanged)
  - 2026-12-02 19:24 w3: status review: landed ti/main c8293a4aed32 (w3 31bb887c0a2e): Clang.cpp forwards last of -freflection/-fno-reflection for C++ inputs (next to -fcoro-aligned-allocation); Options.td unchanged (already ClangOption). Test clang/test/Driver/reflection.cpp (on, last-wins both ways, off, C input not forwarded, C++23 rejected by cc1). ti-check Clang.cpp ok; test not yet run (needs t003 build).
  - 2026-12-02 19:24 coordinator: status review: landed ti/main c8293a4aed32; test Driver/reflection.cpp in t003

#### R-PROXY-AUDIT — Audit every mandated constant-evaluation site for a SemaProxy (the upstream consteval-block PR evaluated without one; fixed in R6)

- status: **open**
- layer: R
- done when: list of sites in the ticket; missing proxies added with a test each
  - 2026-12-02 18:50 coordinator: added

#### G6-NESTED — Design: evaluate an expression from inside a running bytecode evaluation (MetaContext::evaluate(Expr)): needed by expression template arguments, invoke/invoke_info, reflect_invoke-like features

- status: **open**
- layer: R
- depends on: R0-CORE
- done when: design note in architecture.md + prototype test
  - 2026-12-02 18:50 coordinator: added
  - 2026-12-02 18:51 coordinator: shared design with NAT-INVOKE (evaluation nested inside a running bytecode evaluation, from native invoke) - w1/w4

### T — Token injection features (T1-T4, T6, T7) on T0 + R

#### T1-VALUES — T1 token_sequence values: ReflectionKind::TokenSequence, ^^{ } literals (CXXTokenSequenceExpr), interpolation \(e) $name ${e}, token/token_kind, +=, tokenize/id (TokenInjectionSema services)

- status: **open**
- layer: T1
- depends on: INF-SEQ, INF-EFFECTS, R1, R0, T0-NODES
  - 2026-12-02 17:32 coordinator: PORT FROM brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): ExprConstant.cpp:23727 StringizeTokenSequence (+4edc68f1), :23839 MakeIdentifierTokenSequence, :23874 MakeStringLiteralTokenSequence (+472b6179), :23951-24248 InterpolateValueTokens (+97abd427), MetaPunctuators.def, ExprConstantMeta.cpp:~4820-4865 tokenize, SemaReflect.cpp:1425-1530 ActOnTokenSequenceInterpolation, 373fe1ab (captures in interpolations at instantiation). Into Meta/MetaTokens.cpp on the R0 core; token creation via TokenInjectionSema. ~ -1 d
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)

#### T1-INJECT — T1 queue_injection and the drain after consteval blocks (class, block, namespace scope; define_outside), immediate_injection, injection notes

- status: **open**
- layer: T1
- depends on: T1-VALUES, INF-PARSER, INF-LOC, R6
  - 2026-12-02 17:32 coordinator: REFERENCE brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): drain point ParseDeclCXX.cpp:1157; XRay3D namespace_inject. Our semantics unchanged (several declarations per sequence allowed).
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)

#### T1-MODDECL — Reject module and import declarations in injected tokens (续八/续九)

- status: **open**
- layer: T1
- depends on: T1-INJECT
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)

#### T2-CALL — T2 raw-token macro calls name!(...): recognition at statement/declaration/member/expression starts, expansion as an annotation token (parse cache), tentative-parse rule

- status: **open**
- layer: T2
- depends on: T1-INJECT
  - 2026-12-02 17:32 coordinator: PORT FROM brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by) (PARSER ONLY): ParseReflect.cpp:604-983 (ParseMacroInvocation, ParseDeclMacroInvocation, isStartOfStmtMacroInvocation, ParseStmtMacroInvocation, qualified calls, explicit template args), :1131-1243 raw argument capture, :1392 makeInvocationTerminator; not parenthesizeDoExpression. Revzin's Sema (__macro functions, typed params, overloading) is a different model: ours stays.
  - 2026-12-02 17:37 coordinator: owner 2026-12-02: macro arguments never evaluated before the macro runs (tokens only); declaration form consteval name!(params) = impl; (params for overload resolution only; first param with this = receiver macro; reflection of the macro = reflection of impl). milestones-r1 续二十七

#### T2-RECV — T2 receiver form expr.name!(...), -fmacro-lookup=

- status: **open**
- layer: T2
- depends on: T2-CALL
  - 2026-12-02 17:32 coordinator: PORT FROM brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by) (parsing parts): ParseReflect.cpp:654 ParseMemberMacroInvocation, 032eb7b0, bc3916d9. Our receiver semantics stay.
  - 2026-12-02 17:37 coordinator: owner 2026-12-02: receiver macro = first parameter written with this in consteval name!(this T& self, ...) = impl; (续二十七)

#### T2-OPER — T2 expression and operator macros, macro rounds, namespace macros, packs, mangling

- status: **open**
- layer: T2
- depends on: T2-RECV
  - 2026-12-02 17:32 coordinator: PORT FROM brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by) (parsing parts): 032eb7b0 (member/operator macros), 1a9487ca (packs), :1466-1593 ParseExpressionMacroExpansion (speculative mode), mem-initializer macros :1594-1745.
  - 2026-12-02 17:37 coordinator: owner 2026-12-02: no evaluated-once parameters (an && -like macro must be able to short-circuit); do not port Revzin typed __macro parameters

#### T3-INST — T3 injection at template instantiation (S2 design A), new placeholder Stmt kind

- status: **open**
- layer: T3
- depends on: T1-INJECT, T0-NODES
  - 2026-12-02 17:32 coordinator: REFERENCE brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): SemaTemplateInstantiate.cpp:4121-4133, d371d652 (pending injections as dependent bases so this->name works), b8d1153a, 96c8e07c (depth-0 space), b3c4b8a7. Same idea as our design A.

#### T3-DEPMAC — T3 dependent macro calls and rest-of-block deferral

- status: **blocked**
- layer: T3
- depends on: T3-INST, T2-CALL
  - 2026-12-02 17:05 coordinator: status blocked: design pending: macro calls in templates under discussion on the GCC side (milestones-r1 续二十五: [:M:]!(...), expr.[:M:]!(...), P::m!(...), lookup of deferred regions, closing-bracket rule); do not start
  - 2026-12-02 17:32 coordinator: REFERENCE brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): ParseDeferredMacroArguments ParseReflect.cpp:1244-1360 (design pending anyway).
  - 2026-12-02 17:37 coordinator: still blocked: rules decided on the GCC side (续二十五, 续二十六) but the GCC notes are not passed on yet

#### T4-DEC — T4 decorators: @ lexing (not ObjC), @name/@(expr)/@m{...}, runs on classes/functions/variables, decorator_result, order, multi-declarator error

- status: **open**
- layer: T4
- depends on: T1-INJECT

#### T4-ADD — T4 class-level additive work: add_members, add_base (INF-MUT), annotate, work queue (on_class_completing, on_derived), on_finalize (non-layout additions after completion)

- status: **open**
- layer: T4
- depends on: T4-DEC, INF-MUT, R7
  - 2026-12-02 17:32 coordinator: IDEAS brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): cd3837f1 (inject_members callback), e5f7e74d, a80384de.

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
  - 2026-12-02 17:32 coordinator: PORT FROM brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): 256273a7, Sema::DumpTokenExpansion (-fdump-macro-expansions); wording to our spec.

#### T6-SEQ — T6 token sequences and injected-token annotation tokens in PCH/modules

- status: **open**
- layer: T6
- depends on: T1-VALUES, R13
  - 2026-12-02 17:32 coordinator: PORT FROM brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): 69f5c3f5 (token sequences and macros in PCH); our annotation kinds and DeclIDs.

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
  - 2026-12-02 17:32 coordinator: PORT FROM brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): declaration_of commits, resolveCloneSource.

#### T4-HASH — Content hash in the symbol names of added members (milestones-r1 续二十三): Itanium abi_tag carrying a hash of the added declaration tokens; implement the GCC specification and pin its test vectors so Clang and GCC objects merge added members (Itanium only)

- status: **blocked**
- layer: T4
- depends on: T4-ADD
- done when: GCC test vectors pass; mixed GCC/Clang link test of an added member
  - 2026-12-02 17:05 coordinator: added
  - 2026-12-02 17:05 coordinator: status blocked: waits for the GCC specification with test vectors (IMPLEMENTATION_NOTES Symbol names of added members); coordinator passes it on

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
  - 2026-12-02 18:07 coordinator: record once the baseline of upstream clang tests failing with the bytecode interpreter as default (~35 expected); fix only those our code or libc++ <meta> hits

#### TST-STAGE2 — Stage-2 clang built by our clang with all options; an external project

- status: **open**
- depends on: R-I1, T4-ADD

#### TOOL-PRINT — Tooling hardening for ^^, splices, ^^{ }, name!(...), decorators: AST printing/dumping, ASTImporter, matchers, libclang, clang-format, clangd (sources: Revzin 2b577e74 3ae1eaa2 47332dcb c12d2dd2; spwn02 cxx29-epic-close; XRay3D 62add60fc2a)

- status: **open**
- layer: tooling
- depends on: T1-VALUES, T2-CALL
  - 2026-12-02 17:32 coordinator: added

#### TST-ORACLE — Oracle script: compile the same source with the GCC fork (/opt/p3294/install-rel*) and our clang, diff mangled symbols and diagnostics; one invocation per test group

- status: **open**
- layer: tooling
- files: `clang/utils/token-injection/oracle.sh`
- done when: script committed, used on R1 mangling tests
  - 2026-12-02 18:50 coordinator: added

#### FIX-T002-SKEL — ti-t002: TokenInjection/infra/skeleton.cpp fails: nohooks run reports "cannot take address of consteval function __builtin_meta_test_int outside of an immediate invocation" (line 25) - interplay of INF-SKEL test with R0-CORE meta builtins

- status: **open**
- layer: T0
- done when: details: /opt/clang-ti/logs/t002-failures.log (lit -v on ti-t002); verifier binary /opt/clang-ti/wt-infra/build/bin/clang is ti-t002, usable for reproducing
  - 2026-12-02 19:32 coordinator: added

#### FIX-T002-R6 — ti-t002: Reflection/consteval-blocks/consteval-blocks.cpp and SemaCXX/cxx2c-consteval-blocks.cpp fail (-verify mismatches)

- status: **open**
- layer: R
- done when: details: /opt/clang-ti/logs/t002-failures.log (lit -v on ti-t002); verifier binary /opt/clang-ti/wt-infra/build/bin/clang is ti-t002, usable for reproducing
  - 2026-12-02 19:32 coordinator: added

#### FIX-T002-NAT — ti-t002: TokenInjection/native/load.cpp, load-errors.cpp, session.cpp: clang -cc1 exits 70 with no output (crash?) at the first cc1 RUN line after building the .so

- status: **claimed**, owner w1, branch `w1`
- layer: T5
- done when: details: /opt/clang-ti/logs/t002-failures.log (lit -v on ti-t002); verifier binary /opt/clang-ti/wt-infra/build/bin/clang is ti-t002, usable for reproducing
  - 2026-12-02 19:32 coordinator: added
  - 2026-12-02 19:33 w1: claimed (forced: fix first (coordinator); INF-DIAGCKPT paused)

#### FIX-T002-BC — ti-t002: AST/ByteCode/cxx20.cpp, cxx23.cpp, invalid.cpp fail; check whether they are the bytecode-default baseline (our default flip) or need R10A (landed after t002); re-run on ti-t003

- status: **claimed**, owner w3, branch `w3`
- layer: R
- done when: details: /opt/clang-ti/logs/t002-failures.log (lit -v on ti-t002); verifier binary /opt/clang-ti/wt-infra/build/bin/clang is ti-t002, usable for reproducing
  - 2026-12-02 19:32 coordinator: added
  - 2026-12-02 19:33 w3: claimed

### WIN — Windows host (later; design now)

#### WIN-DESIGN — Windows-host section in architecture.md: DLL loading and naming, export of callbacks (C table, no interposition), build configuration (no BUILD_SHARED_LIBS with MSVC), paths, temp files, process spawning

- status: **done**, owner coordinator
  - 2026-12-02 17:06 coordinator: status done: architecture.md section 11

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

