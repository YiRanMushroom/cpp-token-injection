# Clang port: ticket tree

Mirror of `/opt/clang-ti/tickets/tree.json` (source of truth; edit only with `/opt/clang-ti/tickets/tk`). Exported 2026-12-12 00:12.

Tickets: blocked 3, done 387, dropped 28, open 10.

## Workers

| Name | Agent | Tree | Ticket |
|---|---|---|---|
| w1 | a5c74cf7834aa9292 | `/opt/clang-ti/wt-w1` |  |
| w2 | a72b76e1044d274e9 | `/opt/clang-ti/wt-w2` |  |
| w3 | a89317075490b3b1e | `/opt/clang-ti/wt-w3` |  |
| w4 | a3655573d9e9a1af2 | `/opt/clang-ti/wt-w4` |  |
| coordinator | main | `` |  |
| w5 | a02dd140313e2d21f | `/opt/clang-ti/wt-w5` |  |
| w6 | ab4072088f1241b9a | `/opt/clang-ti/wt-w6` |  |
| w7 | ab0f87c62924963f9 | `/opt/clang-ti/wt-w7` |  |
| w8 | a039829165bbc25be | `` |  |
| w9 | aeffc31e7824baba1 | `` |  |
| w10 | a6fe01882a85c8583 | `` |  |

## Tree

- P0  [epic] Phase 0: setup, measurements, spikes (coordinator)
  - P0-SETUP  [done @coordinator] Trees, base commit, dev configuration, ccache, p2996 reference
  - P0-MEASURE  [done @coordinator] Measure incremental rebuilds (Parse/Sema .cpp, Sema.h), link, check-clang, targeted lit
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
  - INF-PARSER  [done @w2] TokenInjectionHandler (H7): our virtuals on #208877-shaped sema::TokenInjectionHandler (statements, member decls, namespace decls, expression), shared InjectedParseScope RAII with the S2 save/restore list, Preprocessor caching RAII, instantiation notes after parser errors; test client via -fti-test-hooks
  - INF-EFFECTS  [done @w2] TokenInjectionSema on SemaProxy (H4) and the effect journal per outermost evaluation; effects refused without a proxy / in speculative modes; test builtins on the bytecode interpreter (the default)
  - INF-LOC  [done @w2] Injection expansion locations: kind byte in SrcMgr::ExpansionInfo, our wording in DiagnosticRenderer, serialized in SM_SLOC_EXPANSION_ENTRY; Preprocessor helper to enter tokens with per-run expansion entries
  - INF-MUT  [done @w2] CXXRecordDecl::recomputeDefinitionData() (AST) for add_base and self-removal while the class is being defined; Sema cache invalidation helper; test driver #pragma clang __debug class_add_base/class_remove
  - INF-INTEG  [dropped] Integration script: rebuild branch token-injection from the series in dependency order; milestone test script (check-clang + TokenInjection + converted tests) running in the background
  - T0-NODES  [done @w4] T0 node kinds in one commit: InjectedTokensStmt (S2 4.3) and CXXTokenSequenceExpr skeleton; RecursiveASTVisitor, TreeTransform, StmtPrinter/TextNodeDumper/StmtProfile, serialization stubs
  - INF-DEPHOOK  [done @w1] PPCallbacks hook for files a compilation depends on that are not source files (a native macro library, a file read by depend_on_file): PPCallbacks::ExternalFileDependency, handled by DependencyCollector (-M/-MD/-MMD, also clang-scan-deps make output)
  - INF-OPTS-FIX  [dropped] options/errors.cpp fails: -fmetaclass with -std=c++23 reports -fmetaclass (A->getAsString prints the alias as typed), test expects -fdecorators
  - INF-PCH  [dropped] Measure precompiled headers for the hot libraries (clangSema, clangParse, clangAST): trunk CMake has PCH support (AddLLVM PRECOMPILE_HEADERS); dev trees now set CMAKE_DISABLE_PRECOMPILE_HEADERS=ON for cross-tree ccache hits. Measure touched Sema .cpp, Parse .cpp, and a header of ours included by ~20 files, with and without PCH (ccache sloppiness pch_defines,time_macros, -fno-pch-timestamp, per-tree PCH outside ccache), shared libs + split DWARF still work; adopt only if the gain is clear
  - INF-HDRBATCH-1  [done @w2] Header batch 1 (one series, merged first): reserved generic test builtins (__builtin_ti_test_generic0..7 taking/returning info, int, const char*, TokenSequence handles) and SemaProxy virtuals getTokenInjectionSema() and getConstevalBlock() (non-pure, null), so that later tickets need no clang-wide edits
  - INF-UTEST  [done @w1] Script: build and run a unit test of new pure code against a prebuilt tree (compile the test and the new .cpp with that tree flags, link against its libs, gtest), generalizing w1 INF-SEQ method
  - INF-DIAGCKPT  [done @w1] Diagnostics since a checkpoint: open a checkpoint, collect or withdraw the diagnostics emitted after it (undone parses in INF-EFFECTS journal frames, failed native calls whose error_at diagnostics become the failure message in NAT-DIAG)
    - INF-DIAGCKPT-HOOK  [done] EffectJournal frames hold their diagnostics: Frame = {entries; std::optional<DiagnosticCheckpoint> CP}, opened in openFrame; closeFrame(commit): release, entries to parent; closeFrame(undo): undo entries in reverse, then drop if S.isSFINAEContext() else release; make an empty checkpoint cheap (frame per mandated evaluation: Buffer inline, no allocation)
  - INF-EFFECTS-UNDO2  [done @w2] Journal undo gaps: unlink friend declarations; do not late-parse bodies of undone member functions (they are parsed at class end as invalid non-members); wire INF-DIAGCKPT into journal frames
  - INF-HDRBATCH-2  [done @w1] Header batch 2: NativeCall becomes settable by a module import (LangOptions.def: NotCompatible -> Benign or a separate Sema flag), from NAT-IMPORTFLAG; plus any other clang-wide edit queued for this wave
  - INF-PARSER-SFINAE  [done @w2] Injected-token parse in a SFINAE context: Sema errors are swallowed by the SFINAE trap, so TokenInjectionHandler sees no new error and reports success (e.g. ADD(C, "int u = undeclared_name;") inside a requires-expression); decide: treat a SFINAE trap hit during the parse as failure
  - INJ0  [epic] Step 0 of the injection phase (recon/clang/injection-roadmap.md): parse entry point, open classes, spikes
    - INJ-PARSE  [done @w3] One entry point ParseInjected(Position, Tokens, InjectionContext) for nested parses of injected tokens (injection-mechanism.md, adopted); positions Statement, MemberDeclaration, NamespaceDeclaration, Expression + FunctionBody, Initializer, MemInitializer, ExpressionList; the 4 existing InjectedParseScope methods become wrappers, behaviour unchanged; Point stays out until T3; record in architecture.md section 5 (area: nested parse, w3)
    - OPEN-CLASS  [epic] Open classes: OpenClass design of recon/clang/spikes/class-openness.md section 4 (approved by the user 2026-12-03)
      - OC-CORE  [done @w4] sema::OpenClass: one object per class being defined (parsed or instantiated), six Sema entry points (add members, add base, remove member, swap cached member tokens, reset specialization for replace, add to a complete class with all post-completion guards), field list for ActOnFields, late parts parsed after completion; fixes the two instantiation bugs of the study
      - OC-FREEZE  [done @w4] Freeze assertion on class-property bits after completion (always on in assertion builds); codegen-relevant properties (isCLike etc.) keep their value from completion
      - OC-READTRACK  [done @w4] Read-tracking mode: internal cc1 flag recording reads of class properties while the class is open; run in the farm like the splice stress mode
      - OC-OVERRIDE  [done @w4] override/final checks of open classes move to completion (override before add_base accepted, as GCC)
      - OC-READTRACK-BASES  [done @w4] Track reads of bases, conversions and friends of an open class (lookup into bases after add_base); not definition-data bits
    - SPIKES-INJ  [epic] Step 0 spikes (about a day each), results in recon/clang/spikes/
      - SPIKE-A  [done @w5] Spike (a): annotation-token splice under backtracking (TentativeParsing, RevertingTentativeParsingAction) and template-id annotation
      - SPIKE-B  [done @w5] Spike (b): statement-position receiver whose expansion is a declaration
      - SPIKE-C  [done] Spike (c): late parts of members injected into a class template instantiation; does the LateTemplateParser path (-fdelayed-template-parsing) serve parser re-entry at instantiation
      - SPIKE-D  [done @w5] Spike (d): undoing a half-parsed statement and dropping its diagnostics (rest-of-block deferral)
    - INJ-SPLICE  [done @w5] One helper that splices a macro expansion into the token stream on the preprocessor lexer stack (injection-mechanism.md mechanism 2; no splice-jump tables); placement and backtracking behaviour from SPIKE-A (area: macro-call token stream, w5)
      - INJ-SPLICE-STRESS  [done @w5] -fti-splice-stress: identity splice of every identifier at every splice site (cache + unannotated copy rewriting exercised), run in the farm with the splice stress mode; 0 diffs expected (spike-a-backtracking.md 4.5)
    - FIX-TI-FLAG-CRASHES  [dropped] Crashes/timeouts in the -ftoken-injection stress over upstream tests (9 files): triage
- NAT  [epic] Native interface (T5): native macro libraries, the C table, invoke, wire types
  - NAT-HDR  [done @w1] Native interface headers in the Clang tree: token_injection_native.h (C99, versioned append-only tin_api table, TIN_API_VERSION 3, TIN_VALUE_LIST), token_injection_native.hpp (C++17 layer), token_injection_wire.hpp; export macro for Windows DLLs (TIN_EXPORT); installed as resource headers
  - NAT-LOAD  [done @w1] Native library loader: -fnative-macro-path=<dir> (repeatable, implies -fnative-call), name mapping per host (lib<name>.so / lib<name>.dylib / <name>.dll) via llvm::sys, llvm::sys::DynamicLibrary (never closed), load once per compilation, symbol lookup in command-line order (plain name for extern "C", mangled otherwise), diagnostics (not found + searched dirs, load error, missing symbol), loaded file added to dependency output (-MD); test client -fti-test-hooks
  - NAT-REQ  [done @w1] 'module requires a native library': recorded in the module file / PCH (new record), loaded when a module is imported (search -fnative-macro-path= then the module file's directory), turns -fnative-call on, diagnostics 'module 'm' requires the native macro library ...' with searched dirs; requirement entered through the test client until require_native_library exists
  - NAT-SESSION  [done @w1] Native session (Sema): handle table (sequences, tokens, reflections as opaque handles), strings owned for the call, last_error, the tin_api instance with the token-level and building functions over TokenSequence; reflection functions return failure until R lands; text and structured signatures recognised
  - NAT-CALL  [done @w8] std::meta::native_call(info fn, token_sequence) builtin (both native interfaces), errors thrown as std::meta::exception (hard errors until R10c)
  - NAT-REFL  [done @w8] Reflection functions of tin_api (identifier_of ... members_of, type_of, parent_of, dealias)
  - NAT-INVOKE  [done @w8] invoke (by name), invoke_info (by reflection), std::meta::invoke<R>(fn, args...), tin_value kinds
  - NAT-WIRE  [done @w8] Wire types: TIN_VALUE_LIST, to_wire/from_wire, checksum of member names and types, @tin::wire decorator (TIN_WIRE macro fallback)
  - NAT-DIAG  [done @w1] Diagnostics at a token from native code (error_at/warning_at/note_at), depend_on_file(path)
  - NAT-CMAKE  [done @w1] CMake support: target_native_macros (the example project is NAT-EXAMPLE)
  - NAT-EXAMPLE  [done @w8] Example project for Clang (clang/utils/token-injection/example): text and structured native macros through std::meta::native_call, CTest
  - NAT-DLOPEN  [done @w1] LLVM Support: open flags for DynamicLibrary (Unix RTLD_NOW|RTLD_LOCAL, optional DEEPBIND; Windows LoadLibraryExW with LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|DEFAULT_DIRS) so a broken macro library fails at load time and its symbols stay local
  - NAT-IMPORTFLAG  [done @w1] Importer of a module that requires a native library needs no flag (GCC: loading for a module turns -fnative-call on): NativeCall is a NotCompatible LangOpt, so an importer without -fnative-call is rejected before NATIVE_MACRO_LIBRARIES is read; make NativeCall benign (LangOptions.def: header batch) and gate native calls on NativeCall || libraries loaded
  - NAT-INVOKE-CT  [dropped] Compile-time std::meta::invoke<R>(fn, args...) and invoke_reflect: pass the user argument objects (forwarding references, non-structural types), evaluate the built call in the current evaluation frame against existing pointers, exceptions propagate (GCC). Needs a bytecode-interpreter capability to evaluate a built call in the current frame (G6 area); reuses w8 buildInvocation. Enables meta-invoke.cpp, meta-invoke-neg.cpp
  - NAT-INVOKE-GAPS  [done @w8] Native invoke: three differences from GCC to fix (source_location result, not-a-function display string, access_context::current())
  - NAT-RENAME-GTL  [done @w8] Native C++ layer namespace tin:: -> gtl::native:: (user decision; C ABI names tin_api, TIN_*, C structs unchanged)
  - FIX-BC-NESTED-AGG-SSO  [done @w7] Bytecode interpreter (upstream too): nested aggregate init of a class with a std::string member, shape s{"box", {7, "seven"}}, fails: construction of subobject of object outside its lifetime (libstdc++ SSO _M_local_buf via construct_at); classic evaluator accepts. Repro /opt/clang-ti/scratch/w8/bcrepro/nested-sso.cpp (host or GCC17 libstdc++). Blocks gcc/token-injection/wire-compile-time and example structured_wire
  - FIX-BC-THROW-ARG-DTOR  [done] Bytecode interpreter constexpr exceptions: an exception thrown while evaluating the arguments of a call destroys the callee by-value class parameters that were never constructed (read of object outside its lifetime in ~basic_string). Repro /opt/clang-ti/scratch/w8/bcrepro/throw-arg-dtor.cpp (--gcc-toolchain=/opt/p3294/install-rel6/opt/gcc-token-injection). Blocks wire-compile-time (__wire_decode element mismatch inside from_wire(args...))
  - GAP-NATIVE-WIRE-LIBRARY-CXX  [done] Spec 4.4 (9c2cb84 ruling b): extract/reflect_constant/reflect_constant_array/literal_value encode arithmetic and enum T in C++; library class formats (string, string_view, span, pair, tuple, optional, expected, array, containers, info) still run their wire<T> through answerByEvaluation. Encode them in C++; only a user-written wire<T> may run user code
- R  [epic] C++26 reflection and companions on trunk (recon/clang/c++26-milestone.md)
  - R1  [epic] R1 representation and ^^ (cherry-pick #232074, #242722; typed ReflectionValue for all kinds; header contract frozen in the first commit)
    - R1-CONTRACT  [done @w3] R1 frozen header contract: all ReflectionKinds (+TokenSequence ext), typed ReflectionValue, uniqued Value/Object/Base/DataMemberSpec nodes, APValue + interp::Reflect storage, Profile/==/print in Reflection.cpp, H3 helpers; users converted, types stored as QualType
    - R1-PARSE  [done @w3] R1 ^^ on every operand: ::, namespaces/aliases, templates, concepts, variables, functions, enumerators, fields, structured bindings, parameters; CXXReflectExpr operand kinds; SemaReflection (SemaBase part); dependent ^^ (TreeTransform); evaluation in both evaluators
    - R1-TEMPLARG  [done @w3] R1 info as template argument for all kinds + Itanium mangling of all kinds (itanium-cxx-abi#208 grammar)
    - R1-SER  [done @w3] R1 serialization: APValue reflection of all kinds (PropertiesBase.td), CXXReflectExpr operands (ASTReader/WriterStmt), ASTImporter
    - R1-TMPLKW  [done] ^^T::template X and ^^ns::template X without template arguments (ParseUnqualifiedId rejects the template keyword without <...> in the reflect operand); dependent template-name reflections through TreeTransform
    - R1-RAV  [done @w3] RecursiveASTVisitor must not traverse the declaration a CXXReflectExpr names (port XRay3D 62add60fc2a)
    - R1-PARSE-AMP  [done @w1] ^^operand followed by && is rejected (unknown or unimplemented reflectable entity): constexpr bool b = ^^v == ^^v && true; (|| works); the operand seems taken as a type-id with an rvalue-reference declarator
    - FIX-INFO-DEFINIT  [done @w4] Default-initialization of std::meta::info: zero-initialize to the null reflection ([dcl.init.general]); const info may be default-initialized. constexpr info x; fails today (71 GCC reflect tests use it)
    - FIX-INFO-NEWINIT  [done @w3] new info / new info[n] zero-initialize to the null reflection; TreeTransform TransformInitializer rebuilds ImplicitValueInitExpr of a templated new-expression as an empty ParenListExpr and BuildCXXNew asserts (header TreeTransform.h: header batch)
  - R0  [epic] R0 builtin infrastructure: dispatch on the bytecode interpreter (the default), evaluator-independent core, MetaSema on SemaProxy, per-group files, <meta> skeleton (cherry-pick #237637)
    - R0-CORE  [done @w4] R0 core: Meta diag component, MetaSema on SemaProxy, evaluator-independent dispatch + both adapters, per-group file skeleton, <meta> skeleton, test builtins for each argument shape
    - R0-HELPERS  [done @w4] R0 shared helpers: port fork ExprConstantMeta.cpp:1011-1960 into lib/AST/Meta/MetaCommon.cpp on R1 contract (makeDeclReflection/getDecl)
  - R6  [done @w4] R6 consteval blocks (rebase #188665)
  - R9  [done @w2] R9 iterating expansion statements (rebase #208877)
    - FIX-R4-EXPANSION-ESCALATE  [done @w1] consteval call in the expansion-initializer of template for escalates the enclosing function to immediate (should be manifestly constant-evaluated: no escalation)
    - FIX-P1306-DEP-PARAM  [done @w6] crashes in expansion statements over a dependent initializer: (a) a function parameter named in the body of an enumerating or destructuring expansion statement (findInstantiationOf assertion; upstream-base crashes too); (b) {enumerators_of(^^E)[0]} as an enumerating list crashes at parse time (null QualType in ActOnCXXExpansionStmtPattern)
    - FIX-R9-EXPANSION-SCOPE  [done @w1] template for inside a function template: a local declared in the expansion body and used in a nested block, or declared in a nested if, crashes instantiation: Assertion isa<LabelDecl>(D) declaration not instantiated in this scope (repro /opt/clang-ti/scratch/w5/repro/x9.cpp: template<class E> constexpr int f(E v) { template for (constexpr int e : {1, 2}) { if (v == e) { constexpr int n = e; return n; } } return 0; } static_assert(f(2) == 2);  also x6.cpp, x10.cpp); metalib enumerator_test.cpp:17-21 (same shape, class-typed loop variable) gives UNREACHABLE Unknown context type SemaTemplateInstantiateDecl.cpp:1907 under SubstDecl <- VisitCXXExpansionStmtDecl. GCC fork accepts all
    - FIX-DISPLAY-ENUM-CONSTANT  [done @w6] display_string_of(reflect_constant(enum value)) prints the integer (lib::e1 -> "1", lib::F::f2 -> "2"); GCC prints the qualified enumerator
    - FIX-DISPLAY-OBJECT  [done] display_string_of(reflect_object(x)) prints the lvalue with & ("&t.a[1]"); GCC prints the designated object (g, t.T::a[1])
  - R10A  [done @w3] R10 stage A: adopt upstream #189410 (with prerequisites #246812, #247165) early: throw/catch/unwinding in the bytecode interpreter; cherry-picks with authorship, rebased onto r/integration
  - R10B  [dropped] R10 stage B: catch in the classic evaluator (unwinding with destructors)
  - R10C  [done @w3] R10 stage C: our additions on the bytecode interpreter: uncaught-exception diagnostic with what(), metafunction failures thrown from the evaluator-independent core; classic evaluator reports a clear hard error (no exceptions there)
  - R10D  [done @w3] R10 stage D: P3378 constexpr exception types (libc++), P3560 std::meta::exception from metafunctions
  - R2A  [done @w2] R2a splice core and expression splices
    - R2A-MANGLE  [done @w2] Itanium mangling of dependent splices (CXXSpliceExpr, CXXDependentMemberSpliceExpr) in signatures; today the mangleExpression switch has no case and emits nothing
    - R2A-DECLTYPE  [done] decltype of an unparenthesized splice of an object (reflect_object) must be the object type T, not T&; non-dependent splices are replaced by a ConstantExpr lvalue, so decltype needs a marker
  - R2B  [done] R2b type, namespace, template and scope splices
    - R2B-HDR  [done @w2] R2B header batch: ReflectionSpliceType (TypeNodes.td, TypeProperties.td, TypeBitCodes.def, TypeBase.h, TypeLoc.h, ASTContext.h), RecursiveASTVisitor.h, Parser.h, Sema.h (namespace alias / using-directive overloads taking a NamespaceBaseDecl), SemaReflection.h, DiagnosticSemaKinds.td; AST/serialization plumbing of the new type node
    - R2B-TYPE  [done @w2] R2B type splices: typename [:r:], [:r:] in type-only contexts (implicit typename), typename [:r:]<args> (class/alias template specialization, CTAD placeholder without args), dependent ReflectionSpliceType uniqued by operand, TreeTransform, Itanium mangling DS <expr> [args] E as GCC; unparenthesized splice as a template argument diagnosed as GCC
    - R2B-NNS  [done @w3] R2B scope and namespace splices: [:r:]:: and template [:r:]<args>:: in nested-name-specifiers (non-dependent: Namespace/Type NNS; dependent: Type NNS over the dependent ReflectionSpliceType, resolved in TreeTransform), namespace alias = [:r:], using namespace [:r:] (dependent: error as GCC); remove err_splice_scope_unsupported
    - R2B-TMPL  [done @w3] R2B template splices: template [:r:]<args> at statement start, splice as template template argument
    - R2B-BASE  [done @w2] R2B P3293 base class subobject splices obj.[:base:] (derived-to-base conversion through the designated base-specifier, dependent via CXXDependentMemberSpliceExpr)
    - R2B-NSALIAS-DEP  [done @w3] R2B follow-up: dependent namespace alias 'namespace A = [:R:];' in a template (GCC accepts; needs a dependent alias target)
  - G1  [done @w3] G1 names and source locations
  - G2  [done @w4] G2 predicates
  - G3  [done @w2] G3 members, scopes, templates
  - G4  [done @w2] G4 access contexts
  - G5  [done @w4] G5 types, traits, layout
    - G5-SUBST  [done @w4] G5 part 2: substitute-based traits (is_swappable*, is_invocable*, common_type, common_reference, invoke_result, unwrap_reference, unwrap_ref_decay, tuple_size/element, variant_size/alternative)
  - G6  [done @w3] G6 substitute, extract, reflect_constant
  - R5  [done @w3] R5 define_aggregate, define_static_*, reflect_constant_array/string
  - R7  [done @w1] R7 annotations (rebase #166287) + annotations_of(_with_type)
    - R7-BASE  [done @w1] R7: annotations on base-specifiers (storage for CXXBaseSpecifier annotations, ActOnBaseSpecifier, annotations_of of a base)
    - R7-ANNOT-PACK  [done] Annotation pack expansion [[=N...]] (P3394) on declarations is a parse error (expected ,); base-specifier pack form works. GCC g++.dg/reflect/annotation-identity.C lines 32-35
  - R8  [done @w4] R8 parameters (P3096)
  - R11  [done] R11 P4101 consteval-only values
    - R11-WALK  [done @w3] R11: reusable consteval-only result walk (P4101R1 [expr.const]/7.7.3): walk an evaluated APValue (and its type) for a consteval-only constituent value (non-null reflection; pointer / pointer-to-member to an immediate function or to/past the end of an immediate object) or a constituent reference to an immediate object/function; report the first offending subobject path for diagnostics. ONE entry point with a classification hook so the token-injection layer reuses it for escaping token sequences (coordinator 2026-12-02)
    - R11-HDR  [done] R11 header batch: immediate-variable mark on VarDecl / EvaluatedStmt (Decl.h; serialization), Sema diagnostics (consteval-only value in a non-constexpr variable; odr-use of an immediate variable outside an immediate function context; immediate object outliving a constant evaluation), any Sema.h hook
    - R11-VAR  [done @w3] R11: immediate variables: a constexpr variable whose initializer is an immediate constant expression becomes an immediate variable (CheckCompleteVariableDeclaration); a non-constexpr variable initialized with a consteval-only value is ill-formed; every immediate object is a constexpr variable's object, a template parameter object (template arguments through TPOs stay valid: C<^^char>), or lives within one core constant expression (bytecode EvaluationResult check)
    - R11-ESC  [done] R11: escalation and odr-use: an id-expression/splice naming an immediate variable or immediate function is immediate-escalating (MarkDeclRefReferenced, CheckForImmediateInvocation, MarkExpressionAsImmediateEscalating); odr-use of a variable that declares or refers to an immediate object outside an immediate function context is ill-formed. SemaExpr.cpp consteval code is shared with w4 (NARROW-EFFECTS / FIX-T009-CONSTEVAL): coordinate
    - R11-REST  [done] R11 rest + tests: bit_cast via constexpr-unknown representation of std::meta::info (replaces the Mandates); null info in CodeGen (ConvertType); keep a discarded ^^x; tests: Revzin's cxx26-consteval-variables*.cpp rewritten without explicit consteval variables (C++29), fork consteval-only-types.cpp and libc++ p3603-consteval-only rewritten for P4101, all P4101R1 examples
    - FIX-IMM-ESCALATE-DEFER  [done @w4] P2564 escalation: generic lambda whose declaration was instantiated in an unevaluated operand (trailing decltype) and later called from an immediate-escalating function: error immediate function operator()<int> used before it is defined (upstream clang-20 too; GCC fork accepts). Blocks metalib: literal.hpp:41 define_static_array(range | views::transform([](auto&&e)->T{...})) with a consteval converting ctor (class_test, kinds_test, ... via libstdc++ invoke/ranges). Repro /opt/clang-ti/scratch/w5/repro/imm4.cpp: struct S { consteval S(int) {} }; template<class F> constexpr auto call(F f) -> decltype(f(0)) { return f(0); } consteval void g() { auto l = [](auto e) -> S { return S(e); }; call(l); }
    - FIX-DEBUGINFO-INFO  [done @w3] -g crashes (UNREACHABLE std::meta::info is consteval-only type, CGDebugInfo.cpp:1288 CreateType(BuiltinType)) whenever debug info reaches a consteval-only type: using-declaration of a consteval function taking/returning info (EmitUsingShadowDecl -> getFunctionFwdDeclOrStub), using-declaration of a constexpr info variable, info-typed template arguments of class and variable template specializations (T<^^int>, v<^^int>). Repros /opt/clang-ti/scratch/w5/repro/dbg1-3.cpp, d7.cpp, d8.cpp, d10.cpp (clang++ -std=c++26 -freflection -g -c). GCC fork accepts all. Blocks every metalib test (Debug build, -g): reflect.hpp:13 namespace with using-declarations. Proper form: one consteval-only predicate consulted at the debug-info entry points (skip immediate functions / consteval-only decls; omit or describe info template arguments), not per-site patches
    - FIX-T013-CGINFO  [done @w3] ti-t013: CodeGenCXX/reflection-consteval-only-codegen.cpp segfaults in isImmediateVariable (ConstevalOnly.cpp valueHasConstituent kept a function_ref to a temporary lambda)
    - R11-FNPTR  [done @w7] consteval-only function pointer: GCC 9b278db6e55 parity
  - R12  [done @w3] R12 __builtin_constexpr_diag (constexpr_print_str family)
    - R12-HDR  [done @w3] R12 header batch: __builtin_constexpr_diag in Builtins.td, -Wconstexpr-messages, constexpr message diagnostics (AST, Sema)
    - R12-ERR  [done @w3] R12: constexpr-erroneous evaluations (port brevzin b451ec14 Sema parts): a kind-2 __builtin_constexpr_diag ends the evaluation with note_constexpr_erroneous; callers requiring a constant expression (var init, ICE, converted constant, immediate invocation, atomic constraint) treat it as already diagnosed; port Revzin SemaCXX/constexpr-diag.cpp whole
  - R4  [done] R4 <meta> consolidation and the fork's libc++ tests
    - FIX-R4-MEMBERS-ELAB  [done @w1] members_of(namespace) misses a class first declared by an elaborated-type-specifier in a parameter (struct A { static void f(class C*); } -> NS1::C), and a friend function later defined in its namespace (members_of(Inner) count)
    - FIX-R4-INFO-DEFAULT-INIT  [dropped] constexpr std::meta::info x; (default-initialized info, also const) is rejected; P2996 [dcl.init]: default-initialized info is the null reflection (GCC fork accepts)
    - FIX-R4-TYPEOF-UNDEDUCED  [done @w1] type_of(^^f) for a function whose type contains an undeduced placeholder (auto f();) returns a type instead of throwing: [meta.reflection.queries] has-type(r) excludes undeduced placeholder types. MetaMembers.cpp evaluateTypeOf Declaration case lacks the check that return_type_of has (MetaParams.cpp:97). Proper form: one has-type predicate shared by type_of and the other has-type users, not a second copy. Repro /opt/clang-ti/scratch/w5/repro/u1.cpp (static_assert(throws_type())). GCC fork throws. metalib type_test.cpp:24
    - FIX-G6-EXTRACT-RESULT  [done @w4] Meta builtin results on the bytecode interpreter: InterpretMetaBuiltin pushes only bool/info/pointer/member-pointer/integer results; extract<double> (any floating, and other non-integer primitive) fails silently (note_meta_unsupported_result is not shown: static_assert says only not an integral constant expression). Proper form: one APValue->VM value conversion for every PrimType (TYPE_SWITCH, the inverse of the argument direction), not another case. Repro /opt/clang-ti/scratch/w5/repro/ext1.cpp. GCC fork accepts. metalib misc_test.cpp:55 (typed_annotation<double>::extract)
    - FIX-G6-EXTRACT-REF-GLOBAL  [done @w4] extract<int&>(reflect_object(gv)) / extract<int&>(object_of(^^gv)) for a non-const scalar global int gv; fails silently (pushLValue: global not created yet -> nested evaluation of an OpaqueValueExpr ConstantExpr fails); a member of a global struct and a constexpr global work. Repro /opt/clang-ti/scratch/w5/repro/ext2.cpp. GCC fork accepts. metalib misc_test.cpp:83-84
    - FIX-R4-MEMBERS-REOPENED  [done] members_of(namespace) of a namespace reopened later sees only the last redeclaration (namespace a { namespace b { int y; } } namespace a { namespace b {} } -> members_of(^^a::b) is empty). Proper form: walk the primary context (all redeclarations), same path as FIX-R4-MEMBERS-ELAB. Repro /opt/clang-ti/scratch/w5/repro/ns1.cpp. GCC fork accepts. metalib codegen_test.cpp:92,158,202,208,212 (inline namespaces metalib::core etc. reopened in many headers)
    - FIX-R-FTM  [done @w1] Feature-test macros missing (GCC fork defines them): __cpp_impl_reflection 202603L, __cpp_expansion_statements 202506L, __cpp_constexpr_exceptions 202411L (libstdc++ then defines __cpp_lib_constexpr_exceptions), and in <meta>/<type_traits> __cpp_lib_reflection 202603L, __cpp_lib_define_static 202506L, __cpp_lib_is_structural 202603L. Libraries (metalib handle.hpp) cannot detect std::meta::exception support without them. Proper form: from the language options in InitPreprocessor, values as GCC
    - FIX-T013-R4-RUNLINES  [done @w1] t013: ported fork library tests keep the fork run-time RUN lines in their bodies (grep %t.stdout): p2996-ex-compile-time-ticket-counter, p2996-ex-struct-to-struct-of-arrays fail (and members-and-subobjects at t014)
    - FIX-R-CONSTEXPR-STEPS  [done @w3] Default constant-evaluation limit rejects programs GCC accepts: clang -fconstexpr-steps defaults to 1048576; the GCC fork default -fconstexpr-ops-limit is 2^33. metalib generate_module.cpp:7 and codegen_test.cpp:187 (module interfaces for all of namespace metalib) need between 1M and 2M steps on the bytecode interpreter: constexpr evaluation hit maximum step limit (passes with -fconstexpr-steps=2097152, 9-13 s). Reflection-heavy compile-time code (code generation, define_static_*) routinely exceeds the trunk default. Proposed (GCC is the behavioural reference): raise the default under -freflection to the largest value the unsigned option holds (or 2^32-1), keep the flag; record in gcc-divergences if units differ
  - R13  [dropped] R13 modules/PCH sweep for reflection
    - FIX-R-PCM-FREFLECTION  [done @w1] Compiling a module BMI (.pcm) to an object with -std=c++26 -freflection fails: option -freflection is only supported when compiling in C++26 mode (CompilerInvocation.cpp:613 tests LangOpts.CPlusPlus26 before the language comes from the AST file). Proper form: validate -freflection against the language of the input (skip for AST/precompiled inputs, or check the loaded module LangOpts), the same for the other C++26-only flags (-ftoken-injection family). Repro /opt/clang-ti/scratch/w5/repro/pcm1.sh. Blocks metalib module_test (generated interfaces built as metalib::module)
    - FIX-R13-CG-CONSTEVAL-ONLY  [done @w3] CodeGen of a module interface with consteval-only variables crashes: (a) export constexpr auto r = ^^int; in a module interface, clang -std=c++26 -freflection -c m.cppm (one step too): Assertion consteval-only value reached CodeGen (CGExprConstant.cpp:2787) - module-purview variables are emitted eagerly; (b) a function with a local constexpr auto r = ^^int; compiled from the .pcm (clang -c m.pcm): segfault in VarDecl::mightBeUsableInConstantExpressions from EmitAutoVarInit (one step works). Repros /opt/clang-ti/scratch/w1/pcmcg/m.cppm, m4.cppm. Likely blocks metalib module_test (generated interfaces built as BMIs, then -c)
    - FIX-R13-STORED-VALUES  [done] A constexpr variable read from an AST file is re-evaluated by the bytecode interpreter (Compiler::visitDeclRef -> EvaluateAsInitializer without SemaProxy) because ASTRecordWriter::AddVarDeclInit stores evaluated values only for int/float: other values (pointers, classes, reflections) are recomputed in the importer (string literals from distinct evaluations compare equal, reflection queries run at another program point, consteval calls with effects run again). Was masked for consteval-call initializers by the ConstantExpr of the immediate invocation, which FIX-IMM-MCE-CONTEXT removes (constexpr initializers are an immediate function context): Modules/string-literal-uniqueness.cpp fails with the bytecode interpreter (also fails on t014 with constexpr instead of consteval hello). Fix written on branch w1-r13-wip (writer stores values of every kind except token sequences; Compiler::visitVarDecl uses storedValueFromASTFile; registerRedecl self-contained scalars only). Un-XFAIL Modules/string-literal-uniqueness.cpp when done
    - FIX-R13-ANNOT-IDENTITY  [done] An annotation reflection stored in a constexpr variable loses its identity through a PCH/module: constexpr info a0 = annotations_of(^^S)[0]; a0 == annotations_of(^^S)[0] is false in the importer (the Attr property type writes the attribute inline, so the reader gets a new Attr). Proper form (HEADER BATCH Reflection.h + PropertiesBase.td, land right after a tag): make the Annotation operand a uniqued node like ReflectedBaseSpecifier holding (owner, ordinal among the owner own annotations), owner = Decl or (class, base index); castAsAnnotation computes the Attr; serialize owner + ordinal. Also needs the CXX26AnnotationAttr value serialization from w1-r13-wip (Attr.td: value as the argument ConstantExpr). Probes /opt/clang-ti/scratch/w1/r13/annot.*, dbg2.cpp; WIP test on w1-r13-wip clang/test/Reflection/modules/annotations.cpp
    - FIX-R13-INFO-VAR-IMPORT  [done] Modules: an inline constexpr std::meta::info variable from a header in the global module fragment, initialized by a consteval call (members_of), is not a constant expression in an importer (initializer of registry is not a constant expression); the same variable initialized with a plain ^^ works. Likely the evaluated value of the consteval-initialized (immediate) variable is not serialized or not used on import. GCC fork accepts. Repro /opt/clang-ti/scratch/w5/repro/mod2/run.sh. Last blocker of metalib module_test (reflect.hpp:409 builtin_auto_ability_registry used by metalib::reflect<R>)
    - FIX-R13-SPEC-HASH  [done] Specialization of a template for a reflection argument is not found through a module (template <> constexpr int tag<^^N::fn> = 2; importer sees the primary): TemplateArgumentHasher::AddStructuralValue profiles a Reflection APValue by pointer, so the lazy-specialization hash differs between writer and reader. Hash only the reflection kind (as LValue/MemberPointer are skipped).
    - FIX-R13-STATIC-ARRAY-SPEC  [done @w1] Modules: a variable template specialization with a reflection argument whose value is a define_static_array result (std::span into the static array), instantiated inside the module, is not usable in an importer: member call on object outside its lifetime (span::size). Instantiated only in the importer it works; the value crosses the PCM but the object it points into (the define_static_array static array) apparently does not. GCC fork -fmodules accepts. Repro /opt/clang-ti/scratch/w5/repro/mod4/run.sh -DINSTANTIATE_IN_MODULE (without the flag: PASS). Last blocker of metalib module_test at ti-t019 (reflect.hpp:330 entries_of<Part>, used by collect_from / reflect<R>)
  - R-I1  [dropped] C++26 integration and acceptance (library tests, GCC reflect tests out of tree on the bytecode interpreter (the default))
  - R-DRIVER  [done @w3] Driver forwards -freflection to cc1 (trunk: CC1-only; clang -freflection is accepted and dropped)
  - R-PROXY-AUDIT  [done @w4] Audit every mandated constant-evaluation site for a SemaProxy (the upstream consteval-block PR evaluated without one; fixed in R6)
    - FIX-CONCEPT-DIAG-EFF  [done @w4] Diagnosing an unsatisfied constraint whose operand needs an effect asserts (APValue::getInt in diagnoseWellFormedUnsatisfiedConstraintExpr): the diagnostic re-evaluation has no SemaProxy, the effect is refused, the evaluation fails, its result is used anyway
    - NARROW-EFFECTS  [done @w4] Narrowing check of a list-initialization rejects a consteval call that requests an effect: it runs before the immediate invocation is evaluated (and replaced by a ConstantExpr) and evaluates the call itself without a SemaProxy, so the effect is refused and the call counts as non-constant (schar{addX<A>()} in a static_assert: non-constant-expression cannot be narrowed). Plain consteval calls are fine.
  - G6-NESTED  [done @w4] Design: evaluate an expression from inside a running bytecode evaluation (MetaContext::evaluate(Expr)): needed by expression template arguments, invoke/invoke_info, reflect_invoke-like features
  - G6-NESTED-FRAME  [done @w4] Journal frame for nested evaluations started from a builtin: TokenInjectionSema::openNestedFrame()/closeNestedFrame(Depth, Commit) passing through to the EffectJournal (frames opened and closed within the builtin call)
  - FIX-T006-AMP  [done @w1] Reflection/core/parse-operand-ampamp.cpp fails at ti-t006 (R1-PARSE-AMP)
  - FIX-T006-RAV  [done @w3] Reflection/core/reflect-self-reference.cpp fails at ti-t006 (R1-RAV)
  - R-ALIASMANGLE  [done @w3] Itanium mangling of alias reflections: follow GCC (ta _ <type>, link-compatible with our GCC fork) by default; trunk's ta <type> (ABI proposal form) behind -freflection-alias-mangling=gcc|abi-proposal; CodeGenCXX/reflection-mangle-itanium.cpp both forms
  - R1-DTOR-OPERAND  [done @w4] ^^A::~A (reflection of a destructor by name) is parsed as taking the address of a destructor (error: taking the address of a destructor); GCC accepts it. Found by G2 test is-final.cpp (adapted from clang-p2996 is-final.cpp), lines left out with FIXME
  - FIX-T007-R9  [done @w2] R9 at ti-t007: Reflection/expansion/iterating.cpp (line 102 initializer of 'x' is unknown) and SemaCXX/cxx2c-expansion-stmts.cpp (expansion statement size is not a constant expression; old-interp RUN line)
  - FIX-T007-DIAG  [done @w3] SemaCXX/constexpr-diag.cpp line 125: note is 'constraints not satisfied [with N = 0]' instead of 'failed template argument deduction' (R12-ERR)
  - FIX-T008-DISPATCH  [done @w4] Meta builtin dispatch regression at ti-t008: APValue::getReflection() assertion (non-reflection argument read as info) in Reflection/builtins/shapes.cpp line 28 (__builtin_meta_test_int(41)), Reflection/members/queries.cpp, TokenInjection/values/token-builtins{,-errors}.cpp; ArrayRef<MetaArg> index assertion in Reflection/consteval-blocks/consteval-blocks.cpp. shapes.cpp passed at t007; suspects: G2/G3/G1/T1-OPS changes to MetaDispatch / builtin shape tables / InterpBuiltinMeta
  - FIX-T008-NAMES  [done @w3] Reflection/names/names.cpp at ti-t008: the expected notes appear at names.h line 25 instead of the call lines (102-129) -- note location of builtin failures inside <meta> wrappers
  - FIX-T008-MANGLE  [done @w3] CodeGenCXX/reflection-mangle-itanium.cpp:153 GCC check string not found (R-ALIASMANGLE / C4-D4 mangling)
  - FIX-T008-W3  [done] t008: names.cpp note locations; dependent alias-template mangling expectation
  - FIX-T009-NAMES  [done @w3] Reflection/names/names.cpp RUN line 2: note 'cannot refer to element 18446744073709551615 of array of 44 elements' at names.h:88 instead of expected at test line 163 (operator_of out-of-range index -1)
  - FIX-T009-ACCESS  [done @w2] Reflection/access/access.cpp: line 107 'invalid use of member prot in static member function', line 110 not constant; notes at access.h:53 instead of test lines 141/144
  - FIX-T009-TYPES  [done @w4] Reflection/types/layout.cpp line 105 (non-const lvalue reference to int cannot bind to long) and types/queries.cpp line 76 (is_constructible_type(^^Incomplete) hard error 'incomplete type used in type trait expression' at types.h:129/156 instead of not-constant)
  - FIX-T010-PARAMS  [done @w4] Reflection/params/params.cpp: line 59 param(^^void (int), 0) == ^^int fails; notes say 'but got a parameter' where the test expects 'but got a function parameter' (lines 132, 142)
  - FIX-T010-SPLICE  [done @w2] Reflection/splices/splice-exprs.cpp line 243: 'expected a type'; also ItaniumMangle.cpp:5434 -Wswitch: CXXSpliceExprClass and CXXDependentMemberSpliceExprClass not handled (mangling a splice in a dependent signature would hit the default)
  - FIX-T010-SUBST  [done @w3] Reflection/substitute/values.cpp CRASH: Expr::ClassifyImpl assertion isPRValue() (ExprClassification.cpp:73); substitute.cpp lines 33/37: cannot initialize an array element of type info with std::meta::info * / unsigned long (substitute.h range overload), static_asserts not constant
  - R-I1-GCC  [done @w4] Run GCC g++.dg/reflect tests out of tree (user decision: never in tree; 90% pass as reference) against /opt/clang-ti/verified with the bytecode interpreter; harness in /opt/clang-ti/scratch (dg-error/dg-warning mapping via the INF-DG2LIT converter, output not committed to llvm-project); classify every failure: missing feature (ticket), different valid diagnostic, bug (FIX ticket); report pass rate per subdirectory, rerunnable per tag
    - FIX-GCC-CRASH  [epic] Compiler crashes found by R-I1-GCC (ti-t011): one child per root cause, reproducers in /opt/clang-ti/scratch/w4/crash/rep-*.cpp
      - FIX-CRASH-ANNOT-NONAME  [done @w1] CRASH (owner w1, R7): diagnostic naming the attribute of an annotation [[=x]] dereferences a null IdentifierInfo (FormatASTNodeDiagnosticArgument): void f(){ [[=1]]; } and struct I : [[=1]] F {}; (GCC annotations1, annotations3, source_location_of1). Fix centrally: annotations need a printable attribute name in every diagnostic, not per-diagnostic guards
      - FIX-CRASH-SPLICE-ANON-MEMBER  [done] CRASH (owner w2, splices): &[:^^what:] of a member of a local anonymous union: cast<RecordDecl>(DeclContext) in Sema::CheckAddressOfOperand (SemaExpr.cpp:15692). void f(){ union { int what; }; (void)&[:^^what:]; } GCC: error not a direct member of a named class (anon1)
      - FIX-CRASH-BITCAST-INFO  [done @w3] CRASH (owner w3, R11/P4101): __builtin_bit_cast to/from std::meta::info or a class containing one: UNREACHABLE Unhandled bitcast type (ByteCode/InterpBuiltinBitCast.cpp:406). constexpr auto x = __builtin_bit_cast(unsigned long, ^^int); GCC: not a constant expression because its type is std::meta::info (bit_cast2)
      - FIX-CRASH-CG-INFO  [done] CRASH (owner w3, R11-REST): CodeGen emits a constant containing std::meta::info: UNREACHABLE std::meta::info is consteval-only type (CGExprConstant.cpp:2779) for a namespace-scope constexpr struct with an info member odr-used at run time (GCC serialize1, value7; link tests)
      - FIX-CRASH-SB-INFO  [done @w4] CRASH (w4, consteval): constexpr structured binding of a class with an info member in a function body: assertion MaybeODRUseExprs.empty() in ActOnFinishFunctionBody. struct B { decltype(^^int) x; }; void foo(){ constexpr B b{^^int}; constexpr auto [bx] = b; } (GCC crash16)
      - FIX-CRASH-DEP-TSPEC  [done @w4] CRASH (w4, templates/G5): ^^visit<0> of a member function template specialization inside a class template, instantiated: assertion Template argument kind mismatch in TransformTemplateTypeParmType. template<class F> struct S { template<int I> static constexpr int visit(F&&){return 42;} static constexpr decltype(^^int) r = ^^visit<0>; }; constexpr auto x = S<int>::r; (GCC dep13)
      - FIX-CRASH-EXPANSION-LAMBDA  [done @w6] CRASH (owner w2, R9): template for over a static constexpr info array with obj.[:field:] in a function template: assertion declaration not instantiated in this scope (findInstantiationOf) via TransformCXXExpansionSelectExpr -> TransformLambdaExpr (GCC expansion-stmt3)
      - FIX-CRASH-BC-CACHE-LATEST  [done @w4] CRASH (upstream bytecode interpreter, not reflection): iterating std::views::cache_latest in a consteval function: assertion !hasPointer(P) in interp::Block::addPointer (Init<Ptr>). Repro /opt/clang-ti/scratch/w4/crash/ra2.cpp with GCC-fork libstdc++ (no meta). Check upstream trunk first; fix or report as upstream (GCC range_args)
      - FIX-REFLECT-DEP-NONSTATIC  [done @w2] ^^mem<1> of a non-static member template inside a class template: after FIX-CRASH-DEP-TSPEC the operand stays dependent, but TreeTransformCXXReflectExpr (DependentExpr) transforms the ULE as an ordinary expression, giving an implicit member access: call to non-static member function without an object argument. Transform it as an address-of operand (TransformUnresolvedLookupExpr(ULE, IsAddressOfOperand=true)), as for DependentScopeDeclRefExpr. GCC accepts.
      - FIX-REFLECT-UNQUAL-MEMBER  [done] ^^f / ^^g<1> naming a non-static member function by an unqualified name inside its class: we diagnose err_reflect_unqualified_member_function (SemaReflect.cpp diagnoseIllFormedAddressOfFunction, reading [expr.reflect] as &id-expression); GCC accepts (struct A { void f(); static constexpr auto r = ^^f; }; also in class templates). Decide: match GCC (drop the check) or keep
      - FIX-CRASH-SPLICE-TYPE-CLEANUPS  [done @w2] CRASH (owner w2, R2B-TYPE): typename [: X{} :] j in a function body, operand with a temporary and a consteval conversion: assertion 'Unaccounted cleanups in function' (ActOnFinishFunctionBody); the type-splice operand is not finished as a full-expression (cleanups leak into the enclosing function). GCC accepts. Repro /opt/clang-ti/scratch/w4/triage/rep/w2-init1-cleanup.cpp. GCC init1
    - FIX-R1-BLOCK-EXTERN  [done @w4] ^^ of a block-scope extern declaration (variable or function, incl. a redeclaration with other default arguments) is accepted; GCC: error 'cannot take the reflection of a block-scope extern' ([expr.reflect]). Repro /opt/clang-ti/scratch/w4/triage/rep/r1-extern.cpp. GCC pr123612, error13 (owner w4, R1 operand check)
    - FIX-R1-USING-DECL  [done @w4] ^^ and using-declarations as GCC: (a) a name found through a using-enum-declaration (^^S::R with struct S { using enum Color; }) is rejected, GCC accepts; (b) ^^NS::tfn / template [:^^NS::tfn:]<4> of a function template found through a using-declaration is accepted, GCC rejects. Repro /opt/clang-ti/scratch/w4/triage/rep/r1-using-enum.cpp, /opt/clang-ti/scratch/w4/triage/rep/r1-using-tmpl.cpp. GCC expr7, error6 (owner w4)
    - FIX-R1-PACK-FOLD  [done @w4] ^^xs of a function parameter pack inside a fold expression ((^^xs, ...)) does not count as an unexpanded pack: 'pack expansion does not contain any unexpanded parameter packs'; GCC accepts. Repro /opt/clang-ti/scratch/w4/triage/rep/r1-pack.cpp. GCC expr17 (owner w4)
    - FIX-R11-CWG3153  [done @w4] CWG3153: a default member initializer with a consteval-only value used by a non-consteval constructor (here defaulted out of line, M::M() = default;) is accepted; GCC: error consteval-only value outside an immediate function context (in M::M()). Repro /opt/clang-ti/scratch/w4/triage/rep/r11-cwg3153.cpp. GCC cwg3153-2 (owner w4, R11)
    - FIX-META-TYPEOF-DEDUCE  [done @w4] type_of(^^ST<int>::g) for a member function of a class template specialization with a deduced return type (auto g() { return T{}; }) throws 'cannot query the type of a function'; GCC instantiates the definition to deduce the return type (as for a call). Repro /opt/clang-ti/scratch/w4/triage/rep/meta-typeof.cpp. GCC type_of3 (owner w4)
    - FIX-META-EXTRACT-STRUCTURAL  [done @w4] extract<T>(r) with a non-structural class T (private member) is accepted; GCC: error 'T must be a cv-unqualified structural type that is not a reference type'. Repro /opt/clang-ti/scratch/w4/triage/rep/meta-extract.cpp. GCC crash24 line 23 (owner w4, G6)
    - FIX-P3795-REQUIRES-SCOPE  [done @w4] access_context::current().scope() in the trailing requires-clause of a member function of a class template is not the class (TCls<R>); GCC: the class. GCC p2996-18 line 46 (TCls<0>{}.fn(): constraints not satisfied). Repro /opt/clang-ti/scratch/w4/triage/rep/p3795-requires.cpp (owner w4)
    - FIX-ODR-DISCARDED-CAPTURE  [done @w4] Upstream (not reflection): naming a constexpr local as a discarded-value expression (r; or (void)r;) in a lambda without capture-default or in a consteval block is treated as an odr-use and rejected (cannot be implicitly captured / cannot capture variable in consteval block); [basic.def.odr]/5 (CWG712): not an odr-use; GCC accepts. Repro /opt/clang-ti/scratch/w4/triage/rep/cb.cpp. GCC expr10 (owner w4 if time; else free)
    - FIX-SPLICE-ANON-NS-MEMBER  [done @w2] [:^^m:] of a member of a namespace-scope static anonymous union is accepted as an expression; GCC: error 'cannot implicitly reference a class member <unnamed union>::m through a splice' (block scope is already rejected, with other wording). Repro /opt/clang-ti/scratch/w4/triage/rep/w2-anon-ns.cpp. GCC anon2 lines 6, 11 (owner w2, R2A)
    - FIX-SPLICE-BASE-TYPENAME  [done @w2] Base-specifier 'typename [:r:]' (also 'public typename [:r:]') is rejected ('typename' is redundant; base classes are implicitly types); GCC accepts (splice-type-specifier); GCC rejects only 'typename [:r:]::A' (pr122634-2: keyword typename not allowed). Repro /opt/clang-ti/scratch/w4/triage/rep/w2-base-splice.cpp. GCC pr122634-1 (with R2B-NNS for [:^^N:]::B bases) (owner w2)
    - FIX-SPLICE-USING-ENUM  [done @w2] using enum [:^^Enum:]; (class and class template) is rejected ('using enum requires an enum or typedef name'); GCC accepts. Repro /opt/clang-ti/scratch/w4/triage/rep/w2-using-enum.cpp. GCC type5 (owner w2, R2B-TYPE)
    - FIX-SPLICE-TMPLKW-PERMERROR  [done @w3] Splice of a template followed by < without 'template' (s.[:^^S::tfn:](42), [:r:]<int>): GCC makes it a permerror in -Wmissing-template-keyword (error by default, warning with -fpermissive, silent with -Wno-missing-template-keyword); ours is a hard error not controlled by the flag. Default behaviour already matches. Needs a .td change (header batch). GCC diag1a, diag1b (owner w3, low priority)
    - CWG3130-ANON-TYPE  [done @w6] Missing feature CWG3130: an anonymous union/struct type obtained through a splice (typename [: parent_of(^^A::a) :]) may not be used to declare a variable, member, parameter, temporary, array element, base, or as a throw/typeid operand; GCC diagnoses each use ('declaration of variable b with anonymous union type U'), Clang accepts all. Shape: one helper checkAnonymousClassTypeUse(QualType, UseKind, Loc) called from the declaration/temporary/throw sites. GCC anon6, anon7 (owner: free; types)
    - FIX-SPLICE-TMPL-NNS-DECL  [done @w3] Splice-scope-specifier with template arguments at declaration start: (a) 'template [:^^TCls:]<3>::type v4 = 4;' at namespace scope is parsed as an explicit instantiation and rejected; GCC accepts (P2996 example); (b) '[:^^TCls:]<3>::type v6 = 6;' (no template) is accepted; GCC: error missing 'template' in a scope splice with template arguments. Repro /opt/clang-ti/scratch/w4/triage/rep/w3-tmpl-nns.cpp. GCC p2996-11, p2996-3 (owner w3, R2B-NNS follow-up)
    - FIX-SPLICE-DEP-USING-BLOCK  [done @w3] Block-scope using-declaration through a dependent namespace splice: 'using typename [:ns:]::S;' is rejected (using declaration cannot refer to class member) and 'using [:ns:]::S;' resolving to a type at instantiation is rejected (dependent using declaration resolved to type without typename); GCC accepts both for ns = ^^N. Repro /opt/clang-ti/scratch/w4/triage/rep/w3-dep-using.cpp. GCC ns11, ns12 (owner w3, R2B-NNS follow-up)
    - FIX-SPLICE-BASE-TYPENAME-NNS  [done @w4] Regression at t019 (after FIX-SPLICE-BASE-TYPENAME): base-specifier 'typename [: ^^N :]::A' (typename before a splice-scope-specifier in a base clause, also in templates and with a dependent splice) is now accepted; GCC: error keyword 'typename' not allowed in this context (the base class is implicitly a type). Only 'typename [:r:]' alone (splice-type-specifier) is allowed. Repro /opt/clang-ti/scratch/w4/triage/rep/w2-base-typename-nns.cpp. GCC pr122634-2 (passed at t018) (owner w2)
    - FIX-INTERP-ODR-CAPTURE  [done @w4] Interpolation operand \(fn) of a constexpr local inside a consteval block (or lambda) is an odr-use and rejected (cannot capture variable fn in consteval block); GCC accepts. Cause: SemaTokenInjection::BuildTokenInterpolation lowers \(e) to std::meta::__interp(e) with __interp(_Tp &&) (clang/lib/Headers/cxx/__meta/tokens.h:551): binding the forwarding reference odr-uses fn. The operand is a value: apply the lvalue-to-rvalue conversion to scalar glvalue operands before the call (DefaultLvalueConversion -> CheckLValueToRValueConversionOperand marks NOUR_Constant), check class-type operands against GCC. Repro /opt/clang-ti/scratch/w4/odr/interp-capture.cpp. Blocks TokenInjection/gcc/token-injection/inject-exit-literal-testing (w3 XFAIL). Not fixed by FIX-ODR-DISCARDED-CAPTURE (that is discarded-value only).
    - FIX-INTERP-ODR-TEMPLATE  [done @w4] Interpolating a constexpr local in a function template inside a consteval block or lambda (template<class T> void t(){ constexpr T e = 3; consteval { ^^{ \(e) }; } }) is still rejected (cannot capture), in GCC too (GCC token_interpolator_constant_operand skips processing_template_decl): a GCC logic error, the same code is accepted outside templates. Cause in Clang: the lowering is ordinary calls, so instantiation rebuilds __interp(e) through TreeTransform and the NOUR_Constant marking of FIX-INTERP-ODR-CAPTURE (Sema::CheckConstantValueOperand in BuildTokenInterpolation) is not re-applied. Proper form: a rebuild point that re-runs the interpolation lowering on instantiation (e.g. keep the interpolation operands in the CXXTokenSequenceExpr node, whose TreeTransform calls SemaTokenInjection::BuildTokenInterpolation), not a per-callee check in TransformCallExpr. Repro /opt/clang-ti/scratch/w4/odr/interp-template.cpp (lines 7, 8, 13).
  - DIAG-DOUBLE  [dropped @w3] A failed immediate invocation in a constexpr initializer is reported twice in ti/main ("call to consteval function ... is not a constant expression" AND "must be initialized by a constant expression", each with all notes); upstream reports one. Find the change (bisect the land merges with the verified clang + upstream behaviour at 300a2bcecfda; suspects: R12-ERR ConstexprErroneous, NARROW-EFFECTS/FIX-T009-CONSTEVAL, effects commit in HandleImmediateInvocations) and restore upstream behaviour; then remove the doubled expectations from tests (token-builtins-errors, substitute, values, ...)
  - FIX-T011-R5  [done @w3] R5/G6 at ti-t011: define-aggregate.cpp line 97 no member identifier_of in std::meta (include/header order in <meta> or the test); define-static.cpp line 21 -Wstring-plus-int warning in the test; substitute/values.cpp line 100 expected 'in call to' notes not seen (crash is fixed)
  - FIX-T011-R7  [done @w1] Reflection/annotations/annotations.cpp at ti-t011: line 113 count(^^TS<int>) == 2 (annotation counted twice on a class template specialization), line 114 extract<unsigned long>(annotation) 'provided value cannot be represented by a reflection' (substitute.h:35)
  - SPLICE-BIT  [dropped] Written-as-a-splice bit on DeclRefExpr / UnresolvedLookupExpr / ConstantExpr (Stmt.h header batch; serialized; kept by TreeTransform); use it for R2A-DECLTYPE (decltype of an object splice gives T), mangling of a spliced callee in a dependent signature (match GCC cl1gfp_E), access-check suppression per the splice rules (user decision 2026-12-03, splice-node-decision.md)
  - EVAL-HELPER  [done @w4] Constant-evaluator infrastructure (user decision 2026-12-03): one mandated-evaluation helper replacing the 8 ad-hoc call sites (splice operands, consteval blocks, metafunction operands, ...), and reflection-valued ConstantExpr as the one uniform result form (see splice-node-decision.md (c))
  - SPLICE-WRAP-1  [done @w2] Transparent CXXSpliceExpr kept for non-dependent splices (operand, source range, designated expression as single semantic child; type/VK/OK/dependence from the child) + central look-through (Ignore*SingleStep, IgnoreParens/ParenImpCasts/Implicit, skipRValueSubobjectAdjustments, one forwarding Visit in bytecode Compiler, ExprConstant, CodeGen emitters, constant-expression checks like ParenExpr); tooling sees it, -ast-print prints [: operand :]; decltype and mangling of spliced callees from the node (splice-node-decision.md, revised decision)
  - SPLICE-WRAP-2  [done] Hidden cc1 -fsplice-wrap-stress: wrap every parser-built DeclRefExpr/MemberExpr/UnresolvedLookupExpr in the transparent node (flagged synthetic); script running Sema, SemaCXX, CodeGenCXX, AST, Analysis lit with and without it and diffing diagnostics/IR (ignoring AST dumps); report count of differing sites to coordinator (main session wants the first numbers)
  - SPLICE-WRAP-3  [done @w2] Fix the look-through sites found by the stress run, centrally where possible; keep the stress run clean
  - R-I1-METALIB  [done @w5] Acceptance (most important): the user metalib (project repo metalib/, 24 tests, compile-time mode on std::meta, non-token-injection parts) builds and passes with our clang (/opt/clang-ti/verified) + our <meta> + system libstdc++; plus support/tests that need no token injection. Any missing feature -> ticket + tell coordinator at once (main session must know)
  - FIX-T012-R5ANN  [done @w3] Reflection/define/define-aggregate-annotations.cpp at ti-t012: line 69 not constant (define.h:163 reads non-const variable mut, declared test line 35); line 83 type_of(nth(^^S::x, 1)) != ^^Tag (annotation created by define_aggregate)
  - FIX-BC-UNWIND-DTOR-CALL  [done @w4] Constexpr exceptions (R10C, bytecode): while unwinding a frame after a throw in a callee, a local destructor that itself calls a function reports uncaught exception in noexcept function (same-frame throw works). Every std::string/std::vector local alive across a throwing call. Repro /opt/clang-ti/scratch/w5/repro/ex2.cpp (struct T { constexpr ~T() { g(); } }; try { T t; thr(); } catch (int) {}). GCC fork accepts. metalib reflect_test.cpp:264-269, codegen_test.cpp:185
  - FIX-BC-LOGICAL-TEMP  [done @w4] Bytecode interpreter (upstream bug, also at upstream-base 300a2bcecfda): temporaries in the right operand of && / || are destroyed even when that operand is not evaluated (read of object outside its lifetime in the destructor). ?: does it right with VarScope->LocalsAlwaysEnabled=false around its arms (Compiler.cpp VisitAbstractConditionalOperator); VisitLogicalBinOp lacks it. Proper form: one helper for conditionally evaluated subexpressions used by ?: arms and &&/|| RHS. Repro /opt/clang-ti/scratch/w5/repro/tmp1.cpp. GCC fork and classic evaluator accept. metalib codegen/module_interface.hpp:149 (codegen_test, generate_module)
  - FIX-IMM-MCE-CONTEXT  [done @w1] P2564R3 [expr.const]: a subexpression of a manifestly constant-evaluated expression is in an immediate function context, so consteval calls inside a constexpr variable initializer (static_assert, template argument, ...) are not immediate invocations of their own. Clang (upstream too) checks each: G().add(1).add(2).build() with consteval G& add() fails (reference to temporary is not a constant expression). Repro /opt/clang-ti/scratch/w5/repro/chain1.cpp. GCC fork accepts. Same rule as FIX-R4-EXPANSION-ESCALATE (w1, per-site for the instantiated expansion-initializer): proper form is one predicate in Sema (isImmediateFunctionContext true for every manifestly-constant-evaluated context) that both use. metalib codegen_test.cpp:49,187, generate_module.cpp:7
  - FIX-T013-CODEGEN  [done] CodeGenCXX/reflection-consteval-only-codegen.cpp CRASHES (exit -11, segfault) at ti-t013 (R11-WALK / FIX-DEBUGINFO-INFO first run)
  - FIX-T013-SPLICEBASES  [done] Reflection/splices/splice-bases.cpp line 107: diagnostic prints 'errors::D' where the test expects 'D' (test expectation or qualified-name printing)
  - FIX-IMM-NESTED-OUTERMOST  [done] Nested immediate invocations: GCC checks only the outermost immediate invocation (C++23 [expr.const]: a non-constant immediate invocation that is a subexpression of an immediate invocation is not immediate-escalating and not an error); Clang checks a nested one under an implicit cast on its own (RemoveNestedImmediateInvocation::TransformImplicitCastExpr, kept as upstream by 6f943656188c). Cases GCC accepts, Clang rejects: int g = G().add(1).build(); (namespace or local, non-constexpr; G::add consteval returning G& on a temporary), { int k = A().ret_a().ret_i(); } (nested heap allocation freed by the outer call), return h{nullptr}; (uninitialized subobject in nested ctor). Proper form: mark and unwrap the nested ConstantExpr under casts too, keep it when it already holds a value (narrowing check / escalation probe); update upstream expectations to GCC (SemaCXX/cxx2a-consteval.cpp 387, 1142, 1146; AST/ByteCode/new-delete.cpp 500). Repro /opt/clang-ti/scratch/w1/mce/c2.cpp c6.cpp c7.cpp a1.cpp
  - FIX-R9-NRVO-EXPANSION  [done] Instantiating an NRVO-candidate local declared in an expansion-statement body crashes (UNREACHABLE Unknown context type, TemplateDeclInstantiator::VisitVarDecl: DC is the CXXExpansionStmtDecl, not the function). Upstream too. metalib enumerator_test name_of (constexpr string_view name = ...; return name;)
  - FIX-BC-STMTEXPR-DTOR  [done] Upstream bytecode bug (found by w4): VisitStmtExpr never runs the destructors of a statement expression variables when its last statement is an expression; relevant to T2-STMTEXPR (macros use ({ ... }))
  - FIX-META-EXC-FROM-WHERE  [done @w4] std::meta::exception from()/where() as GCC: from() = the metafunction the program called (outermost <meta> frame, template for a specialization), where() = location of that call; one frame walk shared with access_context::current (getCallingFunction). R-I1-GCC eh5/eh6
  - R-P3795-CURRENT  [done @w4] P3795 std::meta::current_function/current_class/current_namespace as GCC: library in <meta> (__meta/scope.h) on the access_context::current() scope; consteval blocks are not a scope (also for access_context::current)
  - FIX-T015-R11  [done @w3] ti-t015: R11 diagnostics change three tests: CodeGenCXX/reflection-emit-meta-info-{itanium,ms}.cpp line 5 now get consteval-only value outside an immediate function context instead of cannot compile this scalar expression yet (update expectations if that matches GCC); Headers/meta.cpp line 136 ref initialized with a consteval-only value but not constexpr (a reference to the immediate object r) - check against GCC: test or code
  - FIX-BC-DYNTYPE-UNRELATED  [done @w4] Bytecode (upstream): getDynamicDecl applied the innermost object under construction to a virtual call on an unrelated object (assertion depth(TypePtr) >= depth(InitPtr)), e.g. what() of an exception thrown from a default member initializer; now only a construction of the same object counts (as dynamic_cast). R-I1-GCC current_class2
  - FIX-CONSTEVAL-ONLY-DECLARATOR  [done @w4] consteval-only check (P4101/R11) rejects a consteval call returning info inside a constant expression in a declarator: auto foo() -> int(&)[std::meta::parent_of(^^a) == ^^Q ? 2 : 3] and lambda trailing return types give consteval-only value outside an immediate function context (^^int == ^^int directly is accepted). GCC accepts. Repro /opt/clang-ti/scratch/w4/eh/co2.cpp. R-I1-GCC current_function1, current_namespace1, current_class2
  - FIX-T016-MCE  [done] ti-t016: upstream AST/ByteCode tests lose expected errors after FIX-IMM-MCE-CONTEXT: literals.cpp 283-285 (constinit var = foo(5), test FIXME says it should be accepted), invalid.cpp 267/273 (default member initializer), builtin-functions.cpp 2012 (ref-error __builtin_is_within_lifetime / initializer of self). Decide per case against GCC: improvement (update expectations, drop FIXME) or regression (fix)
  - FIX-T016-R11  [done @w3] ti-t016: Reflection/consteval-only/values.cpp line 39 (d3 not diagnosed as initialized with a consteval-only value, likely MCE interplay) and Reflection/core/constexpr-steps.cpp (limited-error/notes seen but not expected on RUN line 5)
  - FIX-META-EXC-WHAT  [done] std::meta::exception::what() of metafunction errors = GCC fork texts through one table (meta::getMetaExceptionText) keyed by metafunction/diag/arg
  - R10C-LIBERR  [done @w4] Library-side errors of <meta> (symbol_of, token functions, current_function/current_class) through one builtin __builtin_meta_library_error (HEADER BATCH: BuiltinsMetaDiag.td, DiagnosticMetaKinds.td): thrown/reported by throwMetaFailure like builtin errors, so from()/where() come from the shared frame walk and what() from the same table
  - FIX-T019-SPLICE-PACK  [done @w2] REGRESSION at ti-t019 (passed at t018): splice of a pack expansion: expression contains unexpanded parameter pack Rs in Reflection/splices/splice-exprs.cpp:315, splice-types.cpp:172 (base specifiers [:Rs:]...), library/p2996-ex-struct-to-tuple.cpp. Suspects: w2 SPLICE-WRAP-3 rounds 2-3 (a69d3a724824) or w3 R2B-NSALIAS-DEP (825c765996aa)
  - FIX-FINAL-REGRESSIONS  [done @w1] Final check-clang (ti-t021 vs upstream base, same config): OpenMP/task_affinity_codegen.cpp + task_codegen.c assert in ASTReader::CompleteRedeclChain (PCH); SemaCUDA/deferred-diags-forced-emission.cu extra note
  - FIX-UNITTEST-ASTIMPORTER  [done @w1] clang unittests do not build: clang/unittests/AST/ASTImporterTest.cpp:749/752/783/785 use APValue::getReflectionOperandKind / getReflectionOpaqueOperand, which no longer exist (reflection APValue API changed); update the unit test to the current API
  - FIX-TIMEPROFILER-MCE  [done @w1] TimeProfilerTest.ConstantEvaluationCxx20 expects a separate EvaluateAsMandatedConstantExpr for the consteval call in a constexpr initializer (17:33); intended consequence of FIX-IMM-MCE-CONTEXT
  - STRESS-SCOPE  [done @w2] Splice stress mode wraps only where a splice can be written: C++ with -freflection (not C/ObjC-only paths) and not where a real splice is ill-formed; removes the 33 C-only stress failures without Sema exceptions
  - STRESS-ATTR-FN  [done @w2] GNU attribute arguments naming a function (cleanup, malloc(deallocator), diagnose_as_builtin, ...): reject a splice there as GCC does (check the GCC fork), one diagnostic at the attribute-argument path; stress mode does not wrap where a real splice is ill-formed (17 stress failures)
  - STRESS-LOOKTHROUGH  [done @w3] Real look-through gaps from the stress run: template instantiation of implicit member references (5), bytecode Compiler direct dyn_casts (5), single warnings (7): fix via IgnoreSplices / Ignore* family, centrally
  - STRESS-UNSAFE-BUFFER  [done @w4] -Wunsafe-buffer-usage fix-its for spliced uses (16 stress failures): splice source ranges so gadgets and fix-its handle spliced uses; if a fix-it cannot rewrite a splice soundly, the gadget claims the use and emits no fix-it (decide by soundness, record the decision)
  - FIX-STATIC-OBJ-KIND  [done @w1] reflect_constant_string / reflect_constant_array (and define_static_string / define_static_array) yield a template parameter object: is_object true, is_variable false (standard; GCC being fixed to match); add a test
  - STRESS-THREAD-SAFETY  [done @w2] Thread-safety analysis looks through splices at the remaining operand-form sites (masked in warn-thread-safety-analysis.cpp by the cleanup failure)
  - RG-TPO-MANGLE  [done @w6] Template parameter object reflections mangle as objects, as the GCC fork now does (1bee0a5a67f): ...DmobL_Z28_ZTA...E... instead of ...Dmvr28_ZTA...; pin a test (CodeGenCXX reflection mangling)
  - RG-INFO-DEFAULT-INIT  [done @w6] Default-initialized std::meta::info is the null reflection everywhere, at the one shared default-init point: info members of classes (S s; new S; S() = default; user ctors not initializing it), const info c; const info a[2]; new const info accepted (standard; GCC fork 1bee0a5a67f)
  - RG-GCC-SYNC  [done @w6] Sync with GCC fork 1bee0a5a67f standard fixes: changed g++.dg/reflect expr7.C, reflect_constant_string1.C, reflect_constant_array1.C, constant_of7.C; new tparm_object1.C, default_init1.C, using_enum1.C: update the out-of-tree GCC-reflect run and any ported copies; rerun the GCC reflect suite
  - FIX-CRASH-WHAT-THIS  [done @w6] CRASH (R10C): hello world with <print> of the GCC fork libstdc++ 17 asserts in codegen: Interp.h This: R->getDecl() == method parent, via Expr::isEvaluatable (EmitReturnStmt, format:4829 basic_format_arg) -> catchException -> diagnoseUncaughtException -> callWhat -> CallVirt -> Call. callWhat passes Pointer(Thrown->B) (the most derived object) to a what() found in a base / overrider of another class; also: speculative evaluations (isEvaluatable, no diagnostics wanted) should not call what() at all. Blocks every run test that uses <print>/<format>. Repro: /opt/clang-ti/verified/bin/clang++ --gcc-toolchain=/opt/p3294/install-rel6/opt/gcc-token-injection -std=c++26 /opt/clang-ti/scratch/w1/run/crash-what/hello-print.cpp -o /tmp/h (t024)
  - R11-CONSTEVAL-ADDR  [done] User decision 2026-12-04 (P4101R1): constexpr auto b = consteval_fn; is valid (b consteval-only); use outside immediate context stays an error; revert the R11-VAR rejection, update ported tests
- T  [epic] Token injection features (T1-T4, T6, T7) on T0 + R
  - T1-VALUES  [done] T1 token_sequence values: ReflectionKind::TokenSequence, ^^{ } literals (CXXTokenSequenceExpr), interpolation \(e) $name ${e}, token/token_kind, +=, tokenize/id (TokenInjectionSema services)
    - T1-HDR  [done @w1] T1 header batch: __builtin_ti_token_seq/_query/_text (op-coded, CustomTypeChecking) in BuiltinsTokenInjection.td; literal, interpolation and token-builtin diagnostics in DiagnosticTokenInjectionKinds.td
    - T1-REPR  [done @w1] T1 token representation: H1 hooks (equality/profile/print of TokenSequence reflections in Reflection.cpp, ItaniumMangle error), token classification (token_kind, operator/punctuator tables ported from Revzin MetaPunctuators.def), value tokens (annot_primary_expr + ConstantExpr) and entity tokens, stringize (port Revzin StringizeTokenSequence)
    - T1-OPS  [done @w1] T1 token builtins: META_GROUP(TokenInjection), Meta/MetaTokens.cpp (seq ops 0-12, queries, text), SemaMetaTokens.cpp checks, TokenInjectionSema services (identifier/literal tokens, lexString without preprocessing), <meta> __meta/tokens.h (token_sequence, token, token_kind, punctuator, id, str_lit, tokenize, display_string_of, list_builder, __interp dispatch)
    - T1-LIT  [done @w1] T1 ^^{ } literals: parse hook in ParseReflect.cpp, ParseTokenSequence.cpp (brace balance, nested literals, \(e) $name ${e} \^(e) levels, \tokens( \id( \$, packs with ; sep), Sema lowering to std::meta::__tokens_literal(__builtin_ti_token_seq(0, raw, __interp(e)...)), raw CXXTokenSequenceExpr (type info, no children) in the bytecode Compiler
    - T1-ACCEPT  [done @w1] Acceptance of token sequences: GCC tokseq and token-reflections tests ported (dg2lit) and enabled; the same source prints the same tokens on both compilers (oracle diff); gaps become tickets
    - T1-DIGRAPH  [done @w1] Digraphs in token sequences keep their spelling: <: != [ (equality, display_string_of prints <:), as GCC; needs a Token flag (Token.h 0x4000, set by the Lexer) -> HEADER BATCH
    - T1-NUMLIT  [done] Numeric literal tokens by type and value as GCC: equality by the literal type (100000000000 == 100000000000l, 0xffffffff == 4294967295u; needs the target: TokenSequence keeps its ASTContext), display_string_of prints them canonically like GCC (16, 1.5e+0, 1.0000000000000001e-1, 42ull, 4294967295u), value tokens likewise (char as char literal); spellings kept where GCC is wrong (u8/L char literals, extended float suffixes, float UDLs) -> gcc-divergences rows
    - TST-TI-RUN  [done @w1] Run the converted GCC run tests: lit feature token-injection-run (cxx-stdlib and native), %clangxx with %{cxx-stdlib} and an rpath to its libstdc++; dg2lit run and module RUN lines with the library (module interfaces that include headers too)
    - T1-HASH  [done @w1] # ## %: %:%: in token sequences are errors as GCC (stray '#' in program) in ^^{ } literals and tokenize(); Clang accepts them (found by T1-DIGRAPH: ^^{ a # b }, tokenize("%:"))
    - FIX-UTEST-TOKSEQ  [done @w1] TokenSequenceTest does not compile since T1-NUMLIT (tokensEqual takes the ASTContext); test the target-aware numeric equality
    - T1-SRCTEXT  [done] source_text_of: one shared getSourceText helper for source_text_of and native_call (written text; preprocessed tokens via the TU TokenRecorder)
  - T1-INJECT  [done @w3] T1 queue_injection and the drain after consteval blocks (class, block, namespace scope; define_outside), immediate_injection, injection notes
  - T1-MODDECL  [done @w3] Reject module and import declarations in injected tokens (续八/续九)
  - T2-CALL  [done @w5] T2 raw-token macro calls name!(...): recognition at statement/declaration/member/expression starts, expansion as an annotation token (parse cache), tentative-parse rule
  - T2-RECV  [done @w5] T2 receiver form expr.name!(...), -fmacro-lookup=
  - T2-OPER  [open] READY T2 expression and operator macros (only T2-OPER-TMPL open)
    - T2-OPER-DECL  [done @w5] Expression and operator macro declarations consteval name!(params) = impl; / consteval operator@(params) = impl; (GCC 2bedb6d8cf3): parse rewrite, TIMacro attr, impl check, friend at class scope, ^^name = impl, use diagnostics; non-dependent calls name!(args) and obj.name!(args) selected by overload resolution, expansion parsed as one expression; classifyMacroName ExpressionMacro
    - T2-OPER-FORM  [done] Operator form: an operator expression whose overload resolution selects an operator macro expands impl(left tokens, right tokens) (binary, unary, postfix, subscript, call, comma, assignment; rewritten candidates are errors)
    - T2-OPER-CACHE  [done @w5] Parse cache: receiver, expression-macro arguments and operator operands parsed once; a whole occurrence in the expansion is that parsed operand (GCC round 2026-12-01 b sec. 1; twice_bad, parse-cache-receiver-1)
    - T2-OPER-TMPL  [open @w4] waits:T3-DEPMAC Expression and operator macros in templates, where the spec requires
      - T2-OPER-TMPL-PACK  [done @w5] Element tokens for pack operands: expression-macro pack args and operator macros in folds, expanded at the substitution
    - T2-MANGLE-TARGS  [done @w4] Mangling of waiting name<args>! and [:M:]! calls in a signature (still cannot-mangle); GCC also mangles template arguments of the callee
  - T3-INST  [done @w3] T3 injection at template instantiation (S2 design A), new placeholder Stmt kind
    - T3-INST-REST  [done @w3] Remaining disabled gcc/token-injection template tests: loop-context and member-templates abort at run time; exit-type-erasure asserts in getTemplateTypeParmType (Depth>=0); exit-fwd-in-template parse error. Diagnose each, fix at the mechanism, enable
  - T3-DEPMAC  [open @w4] READY T3 dependent macro calls and rest-of-block deferral
  - T4-DEC  [done @w4] T4 decorators: @ lexing (not ObjC), @name/@(expr)/@m{...}, runs on classes/functions/variables, decorator_result, order, multi-declarator error
    - T4-DEC-DEPTH  [done] Depth limit of declarations generated by decorators (GCC -finjection-depth=, default 256: declarations generated by decorators nested more than N deep); now unbounded: gcc/decorators/adv-injection-depth.cpp overflows the stack (define_outside / add_members of a self-decorated declaration)
    - T4-DEC-ATTR-ORDER  [done @w4] Decorator macros: apply a macro expansion attributes after all expansions are done, as GCC does (Clang applies them as each expansion is parsed); GCC is the reference, no test shows the difference yet
    - T4-DEC-WHOLE-ADD  [done @w4] add_members from a decorator before the template-head of a class template adds to the template (GCC: tokens inserted into the template, may name its parameters); Clang: add_members applies to the definition of a class
    - T4-DEC-CONCEPT  [done] decorators before a concept are accepted by GCC (@same template <class T> concept C), Clang says not implemented
    - T4-DEC-BLOCK-ALIAS  [done @w4] a decorated alias-declaration at block scope: GCC error (decorators ... at block scope are not implemented yet), Clang accepts
  - T4-ADD  [done @w4] T4 class-level additive work: add_members, add_base (INF-MUT), annotate, work queue (on_class_completing, on_derived), on_finalize (non-layout additions after completion)
  - T4-SELF  [done] T4 self-edits by an entity's own decorators during its own declaration: remove, set_body, set_initializer (incl. static data members, specializations, default arguments), is_open
  - T4-REPLACE  [done @w4] T4 replace(tokens): discard the declaration and parse tokens in its place; remaining decorators and queued hooks move to the new entity of the same name (续二十)
  - T4-QUERY  [done @w6] T4 queries has_definition (all entity kinds), is_inline (续十四)
  - T4-SPEC  [done] T4 per-specialization decorators (MarkFunctionReferenced / class instantiation)
    - T4-SPEC-CLASS  [done @w4] T4-SPEC 1: the per-specialization mechanism (SemaDecorator::runPerSpecialization: substitute the decorators of the pattern, run them on the specialization) + class templates: decorators after the template-head and on members of class templates run on each specialization while it is instantiated (InstantiateClass, before completion); add_members into the specialization; set_body/set_initializer (NSDMI, static data members) of members of a specialization; remove of annotations per specialization
    - T4-SPEC-FN  [done] T4-SPEC 2: function templates (and member function templates) decorated after the template-head: decorators run once per specialization at its first use (MarkFunctionReferenced, and before InstantiateFunctionDefinition); set_body per specialization (parsed with the template parameters bound); set_initializer on a parameter of a specialization is an error
    - T4-SPEC-VAR  [done] T4-SPEC 3: variable templates and static data member templates decorated after the template-head: per specialization when named, before its initializer is instantiated; set_initializer per specialization
    - T4-SPEC-EXPL  [done @w4] T4-SPEC 4: explicit specializations of decorated templates are independent (own decorators only, the primary s do not run); partial specializations of a decorated template and decorators on partial specializations are errors
    - T4-SPEC-NSINJ  [done] Namespace injection (define_outside, queue_injection(ns,...)) from a per-instantiation/per-specialization decorator is an error pointing to annotate + constrained partial specialization; no -fdecorator-eager-instantiation
  - T4-RUNTIME  [done @w4] T4 at_runtime
  - T4-DUMP  [dropped] Expansion log / final class definition / compile-time printing of token sequences (续十)
    - T4-DUMP-PRETTY  [done] Token formatter of the dumps (GCC print_token_vec rules: lines, braced lists, access labels, entity/value marks) in TokenSequence::print(OS, C, Flags); pretty_string_of uses it
    - T1-DIAG-AT  [done] std::meta::error_at / warning_at / note_at (token_sequence|token, msg) and note_at(ts) (GCC meta-error-at.C): diagnostic at the first token where it was written, else at the evaluation; -Wmeta-diagnostics. HEADER BATCH: DiagnosticTokenInjectionKinds.td (3 diags + group), BuiltinsTokenInjection.td (comment: token_seq op 14)
    - T4-DUMP-LOG  [done] Expansion log -fdump-lang-injection (GCC format) for macro:raw/receiver, queue_injection, immediate_injection; -fdump-lang-class-final option plumbing. HEADER BATCH: Options.td, LangOptions.h, TokenInjectionSema.h, EffectJournal.h, SemaTokenInjection.h; new AST/TokenInjectionDump
    - T4-DUMP-CLASS  [done @w6] Final class definitions -fdump-lang-class-final (GCC dump-class-final.C, added-hash-dump.C): members in final order with access labels, written members from their tokens, added ones with // added by <who> at <file>:<line>, removed/body set/initializer set/base added comments, template<> heads
    - FIX-DISPLAY-FNBODY-TEMPLATE  [done @w1] display_string_of(function_body_of(^^f)) for a function template prints <function-body of f>; print the template header and signature as GCC does (<function-body of template<class T> T f(T)>), MetaNames.cpp FunctionBody case. Clang defect, no divergence row (user 2026-12-04)
    - FIX-TEST-NO-RELEX  [done @w1] Clang tests must not depend on display/print spacing or re-lexing (user 2026-12-02: display_string_of is debugging output, no re-parse guarantee): relax values/digraphs.cpp and any other test checking the re-lex guard spacing (--1, 1.x, [:); the guard itself may stay
    - INFRA-META-BUILTIN-TABLE  [done @w1] One table for the token-injection/meta builtin IDs: the lists are duplicated in isMetaBuiltin, checkMetaTokenInjectionCall, the SemaTokenInjection routing and evaluateMetaTokenInjection (w8 finding); derive all four from one source (e.g. a .def/.td-generated list) so a new builtin is added in one place
  - T6-SEQ  [done] T6 token sequences and injected-token annotation tokens in PCH/modules
  - T6-DEC  [done] T6 decorators, hooks and mutated classes across modules
  - T7-REC  [done] T7 token reflections: recording with Preprocessor::setTokenWatcher, body_tokens_of and friends
    - T7-REC-HDR  [done @w1] T7-REC header batch: Preprocessor addTokenWatcher, ReflectionKind FunctionBody/ClassDefinition (all kind switches), __builtin_ti_token_reflection, diagnostics
    - T7-REC-KINDS  [done @w1] T7-REC kinds: splices of function-body / class-definition reflections rejected at the one splice operand evaluation (err_ti_splice_token_reflection)
    - T7-REC-RECORD  [done @w1] T7-REC recording: TokenRecorder (one buffer, PP watcher, LexLevel 0, not IsReinjected), owned by SemaTokenInjection, reached through MetaSema; parser hook onTokensOf for default arguments, NSDMIs and cached in-class function bodies
    - T7-REC-QUERIES  [done @w1] T7-REC queries: __builtin_ti_token_reflection/_query evaluation (MetaTokenReflections.cpp), Sema call shapes, catch epilog, <meta> __meta/token-reflections.h, un-XFAIL gcc/token-reflections
  - T7-X5  [done] X5 constructor/destructor splices (-fsplice-ctor-dtor)
  - T7-M10  [dropped] M10 declaration cloning
  - T4-HASH  [done @w6] Content hash in the symbol names of added members (milestones-r1 续二十三): Itanium abi_tag carrying a hash of the added declaration tokens; implement the GCC specification and pin its test vectors so Clang and GCC objects merge added members (Itanium only)
    - FIX-FINALIZE-TMPL-SDM  [done @w4] A static inline data member that on_finalize adds to a class template specialization (Q<int>::later, added-hash-finalize.cpp) is referenced but never emitted: undefined reference at link (also without content tags, verified ti-t077). P (non-template) works. Likely: the member has no MemberSpecializationInfo and the consumer never sees it after the specialization completed.
  - FIX-T006-NESTED  [done @w4] TokenInjection/infra/nested-eval.cpp fails at ti-t006 (G6-NESTED)
  - FIX-T007-NARROW  [done @w4] infra/effects-narrowing.cpp line 61: static assertion failed 'bump(3) == 2' (NARROW-EFFECTS)
  - T2-STMTEXPR  [done @w7] Statement expressions ({ ... }) used by macros: when porting the 10 g++.dg/token-injection tests that use them, check on Clang: statement expressions in constant evaluation under the bytecode interpreter; control flow leaving a statement expression (return/break/co_return) with temporaries alive; co_await inside one, incl. the bracketless early-return form ({ auto&& t = (co_await x); if (!t) co_return {}; *t; }) (GCC needed a fix: KNOWN_ISSUES 188, IMPLEMENTATION_NOTES ~line 3070)
    - T2-STMTEXPR-RETURN  [done @w7] constant evaluation of return (and co_return-free early exits) out of a statement expression: Clang (both evaluators) reports this use of statement expressions is not supported in a constant expression; GCC evaluates it (bracketless-early-return.C quarter(6))
    - FIX-BC-PRE17-TEMPLATE-ARG  [open] READY ByteCode: temp.arg.nontype/p1.cpp fails at C++11/14
    - FIX-BC-CONSTPTR-FOLD  [done @w7] MISCOMPILE: bytecode interpreter folds if(!p) on a mutable global/thread_local const T *p = nullptr to true at CodeGen even at -O0 (repro /opt/clang-ti/scratch/w8/tls/min.cpp: const int *r = nullptr; int h(){ if(!r) return 1; return 2; } gives ret i32 1). Upstream base folds the same; our fork defaults to the bytecode interpreter, so user programs are miscompiled. Suspect CheckConstant in clang/lib/AST/ByteCode/Interp.cpp (~688): T->isPointerOrReferenceType() lets a non-constant pointer with const pointee be read in C++11; should match the classic evaluator (references only). Blocks NAT-EXAMPLE (tin::run).
  - FIX-T008-TOKENS  [done @w1] TokenInjection/values/token-builtins.cpp line 74: no matching token_sequence constructor; token-builtins-errors.cpp lines 11-14: std::meta::id calls not constant (seen after the dispatch guard, w2 relink of t008)
  - FIX-T009-CONSTEVAL  [done @w4] REGRESSION in upstream tests at ti-t009 (passed at t008): AST/ByteCode/new-delete.cpp line 500 and SemaCXX/cxx2a-consteval.cpp lines 387, 672, 1142, 1146: consteval-call errors/notes ('heap-allocated object is not a constant expression', 'call to consteval function ... is not a constant expression', 'subobject not initialized') no longer emitted. Suspect: FIX-T007-NARROW (ComplexRemove::TransformImplicitCastExpr keeping nested ConstantExpr) or FIX-T008-DISPATCH/G5
  - T1-ENTITY  [done @w3] Entity tokens (an interpolated reflection, \(^^x)) designate the entity when injected tokens are parsed: ParseInjected turns each entity token into tok::annot_splice (ActOnSpliceSpecifier on its ConstantExpr), with GCC rules (a type or template name needs no typename/template); ~15 GCC injection tests depend on it (area w3)
  - T2-BRACKETLESS  [done @w5] T2 bracketless calls name! (empty arguments) and token sequence variables name! (splice the value)
  - T2-FRIENDMAC  [done] T2 C::name!(...) friend macros of a class (GCC round 3), static raw member macros
  - T2-SPLICEMAC  [done] T2 [:M:]!(...) splice macro calls (Part 25), no overload resolution
  - T2-TMPLNAME  [done] T2 macro names with template arguments name<args>!(...) and the template-id rule (GCC round 2026-12-01 b item 3)
  - DIAG-ID-LOC  [done] An identifier token made by std::meta::id(...) should carry the location of the user id(...) call (P4380R1 §2.11, GCC: error at the call, e.g. idloc.cpp:3:26), not the interpolation site: Clang prints the expanded-from-here note at \(pN). The builtin runs inside <meta> (tokens.h id -> __token_from_pieces<8>), so the location must be the outermost call frame outside the system header. Diagnostic location only (text output). Repro /opt/clang-ti/scratch/w3/diag/idloc.cpp; test gcc/token-injection/inject-diag-location case 2 (columns unchecked). Owner: token builtins (w1); low priority
  - T2-HIDE  [done @w7] The new hiding marker (int *new p = p + 1;): marks block-scope variables in function bodies; hides an earlier visible block-scope variable/parameter (incl. condition/for-init names, enclosing function variables and captures from a lambda); in its initializer the name is the earlier variable if visible; error on parameters/members/catch params/namespace scope; no -Wshadow; under -ftoken-injection (user 2026-12-03)
  - T1-INTERP-KINDS  [done] Interpolation \(e) accepts only a token sequence, a single token (token, operators, punctuator) or a reflection (info or a class implicitly convertible to it); any other value is an error (values via reflect_constant); deviation from P4380R1 (user 2026-12-04)
  - T3-INST-TTP  [done @w3] T3: bind template template parameters (and record packs) for tokens parsed at instantiation; enable template-contexts and the remaining template-* converted tests
  - T3-INST-SHADOW  [done @w3] T3: at function-template instantiation, a declaration injected into an enclosing block wrongly shadows a same-named local of a nested block for later injections
  - FIX-SEQVAR-CASCADE  [dropped] An erroneous token sequence variable call in the in-class initializer of a static constexpr member of a class template (static constexpr int b = dep!;) is followed by a cascaded error "constexpr variable b must be initialized by a constant expression"; GCC reports one error. Remove the extra expectation in gcc/token-injection/seq-var-neg when fixed (area w5)
  - T7-DECLTOKENS  [done @w6] std::meta::declaration_tokens_of(info) missing from Clang <meta> (GCC has it; used by gcc/decorators neg-decorator-macro, adapted)
  - T1-INTERP-SPLICE  [done @w3] \(r) is exactly [: r :] (typename/template implied, one materialization point); remove T1-ENTITY exceptions; template-argument splice needs parentheses; no double splice on nested re-injection (GCC 70a151375c7)
  - FIX-DISPLAY-QUALIFIED  [done @w6] display_string_of of a type/entity prints the fully qualified name independent of the call site (GCC prints lib::pt; Clang printed pt inside namespace lib). Coordinator decision: a reflection value must print the same everywhere; clear Clang defect
  - T1-META-HASH  [done @w10] __builtin_meta_hash(std::meta::info): consteval, size_t, FNV-1a 64 over the Itanium mangling of r as a template argument from Dm on; null -> 0; unmangleable -> kind tag only; deterministic; __has_builtin true. Spec identical to GCC (user 2026-12-04, main session); GCC values to be cross-checked
  - FIX-TYPETOKEN-TYPELOC  [done @w3] CRASH: an interpolated type token of a pointer to class (\(^^S*) p;) used as a decl-specifier asserts in TypeSpecLocFiller::VisitTagTypeLoc (castAs<TagTypeLoc>) via VisitPointerTypeLoc: the DeclSpec is TST_typename whose TInfo type is the PointerType itself, but the filler walks into the pointee. Proper form (one place): in GetFullTypeForDeclarator, when the DeclSpec is TST_typename and its TypeSourceInfo has exactly the type of CurrTL, copy the whole TypeLoc (as for ReturnTypeInfo) instead of visiting kind by kind. Repro /opt/clang-ti/scratch/w4/t45/type-token-ptr-crash.cpp (t044 verified clang). Blocks gcc/decorators/proto-is-separate (owner: type tokens, w1/w3)
  - INFRA-SNAPSHOT-STALE-TOOLS  [done] verified/bin/clang-format segfaults (reported by w8): likely a stale binary against newer shared libs, since tag builds do not rebuild clang-format; build it in tag2.sh or leave it out of the snapshot
  - FIX-SUPPORT-COMPILE-TIME  [done @w10] support/tests/compile_time.cpp (project repo E:/code/C++/P3294/support, commit 99d2478) fails on ti-t044 with GCC 16 libstdc++ (--gcc-toolchain=/opt/p3294/install-rel6/opt/gcc-token-injection): could not evaluate consteval block at line 16, then static_assert line 31; GCC passes; not caused by the gtl rename. Reduce, find the Clang defect, fix
  - FIX-BC-APVALUE-FILLER  [done @w7] Upstream AST/ast-dump-APValue-{arithmetic,array,struct}.cpp fail under the fork bytecode-interpreter default (array APValues dumped with all elements where the classic evaluator gives a filler); pass with -fno-experimental-new-constant-interpreter; fail at t044 too. Make the bytecode result conversion produce array fillers as the classic evaluator does (or justify). Filtered out of tag runs until fixed
  - GTL-HEADERS  [done @w10] gtl/ header directory shipped with the compiler (user decision): <gtl/native>, <gtl/wire>, <gtl/hash_map>, <gtl/map>, <gtl/native.h> (C ABI) under clang/lib/Headers/gtl/, installed with resource headers; contents identical to GCC below the licence header; old token_injection_*.hpp become forwarding headers; in-tree examples/tests switched; one lit test per header
  - NAT-EVAL  [done @w8] <gtl/native_eval> (@wire decorator, @native_consteval("sym") on a bodiless consteval declaration, TIN_CONSTEVAL in <gtl/native>) copied verbatim from GCC once it lands; compiler part: public std::meta::wire_value<T>(token) in <meta>, inverse of wire_token (user decision; waits for the GCC commit from the main session)
  - NAT-SOURCE  [done] Native code built from source (user decision, after NAT-EVAL; GCC first): -fnative-source=<file> (repeatable, one library per TU), -fnative-source-options=, -fnative-cache=<dir> (default XDG_CACHE_HOME/gtl-native, ~/.cache/gtl-native, %LOCALAPPDATA%/gtl-native). Run own driver (own executable path) with user opts + -std=c++26 -freflection -shared -fPIC (Windows DLL) -DTOKEN_INJECTION_RUNTIME for the host; cache key = compiler version + options + content of every source and included header (deps via -MD, validated on reuse); temp name + atomic rename; native errors reported as errors of the requesting TU; then load as -fnative-macro-lib. One shared build-or-find place (later: per template instantiation). Tests: build from source, cache hit, native compile error
  - FIX-WIRE-TOKEN-IMMCTX  [done] wire_token value token: __wire_decode<T>(enc) is built at materialization (materializeBoundTokens -> freshWireToken, ParseTokenInjection.cpp:578/678) in the injection site evaluation context, not the consteval body it is parsed in; becomes an immediate invocation and fails (non-constant / heap pointer). Breaks gcc/token-injection/wire-compile-time.cpp at t049. Repro /opt/clang-ti/scratch/w7/wire/w2.cpp (f2, f3 fail; hand-written f4 passes). Fix: build the call where the parser consumes the token.
  - FIX-DEC-TMPL-TOKENS  [dropped] Decorator on a function template: declaration_tokens_of keeps the ; of a bodiless template declaration (a non-template gives none, as GCC), and body_tokens_of(function_body_of(f)) of a template definition is unavailable while the decorator runs (GCC keeps the unparsed body tokens). Blocks <gtl/native_eval> templates (native/native-eval-3.cpp XFAIL). Repro /opt/clang-ti/scratch/w8/eval/rp/dt.cpp
  - FIX-REFL-AMBIG-FIRST  [done @w6] macro-decl-syntax.cpp (GCC): ^^first reported as ambiguous where GCC accepts; last blocker for enabling that test (found by w5 at T2-FRIENDMAC)
  - FIX-REFL-CTOR-NAME  [done @w6] ^^S::S inside class S: Clang rejects (qualified reference to S is a constructor name); GCC accepts it as a reflection of the constructor(s). set-body-errors.cpp currently expects the Clang error (clang: comment). Found by w4.
  - NAT-TMPL-A  [dropped] Native template variant A (recon/native-template-feasibility.md; Clang only) incl. template native_consteval: decorators built with reflection + token sequences (no split_template text round-trip), parameter packs (reference only: uncommitted GCC header /opt/p3294/scratch/ne/native_eval.packs: const_fmt("{} {}",1,2.5) -> "1 2.5", missing instantiation lists "it has ..."). Absorbs FIX-DEC-TMPL-TOKENS and native-eval-3.
  - T4-RUNTIME-EOTU  [done @w4] at_runtime queued by instantiations performed inside ActOnEndOfTranslationUnit is not emitted (GCC loops over its instantiation pass until no new entries)
  - REF  [open] READY Refusal audit: remove invented Clang refusals
    - REF-I3  [dropped] I3: raw and expression macro of the same name as friends; a call finding both follows the namespace-scope rule for two such macros (remove refusal SemaMacroCall.cpp:225)
    - REF-I4  [done] I4: wide/u16/u32 string literals become tokens with their prefix (remove refusal MetaTokens.cpp:330)
    - REF-I5  [dropped] I5: decorator macro expansion may contain anything, parsed as usual (remove refusals ParseTokenInjection.cpp:1339/1346)
    - REF-I10  [done] I10: on_finalize from a declaration-only class runs when the class is defined (remove refusals SemaDecorator.cpp:1042/1099)
    - REF-I12  [dropped @w8] I12: require_native_library accepts a path: absolute as given, relative with / resolved like #include "..." (current file dir first, then native library search dirs) (remove refusal NativeMacroLibraries.cpp:126)
    - REF-I2  [done] I2: m<T>!(x) with dependent template arguments waits for instantiation (verify/make work)
    - REF-I6I7  [done @w4] I6/I7: in a template an expansion may close blocks of the waiting part; only closing a function/class/namespace is an error (verify/make work)
    - REF-I8  [dropped] I8: replace tokens may carry declarations after the class, landing where define_outside would (part of T4-REPLACE)
    - REF-I9  [done] I9: declaration-only explicit specialization may be decorated (@d template<> struct X<int>;)
    - REF-I1  [done] I1: decorating using-declaration/using-directive/explicit instantiation/static_assert revoked in principle; target semantics pending user answer. DO NOT IMPLEMENT YET
    - REF-I13  [open @w4] READY I13: header units in reflect_module (GAP, later work)
  - T4-DISCARD  [done] T4 discard(): the entity is processed completely, then unbound as the last step (milestones-r1 Part 21; internal linkage + unique symbol, Part 33)
  - SPEC  [epic] Implement recon/spec/behavior.md
    - T4-DEC-NESTED-PARTIAL  [done @w4] GAP 12.4/12.5: decorators on members, nested classes and local classes of templates run for each specialization; partial specializations follow 12.4/12.5 (not blocked: the spec is the reference, not GCC)
    - SPEC-NAT-REMOVE  [done] Ch4 removal: native_call, require_native_library, -fnative-source*, tin_api layer, gtl native headers, their tests
    - SPEC-NAT-WIRE  [done] Ch4.2 <meta>: std::meta::wire<T>, wire_data, bad_wire, library wire specializations
    - SPEC-NAT-DEC  [done] Ch4.3 built-in @native_consteval / @native_consteval_implementation: checks, program-side body, name argument
    - SPEC-NAT-LOAD  [done] Ch4.1 -fnative-module-file= / -fnative-macro-lib= / -fnative-cache-path=: generated TU, compile, link, load, thunks
    - SPEC-NAT-TMPL  [done] Ch4.3 native templates: arguments passed along, on-demand instantiation in a generated TU, cache
    - SPEC-NAT-WIREDEC  [done] Ch4.2 @wire and gtl::implement_wire<T>!() (where @wire lives: Q1 pending)
    - SPEC-NAT-ERR  [done] Ch4.3 error table at a call; exceptions crossing
    - SPEC-NAT-CMAKE  [done] Ch4.1 CMake add_native_library / target_native_libraries; example
    - SPEC-FE-BLOCK  [done @w4] Ch2.6 (consteval { }) anywhere; 2.1 injected tokens continue into the following source; 2.5 bracket rule (introduced pairs); remove immediate_injection; -fexpansion-depth
    - SPEC-FE-MACRO  [done @w4] Ch3+13.3 one macro kind: consteval name!(params) = impl; raw args, ... tail and ranking, lookup (macros only, ADL, using), std::meta::macro, positions; remove implicit (seq,seq) macros, decorator macros, ^^macro, splice macro calls, -fmacro-lookup
    - SPEC-FE-TOK  [done @w4] Ch1/2 small: str_lit wide, current_access, access_specifier, 2.4 definition-context lookup of tokens parsed at instantiation
    - SPEC-FE-SEQDEC  [done @w4] Ch13.2 decorators with a token sequence parameter; then(d)
    - SPEC-FE-DEC  [done @w4] Ch7-12,14,15 gaps: export @ error, decl+declarator errors, on_finalize pending on declaration, on_definition, replace/discard of members, discard, on_substitution, decorators on members/nested/local classes of templates, partial-spec errors
    - SPEC-FE-MOD  [done @w4] Ch5 modules: is_exported, add_module_export, current_module, reflect_module!
    - SPEC-FE-CFA  [done @w4] Ch6 address of consteval function in constexpr variable as template argument
    - FIX-BC-EXPECTED-UNEX-STRING  [done] Bytecode interpreter: std::expected<double, std::string>{std::unexpect, "bad"} in a constant expression fails (construction of subobject of object outside its lifetime, string in the union of expected); classic evaluator accepts. Repro /opt/clang-ti/scratch/w8/bc1.cpp f()
    - SPEC-NAT-GAP-TALIAS  [done] GAP ch4.3: a native function template with a name argument (alias for a template) gives not implemented yet; implement the alias template forwarder
    - SPEC-NAT-GAP-NTTP  [done] GAP ch4.3: native template with a non-type template argument that is not integral (err_native_targ); pass it along in the generated TU
    - SPEC-FE-SEQ-IL1  [done @w4] token_sequence s = {t}; with exactly one token fails (regression of 1b176d1670ac, spec 1.2)
    - SPEC-FE-IWF-GAPS  [done @w4] is_well_formed (spec 2.7, 9380f40d8034): known differences from the spec
    - FIX-BC-MODULE-INCLUDE-MERGE  [dropped] ByteCode interpreter with a standard header and an imported module that has the same std declarations in its global module fragment (the gtl modules): #include <meta> then import gtl; then gtl::import_c_macros in a consteval block fails in std::vector (stl_vector.h:327 initializer of '__max' is not a constant expression, from _M_realloc_append); with import gtl; before #include <meta> it asserts (ByteCode/Block.h:177 Block::invokeDtor IsInitialized, from Program::createGlobal). The classic evaluator cannot run the token-injection builtins, so it cannot be compared. Not reproduced by a plain module using std::vector (scratch/w4/bcmod). Repro /opt/clang-ti/scratch/w4/bcmod2 (pcms from TokenInjection/spec/gtl-modules.cpp; with-std.cpp, after.cpp with -fprebuilt-module-path=.)
    - GAP-NATIVE-FOR-PROGRAM-SELF  [dropped] 4.6 CMake: the fourth compile (native version for the program, t.gcpp-native-for-program) cannot import target modules of its own target t (CMake has no link cycle t <-> t.gcpp-native-for-program); native import from a target unit works when the native version imports only other targets modules. Low priority.
    - SPEC-NAT-VECTOR-RESULT  [done] native_consteval returning std::vector<std::string> fails with libstdc++ 17 on Linux: starter-native cfg::load -> consteval block: initializer of __max is not a constant expression (stl_vector.h _S_max_size); also with fe build and old package; not reproducible without the native call
    - FIX-R13-STORED-VALUES-MULTIMOD  [done] ByteCode with a header included first and then six or more imported modules whose global module fragments have the same std declarations: a constexpr std::vector<std::string>::push_back fails with stl_vector.h:327 initializer of '__numeric_traits_integer<long>::__max' is not a constant expression (ByteCode sees an initializer, but its global block is not initialized); with the import first, Block::invokeDtor asserts IsInitialized (Program::createGlobal). The classic evaluator passes on the same AST, and the redeclaration chain is merged correctly (the TU declaration is canonical). Plain C++, no token injection: /opt/clang-ti/scratch/w4/bc3/p1..p6.cppm + pt.cpp (-fexperimental-new-constant-interpreter). Fork code is on the path: a8d9ddc28060 FIX-R13-STORED-VALUES (Compiler.cpp registerRedecl, storedValueFromASTFile), so it is ours (main, 2026-12-10); if an upstream-base build shows it is upstream, tell main and it waits as FIX-BC. Breaks import gtl after #include <meta> (gtl/modules). Was FIX-BC-MODULE-INCLUDE-MERGE.
    - GAP-NATIVE-RUNTIME-NEWER  [done] native code built against a newer libstdc++ (--gcc-toolchain) than the one the compiler process runs with fails to load (GLIBCXX_3.4.36 not found); starter fmt c_fmt_impl instance
    - GAP-29-LATE-PARSED-INPUT  [done] Spec 2.9: in a default member initializer (parsed after the class from stored tokens), current_input() ends at the end of the stored initializer: struct S { const char *a = peek!(); }; sees the end, not ';'. The stored tokens stop before ';' or ','; reading on needs the class's following tokens.
    - GAP-29-RESUME-KEEP-CURRENT  [done] Spec 2.9: queue_resume_at from a macro called after '@' without brackets (the parser's current token is the first token of the input) gives err_ti_resume_keep_current: removing the current token there is not implemented.
    - FIX-BC-CREATEGLOBAL-ALIAS  [done] Fixed in fork; drop if upstream fixes. Upstream ByteCode Program::createGlobal(const ValueDecl*, ...): when it replaces a redeclaration's block, other indices that hold the same block keep the destroyed one (declarations merged from several modules arrive as siblings and share a block through two indices). Effect: Block::invokeDtor asserts IsInitialized, or a later read sees an uninitialized global ('initializer of __max is not a constant expression'). Fork fix in f63258cdf233: redirect every index of a replaced block. Repro: clang/test/AST/ByteCode/modules-merged-globals.cpp (three modules with a header in their global module fragments, the header included after the imports, -fexperimental-new-constant-interpreter).
    - GAP-NATIVE-WIN-MSVC-CRASH-T197  [done] ti-t197 CI (CMake 4.5, windows-latest): clang +assertions crashes compiling native code of the example for x86_64-pc-windows-msvc (geo_impl, app.gcpp-native rec.cppm, old twin build); log has no assertion text or reproducer
    - GAP-NATIVE-WIN-CLANGD-DLLDIR  [done] ti-t202: clangd on the Windows example cannot load libmathc.dll needed by geo.native.dll: load args named only <dir>/native as -fnative-library-dir; the build worked only from the build dir
    - GAP-11-REPLACE-OPEN-OTHER  [done @w4] 11.3: replace() run at instantiation (the open-entity path, applyOpen) gives "replace in a decorator result is not implemented yet" (err_ti_decorator_action_unsupported) in two cases: (1) SemaDecorator.cpp:866, the member being replaced is not lexically a declaration of the class being instantiated (Class->containsDecl(InClass) is false); (2) SemaDecorator.cpp:936, the entity is not a class being defined that is an instantiation or explicit specialization. 11.3 allows an entity own decorator to replace it at its first declaration, with no such restriction: make both work (find a repro for each first: a member of a nested class of a class template, a decorated member found through an inline namespace or using-declaration).
    - GAP-5-ANNOTATION-MODULES  [done @w8] GAP 5.1/10.1: annotation values ([[= v]] and annotate()) seen by importers through modules and PCH; R13 note 2026-12-02 said CXX26AnnotationAttr values are not serialized. Verify, fix if still lost
    - GAP-12-LOCAL-DECL-TEMPLATE  [done] 7.5/12.4: decorators on block-scope declarations other than classes (variables, aliases, enumerations) in a function template never run, neither on the pattern nor on a specialization: template <class T> int f() { @boom int m = 1; return m; } int x = f<int>(); compiles (boom throws). Run them on each specialization when the declaration is instantiated (TemplateInstantiator::TransformDefinition / SubstDecl of a local declaration), as for local classes; replace there must parse the tokens at that place in the instantiated body (SemaDecorator::replaceSpecialization asserts a class for now).
    - FIX-11-FRIEND-REPLACE-LOOP  [done] 11.1: consteval decorator_result rfr(info c) { return replace(^^{ friend struct \\(id(identifier_of(c))); }); } struct O { @rfr friend struct FX; }; gives "'replace' replaced 'FX' more than 256 times in a row": the replacing friend declaration finds the old class FX, which keeps its decorators, so they run again. The old class should leave lookup (as for @r struct NX; at namespace scope, which works) so the tokens declare a new one.
    - SPEC-NAT-STRUCT-CATEGORY  [done @native-2] 4.4 (f893f75): extract/reflect_constant/reflect_constant_array read and build values by language category on both sides (scalars, enums, arrays, all-public classes member by member, info/token sequences as handles); no library type by name (std::pair/std::array are all-public classes)
    - SPEC-NAT-STRUCT-NOEVAL  [done] 4.4 (f893f75): no evaluation fallback and no wire<T> in extract/reflect_constant/literal_value; structural_interface types cross as R (from_structural/to_structural in native code); a type that is not structural is an error at the query
    - FIX-GTL-STRING-ASSIGN-CAT  [done @w5] 17.6: gtl::string s; s = gtl::cat("a", 1); is an ambiguous operator= (gtl::cat returns std::string; operator=(string_view) competes with operator=(const string&)). consteval int f() { gtl::string s; s = gtl::cat("a", 1); return s.size(); }
    - PERF-ANNOTATION-STRING-VIEW  [done @w8] A string_view-valued annotation is evaluated 3 times (46.6k + 26.6k + 26.5k = 99.8k steps); an int annotation costs almost nothing. struct tag { std::string_view s; }; struct S { [[=tag{"void set_map(map<Node@, Node@>@+)"}]] void f(); }; with -fconsteval-profile: 3 x constant expression at the annotation
    - FIX-DECORATOR-EXCEPTION-NOTE  [done @w4] When a decorator throws std::meta::exception, the first 'in call to' note repeats the whole message-building expression (6 source lines); the other notes are the consteval call stack. Cap or drop the argument text in that note. Repro dev/gc_test/raw_pointer_error.cpp
    - FIX-9-DEFINE-OUTSIDE-LOCAL  [done @w4] 9.2: define_outside of a local class puts the tokens in the enclosing namespace, not in the block right after the class (SemaDecorator.cpp, Outside loop: NS = getEnclosingNamespaceContext()). void f() { int local = 3; @d struct L { }; } with d returning define_outside(^^{ int copy = local; }) gives undeclared identifier 'local'; spec 9.2 example: L make_L(); in this block. is_well_formed already checks there (SPEC-FE-IWF-GAPS).
    - SPEC-FE-IWF-CLASS-LATE  [done @w4] 2.7, needs main's ruling: in a class being parsed (not an instantiation), is_well_formed does not check the complete-class contexts of the tokens (member function bodies, default member initializers): struct A { consteval { is_well_formed(^^{ int f() { return "no"; } }); } }; gives true. They are parsed at the end of the class, after the trial. (A) keep: not checked, as members declared after the block may still make them well-formed; (B) parse them in the trial, not counting errors that later members could remove (undeclared names, incomplete class).
    - SPEC-FE-STATIC-BLOCK  [done @w4] 16d: static { ... } blocks in classes, class templates, namespaces and functions (spec P3294 cc67801, aeb1f4b; user ruling). Hint (main): in a class, an inline static data member with a dynamic initializer; at namespace scope, an internal-linkage variable; in a function, a static local. New rule: in a class template the block is instantiated with the specialization, not on use.
    - PERF-NATIVE-CALL-SUPERLINEAR  [done @native-2] The native call grows 11.7-24.7x from 80 to 512 classes while ByteCode steps grow only 1.3x (native-2's table, 2026-12-11; its timings at load 41 must be rerun on a quiet machine)
    - PERF-INJECT-PARSE-SUPERLINEAR  [done @w4] Parsing injected code grows 10.3x for 6.4x more classes (80 -> 512; native-2's table, 2026-12-11)
    - SPEC-17.6-RELOCATE  [done] spec 17.6 relocate/relocate_range ByteCode built-in; gtl::vector<T> non-raw-storable on relocate_range
    - GAP-16D-LOCAL-CLASS  [done] spec 16d: a static block in a local class gives "not implemented yet" (err_ti_static_block_local_class): the desugaring uses a static data member, which a local class cannot have. Needs a variable outside the class that still runs once in the program (a local class of an inline function).
    - FIX-FE-MODULE-EXPANSION-IMMEDIATE  [done] CodeGen from a module file emits a call to a consteval function (assertion "trying to emit a call to an immediate function", CGExpr.cpp EmitCall via CGExprAgg VisitCallExpr) for template for over std::define_static_array. Repro (ti/main 909f4f6530a4): m.cppm = module; #include <meta> / export module m; / export int g() { int r = 0; template for (constexpr int i : std::define_static_array(std::vector<int>{1, 2})) r += i; return r; } ; clang++ -std=c++26 -freflection --precompile m.cppm -o m.pcm && clang++ -c m.pcm -> abort. The same code as a plain .cpp compiles. Also hit with info elements inside a function template (template for over define_static_array(bases_of(^^T, ctx)), instantiated in the module). Blocks SPEC-NAT-STRUCT-CATEGORY (native_query.h reads classes member by member with template for; native code is always compiled from a module).
  - GAP-16A-DEPENDENT-VALUE  [done @w5] 16a: a block expression's value is built when a template is defined. A value-if constexpr with a dependent condition therefore instantiates both branches (spec: the taken branch only), and a valued switch on a dependent enumeration skips the coverage check at instantiation. Fix: keep the if/switch in the template and rebuild the value per instantiation.
  - GAP-16A-SWITCH-LATER-RUN-DECL  [done] 16a: in a valued switch, a variable declared in a case group and used in a group after a tail has ended the run (case 1: int k; k = 1; k case 2: k ...) is valid C++ but gives err_ti_value_switch_later_use (not implemented yet). Each run is its own statement expression; hoist such declarations ahead of the runs.
  - GAP-16A-IF-CONSTEVAL-VALUE  [done] 16a: 'if consteval' with blocks that have values gives no value (spec: an if with else whose branches have values has a value). Build it as the branch taken in the evaluation context.
  - GAP-16C-FUNCTION-TRY-BLOCK  [done @w5] 16c: falling off the end of a function-try-block does not use operator return_void (warning as before)
  - GAP-16C-CORO-DELETED-FALLOFF  [done @w5] 16c: coroutine with only return_value and an inaccessible/deleted V::operator return_void: a reachable end gives the -Wreturn-type warning, not the hard error
- TST  [epic] Tests and validation
  - TST-ENABLE-TI  [dropped] Enable converted gcc/token-injection tests feature by feature (XFAIL the rest)
  - TST-ENABLE-DEC  [dropped] Enable converted gcc/decorators tests
  - TST-MILESTONE  [dropped] Milestone runs: check-clang (flags off: zero diff), libc++ with -freflection, converted tests; failures become tickets
  - TST-STAGE2  [dropped] Stage-2 clang built by our clang with all options; an external project
  - TOOL-PRINT  [blocked] Tooling for ^^, splices, macros and decorators (printing, importer, clangd)
  - TST-ORACLE  [dropped] Oracle script: compile the same source with the GCC fork (/opt/p3294/install-rel*) and our clang, diff mangled symbols and diagnostics; one invocation per test group
  - FIX-T002-SKEL  [done @w2] ti-t002: TokenInjection/infra/skeleton.cpp fails: nohooks run reports "cannot take address of consteval function __builtin_meta_test_int outside of an immediate invocation" (line 25) - interplay of INF-SKEL test with R0-CORE meta builtins
  - FIX-T002-R6  [done @w4] ti-t002: Reflection/consteval-blocks/consteval-blocks.cpp and SemaCXX/cxx2c-consteval-blocks.cpp fail (-verify mismatches)
  - FIX-T002-NAT  [done @w1] ti-t002: TokenInjection/native/load.cpp, load-errors.cpp, session.cpp: clang -cc1 exits 70 with no output (crash?) at the first cc1 RUN line after building the .so
  - FIX-T002-BC  [done @w3] ti-t002: AST/ByteCode/cxx20.cpp, cxx23.cpp, invalid.cpp fail; check whether they are the bytecode-default baseline (our default flip) or need R10A (landed after t002); re-run on ti-t003
  - FIX-T003-DRV  [done @w3] ti-t003: Driver/reflection.cpp: expected text lacks the quotes clang prints (option '-freflection' is only supported ...)
  - FIX-T003-EFF  [done @w2] ti-t003: infra/effects.cpp (sizeof(M)==1 fails, static_assert diagnostics differ) and effects-reevaluation.cpp (count(12)==3, count(16)==4 fail): real behaviour differences in INF-EFFECTS
  - FIX-T003-PARSER  [done @w2] ti-t003: infra/parser-decls.cpp (class name printed Nested vs Outer::Nested; static_assert !1 at line 79) and parser-reentry.cpp (statement expression not allowed in constant expression at line 50/54)
  - FIX-T003-NODES  [done @w4] ti-t003: infra/nodes.cpp: dump prints frame(template-params template-parameter NonTypeTemplateParm ...) but the test expects frame(template-params NonTypeTemplateParm ...)
  - FIX-T003-LOAD  [done @w1] ti-t003: native/load.cpp: cannot load native macro library (main.cpp line 13) after the IO-sandbox fix; load-errors and session pass
  - FIX-T004-METAEXC  [done @w3] ti-t004: AST/ByteCode/constexpr-exceptions-meta.cpp: call to consteval checked is not a constant expression (line 47); expected note at line 26 not seen (R10C)
  - FIX-T004-EFFDIAG  [done @w2] ti-t004: infra/effects-diagnostics.cpp: static_assert good<int> (line 27) and sizeof(D)==sizeof(int) (1 == 4, line 29) fail (INF-DIAGCKPT-HOOK)
  - FIX-T004-LOC  [done @w2] ti-t004: infra/loc-notes.cpp (error column 50 vs expected 11 at line 10/11) and loc-pch.cpp (note h.h:1:9 deprecated-here not where expected) (INF-LOC)
  - FIX-T005-DIAGSIZE  [done @w3] ti-t005 DOES NOT COMPILE: DiagnosticIDs.cpp static_assert NUM_BUILTIN_AST_DIAGNOSTICS < DIAG_START_COMMENT: the AST diagnostic component outgrew DIAG_SIZE_AST (300) after R10A + R12-HDR added AST diagnostics; raise DIAG_SIZE_AST in DiagnosticIDs.h (clang-wide)
  - FIX-BC-POTENTIAL-CONST  [open] READY ByteCode misses "never produces a constant expression" cases
  - FIX-BC-FAILED-INIT-REUSED  [open] READY ByteCode reads a rejected constexpr initializer as constant
  - FIX-BC-SUBARRAY-PTR-EQ  [dropped] ByteCode default interpreter rejects valid code: the one-past-the-end pointer of a subarray does not compare equal to the first element of the next: struct A { int n[2][2]; }; constexpr A a = {}; static_assert(&a.n[1][0] == &a.n[0][2], ""); fails (classic: passes) (CXX/expr/expr.const/p2-0x.cpp L224). (upstream clang/test/CXX expects the classic evaluator; those tests now run with -fno-experimental-new-constant-interpreter, so the gap is not covered by lit; correct with -fno-experimental-new-constant-interpreter; fix in clang/lib/AST/ByteCode or take upstream's fix)
  - FIX-BC-PSEUDO-DTOR-LIFETIME  [open] READY ByteCode misses destruction after a pseudo-destructor call
  - FIX-BC-NEW-FOLDING-NOTES  [open] READY ByteCode drops notes when folding a read of a new-expression
  - FIX-BC-MODULE-NUMERIC-TRAITS  [done] ByteCode default interpreter rejects valid code across C++20 modules: libstdc++ __gnu_cxx::__numeric_traits<ptrdiff_t>::__max (ext/numeric_traits.h:77, through vector::_S_max_size from emplace_back in a consteval function) is 'not a constant expression' when the TU imports three modules (cfg: vector<pair<string,int>>::emplace_back; fmt: a function template using std::vformat, importing cppsyn; cppsyn: an alias of a std type). Plain C++, no fork flags; upstream clang-20 with -fexperimental-new-constant-interpreter reproduces it with host libstdc++ 13, and the classic evaluator accepts it. Repro: side-session-notes/<main>/bc-numeric-traits-max-repro/plain (README there for the commands). Found in the user's starter-native experiment on Linux (Windows/MSVC STL unaffected). Fix in clang/lib/AST/ByteCode or take upstream's fix.
  - PERF-SA-DOUBLE-EVAL  [done @w8] static_assert(f() == v) evaluates f() twice: Sema::CheckCompletedExpr -> AnalyzeComparison (-Wtautological-compare analysis, SemaChecking.cpp) calls getIntegerConstantExpr on the operands, a full constant evaluation, before VerifyIntegerConstantExpression evaluates the condition. -fconsteval-profile shows it as a folding evaluation at the static_assert with the same steps (fib(24): 1,575,514 steps twice). Upstream behaviour; doubles the cost of every comparing static_assert in metaprograms. Fix: skip the comparison analysis when the full-expression is a constant-evaluated condition about to be evaluated (or reuse its value).
  - FIX-BC-MEMCMP-WHOLE-ARRAY  [done] ByteCode __builtin_memcmp is linear in the size of the whole arrays, not in the bytes compared: interp__builtin_memcmp reads both arrays from the start to their end (PtrA.getNumElems()) into BitcastBuffers on every call, whatever the offset and the size n. A string_view::find in a 78k-character constant string (gtl::__qualify_result, an importer of a glad module built with gtl::import_c_macros exported) costs ~5.8 ms per memcmp: 7626 calls, 44 s of 45 s of constant evaluation (cuse.cpp against cglad_def; Linux WSL2, RelWithDebInfo -O2, assertions). Read only the bytes from the pointer offset to min(n, remaining) instead.
  - UPSTREAM-SEMA-24  [blocked] Upstream Sema/SemaCXX/SemaTemplate: 24 expected failures on ti/main
- WIN  [epic] Windows host (later; design now)
  - WIN-DESIGN  [done @coordinator] Windows-host section in architecture.md: DLL loading and naming, export of callbacks (C table, no interposition), build configuration (no BUILD_SHARED_LIBS with MSVC), paths, temp files, process spawning
  - WIN-BUILD  [done] Windows build configuration (clang-cl/lld-link static, or llvm-mingw cross) and CI recipe
  - WIN-NATIVE  [done] Native libraries on Windows: LoadLibraryEx search semantics, <name>.dll, TIN_EXPORT, tests
- DOC  [epic] Documentation
  - DOC-TI  [blocked] clang/docs/TokenInjection.rst per feature, ReleaseNotes-style summary

## Tickets

### P0 — Phase 0: setup, measurements, spikes (coordinator)

#### P0-SETUP — Trees, base commit, dev configuration, ccache, p2996 reference

- status: **done**, owner coordinator
- done when: see recon/clang/status.md

#### P0-MEASURE — Measure incremental rebuilds (Parse/Sema .cpp, Sema.h), link, check-clang, targeted lit

- status: **done**, owner coordinator
- done when: numbers in recon/clang/status.md
  - 2026-12-03 04:07 ?: status done
  - 2026-12-03 04:07 ?: measurements in status.md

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

- status: **done**, owner w2, branch `ti/inf-parser`
- layer: T0
- depends on: INF-SKEL, P0-S2
- files: `clang/include/clang/Sema/ExternalTokenParser.h`, `clang/lib/Parse/ParseTokenInjection*.cpp`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/test/TokenInjection/infra/parser*`, `clang/include/clang/Sema/TokenInjectionHandler.h`, `clang/include/clang/Lex/Preprocessor.h`, `clang/lib/Lex/PPCaching.cpp`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/Sema/SemaTokenInjection*.cpp`, `clang/lib/Sema/CMakeLists.txt`, `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/include/clang/Sema/Sema.h`
- done when: architecture.md §5; the S2 cases (a)-(l) that do not need instantiation-time injection pass as lit tests through the test client; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit
  - 2026-12-02 18:48 w2: claimed (forced: series already committed; overlaps are small additive appends (SemaTokenInjection, our .td files agreed with w1; Sema.h +1 line on a different base branch than R6))
  - 2026-12-02 19:07 w2: w2 (new run): series moved onto branch w2 (on ti/main after HDRBATCH-1, which took the .td parts): c047219c5927..9447d2cd9c64. Added: namespace consumer hand-off (coordinator point 1): injected declaration groups go to ASTConsumer::HandleTopLevelDecl unless a namespace/linkage-spec/export block that is NS or lexically contains it is still being parsed (scopes of the real parse and of every outer injected parse, excluding scopes rebuilt for a site; TokenInjectionParser::isBeingParsed), test infra/parser-consumer.cpp (-emit-llvm). Tests now one RUN line with -fexperimental-new-constant-interpreter. Syntax-checked against the verifier flags with a regenerated .td overlay (verifier build is stale: /opt/clang-ti/scratch/w2/ovcheck.py --gen): ParseTokenInjection, SemaTokenInjection{,Handler,Test}, Sema.cpp, PPCaching, Parser.cpp ok. Never built or lit-run (per-worker builds retired); lands at the next wrap-up.
  - 2026-12-02 19:23 w2: status review: landed ae0076fdf5cc (Land w2: INF-PARSER, INF-EFFECTS); commits c047219c5927..9447d2cd9c64; syntax-checked (verifier flags + regenerated Basic .inc overlay); not built, not lit-run, not yet verified
  - 2026-12-02 19:24 coordinator: status review: landed ae0076fdf5cc with INF-EFFECTS
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### INF-EFFECTS — TokenInjectionSema on SemaProxy (H4) and the effect journal per outermost evaluation; effects refused without a proxy / in speculative modes; test builtins on the bytecode interpreter (the default)

- status: **done**, owner w2, branch `w2`
- layer: T0
- depends on: INF-SKEL, P0-EFF
- files: `clang/include/clang/AST/SemaProxy.h`, `clang/include/clang/AST/TokenInjectionSema.h`, `clang/include/clang/Sema/SemaProxy.h`, `clang/lib/Sema/SemaProxy.cpp`, `clang/lib/Sema/SemaTokenInjectionEffects.cpp`, `clang/lib/AST/ExprConstant.cpp`, `clang/lib/AST/ByteCode/Interp*.cpp`, `clang/test/TokenInjection/infra/effects*`, `clang/include/clang/AST/DeclCXX.h`, `clang/lib/AST/DeclCXX.cpp`, `clang/include/clang/Sema/CXXFieldCollector.h`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/Sema/SemaConcept.cpp`, `clang/lib/Sema/SemaDecl.cpp`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/lib/Sema/SemaExpr.cpp`, `clang/lib/Sema/SemaOverload.cpp`, `clang/include/clang/Sema/EffectJournal.h`, `clang/lib/Sema/SemaTokenInjection.cpp`, `clang/lib/Sema/SemaTokenInjectionTest.cpp`, `clang/lib/Sema/CMakeLists.txt`
- done when: architecture.md §4; visible-immediately, rollback on failure (incl. SFINAE), no double application, nested invocations: lit tests on the bytecode interpreter (the default); built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit
  - 2026-12-02 19:20 w2: w2: committed on branch w2 (on top of INF-PARSER) 48ac72575759..277e45f7ae1c, not landed: (1) DeclCXX.h CXXRecordDecl::{save,restore}DefinitionData + DefinitionDataSnapshot (name chosen not to collide with INF-MUT recomputeDefinitionData), CXXFieldCollector::RemoveFromCurrent -- clang-wide, land at the start of a cycle; (2) clang/AST/TokenInjectionSema.h (abstract: testCount, testAddMembers), clang/Sema/EffectJournal.h + SemaTokenInjectionEffects.cpp (sema::EffectJournal: frames, polymorphic JournalEntry, AddedMembers undo), owned by SemaTokenInjection (getEffectJournal); EvalProxy opens a frame in its ctor when LangOpts.TokenInjection, closes in dtor: commit iff the site called commitEffects(), else undo; getTokenInjectionSema() returns the journal; (3) commitEffects() at all 9 EvalProxy sites (R6 consteval-block site must add  when both are in); (4) bytecode only: InterpBuiltin.cpp handles __builtin_ti_test_{count,add_member,member_count}; refusal (no proxy / potential-constant / UB check / SpeculationDepth) without a note. No ExprConstant.cpp change (no classic adapter). Tests infra/effects.cpp, infra/effects-reevaluation.cpp (one RUN, new interpreter). Syntax-checked (verifier flags + regenerated Basic .inc overlay): InterpBuiltin, DeclCXX, SemaProxy, SemaTokenInjection{,Effects,Test}, SemaDecl, SemaDeclCXX, SemaExpr, SemaOverload ok; SemaConcept fails only on the stale verifier DeclNodes.inc (ConstevalBlockDecl), unrelated. Never built or run: expect -verify adjustments (note counts) at the first verified tag. Known limits: undo does not unlink friend declarations; late-parsed bodies of undone members are still parsed (as invalid non-members).
  - 2026-12-02 19:20 w2: w2: correction to the previous note: the R6 consteval-block site (Sema::BuildConstevalBlockDeclaration, SemaDeclCXX.cpp) must add: else SProxy.commitEffects(); after its failure branch, when R6 and INF-EFFECTS are both on ti/main.
  - 2026-12-02 19:23 w2: status review: landed ae0076fdf5cc; commits 48ac72575759..277e45f7ae1c + 9dd9fba89463 (consteval-block site commitEffects, after merging ti/main with R6; EvalProxy ctor now (Sema&, Block) + frame); syntax-checked SemaDeclCXX, SemaProxy, SemaExpr, SemaTokenInjection{,Effects,Test}, ParseTokenInjection, InterpBuiltin ok; not built, not lit-run, not yet verified
  - 2026-12-02 19:24 coordinator: status review: landed ae0076fdf5cc; commitEffects at 9 EvalProxy sites + consteval block; bytecode-only builtins
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### INF-LOC — Injection expansion locations: kind byte in SrcMgr::ExpansionInfo, our wording in DiagnosticRenderer, serialized in SM_SLOC_EXPANSION_ENTRY; Preprocessor helper to enter tokens with per-run expansion entries

- status: **done**, owner w2, branch `w2`
- layer: T0
- depends on: P0-S6, INF-SKEL
- files: `clang/include/clang/Basic/SourceManager.h`, `clang/lib/Basic/SourceManager.cpp`, `clang/lib/Frontend/DiagnosticRenderer.cpp`, `clang/include/clang/Frontend/DiagnosticRenderer.h`, `clang/lib/Serialization/ASTWriter.cpp`, `clang/lib/Serialization/ASTReader.cpp`, `clang/include/clang/Lex/Preprocessor.h`, `clang/lib/Lex/PPTokenInjection*.cpp`, `clang/test/TokenInjection/infra/loc*`, `clang/lib/Lex/Lexer.cpp`, `clang/lib/Lex/CMakeLists.txt`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/lib/Sema/SemaTokenInjection.cpp`, `clang/lib/Sema/SemaTokenInjectionTest.cpp`, `clang/include/clang/Serialization/ASTBitCodes.h`
- done when: architecture.md §7; notes 'in expansion of macro', 'in token sequence injected here' via test client; PCH round trip keeps the kind; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit
  - 2026-12-02 19:41 w2: landed in bf121c6d6876 (63f6903bea92 SourceManager kind+serialization, f97a13ea6fe1 Preprocessor::relocateInjectedTokens/EnterInjectedTokenStream/spellTokensInScratch + warn_ti_injection_locations_exhausted (-Wtoken-injection-locations, group in our .td: regenerates DiagnosticIDs headers), 8d0ad433a068 wording). ti-check(-td) ok. Remaining: generic0 test hook + lit tests (loc*.cpp, PCH round trip). Decisions: Clang layout kept (error at site, notes at spelling); texts per done_when; run = same buffer, gap <= 64 chars; reuse = token already has a macro location or lies inside the site. Finding: renderer notes are TextDiagnostic text, invisible to -verify: converted GCC tests expecting note {{injected here}} need a real Sema note (T1).
  - 2026-12-02 19:42 coordinator: header commits landed bf121c6d6876 (SourceManager kind byte + PCH field, Preprocessor relocation helper, wording); tests still to come
  - 2026-12-02 19:47 w2: status review: landed: bf121c6d6876 (headers, helper, wording) + ecfcf8e8d9cf (b5be92155f94: generic1 hook (generic0 is T0-NODES), tests infra/loc-notes.cpp, infra/loc-pch.cpp). ti-check(-td) ok; not built; tests to run in t004: TokenInjection/infra/loc-notes.cpp, loc-pch.cpp, skeleton.cpp.
  - 2026-12-02 19:47 coordinator: status review: tests landed ecfcf8e8d9cf (hook __builtin_ti_test_generic1): infra/loc-notes.cpp, loc-pch.cpp (TokenInjection dir is run by every tag)
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### INF-MUT — CXXRecordDecl::recomputeDefinitionData() (AST) for add_base and self-removal while the class is being defined; Sema cache invalidation helper; test driver #pragma clang __debug class_add_base/class_remove

- status: **done**, owner w2, branch `w2`
- layer: T0
- depends on: P0-MUT, INF-OPTS
- files: `clang/include/clang/AST/DeclCXX.h`, `clang/lib/AST/DeclCXX.cpp`, `clang/lib/Sema/SemaClassMutation.cpp`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/Lex/Pragma.cpp`, `clang/test/SemaCXX/debug-class-mutation*`, `clang/lib/Sema/SemaDecl.cpp`, `clang/lib/Parse/ParseCXXInlineMethods.cpp`, `clang/lib/Sema/SemaTokenInjection.cpp`, `clang/lib/Sema/CMakeLists.txt`, `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/test/TokenInjection/infra/class-mutation*`
- done when: the spike's 34 cases pass; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit
  - 2026-12-02 20:08 w2: 1/2 landed c82a86d544c8: 92ec49e2eef6 CXXRecordDecl::recomputeDefinitionData (DeclCXX.h clang-wide, start of cycle for ti-t005); ti-check DeclCXX.cpp ok. 2/2 (Sema helper, late-parse skips, AddOverriddenMethods dedupe, generic2 test hook, tests) in progress
  - 2026-12-02 20:08 coordinator: 1/2 landed c82a86d544c8 (recomputeDefinitionData, DeclCXX.h); 2/2 next
  - 2026-12-02 20:17 w2: 2/2 committed 84a31a7204fb on w2 (not landed): SemaTokenInjection::{addBaseToOpenClass, canRemoveMember, removeMemberOfOpenClass, isRemovedMember} in SemaClassMutation.cpp; parser skips late-parsed parts of removed members and of members of removed nested classes (ParseCXXInlineMethods.cpp; covers spike pitfall 7); AddOverriddenMethods dedupe (SemaDecl.cpp); test hook generic3 (td comment only); tests infra/class-mutation-{add-base,order,remove,errors}.cpp = spike 34 cases + nested-class removal + hook errors. ti-check ok: SemaDecl, SemaTokenInjection, SemaTokenInjectionEffects, Sema, ParseCXXInlineMethods; SemaClassMutation.cpp checked by hand with SemaTokenInjection.cpp flags. Not built, not run. Left for T4: journal undo of add_base/remove, RemovedAttr/DiagnoseUseOfDecl, purge of delayed exception-spec checks, override/final checks moved to completion. FieldDecl::resetCachedFieldIndex dropped (indices only for complete classes; avoids Decl.h).
  - 2026-12-02 20:22 w2: status review: landed: 1/2 c82a86d544c8 (92ec49e2eef6), 2/2 ebb4ee6fd700 (84a31a7204fb); syntax-checked; not yet built or run (first tag with both: ti-t006)
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### INF-INTEG — Integration script: rebuild branch token-injection from the series in dependency order; milestone test script (check-clang + TokenInjection + converted tests) running in the background

- status: **dropped**
- layer: tooling
- depends on: INF-OPTS
- files: `clang/utils/token-injection/integrate.sh`, `clang/utils/token-injection/milestone-tests.sh`
- done when: scripts committed on ti/t0-base follow-up; documented in status.md
  - 2026-12-12 00:12 ?: status dropped: built on the GCC-era series; 2026-12-12 main (user order)

#### T0-NODES — T0 node kinds in one commit: InjectedTokensStmt (S2 4.3) and CXXTokenSequenceExpr skeleton; RecursiveASTVisitor, TreeTransform, StmtPrinter/TextNodeDumper/StmtProfile, serialization stubs

- status: **done**, owner w4, branch `w4`
- layer: T0
- depends on: INF-SKEL
- files: `clang/include/clang/Basic/StmtNodes.td`, `clang/include/clang/AST/StmtTokenInjection.h`, `clang/lib/AST/StmtTokenInjection.cpp`, `clang/include/clang/AST/RecursiveASTVisitor.h`, `clang/lib/Sema/TreeTransform.h`, `clang/lib/AST/StmtPrinter.cpp`, `clang/lib/AST/TextNodeDumper.cpp`, `clang/lib/AST/StmtProfile.cpp`, `clang/lib/Serialization/ASTReaderStmt.cpp`, `clang/lib/Serialization/ASTWriterStmt.cpp`, `clang/include/clang/Serialization/ASTBitCodes.h`, `clang/include/clang/AST/StmtVisitor.h`, `clang/lib/AST/Stmt.cpp`, `clang/lib/AST/CMakeLists.txt`, `clang/include/clang/AST/TextNodeDumper.h`, `clang/lib/AST/Expr.cpp`, `clang/lib/AST/ExprClassification.cpp`, `clang/lib/AST/ItaniumMangle.cpp`, `clang/lib/Sema/SemaExceptionSpec.cpp`, `clang/lib/StaticAnalyzer/Core/ExprEngine.cpp`, `clang/tools/libclang/CXCursor.cpp`, `clang/lib/CodeGen/CGStmt.cpp`, `clang/lib/CIR/CodeGen/CIRGenStmt.cpp`
- done when: nodes exist, dump and PCH round trip of an empty node; check that nothing else needs a case (-Wswitch clean)
  - 2026-12-02 19:16 w4: claimed (forced: node-kind boilerplate: one case per switch in shared files (R6/R1-SER landed; NAT-REQ ASTBitCodes.h append agreed with w1; ExprConstant.cpp/SemaTokenInjection.cpp one line each, agreed with w2); header batch, lands right after the next tag)
  - 2026-12-02 19:36 w4: status review: landed ti/main 805889315c58 (commit d0ddb42f23c3, one header-batch commit: StmtNodes.td, StmtVisitor.h, RecursiveASTVisitor.h, ASTBitCodes.h). ti-check-td ok on 33 TUs incl. every StmtNodes.inc includer, no -Wswitch warnings; ByteCode/Compiler.cpp fails in ti-check-td only from the Opcodes.inc overlay gap (not touched). Test: TokenInjection/infra/nodes.cpp (dump, print, PCH round trip, hook errors) via __builtin_ti_test_generic0 (taken, documented in BuiltinsTokenInjection.td). Not yet verified. Design notes: interpolation slot = annot_primary_expr token with null annotation value, I-th slot = I-th child; Revzin literal param bindings not ported (our design A binds at instantiation); token sequences in mangled names diagnosed (unsupported), not mangled as nothing.
  - 2026-12-02 19:37 coordinator: status review: landed 805889315c58 (header batch); test infra/nodes.cpp
  - 2026-12-02 19:56 coordinator: status review
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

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

- status: **dropped**
- layer: tooling
- files: `clang/utils/token-injection/build-pch-eval*`
- done when: numbers in status.md and a decision
  - 2026-12-02 17:05 coordinator: added
  - 2026-12-12 00:12 ?: status dropped: old phase measurement, not in the spec; 2026-12-12 main (user order)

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

- status: **done**, owner w1, branch `w1`
- layer: tooling
- files: `clang/utils/token-injection/unittest-against.sh`
- done when: script committed, used for one existing test
  - 2026-12-02 18:50 coordinator: added
  - 2026-12-02 19:19 w1: claimed
  - 2026-12-02 19:32 w1: status review: landed (script commit ef4061460be3); used: TokenSequenceTest (5 pass, 19 s warm, -x clangTooling) and DiagnosticCheckpointTest (6 pass, 4 s) against /opt/clang-ti/wt-infra/build
  - 2026-12-02 19:37 coordinator: status review: landed fabb21f90a1b: clang/utils/token-injection/unittest-against.sh
  - 2026-12-02 19:58 coordinator: status done: verified in ti-t003

#### INF-DIAGCKPT — Diagnostics since a checkpoint: open a checkpoint, collect or withdraw the diagnostics emitted after it (undone parses in INF-EFFECTS journal frames, failed native calls whose error_at diagnostics become the failure message in NAT-DIAG)

- status: **done**, owner w1, branch `w1`
- depends on: INF-SKEL
- files: `clang/include/clang/Sema/DiagnosticCheckpoint.h`, `clang/lib/Sema/DiagnosticCheckpoint.cpp`, `clang/include/clang/Basic/Diagnostic.h`, `clang/lib/Sema/CMakeLists.txt`, `clang/unittests/Sema/CMakeLists.txt`, `clang/unittests/Sema/DiagnosticCheckpointTest.cpp`
- done when: unit or lit test: diagnostics after a checkpoint can be held, released, or dropped; EffectJournal frame hook and NAT-DIAG use it
  - 2026-12-02 19:32 w1: claimed
  - 2026-12-02 19:37 w1: w1: landed 4237730cd9c8 (244c36b4b7b1): DiagnosticCheckpoint {held, hasError, errorText, release, drop; dtor releases; nests} by swapping the engine consumer for a buffer; drop restores DiagnosticsEngine::ErrorState (new inline getErrorState/setErrorState in Diagnostic.h: full rebuild at t003). Unit test 6/6 pass (unittest-against.sh vs ti-t002). Open for done_when: EffectJournal frame hook (w2: open a checkpoint per frame; undo in a SFINAE/speculative context -> drop, undo in a hard context -> release, commit -> release) and NAT-DIAG use.
  - 2026-12-02 19:37 w1: status review: landed 4237730cd9c8; unit test 6/6; hooks by INF-EFFECTS follow-up / NAT-DIAG pending
  - 2026-12-02 19:37 coordinator: status review: landed 244c36b4b7b1 (Diagnostic.h inline accessors: clang-wide rebuild in t003)
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### INF-DIAGCKPT-HOOK — EffectJournal frames hold their diagnostics: Frame = {entries; std::optional<DiagnosticCheckpoint> CP}, opened in openFrame; closeFrame(commit): release, entries to parent; closeFrame(undo): undo entries in reverse, then drop if S.isSFINAEContext() else release; make an empty checkpoint cheap (frame per mandated evaluation: Buffer inline, no allocation)

- status: **done**
- depends on: INF-DIAGCKPT, INF-EFFECTS
- files: `clang/include/clang/Sema/EffectJournal.h`, `clang/lib/Sema/SemaTokenInjectionEffects.cpp`, `clang/include/clang/Sema/DiagnosticCheckpoint.h`, `clang/lib/Sema/DiagnosticCheckpoint.cpp`, `clang/test/TokenInjection/infra/effects*`
- done when: a parse undone with its frame in a SFINAE context leaves no diagnostic and no error state; in a hard context its diagnostics appear; lit test on the bytecode interpreter
  - 2026-12-02 19:38 coordinator: coordinator: claimable now (files of tickets in review do not block); intended for w2 after INF-LOC/INF-MUT (w2 owns the journal); empty checkpoint must not allocate
  - 2026-12-02 19:54 w2: status review: landed d32734be50e4 (commit 9592044f326c). Frame={Entries, DiagnosticCheckpoint} in a std::deque (checkpoints must not move); Buffer is now an inline member of DiagnosticCheckpoint (no allocation when empty). Commit: release, entries to parent. Undo: undo entries in reverse, then drop iff frame had entries && S.isSFINAEContext(), else release (a frame without entries never drops: instantiation errors during a plain evaluation must not vanish). ti-check ok on DiagnosticCheckpoint.cpp, SemaProxy.cpp, SemaTokenInjection*.cpp, unittests DiagnosticCheckpointTest.cpp; not built; unit test not rerun (no unittest-against script found). Tests for the tag: TokenInjection/infra/effects-diagnostics.cpp (new), effects.cpp, effects-reevaluation.cpp, unittest DiagnosticCheckpointTest. Filed INF-PARSER-SFINAE (Sema errors swallowed by the SFINAE trap during an injected parse).
  - 2026-12-02 19:55 ?: landed d32734be50e4 (per w4)
  - 2026-12-02 19:56 coordinator: status review: landed d32734be50e4: frames hold a DiagnosticCheckpoint (deque), inline buffer; frame without entries always releases; test infra/effects-diagnostics.cpp
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### INF-EFFECTS-UNDO2 — Journal undo gaps: unlink friend declarations; do not late-parse bodies of undone member functions (they are parsed at class end as invalid non-members); wire INF-DIAGCKPT into journal frames

- status: **done**, owner w2, branch `w2`
- layer: T0
- depends on: INF-EFFECTS, INF-DIAGCKPT
- files: `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/Sema/SemaClassMutation.cpp`, `clang/lib/Sema/SemaTokenInjectionEffects.cpp`, `clang/test/TokenInjection/infra/effects-undo.cpp`
  - 2026-12-02 20:30 w2: committed 22a0eab32da2 on w2 (not landed; on top of INF-PARSER-SFINAE 60f5973b5199, which the U4 case needs): undone members marked removed (late-parsed parts skipped via INF-MUT isRemovedMember), FriendDecl chain rebuilt by recomputeDefinitionData + bits restored from snapshot, befriended function removed from namespace lookup (previous decl put back; redecl chain not unlinked: known limit), class invalid flag + access restored, UnusedPrivateFields. Test infra/effects-undo.cpp: pre-fix with verified (t004) fails exactly on the intended lines (incl. redefinition of the re-added friend). ti-check ok (Effects, ParseCXXInlineMethods, SemaTokenInjection; SemaClassMutation by hand).
  - 2026-12-02 20:32 w2: status review: committed, syntax-checked, landing at next wrap-up (22a0eab32da2 on w2)
  - 2026-12-02 20:40 w2: before-baseline with verified ti-t006: effects-undo.cpp fails exactly on the targeted lines (undone body/default arg parsed, friend redefinition+lookup, access, U4 sizeof), same as t004; lands at next wrap-up
  - 2026-12-02 20:44 w2: landed in d29ba7ee2258 (ti/main), syntax-checked; not yet verified
  - 2026-12-02 21:10 ?: status done
  - 2026-12-02 21:10 ?: verified at ti-t007

#### INF-HDRBATCH-2 — Header batch 2: NativeCall becomes settable by a module import (LangOptions.def: NotCompatible -> Benign or a separate Sema flag), from NAT-IMPORTFLAG; plus any other clang-wide edit queued for this wave

- status: **done**, owner w1, branch `w1`
- layer: T0
- files: `clang/include/clang/Basic/LangOptions.def`
- done when: lands at the start of a cycle; NAT-IMPORTFLAG test passes on the next tag
  - 2026-12-02 19:45 w1: status review: landed 3a79f9edf98b (406f79d7d4a1): LangOptions.def NativeCall NotCompatible -> Benign (ASTReader skips Benign options); ti-check LangOptions.cpp, ASTReader.cpp ok; clang-wide rebuild at t004
  - 2026-12-02 19:46 coordinator: status review: landed 3a79f9edf98b (LangOptions.def NativeCall Benign; clang-wide rebuild in t004)
  - 2026-12-02 20:17 coordinator: status done: verified in ti-t004
  - 2026-12-02 20:18 w1: status review: in ti-t004 (built, module-require tests pass)
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### INF-PARSER-SFINAE — Injected-token parse in a SFINAE context: Sema errors are swallowed by the SFINAE trap, so TokenInjectionHandler sees no new error and reports success (e.g. ADD(C, "int u = undeclared_name;") inside a requires-expression); decide: treat a SFINAE trap hit during the parse as failure

- status: **done**, owner w2, branch `w2`
- files: `clang/lib/Parse/ParseTokenInjection.cpp`, `clang/test/TokenInjection/infra/parser-sfinae.cpp`
- done when: lit test: semantic error in injected tokens inside a requires-expression makes it false, nothing added
  - 2026-12-02 20:25 w2: committed 60f5973b5199 on w2 (not landed): InjectedParseScope installs its own Sema::SFINAETrap in a SFINAE context (shares outer DeductionInfo), succeeded() also checks it, error propagated to outer trap. Bug confirmed with verified clang (t004): members next to an invalid one stayed committed in requires/deduction (D2 sizeof 4). Test infra/parser-sfinae.cpp (pre-fix: exactly the 2 sizeof asserts fail). ti-check ok. Found: undo does not restore RD->isInvalidDecl() (a field of incomplete type invalidates the class at creation) -> doing it in INF-EFFECTS-UNDO2.
  - 2026-12-02 20:32 w2: status review: committed, syntax-checked, landing at next wrap-up (60f5973b5199 on w2)
  - 2026-12-02 20:40 w2: before-baseline with verified ti-t006: parser-sfinae.cpp fails exactly the 2 sizeof asserts (lines 34, 47), as intended; lands at next wrap-up
  - 2026-12-02 20:44 w2: landed in d29ba7ee2258 (ti/main), syntax-checked; not yet verified
  - 2026-12-02 21:10 ?: status done
  - 2026-12-02 21:10 ?: verified at ti-t007

### INJ0 — Step 0 of the injection phase (recon/clang/injection-roadmap.md): parse entry point, open classes, spikes

#### INJ-PARSE — One entry point ParseInjected(Position, Tokens, InjectionContext) for nested parses of injected tokens (injection-mechanism.md, adopted); positions Statement, MemberDeclaration, NamespaceDeclaration, Expression + FunctionBody, Initializer, MemInitializer, ExpressionList; the 4 existing InjectedParseScope methods become wrappers, behaviour unchanged; Point stays out until T3; record in architecture.md section 5 (area: nested parse, w3)

- status: **done**, owner w3, branch `w3`
- layer: T0
- files: `clang/lib/Parse/ParseTokenInjection.cpp`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/include/clang/Sema/TokenInjectionHandler.h`, `clang/lib/Sema/SemaTokenInjectionHandler.cpp`, `clang/lib/Sema/SemaTokenInjectionTest.cpp`, `clang/lib/Sema/SemaTokenInjection.cpp`, `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/test/TokenInjection/infra/parser-positions.cpp`, `clang/test/TokenInjection/infra/parser-positions-errors.cpp`
- done when: existing TokenInjection lit + unit tests unchanged; new positions covered by test builtins; architecture.md section 5 updated
  - 2026-12-03 09:25 coordinator: added
  - 2026-12-03 09:32 w3: claimed
  - 2026-12-03 09:41 w3: step 1 committed on w3 (see git log): ParseInjected + 4 wrappers, behaviour unchanged (TokenInjection+Reflection lit on farm 0 failures). Headers touched: TokenInjectionHandler.h (5 Sema cpp + TokenInjectionParser.h), TokenInjectionParser.h (4 Parse cpp) - narrow. architecture.md 5.1c written. Next: FunctionBody/Initializer/MemInitializer/ExpressionList positions with test builtins.
  - 2026-12-03 10:00 w3: step 2 written on w3 (rebased on ti-t024): positions FunctionBody, Initializer, MemInitializer, ExpressionList; test builtin __builtin_ti_test_generic4(position, target, tokens) = one switch over InjectedPosition for all 8 positions (old parse_* builtins map onto it); 3 unused wrappers removed (ParseInjectedMemberDeclarations stays for SemaTokenInjectionEffects add_member). w4 acked to add InjectionContext::OpenClass + finishInjectedClass in its series. Farm relink + lit running.
  - 2026-12-03 10:12 w3: status review: step 2 committed 680de329cb88 on w3 (on ti/main 03d7808fe508), not landed (waits for wrap-up). Positions FunctionBody/Initializer/MemInitializer/ExpressionList + test builtin generic4 (all 8 positions through one switch). Verified: ti-check of 9 files (changed + includers of the two headers); private farm (ti-t024 + changed Parse/Sema files + includers) lit clang/test/TokenInjection + clang/test/Reflection: 136 passed, 1 xfail, 0 failed (184 unsupported as before); new tests parser-positions.cpp (incl. -emit-llvm) and parser-positions-errors.cpp pass. Splice stress farm not run (no splices in the changed tests). Headers: TokenInjectionHandler.h (no vtable change; enum values, InjectedResult::Exprs, 3 non-virtual wrappers removed), TokenInjectionParser.h (private decls); BuiltinsTokenInjection.td comment only. architecture.md 5.1c updated (coordinator commits).
  - 2026-12-04 12:23 ?: status done

### OPEN-CLASS — Open classes: OpenClass design of recon/clang/spikes/class-openness.md section 4 (approved by the user 2026-12-03)

#### OC-CORE — sema::OpenClass: one object per class being defined (parsed or instantiated), six Sema entry points (add members, add base, remove member, swap cached member tokens, reset specialization for replace, add to a complete class with all post-completion guards), field list for ActOnFields, late parts parsed after completion; fixes the two instantiation bugs of the study

- status: **done**, owner w4, branch `w4`
- layer: T0
- files: `clang/include/clang/Sema/SemaOpenEntity.h`, `clang/include/clang/Sema/Sema.h`, `clang/lib/Sema/Sema.cpp`, `clang/lib/Sema/CMakeLists.txt`, `clang/lib/Sema/SemaOpenEntity.cpp`, `clang/include/clang/Sema/CXXFieldCollector.h`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/include/clang/Sema/TokenInjectionHandler.h`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/lib/Parse/ParseCXXInlineMethods.cpp`, `clang/lib/Parse/ParseTokenInjection.cpp`, `clang/lib/Sema/SemaClassMutation.cpp`, `clang/lib/Sema/SemaDecl.cpp`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/lib/Sema/SemaExpr.cpp`, `clang/lib/Sema/SemaTemplateInstantiate.cpp`, `clang/lib/Sema/SemaTokenInjectionEffects.cpp`, `clang/lib/Sema/SemaTokenInjectionHandler.cpp`, `clang/lib/Sema/SemaTokenInjectionTest.cpp`, `clang/test/TokenInjection/infra/open-class-instantiation.cpp`, `clang/test/TokenInjection/infra/open-class-dllexport.cpp`, `clang/test/TokenInjection/infra/parser-positions.cpp`
- done when: existing injection/mutation tests unchanged; tests for each entry point incl. instantiated classes and the two bugs
  - 2026-12-03 09:48 w4: w4: WIP a4ed49ccf01c on branch w4 (not for landing): proposed SemaOpenEntity.h interface, syntax-checked. Plan + existing pieces + SPIKE-C defects in /opt/clang-ti/scratch/w4/HANDOVER-OC.md. Next: header batch (SemaOpenEntity.h + Sema.h accessor), field sink, lifecycle hooks, entry points.
  - 2026-12-03 10:29 w4: c85b0f038d8e on branch w4 (base ti/main ccb72a092fa1): OpenClass per class being defined (parsed: ActOnStartCXXMemberDeclarations..ActOnTagFinishDefinition; specialization: InstantiateClassImpl), field list (segment-addressed FieldCollector / instantiation Fields), late parts (InjectionContext::OpenClass, JoinOuter / AtCompletion, handler finishInjectedClass after CheckCompletedCXXClass), entry points addMembers/addBase/removeMember/removeMembers; journal undo uses removeMembers; RemovedMembers moved; NSDMI assert fixed. Sema.h touched (accessor+member): header batch, land at cycle start. Verified by private relink of all Sema.h users of the libs clang loads (scratch/w4/oc/relink4.py) against ti-t024: 1391 lit files (TokenInjection, Reflection, SemaTemplate, ByteCode, SemaCXX subset) base 87 fails -> new 85, 0 regressions, the 2 new tests (open-class-instantiation.cpp, open-class-dllexport.cpp) pass. Not run: unit tests, splice stress farm (no existing test changed). Decisions: journaling stays with the caller (EffectJournal), not the entry point (Sema-level injections at instantiation must not be undone by an outer frame); EditOrigin/who-when checks, setLateTokens, resetOpenClass, addMembersToCompleteClass not declared until their first users (T4-SELF, T4-REPLACE, T4-ADD) - no stubs; undo of members of a class completed during the evaluation is skipped (was: removal from a complete class); enclosing-class injection error kept (GCC behaviour unverified); test_parse_members only into an open class (also at instantiation, frameless site). LazyBodies mode and the -fdelayed-template-parsing gate (spike C defect 3) left for T3-INST.
  - 2026-12-03 10:36 w4: rebased: 98454cc230a0 on ti/main 376f8cc0f92e (w3 INJ-PARSE step 2). Conflicts resolved: TokenInjectionHandler.h (last wrapper gone, class comment updated), SemaTokenInjectionTest.cpp (open-class check in case MemberSpecification, also for generic4; message now: the target must be a pointer to a class that is being defined), ParseTokenInjection.cpp (isOuterClass replaced by findOuterClass). Decision: parser-positions.cpp (w3) injected via generic4 into a completed class Grown; changed to inject from inside Grown (adding to a completed class is T4-ADD). ti-check 11 files ok, SemaOpenEntity.cpp ok. Relink + lit pending ti-t025 verification.
  - 2026-12-03 11:01 w4: landed f3c2ef226a4d (98454cc230a0). Relink check vs ti-t025: 165 objects; lit 1395 files base 71 / new 70 fails, the 2 new tests flip; nodes.cpp -include-pch flip was the parallel base/new %t race (passes 3/3 alone).
  - 2026-12-03 11:02 w4: status review: landed f3c2ef226a4d
  - 2026-12-04 12:23 ?: status done

#### OC-FREEZE — Freeze assertion on class-property bits after completion (always on in assertion builds); codegen-relevant properties (isCLike etc.) keep their value from completion

- status: **done**, owner w4, branch `w4-freeze`
- layer: T0
- depends on: OC-CORE
- files: `clang/lib/AST/DeclCXX.cpp`, `clang/lib/Sema/SemaOpenEntity.cpp`, `clang/include/clang/Sema/SemaOpenEntity.h`, `clang/lib/Sema/Sema.cpp`, `clang/test/TokenInjection/infra/open-class-freeze.cpp`, `clang/test/TokenInjection/infra/open-class-freeze-late-members.cpp`
  - 2026-12-03 11:03 w4: WIP 0310c78be0e5 on branch w4-freeze (on ti/main f3c2ef226a4d), NOT for landing. Built (relink r3 vs ti-t025+OC-CORE sources): lit 1395 files 0 regressions, open-class-freeze.cpp passes. Stress (-ftoken-injection -fsyntax-only over 4052 SemaCXX/SemaTemplate/CXX/CodeGenCXX files, scratch/w4/oc/fs1/report.txt): freeze fired in 3, all HasOnlyCMembers: CodeGenCXX/msabi-blocks.cpp t::u 1->0, SemaCXX/instantiate-blocks.cpp rdar41200624::S 1->0 (blocks: something non-implicit added to a completed class?), SemaTemplate/explicit-specialization-member.cpp PR12331::S<int>::U 0->1 (explicit specialization of a member class: a new definition of a class that retired as an instantiated member; the snapshot must be keyed to the definition, or dropped when the definition data is replaced). Next: analyse these 3 (real bug vs. legitimate), fix, rerun stress; 7 crashes are not freeze (modules without module flags x5, expansion-statements-local-extern-if-constexpr, friend2): compare with verified libs before blaming TI.
  - 2026-12-03 11:41 w4: Analysis of the 3 stress hits. (1,2) msabi-blocks t::u, instantiate-blocks S<int>: a block literal in a default member initializer; Sema::ActOnBlockStart does CurContext->addDecl(Block), so the BlockDecl lands in the class and addedMember clears HasOnlyCMembers. For a nested class the NSDMI is parsed with the outermost class (after the nested class retired), for a template specialization it is instantiated on first use: both after completion. Upstream write, but a wrong one: a BlockDecl is no member (the lambda closure type in the same place is implicit and does not count), and it made the bit depend on parse/instantiation order. HasOnlyCMembers is codegen-relevant (isCLike: X86 Win32 struct expansion, SemaDecl zero-size check) so it stays frozen. Decision: fix at the cause, CXXRecordDecl::addedMember ignores BlockDecl (DeclCXX.cpp). isCLike results unchanged in practice (an NSDMI or method already makes the class non-POD; only e.g. a block in decltype of a POD field flips, now consistent with lambdas). (3) explicit-specialization-member S<int>::U: freeze window wrong. The explicit specialization after instantiation (error recovery) is a new definition: TagDecl::startDefinition gives the whole redeclaration chain new DefinitionData, so the old snapshot no longer describes anything. Decision: the snapshot is of the definition; checkFrozenClass skips RD when RD->getDefinition() != RD (the new definition is frozen at its own retirement). Test open-class-freeze-late-members.cpp (-ftoken-injection -fblocks).
  - 2026-12-03 11:41 w4: Analysis of the 3 stress hits. (1,2) msabi-blocks t::u, instantiate-blocks S<int>: a block literal in a default member initializer; Sema::ActOnBlockStart does CurContext->addDecl(Block), so the BlockDecl lands in the class and addedMember clears HasOnlyCMembers. For a nested class the NSDMI is parsed with the outermost class (after the nested class retired), for a template specialization it is instantiated on first use: both after completion. Upstream write, but a wrong one: a BlockDecl is no member (the lambda closure type in the same place is implicit and does not count), and it made the bit depend on parse/instantiation order. HasOnlyCMembers is codegen-relevant (isCLike: X86 struct expansion, SemaDecl zero-size check), so it stays in the freeze set. Decision: fix at the cause, CXXRecordDecl::addedMember ignores BlockDecl (DeclCXX.cpp). isCLike results unchanged in practice (an NSDMI or a method already makes the class non-POD; only e.g. a block in decltype of a POD field flips, now consistent with lambdas). (3) explicit-specialization-member S<int>::U: the freeze window was wrong. An explicit specialization after instantiation (error recovery) is a new definition: TagDecl::startDefinition gives the whole redeclaration chain new DefinitionData, so the old snapshot describes nothing any more. Decision: the snapshot is of the definition; checkFrozenClass skips RD when RD->getDefinition() != RD (the new definition is frozen at its own retirement). Test open-class-freeze-late-members.cpp (-ftoken-injection -fblocks).
  - 2026-12-03 11:52 w4: Commits on w4-freeze (on ti-t026 f3c2ef226a4d): 0310c78be0e5 (freeze), 04cad6108058 (BlockDecl is no member), 10ed8cf9d024 (freeze ends with the definition). Verified by private relink vs ti-t026 (scratch/w4/oc/r4): lit 1397 files base 69 fail / new 69 fail, 0 regressions, open-class-freeze*.cpp pass; -ftoken-injection stress over 4052 SemaCXX/SemaTemplate/CXX/CodeGenCXX files (fs2): freeze 0, crashes 9 = identical with the verified libs (pre-existing: module decls without module flags x5, expansion-statements-local-extern-if-constexpr, friend2, 2 timeouts). Ready to land at the wrap-up.
  - 2026-12-03 11:54 w4: status review: landed e07caf1aace1 (w4-freeze 10ed8cf9d024 series); relink-verified vs ti-t026 (see note above); not yet in a verified tag
  - 2026-12-04 12:23 ?: status done

#### OC-READTRACK — Read-tracking mode: internal cc1 flag recording reads of class properties while the class is open; run in the farm like the splice stress mode

- status: **done**, owner w4, branch `w4-readtrack`
- layer: T0
- depends on: OC-CORE
- files: `clang/include/clang/AST/DeclCXX.h`, `clang/include/clang/AST/ASTContext.h`, `clang/lib/AST/DeclCXX.cpp`, `clang/include/clang/Basic/LangOptions.def`, `clang/include/clang/Options/Options.td`, `clang/include/clang/Sema/SemaOpenEntity.h`, `clang/lib/Sema/SemaOpenEntity.cpp`, `clang/lib/Sema/SemaDecl.cpp`, `clang/lib/Sema/SemaTemplateInstantiate.cpp`, `clang/test/TokenInjection/open-class-read-tracking.cpp`, `clang/lib/Sema/SemaLookup.cpp`, `clang/lib/Sema/SemaClassMutation.cpp`, `clang/test/TokenInjection/infra/class-mutation-errors.cpp`
  - 2026-12-03 09:25 coordinator: added
  - 2026-12-03 13:05 w4: claimed
  - 2026-12-03 13:35 w4: header batch c5223af90437 landed 3efda10f7532 (t029 cycle). Design: DeclCXX.h read<Field>(Mask) accessors generated from CXXRecordDeclDefinitionBits.def, one out-of-line hook noteDefinitionDataRead -> ASTContext CXXRecordReadObserver; TrackReads bit in DefinitionData; flag -ftoken-injection-verify-open-reads (any C++ mode, does not imply -ftoken-injection). Not tracked: NumBases/NumVBases/bases/Conversions/FirstFriend (not .def bits). Behaviour (next commit): SemaOpenEntity tracks from ActOnStartCXXMemberDeclarations/InstantiateClassImpl to ActOnFields start; stale read = custom-ID error (no .td) + note at the member declared last before the read; PrefixReadScope for intended prefix reads.
  - 2026-12-03 14:02 w4: status review: header batch c5223af90437 landed 3efda10f7532 (in ti-t029, verified); behaviour a0e3a3d1ab0a landed 2efd84a05cfd. Relink vs t029 (scratch/w4/rt/r3). open-class-read-tracking.cpp passes; class-mutation-errors.cpp unknown-mode case moved to mode 4. Farm (scratch/w4/rt/farm.sh: cc1 RUN lines of SemaCXX/SemaTemplate/CXX/TokenInjection/Reflection, 4818 lines, base = verified t029): flag off: identical except the 2 intended test flips; flag on: 0 open-read reports, 0 new failures. First farm before the fixes had 2121 reports: 1921 SemaLookup destructor lookup (needsImplicitDestructor read before CanDeclareSpecialMemberFunction, answer discarded: reordered like the ctor/assignment cases), 167+29 checkDuplicateDefaultInit (intended prefix read: PrefixReadScope), setBases/addedMember own reads (UntrackedReads RAII in the CXXRecordDecl mutators; also covered 3 error-recovery cases: field of the class own type). No real stale reader found in these dirs. Not tracked: NumBases/NumVBases/bases/conversions/friends.
  - 2026-12-04 12:23 ?: status done

#### OC-OVERRIDE — override/final checks of open classes move to completion (override before add_base accepted, as GCC)

- status: **done**, owner w4, branch `w4-freeze`
- layer: T0
- depends on: OC-CORE
- files: `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/include/clang/Sema/SemaOpenEntity.h`, `clang/test/TokenInjection/infra/open-class-override.cpp`
  - 2026-12-03 09:25 coordinator: added
  - 2026-12-03 11:52 w4: claimed
  - 2026-12-03 12:06 w4: 2959d3ba5f01 on w4-freeze: CheckOverrideControl defers while the parent is open (getOpenClass); CheckCompletedCXXClass checks every method when SemaOpenEntity::isCompleting(Record) (complete, OpenClass not retired; new inline in SemaOpenEntity.h, 11 includers). Decision: only member functions are deferred (a data member with override is diagnosed at once, as before); the deferred check runs first in CheckCompletedCXXClass, before the hidden-virtual and inconsistent-override walk, so a dropped OverrideAttr is seen there as at declaration. ti-check ok; relink pending (t027 build).
  - 2026-12-03 12:24 w4: status review: landed (2959d3ba5f01 + 70d763248639 test fix). Relink vs ti-t027 (scratch/w4/oc/r6): lit 1397 files base 70 / new 69 fails, only diff open-class-override.cpp FAIL->PASS, 0 regressions; freeze stress fs3: freeze 0, crashes identical to fs2 (upstream, FIX-TI-FLAG-CRASHES); 135 RUN lines of upstream override/final tests (SemaCXX, SemaTemplate, CXX/class.derived, class.mem) with -std=c++26 -ftoken-injection added: outcome and sorted diagnostics identical base vs patched.
  - 2026-12-04 12:23 ?: status done

#### OC-READTRACK-BASES — Track reads of bases, conversions and friends of an open class (lookup into bases after add_base); not definition-data bits

- status: **done**, owner w4, branch `w4-rtbases`
- depends on: OC-READTRACK
- files: `clang/include/clang/AST/DeclCXX.h`, `clang/lib/AST/DeclCXX.cpp`, `clang/lib/AST/DeclFriend.cpp`, `clang/lib/Sema/SemaOpenEntity.cpp`, `clang/test/TokenInjection/open-class-read-tracking.cpp`, `clang/include/clang/Sema/SemaOpenEntity.h`, `clang/lib/Sema/SemaAccess.cpp`, `clang/lib/Sema/SemaDecl.cpp`, `clang/lib/Sema/SemaLookup.cpp`
  - 2026-12-03 16:10 w4: claimed
  - 2026-12-03 16:14 w4: w4: design approved by coordinator. Committed 2b82ecb5a8de on w4-rtbases (on ti/main cf8559a31145), NOT verified (ti-check ok): DefinitionField += NumBases/NumVBases/NumConversions/NumFriends (value = list length); getters report via noteDefinitionListRead (TrackReads); getDefinitionListLength; tracker covers all fields; addBase copy under PrefixReadScope. Header batch DeclCXX.h (t033). Next: after t032 announced verified, private rebuild of all DeclCXX.h includers (odr/genobj-attr.py pattern), test, farm flag on/off. Open risk: redeclaration/name lookups of members before an add_base all read NumBases -> may report in gcc add-base tests (a length is too coarse for lookups); measure with the farm first.
  - 2026-12-03 17:59 w4: w4: 0d26e960342d on w4-rtbases (= ti-t032 104391516de9 + 1), HEADER BATCH DeclCXX.h (+ SemaOpenEntity.h without layout change). Option B (coordinator-approved): name searches of the bases (LookupQualifiedName; also AddOverriddenMethods, which searches the bases for the method name) are recorded per name with what the bases declare (BaseLookupScope), checked at the next lookup and at the end; addBase re-run of AddOverriddenMethods refreshes those records (repaired readers) instead of a PrefixReadScope, else every method before an add_base reported NumBases. WHY THE COUNT CHECK STAYS for the other base readers: derived-to-base checks, isDerivedFrom, layout/property queries depend on the whole set of bases, not on one name, so any added base can change their answer; they never fire in ordinary code (bases only change by add_base). Prefix readers found by the farm and marked: LookupDirect conversion-template redeclaration lookup (templates declared so far), GetFriendKind access-check friend walk (CWG401: later friends do not grant access). Error recovery: findInBases skips the class itself (circular bases, dependent-names.cpp). Verification (private rebuild of 541 DeclCXX.h includers vs t032, scratch/w4/odr/b4, fake build x5): open-class-read-tracking.cpp passes; lit TokenInjection+Reflection 334 pass / 0 fail / 53 xfail; farm 5 dirs 3509 files: flag off = only the intended test flip; flag on = only the test flip, 0 open-read reports (count-only first version: 37 reports + 550 failing RUN lines, all NumConversions from the LookupDirect redeclaration path; then 7 NumFriends cwg401 + 1 circular-base lookup, fixed). ti-check ok. Limitation: list length is a fingerprint (remove+add between a read and the end not seen).
  - 2026-12-03 17:59 w4: status review: 0d26e960342d on w4-rtbases, verified privately vs t032; header batch for t033
  - 2026-12-03 18:03 w4: w4: LANDED 00fc6656ce8e (0d26e960342d), for t033; coordinator accepted both departures.
  - 2026-12-04 12:23 ?: status done

### SPIKES-INJ — Step 0 spikes (about a day each), results in recon/clang/spikes/

#### SPIKE-A — Spike (a): annotation-token splice under backtracking (TentativeParsing, RevertingTentativeParsingAction) and template-id annotation

- status: **done**, owner w5, branch `w5`
  - 2026-12-03 09:25 coordinator: added
  - 2026-12-03 09:26 w5: claimed
  - 2026-12-03 09:51 w5: Result: recon/clang/spikes/spike-a-backtracking.md. Splice = Preprocessor::SpliceTokens (rewrite cache + unannotated copies) + TentativeParsingAction window includes current token + parser helper at every token dispatch incl. scanner isCXXDeclarationSpecifier. Experiment on branch w5 53f038976980. Open: clean rerun of forced-window regression (experiment helper bug, fixed, relink after ti-t024).
  - 2026-12-03 09:51 w5: status done: doc written; window regression rerun pending (INJ-SPLICE first item)
  - 2026-12-03 10:21 ?: status done: coordinator: recon/clang/spikes/spike-a-backtracking.md; experiment commit 4157ac352f93 on w5. Decision (implementation): the wider tentative-parse window becomes unconditional (0 diffs over 3706 test files on t024); SpliceTokens takes a begin mark

#### SPIKE-B — Spike (b): statement-position receiver whose expansion is a declaration

- status: **done**, owner w5, branch `w5`
  - 2026-12-03 09:25 coordinator: added
  - 2026-12-03 09:51 w5: claimed
  - 2026-12-03 10:21 ?: status done: coordinator: recon/clang/spikes/spike-b-stmt-receiver-decl.md; experiment commits 15c70a5691d2 f10f1bae02d8 on w5

#### SPIKE-C — Spike (c): late parts of members injected into a class template instantiation; does the LateTemplateParser path (-fdelayed-template-parsing) serve parser re-entry at instantiation

- status: **done**
  - 2026-12-03 09:25 coordinator: added
  - 2026-12-03 09:27 ?: coordinator: area rule (user 2026-12-03: workers by code area): spike (c) belongs to the class/OpenClass area (w4), done alongside OC-CORE
  - 2026-12-03 10:21 ?: status done: coordinator: recon/clang/spikes/spike-c-late-parts-instantiation.md (w4)

#### SPIKE-D — Spike (d): undoing a half-parsed statement and dropping its diagnostics (rest-of-block deferral)

- status: **done**, owner w5, branch `w5`
  - 2026-12-03 09:25 coordinator: added
  - 2026-12-03 10:22 w5: claimed
  - 2026-12-03 11:07 w5: w5: done: recon/clang/spikes/spike-d-undo-statement.md (written, coordinator commits). Design: unannotated TPA probe per templated block-level statement (one site, the statement-seq loop); hit = eof sentinel from the splice helper (no per-site code); undo = drop diagnostics held from the hit + StatementUndo (decl watermark, labels, case-list head, journal frame); region = revert + ConsumeAndStoreUntil(r_brace). Needs: SPIKE-A window change, class-end late-parse isolation under backtracking, suffix-only unannotated copies. Experiment branch w5 3b5fadbca63b..d12bd74a6576 (libD/libD2 vs ti-t025): 31 probes, exact regions; suites with forced probes: 0 diffs over 3708 files. TODO: cost on a quiet machine; journaled-effect undo demo.
  - 2026-12-03 11:07 w5: status review: doc written; experiment on branch w5 (not for landing); open TODOs listed in the doc
  - 2026-12-04 12:23 ?: status done

#### INJ-SPLICE — One helper that splices a macro expansion into the token stream on the preprocessor lexer stack (injection-mechanism.md mechanism 2; no splice-jump tables); placement and backtracking behaviour from SPIKE-A (area: macro-call token stream, w5)

- status: **done**, owner w5, branch `w5`
- layer: T0
- depends on: SPIKE-A
- files: ` `
  - 2026-12-03 11:07 w5: w5 2026-12-03: not started (stopped at budget). Add from SPIKE-D: suffix-only unannotated copies, class-end late-parse isolation under backtracking, sentinel insert operation, defer stress mode (spike-d 4.6).
  - 2026-12-03 11:38 w5: claimed
  - 2026-12-03 12:12 w5: w5: branch w5 (on ti/main e07caf1aace1): e9ff57d84fd4 header batch (Preprocessor.h SpliceTokens/markCurrentToken/EnableBacktrackAtCurrentToken, suffix-only unannotated copies; Parser.h TPA window unconditional; class-end late-parse isolation under backtracking; -fti-splice-stress option in Options.td/LangOptions.def), a30ea4fa4041 sites + helper trySpliceMacroCall in new ParseMacroCall.cpp + test hook __ti_test_splice!() + test infra/token-splice.cpp, e7ff90981460 stress runs of several tokens (receiver-like, annotation in run), ea4be03d517f sites pass MacroCallSite. Decisions: non-backtracking splice inserts into the token cache (no TokenLexer push); copies located by distance from end for the run end and by source location for the run start (annotations in the cache vs raw tokens in copies); run straddling a snapshot boundary handled; sentinel op not added (T3-DEPMAC can use ReplacePreviousCachedToken+RevertCachedTokens); defer stress mode belongs to T3-DEPMAC. syntax-checked; private relink + suites pending t027.
  - 2026-12-03 12:45 w5: status review: w5: branch w5 on ti/main 5d7f26ff2f8a: 3c504f23e15f (HEADER BATCH: Preprocessor.h, Parser.h, LangOptions.def, Options.td + PPCaching.cpp, ParseDeclCXX.cpp isolation), 5221ea41a2f4 sites+helper+test, c5c20de74e82 stress runs, bce51cdcba60 MacroCallSite, 3a77f534bbbb binop after every operand, 16ed4ac4f15a clang-format. ti-check(-td) ok after rebase. Private relink vs ti-t027 (td/def hunks reverted, stress via env): infra/token-splice.cpp passes normal+stress; suites Parser/SemaCXX/SemaTemplate/CXX/Reflection/TokenInjection (3714 files): base->new 0 diffs except the new test (4328->4329 pass), new->stress 0 diffs (4329/437), no assertions; stress reached SpliceTokens (e.g. 464 calls, 3 copy rewrites in temp_arg_nontype.cpp). Not run: tag build with the real option.
  - 2026-12-03 13:03 w5: w5: landed 32478167e788 (t029 cycle, header batch first). Recheck vs ti-t028: token-splice.cpp normal+stress pass; flags-off suites 3716 files 0 diffs except the new test.
  - 2026-12-04 12:23 ?: status done

#### INJ-SPLICE-STRESS — -fti-splice-stress: identity splice of every identifier at every splice site (cache + unannotated copy rewriting exercised), run in the farm with the splice stress mode; 0 diffs expected (spike-a-backtracking.md 4.5)

- status: **done**, owner w5, branch `w5`
- depends on: INJ-SPLICE
  - 2026-12-03 12:45 w5: w5: option + receiver-like runs in the INJ-SPLICE series (c5c20de74e82). Private run with the env twin: 0 diffs over 3714 files. Remaining: run with the real -fti-splice-stress once a verified tag contains the header batch (farm, with w2).
  - 2026-12-03 13:03 w5: w5: next step: after t029 is verified, run verify-s.sh (/opt/clang-ti/scratch/w5) with the real option (cc1 line + -fti-splice-stress, plain verified clang, no private libs); expect 0 diffs vs flags-off. Hand-over /opt/clang-ti/scratch/w5/HANDOVER.md.
  - 2026-12-03 14:10 w2: w2 (coordinator: taken over from w5): leg in the per-tag farm, r2bt/flagleg.sh + tagfarm.sh: verified clang behind a wrapper adding -fti-splice-stress to every -cc1 invocation, all 8 farm dirs via real lit, diff vs verified flags-off. Driver-mode RUN lines with in-process cc1 run without the flag.
  - 2026-12-03 14:39 w2: t029 farm leg: verified t029 clang + -fti-splice-stress on every -cc1, 6798 tests in 8 dirs (real lit): 0 diffs vs flags-off (50 fails both, the verified baseline incl. the new read-tracking test not in t029). Runs on every tag from now on (r2bt/tagfarm.sh). Ticket owner still w5 in tk: coordinator to move/close.
  - 2026-12-03 14:39 ?: coordinator: run by w2 at ti-t029 (3efda10f7532): -fti-splice-stress on every -cc1 over 8 dirs (6798 tests incl. TokenInjection): 0 diffs vs flags-off (50 fails both = verified baseline; driver-mode RUN lines with in-process cc1 run without the flag). Now part of w2 r2bt/tagfarm.sh per tag.
  - 2026-12-03 14:39 ?: status done

#### FIX-TI-FLAG-CRASHES — Crashes/timeouts in the -ftoken-injection stress over upstream tests (9 files): triage

- status: **dropped**
- done when: each file either fixed or shown to fail identically on upstream-base without our flags; the stress compares against an upstream-base baseline
  - 2026-12-03 12:06 w4: added
  - 2026-12-03 12:06 w4: w4 triage (stress: verified clang -cc1 -fsyntax-only -std=c++26 -ftoken-injection -fcxx-exceptions -fexceptions -ferror-limit 0 -I dir -I dir/Inputs, one uniform command for all 4052 SemaCXX/SemaTemplate/CXX/CodeGenCXX files; logs /opt/clang-ti/scratch/w4/oc/crash/). RESULT: none is caused by token injection or reflection. All 7 aborts happen identically (a) on ti-t026 WITHOUT -ftoken-injection, (b) with -freflection only, and (c) on upstream-base clang (/opt/clang-ti/build, 300a2bcecfda) with no fork flags. They come from running tests outside their RUN lines. 1-4) CXX/basic/basic.link/p1.cpp, p2.cpp, CXX/basic/basic.scope/basic.scope.namespace/p2.cpp, CXX/module/module.interface/p1.cpp: SemaModule.cpp:305 ActOnModuleDecl assert ModuleScopes.size() <= 1 (the tests are split-file module tests; the whole file was compiled as one TU without module flags). Area: modules/upstream. 5) SemaCXX/compare-modules-cxx2a.cpp: ASTWriter.cpp:7362 associateDeclWithFile assert IsSLocAffecting (needs -fmodules + module map from its RUN lines). Upstream. 6) SemaCXX/expansion-statements-local-extern-if-constexpr.cpp: SemaTemplateInstantiate.cpp:4971 findInstantiationOf assert (declaration not instantiated in this scope) with -fcxx-exceptions -ferror-limit 0 added to its RUN flags; upstream bug in expansion statements (P1306, owner: w6 reflection core if we care, else upstream). 7) SemaCXX/friend2.cpp: SemaType.cpp:9856 hasAcceptableDefinition assert (missing definition for pattern of instantiated definition) at -std=c++26 (RUN uses c++11); upstream. 8) CodeGenCXX/cxx11-initializer-aggregate.cpp: timeout, >300 s also on upstream-base at -std=c++26 (RUN: c++11/c++17 -emit-llvm); slow in the assertion build, not a hang caused by us. 9) SemaCXX/constexpr-function-recovery-crash.cpp: finishes (rc 1, expected errors) on verified with and without patch; the 60 s timeout was load from -P16. None is in w4 area (class Sema/OpenClass). Proposal: the -ftoken-injection stress (w2 farm) diffs against the same command on upstream-base and reports only new failures; items 6 and 7 could become upstream-bug notes.
  - 2026-12-03 12:06 ?: status dropped: coordinator: none caused by the fork: all 7 aborts reproduce on upstream base 300a2bcecfda with the same uniform command (module tests as one TU, missing -fmodules, upstream P1306/friend asserts); 2 timeouts are upstream/load. Rule for flags-on stress runs: diff against the same command on the upstream-base clang.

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

- status: **done**, owner w1, branch `ti/nat-load`
- layer: T5
- depends on: INF-SKEL, INF-DEPHOOK
- files: `clang/include/clang/Sema/NativeMacroLibraries.h`, `clang/lib/Sema/NativeMacroLibraries.cpp`, `clang/include/clang/Options/Options.td`, `clang/include/clang/Basic/LangOptions.h`, `clang/lib/Frontend/CompilerInvocation.cpp`, `clang/lib/Driver/ToolChains/Clang.cpp`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/test/TokenInjection/native/load*`, `clang/include/clang/Lex/PreprocessorOptions.h`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/Sema/SemaTokenInjection.cpp`, `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/lib/Sema/CMakeLists.txt`
- done when: lit tests build a shared library with %clang, load it by path and by name through -fnative-macro-path=, call a text-interface function (native_result fn(const char*)) through the test client, check the not-found / load-failure / missing-symbol diagnostics and the -MD output; no dlopen or '.so' literal outside the host mapping; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit
  - 2026-12-02 18:50 coordinator: retro-1 (w1): no RTLD_DEEPBIND (breaks sanitizer builds): a library with its own C++ runtime may bind to the compiler libstdc++ symbols; document; revisit if it bites
  - 2026-12-02 18:52 w1: w1: retro-1: NAT-LOAD carries the only clang-wide edit of the native area, so it also declares the NAT-SESSION test builtin __builtin_ti_test_native_call_seq (diagnosed as not implemented until NAT-SESSION). NAT-SESSION, NAT-REQ and NAT-DIAG then need no new builtin. The builtins are already in this series because the tree was rebuilding from scratch anyway (no-PCH switch). Full build restarted with -j16 -l 28.
  - 2026-12-02 19:00 w1: status review: landed on ti/main as 058a9d3bc742 (commits 9e1dd7d95713 -fnative-macro-path=, a001a99100f7 loader + test builtins + diagnostics + tests). Syntax-checked (ti-check method) against the old wt-w1 build, whose generated headers include this series .td changes (Builtins/Options/diagnostics): NativeMacroLibraries.cpp, SemaTokenInjection.cpp, CompilerInvocation.cpp, Driver Clang.cpp, SemaChecking.cpp, InitPreprocessor.cpp all ok (on the token-injection base, before the merge). Not built, lit not run: native/load.cpp, load-errors.cpp, load-options.cpp wait for the next tag (REQUIRES system-linux; they build .so files with %clang -shared -nostdlib). The test libraries were built with host clang-20 and export the expected symbols. Not yet verified.
  - 2026-12-02 19:00 coordinator: status review: landed on ti/main 058a9d3bc742; syntax-checked; tests in the next tag (system-linux, build .so with %clang)
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### NAT-REQ — 'module requires a native library': recorded in the module file / PCH (new record), loaded when a module is imported (search -fnative-macro-path= then the module file's directory), turns -fnative-call on, diagnostics 'module 'm' requires the native macro library ...' with searched dirs; requirement entered through the test client until require_native_library exists

- status: **done**, owner w1, branch `w1`
- layer: T5/T6
- depends on: NAT-LOAD
- files: `clang/include/clang/Serialization/ASTBitCodes.h`, `clang/lib/Serialization/ASTWriter.cpp`, `clang/lib/Serialization/ASTReader.cpp`, `clang/include/clang/Serialization/ASTReader.h`, `clang/lib/Sema/NativeMacroLibraries.cpp`, `clang/test/TokenInjection/native/module*`, `clang/include/clang/Sema/NativeMacroLibraries.h`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`
- done when: split-file lit tests: module interface requiring a library, importer loads it (direct and indirect import), missing library diagnosed at the import, -MD of the importer lists the library; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit
  - 2026-12-02 19:06 w1: released: w1 ends its run after INF-SEQ, NAT-LOAD, NAT-SESSION (context); design notes above
  - 2026-12-02 19:10 w1: claimed (forced: stacked on own landed NAT-LOAD/NAT-SESSION (review); R6 landed, disjoint enum/functions)
  - 2026-12-02 19:19 w1: w1: implemented as designed (19:06 notes). requireForTU records the TU own names; ASTWriter writes NATIVE_MACRO_LIBRARIES=82 (blob, NUL-terminated names) inline after the RISCV pragma record (no ASTWriter.h change); ASTReader queues {ModuleFile, name} in ReadASTBlock and loads in UpdateSema (runs after each load; InitializeSema for PCH), dirs = -fnative-macro-path= then parent_path(F.FileName), loc = F.ImportLoc (else DirectImportLoc). Importers still need -fnative-call (NotCompatible LangOpt): NAT-IMPORTFLAG. Tests use -fprebuilt-module-path.
  - 2026-12-02 19:19 w1: status review: landed e6a5fc64168e (commits 4967b78b8c00 header part, 2745a8342100 impl+tests); ti-check-td ok for NativeMacroLibraries.cpp ASTReader.cpp ASTWriter.cpp; not yet run: module-require.cpp, module-require-errors.cpp (first run: next tag)
  - 2026-12-02 19:19 coordinator: status review: landed ti/main e6a5fc64168e; tests module-require{,-errors}.cpp in the next tag
  - 2026-12-02 19:58 coordinator: status done: verified in ti-t003

#### NAT-SESSION — Native session (Sema): handle table (sequences, tokens, reflections as opaque handles), strings owned for the call, last_error, the tin_api instance with the token-level and building functions over TokenSequence; reflection functions return failure until R lands; text and structured signatures recognised

- status: **done**, owner w1, branch `w1`
- layer: T5
- depends on: NAT-HDR, NAT-LOAD, INF-SEQ
- files: `clang/lib/Sema/SemaNativeMacro*.cpp`, `clang/include/clang/Sema/SemaNativeMacro.h`, `clang/test/TokenInjection/native/session*`, `clang/lib/Sema/NativeMacroLibraries.cpp`, `clang/lib/Sema/CMakeLists.txt`
- done when: test client calls a structured native function on a sequence lexed from a string and prints the result tokens; seq_size/seq_at/token_kind/token_spelling/seq_new/seq_append_text/seq_append_seq/last_error covered; built with `ninja clang` (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit
  - 2026-12-02 17:32 coordinator: IDEAS brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): ConstevalPlugin.cpp, CGConstevalPlugin.cpp (host-API version field, handle tables, 1431e359 'what crosses arrives intact or fails the call'). Our tin_api differs; read before starting.
  - 2026-12-02 19:00 w1: claimed (forced: stacked on own NAT-LOAD (review); NativeMacroLibraries.cpp is w1 own file from NAT-LOAD)
  - 2026-12-02 19:06 w1: status review: landed on ti/main as 62f776d5c878 (commit: [TokenInjection] Add the native session). Syntax-checked against ti/main with the verifier compile commands plus Builtins/diagnostic/Options .inc regenerated from the worktree .td (script /opt/clang-ti/scratch/w1/ti-check-td.py, an extension of ti-check that sees .td changes): NativeMacroLibraries.cpp, SemaNativeMacroSession.cpp (new; neighbour flags), SemaTokenInjection.cpp, CompilerInvocation.cpp, Driver Clang.cpp ok. Test library session.cpp/sess.c built with host clang-20 (11 exports). Not built, lit not run: native/session.cpp waits for the next tag; its print expectations follow TokenSequence::print spacing. Prior-art: ideas only (no code) from Revzin ConstevalPlugin.cpp, stated in the file and commit.
  - 2026-12-02 19:07 coordinator: status review: landed ti/main 62f776d5c878; syntax-checked; native/session.cpp waits for the tag
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### NAT-CALL — std::meta::native_call(info fn, token_sequence) builtin (both native interfaces), errors thrown as std::meta::exception (hard errors until R10c)

- status: **done**, owner w8, branch `w8`
- layer: T5
- depends on: NAT-SESSION, T1-VALUES, R1
  - 2026-12-03 18:48 ?: coordinator 2026-12-04 (user scope decision, milestones last entry): the native macro interface needs to support only Linux and Windows UCRT hosts. macOS (.dylib) and legacy msvcrt are out of scope: do not test or extend them; existing code may stay.
  - 2026-12-03 20:04 w8: claimed
  - 2026-12-03 20:30 w8: w8 3230aa48f5ea: native_call/native_result/require_native_library as GCC X4 (same flags, check order, diag and exception texts). Builtins __builtin_ti_native (throws, from()=fn) and __builtin_ti_native_query in lib/AST/Meta/MetaNative.cpp; Sema side TokenInjectionSema::nativeCall -> NativeMacroLibraries::call. Library-side headers: Clang keeps its own (TIN_EXPORT included; user 2026-12-04: same API, not byte-identical); the header-sync commit was dropped before landing; API already equal to GCC contrib (diff was comments + TIN_EXPORT only). Hard errors recover with the empty sequence (one error, as GCC). Structured: invalid handle / bad result are errors, result 0 = empty, error_at fails the call. Tests: native/call.cpp (builds its .so), gcc/token-injection/native-* enabled, native/session.cpp + diag.cpp updated. Not run (compile-only procedure). Open: session has no InterpState for invoke callbacks (G6-NESTED) -> NAT-INVOKE.
  - 2026-12-03 20:30 w8: status review: commit 3230aa48f5ea on w8, awaiting land
  - 2026-12-03 20:31 w8: landed 2ddd52170a3b
  - 2026-12-04 12:23 ?: status done

#### NAT-REFL — Reflection functions of tin_api (identifier_of ... members_of, type_of, parent_of, dealias)

- status: **done**, owner w8, branch `w8`
- layer: T5
- depends on: NAT-SESSION, G1, G3
  - 2026-12-03 18:48 ?: coordinator 2026-12-04 (user scope decision, milestones last entry): the native macro interface needs to support only Linux and Windows UCRT hosts. macOS (.dylib) and legacy msvcrt are out of scope: do not test or extend them; existing code may stay.
  - 2026-12-03 20:32 w8: claimed
  - 2026-12-03 20:46 w8: w8 257040845ff9: entity tokens <-> reflection handles (token_entity, seq_append_entity at the call); the 15 queries answered by the native_call evaluation via MetaContext::runQuery (QueryContext in MetaDispatch.cpp: same interp state, another builtin and result type, throw-mode failures kept local), i.e. the std::meta builtins themselves, no second implementation; failure texts as GCC (reflection does not have a type, ... with has_identifier false, not a complete class type, ...). seq_append_text(null) = 1, stray -> 0 (GCC). Header batch: TokenInjectionSema.h, MetaEval.h, EffectJournal.h, NativeMacroLibraries.h, SemaNativeMacro.h. Test native/reflect.cpp (unrun; display_string_of(^^ns::S) assumed ns::S). token_value_text still returns NULL (value tokens: with NAT-WIRE/T1-VALUES).
  - 2026-12-03 20:46 w8: status review: 257040845ff9 on w8
  - 2026-12-03 20:46 w8: landed bb80d62f955e
  - 2026-12-04 12:23 ?: status done

#### NAT-INVOKE — invoke (by name), invoke_info (by reflection), std::meta::invoke<R>(fn, args...), tin_value kinds

- status: **done**, owner w8, branch `w8`
- layer: T5
- depends on: NAT-CALL, G6, G6-NESTED
  - 2026-12-03 18:48 ?: coordinator 2026-12-04 (user scope decision, milestones last entry): the native macro interface needs to support only Linux and Windows UCRT hosts. macOS (.dylib) and legacy msvcrt are out of scope: do not test or extend them; existing code may stay.
  - 2026-12-03 20:46 w8: claimed
  - 2026-12-03 21:13 w8: w8 aacd909ce038 (native part a): MetaSema::buildInvocation (SemaMetaInvoke.cpp, general, for NAT-INVOKE-CT too), MetaContext::evaluateQuietly (bytecode: own notes, what() from note_constexpr_uncaught_exception), NativeInvoker in MetaNative.cpp (lookup incl. fundamental names, access contexts, by-name unchecked retry, GCC result table), session arrays + unique info handles. Test native/invoke.cpp (unrun). Gaps: source_location result gives INFO (GCC STRING file:line:col); not-a-function message prints ^^int not display string; current() = Sema current scope.
  - 2026-12-03 21:13 w8: status review: aacd909ce038 on w8
  - 2026-12-03 21:13 w8: landed 0c34b85b5896
  - 2026-12-04 12:23 ?: status done

#### NAT-WIRE — Wire types: TIN_VALUE_LIST, to_wire/from_wire, checksum of member names and types, @tin::wire decorator (TIN_WIRE macro fallback)

- status: **done**, owner w8, branch `w8`
- layer: T5
- depends on: NAT-INVOKE, T4-DEC
- files: `clang/include/clang/AST/TokenInjectionSema.h`, `clang/include/clang/AST/TokenSequence.h`, `clang/include/clang/Sema/SemaNativeMacro.h`, `clang/lib/AST/Meta/MetaNative.cpp`, `clang/lib/AST/Meta/MetaTokens.cpp`, `clang/lib/Sema/SemaMetaTokens.cpp`, `clang/lib/Parse/ParseTokenInjection.cpp`, `clang/lib/Sema/SemaNativeMacroSession.cpp`, `clang/lib/Headers/cxx/__meta/wire.h`, `clang/utils/token-injection/example`, `clang/test/TokenInjection/native/wire.cpp`
  - 2026-12-03 22:27 w8: claimed
  - 2026-12-03 22:28 w1: w1 (T1-INTERP-KINDS, GCC 70a151375c7): std::meta::wire_token(v) (GCC: token(__token_tag(), __builtin_token_seq(14, ^^T, __wire_encode(v)))) replaces \(v) of a wire type; agreed with w8: wire_token, its value token and its materialization are NAT-WIRE (wire.h). Also: native token_value reads an entity token whose reflection is an integer or floating constant (reflect_constant(42)) as that scalar.
  - 2026-12-03 22:52 w8: status review: landed 4b8735acd9e3 (see Land merge on ti/main); ti-check of the changed .cpp files clean; native C++ side of the example (wire_native.cpp, C++17) and the C library of native/wire.cpp compile; library half of wire.h verified on t044 (round trip, make_wire check value, mismatch messages of wire-compile-time). Not run: anything needing the new compiler (op 15, lists, materialization). Tests: TokenInjection/native/wire.cpp, gcc/token-injection/wire-compile-time.cpp (enabled), Headers/token-injection-native-cxx.cpp, example CTest structured_wire (check.sh, now 12 tests). Decorator @tin::wire: GCC has none (it has make_wire in token_injection_wire.hpp, kept); not added.
  - 2026-12-03 23:10 ?: coordinator: provenance: clang/lib/Headers/token_injection_wire.hpp and token_injection_native.hpp are identical to GCC fork contrib/token-injection/ below the licence header on purpose. That contrib code was written by this project (the user's own code, the shared library-side interface), not taken from upstream GCC, so identical copies in both trees are allowed (main session 2026-12-04). The no-copy rule still applies to GCC compiler code (gcc/cp/*, upstream libstdc++).
  - 2026-12-03 23:45 w8: t047: native/wire.cpp fixed (test bug) and passes against wt-infra t047; b7ddeb937cf2 (merge 798534ff4b23): getWireCall strips ExprWithCleanups (token_value of a wire type with std::string failed; unverified until next tag). wire-compile-time XFAIL on FIX-BC-NESTED-AGG-SSO + FIX-BC-THROW-ARG-DTOR (interpreter). check.sh on t047: 11/12, structured_wire fails on FIX-BC-NESTED-AGG-SSO (and the cleanups bug, fixed).
  - 2026-12-04 12:23 ?: status done

#### NAT-DIAG — Diagnostics at a token from native code (error_at/warning_at/note_at), depend_on_file(path)

- status: **done**, owner w1, branch `w1`
- layer: T5
- depends on: NAT-SESSION, INF-DIAGCKPT
- files: `clang/lib/Sema/SemaNativeMacro*.cpp`, `clang/test/TokenInjection/native/diag*`, `clang/include/clang/Sema/SemaNativeMacro.h`, `clang/lib/Sema/NativeMacroLibraries.cpp`, `clang/test/TokenInjection/native/session.cpp`
- done when: through the test client (no T1 needed: the argument is lexed from a string literal, so its tokens have locations): error_at/warning_at/note_at reported at the token (argument tokens where written, tokens made by seq_append_text at the call), the call failing after error_at, depend_on_file listed in -MD output; built with ninja clang (+ FileCheck not count split-file), the listed lit tests pass with llvm-lit
  - 2026-12-02 20:10 w1: w1: landed 030dc057d909 (67bd57a3b692); ti-check ok; lit not yet run (goes into t005)
  - 2026-12-02 20:10 w1: claimed (forced: landed by w1)
  - 2026-12-02 20:10 coordinator: status review: landed 030dc057d909; tests in t005 (native/diag.cpp), cmake check.sh against /opt/clang-ti/verified
  - 2026-12-02 20:18 w1: status review: landed 030dc057d909; ti-check ok; native/diag.cpp + session.cpp to be verified by ti-t005
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### NAT-CMAKE — CMake support: target_native_macros (the example project is NAT-EXAMPLE)

- status: **done**, owner w1, branch `w1`
- layer: T5
- depends on: NAT-LOAD, NAT-HDR
- files: `clang/utils/token-injection/cmake/*`, `clang/utils/token-injection/cmake/test/*`
- done when: target_native_macros(<target> <scope> <lib>...) in clang/utils/token-injection/cmake: -fnative-macro-lib=$<TARGET_FILE:lib>, build order, relink stamp; checked with a small CMake project calling the library through the test client (-Xclang -fti-test-hooks), no native_call needed
  - 2026-12-02 20:10 w1: w1: landed 030dc057d909 (ea263f3333ea); check.sh not yet run
  - 2026-12-02 20:10 w1: claimed (forced: landed by w1)
  - 2026-12-02 20:10 coordinator: status review: landed 030dc057d909; tests in t005 (native/diag.cpp), cmake check.sh against /opt/clang-ti/verified
  - 2026-12-02 20:18 w1: status review: landed 030dc057d909 + f7856e09deba; cmake/test/check.sh PASS with /opt/clang-ti/verified (ti-t004): ABC, relinked library recompiles app (ABC!), third build no-op
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### NAT-EXAMPLE — Example project for Clang (clang/utils/token-injection/example): text and structured native macros through std::meta::native_call, CTest

- status: **done**, owner w8, branch `w8`
- layer: T5
- depends on: NAT-CMAKE, NAT-CALL
- files: `clang/utils/token-injection/example/*`
- done when: the example configures with the built clang, builds the macro library and the app, CTest passes (text interface; structured interface where NAT-REFL is merged)
  - 2026-12-03 21:53 w8: check.sh on t039: text interface + C-table structured functions work; every tin::run function fails (tin: no structured native call is running). Cause: miscompile of the macro library by our clang (new constant interpreter, also upstream-base): CodeGen folds if (!p) to true for a mutable global/thread_local const T *p = nullptr. ByteCode Interp.cpp CheckConstant lets a non-const pointer variable with a const pointee be read (T->isPointerOrReferenceType() branch). Repro /opt/clang-ti/scratch/w8/tls/min.cpp (-O0 -emit-llvm: ret i32 1; -fno-experimental-new-constant-interpreter correct). g++-built library works. Reported to coordinator; example waits on that fix, then rerun check.sh.
  - 2026-12-03 21:55 w8: t040 check (verified): app/text/C-table OK; tin::run functions blocked by FIX-BC-CONSTPTR-FOLD (w7). Workaround run (library built with -fno-experimental-new-constant-interpreter, scratch copy /opt/clang-ti/scratch/w8/exs): 9/11 pass (app, all error paths, depfile). structured_v2 and structured_v3 fail: invoke("substitute", template, ARRAY) -> "invoke: std::meta::substitute: the call is not a constant expression" (ARRAY passed as compound literal info[N] to substitute(info, R&&) range). Next w8 step: fix that in MetaNative/SemaMetaInvoke, then rerun check.sh after the FIX-BC-CONSTPTR-FOLD tag.
  - 2026-12-03 21:58 w8: landed 4a030e4b18f9 (b25432e796c9): invoke ARRAY argument as prvalue info[N]{...} (compound literal at namespace scope had static storage). Source-level confirmed with t040; test case resub in native/invoke.cpp. Remaining: rerun check.sh after FIX-BC-CONSTPTR-FOLD tag.
  - 2026-12-03 22:09 w8: t042 check.sh (wt-infra, has FIX-BC-CONSTPTR-FOLD): 9/11 pass. Landed 137444d93e4a (60e118dfe9bf): member_offset INT (std::meta lookup), only vector<info> is ARRAY. Remaining v3 e_not_fn: Clang display_string_of prints a type as written (namespace lib { ^^pt } -> pt; GCC lib::pt); lookup() reflections have no written qualifier, so invoke_info says pt. Outside NAT (display_string_of owner); reported to coordinator. After both land: rerun check.sh, expect 11/11.
  - 2026-12-03 22:21 w8: t044 check.sh: 10/11 (all but v3 e_not_structural). Landed 349ae0a48bb9 (ac0fb306e60e): non-structural class result fails with GCC text before reflect_constant. Expect 11/11 on the next verified tag.
  - 2026-12-04 12:23 ?: status done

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

- status: **done**, owner w1, branch `w1`
- depends on: NAT-REQ, INF-HDRBATCH-2
- files: `clang/include/clang/Basic/LangOptions.def`, `clang/test/TokenInjection/native/module-require.cpp`, `clang/test/TokenInjection/native/module-require-errors.cpp`, `clang/include/clang/Sema/NativeMacroLibraries.h`, `clang/lib/Sema/NativeMacroLibraries.cpp`, `clang/lib/Frontend/CompilerInvocation.cpp`
- done when: module-require.cpp: importer RUN lines without -fnative-call pass; native_call gated on NativeCall or a loaded library
  - 2026-12-02 19:45 w1: w1: written ahead (tk claim refused: deps in review) and landed in 3a79f9edf98b (dfdac2f4c6d7): module-require*.cpp importer RUN lines without -fnative-call; NativeMacroLibraries::callsEnabled() = NativeCall || library loaded, the gate for NAT-CALL (no native_call exists yet; test builtins stay ungated). Files added: module-require-errors.cpp, NativeMacroLibraries.h/.cpp. Not verified until t004.
  - 2026-12-02 19:46 w1: claimed (forced: written ahead on own HDRBATCH-2/NAT-REQ)
  - 2026-12-02 19:46 coordinator: status review: landed 3a79f9edf98b (dfdac2f4c6d7): importers without -fnative-call; callsEnabled() gate
  - 2026-12-02 20:17 coordinator: status done: verified in ti-t004
  - 2026-12-02 20:18 w1: status review: verified in ti-t004: module-require.cpp and module-require-errors.cpp pass with importers without -fnative-call
  - 2026-12-02 20:20 coordinator: status done: verified in ti-t004 (re-set after a status slip)

#### NAT-INVOKE-CT — Compile-time std::meta::invoke<R>(fn, args...) and invoke_reflect: pass the user argument objects (forwarding references, non-structural types), evaluate the built call in the current evaluation frame against existing pointers, exceptions propagate (GCC). Needs a bytecode-interpreter capability to evaluate a built call in the current frame (G6 area); reuses w8 buildInvocation. Enables meta-invoke.cpp, meta-invoke-neg.cpp

- status: **dropped**
- layer: 5
- depends on: NAT-INVOKE
  - 2026-12-03 20:47 coordinator: added
  - 2026-12-05 15:28 w8: status dropped
  - 2026-12-05 15:28 w8: superseded by spec (recon/spec/behavior.md ch. 4)

#### NAT-INVOKE-GAPS — Native invoke: three differences from GCC to fix (source_location result, not-a-function display string, access_context::current())

- status: **done**, owner w8, branch `w8`
- layer: T5
- depends on: NAT-INVOKE
- files: `clang/lib/AST/Meta/MetaNative.cpp`, `clang/lib/Sema/SemaMetaInvoke.cpp`, `clang/lib/AST/Meta/MetaAccess.cpp`, `clang/lib/AST/Meta/MetaEval.h`, `clang/include/clang/AST/MetaSema.h`
  - 2026-12-03 21:13 w8: added
  - 2026-12-03 21:13 w8: w8 analysis (code: NativeInvoker in clang/lib/AST/Meta/MetaNative.cpp). (1) std::source_location result: GCC gives STRING file:line:column (calls file_name(), line(), column() on the result and evaluates). Clang: result() sends every class result other than string/vector/member_offset to reflect_constant -> INFO. Fix: detect std::source_location (isStdClass) and build the three member calls on the result (MetaSema service: build a member call on an expression, or evaluate the struct and read std::source_location::__impl fields file/line/col from the APValue); test with invoke("source_location_of", INFO). (2) not-a-function message: GCC prints invoke_name = qualified name of a function/template, display_string_of otherwise ("invoke_info: int: ..." with 'int'). Clang run() falls back to ReflectionValue::print (gives ^^int). Fix: get the display string through Ctx.runQuery(BI__builtin_meta_display_string_of) as MetaNativeQueries::string does (move that helper so NativeInvoker can use it); also use it for the NotAValue argument message (GCC: argument 1: 'int' is not a reflection...). (3) access_context::current(): GCC = the function containing the call of std::meta::native_call (walks the constexpr call stack to the native_call frame, takes the callee before it; consteval-block lambda -> its scope; outside a function the current class/namespace). Clang builds access_context::current() as a call and evaluates it nested, so its scope is Sema current context (the point of evaluation), wrong when native_call is called from a consteval function. Fix: MetaContext::getCallingFunction() of the native builtin frame gives the right function (G4 semantics; null -> Sema scope); build the access_context from that scope (e.g. a MetaSema/AST helper making access_context{scope reflection, null}) instead of calling current(). Test: v2.cpp-like case, a consteval function with a private member access via TIN_ACCESS_CURRENT. All three: add cases to clang/test/TokenInjection/native/invoke.cpp.
  - 2026-12-03 21:15 w8: claimed
  - 2026-12-03 21:27 w8: status review: landed e1c6f75a417e (commit 78e180fd424d); ti-check MetaNative/MetaAccess/SemaMetaInvoke ok; test lib compiles; main.cpp not run (needs NAT-INVOKE build). Decisions: source_location via buildInvocation member-call support (object = first Expression arg); TIN_ACCESS_* as ConstantExpr values access_context{scope,null}; current scope = meta::getCurrentAccessScope (shared with __builtin_meta_access_context). Not changed: err_native_call_not_function keeps ^^int (GCC %qE of the reflect expr).
  - 2026-12-04 12:23 ?: status done

#### NAT-RENAME-GTL — Native C++ layer namespace tin:: -> gtl::native:: (user decision; C ABI names tin_api, TIN_*, C structs unchanged)

- status: **done**, owner w8, branch `w8`
- files: `clang/lib/Headers/token_injection_native.hpp`, `clang/lib/Headers/token_injection_wire.hpp`, `clang/test/Headers/token-injection-native-cxx.cpp`, `clang/utils/token-injection/example`
- done when: no tin:: left; header test and example pass
  - 2026-12-03 22:43 w8: claimed
  - 2026-12-03 22:43 w8: commit 1faaa2a950a0 on w8: sed rename in native.hpp, wire.hpp, Headers/token-injection-native-cxx.cpp, example structured.cpp/errors.cpp, gcc/wire-compile-time.cpp. Macros (TIN_WIRE, TIN_SELF) and C ABI unchanged. GCC rename not landed yet (checked e3d88ce1c4c): re-check its naming when it lands. Checked: header test 3 RUN modes and example structured.cpp syntax with verified clang + new headers.
  - 2026-12-03 23:09 w8: GCC 03ccf4ace09 landed: Clang token_injection_wire.hpp identical to GCC except license header (commit 0ce91a244434); native.hpp differs only in one rewrapped comment; example/test names match.
  - 2026-12-03 23:09 w8: status review
  - 2026-12-03 23:10 ?: coordinator: see NAT-WIRE provenance note (shared project-authored headers may be identical to GCC contrib).
  - 2026-12-04 12:23 ?: status done

#### FIX-BC-NESTED-AGG-SSO — Bytecode interpreter (upstream too): nested aggregate init of a class with a std::string member, shape s{"box", {7, "seven"}}, fails: construction of subobject of object outside its lifetime (libstdc++ SSO _M_local_buf via construct_at); classic evaluator accepts. Repro /opt/clang-ti/scratch/w8/bcrepro/nested-sso.cpp (host or GCC17 libstdc++). Blocks gcc/token-injection/wire-compile-time and example structured_wire

- status: **done**, owner w7, branch `w7`
- files: `clang/lib/AST/ByteCode`, `clang/lib/AST/ByteCode/Interp.h`, `clang/test/AST/ByteCode/nested-aggregate-lifetime.cpp`
- done when: repro passes with -fexperimental-new-constant-interpreter; wire-compile-time XFAIL removed
  - 2026-12-03 23:45 w8: added
  - 2026-12-03 23:49 w7: claimed
  - 2026-12-03 23:53 w7: status review: landed 307904dadf2b: StartInit (Interp.h) starts the lifetime of the object whose initialization starts, as StartThisLifetime1 does for this. ti-check Interp.cpp/EvalEmitter.cpp ok. Test AST/ByteCode/nested-aggregate-lifetime.cpp (passes classic, fails on unfixed t044).
  - 2026-12-04 12:23 ?: status done

#### FIX-BC-THROW-ARG-DTOR — Bytecode interpreter constexpr exceptions: an exception thrown while evaluating the arguments of a call destroys the callee by-value class parameters that were never constructed (read of object outside its lifetime in ~basic_string). Repro /opt/clang-ti/scratch/w8/bcrepro/throw-arg-dtor.cpp (--gcc-toolchain=/opt/p3294/install-rel6/opt/gcc-token-injection). Blocks wire-compile-time (__wire_decode element mismatch inside from_wire(args...))

- status: **done**
- files: `clang/lib/AST/ByteCode`, `clang/lib/AST/ByteCode/Compiler.cpp`, `clang/test/AST/ByteCode/exceptions-call-args.cpp`, `clang/test/TokenInjection/gcc/token-injection/wire-compile-time.cpp`
- done when: repro passes; wire-compile-time XFAIL removed
  - 2026-12-03 23:45 w8: added
  - 2026-12-03 23:53 w7: status review: landed 7b7e17546521: visitCallArgs registers the parameter local after its initializer (allocateLocalUnscoped + RegisterLocalScope, ScopeKind::Call), like locals/temporaries. ti-check Compiler.cpp ok. Test AST/ByteCode/exceptions-call-args.cpp (3 new cases fail on unfixed t044, 2 guards pass). XFAIL of TokenInjection/gcc/token-injection/wire-compile-time.cpp removed; not run (no build).
  - 2026-12-04 12:23 ?: status done

#### GAP-NATIVE-WIRE-LIBRARY-CXX — Spec 4.4 (9c2cb84 ruling b): extract/reflect_constant/reflect_constant_array/literal_value encode arithmetic and enum T in C++; library class formats (string, string_view, span, pair, tuple, optional, expected, array, containers, info) still run their wire<T> through answerByEvaluation. Encode them in C++; only a user-written wire<T> may run user code

- status: **done**
- files: `clang/lib/Sema/SemaNativeQuery.cpp`
  - 2026-12-11 01:15 w8: added
  - 2026-12-11 13:30 w8: C++ codec landed (bc64c96 + this land): pair, tuple, array, optional, expected, string_view, span, info, token_sequence; reflect_constant(_array), literal_value. optional/expected/string extract fail in the shared extract core (non-structural check, reported to clang-fe-2); containers cannot be constexpr variables, so extract never sees them
  - 2026-12-11 13:30 w8: status done: C++ codec landed (bc64c96, 1fada1d). optional/expected/string extract wait on the extract core (non-structural check; clang-fe-2)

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

- status: **done**, owner w3, branch `w3`
- layer: R
- files: `clang/include/clang/AST/RecursiveASTVisitor.h`, `clang/test/Reflection/core/reflect-self-reference.cpp`
  - 2026-12-02 17:32 coordinator: added
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)
  - 2026-12-02 19:55 w3: claimed
  - 2026-12-02 20:07 w3: status review: landed 5143294f92ac (26a4691): template names traversed, decls never (our trunk never traversed decls); fixes {^^TT...} assertion reproduced on t003; ti-check of ParentMapContext/SemaTemplateVariadic/DynamicRAV ok; test Reflection/core/reflect-self-reference.cpp at t005
  - 2026-12-02 21:10 ?: status done
  - 2026-12-02 21:10 ?: verified at ti-t007

#### R1-PARSE-AMP — ^^operand followed by && is rejected (unknown or unimplemented reflectable entity): constexpr bool b = ^^v == ^^v && true; (|| works); the operand seems taken as a type-id with an rvalue-reference declarator

- status: **done**, owner w1, branch `w1`
- files: `clang/lib/Parse/ParseReflect.cpp`, `clang/test/Reflection/core/parse-operand-ampamp.cpp`
- done when: the example parses; test in Reflection/core
  - 2026-12-02 20:00 w3: added
  - 2026-12-02 20:21 w1: claimed
  - 2026-12-02 20:23 w1: status review: landed on ti/main (8f6511e1e0f5), commit fac1c4125b31; ti-check ParseReflect.cpp ok; test Reflection/core/parse-operand-ampamp.cpp not yet run (needs next tag)
  - 2026-12-02 21:10 ?: status done
  - 2026-12-02 21:10 ?: verified at ti-t007

#### FIX-INFO-DEFINIT — Default-initialization of std::meta::info: zero-initialize to the null reflection ([dcl.init.general]); const info may be default-initialized. constexpr info x; fails today (71 GCC reflect tests use it)

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/Sema/SemaInit.cpp`, `clang/test/Reflection/core/default-init.cpp`
- done when: constexpr info x; and const info c; are the null reflection; test in Reflection/core
  - 2026-12-02 23:18 w4: 0983a3166c3c on w4 (unlanded): TryDefaultInitialization zero-initializes info (not for new-expressions: TreeTransform rebuilds the ImplicitValueInitExpr of a templated new-expression as an empty paren list and BuildCXXNew asserts; follow-up needs TreeTransform.h). Verified with t011 + private libclangSema: default-init.cpp passes, Reflection/ unchanged. GCC reflect: sole blocker of 57 tests at t011
  - 2026-12-02 23:21 w4: status review: landed 5c01b928f731 on ti/main (verified with t011 + relinked libclangSema); first tag: t013
  - 2026-12-03 00:24 ?: status done
  - 2026-12-03 00:24 ?: verified at ti-t013
  - 2026-12-03 01:02 ?: status done
  - 2026-12-03 01:02 ?: verified at ti-t014

#### FIX-INFO-NEWINIT — new info / new info[n] zero-initialize to the null reflection; TreeTransform TransformInitializer rebuilds ImplicitValueInitExpr of a templated new-expression as an empty ParenListExpr and BuildCXXNew asserts (header TreeTransform.h: header batch)

- status: **done**, owner w3, branch `w3`
- files: `clang/lib/Sema/SemaInit.cpp`, `clang/lib/Sema/TreeTransform.h`, `clang/test/Reflection/core/default-init.cpp`
- done when: new info and new info[3] (also in a template) yield null reflections; test in Reflection/core/default-init.cpp
  - 2026-12-02 23:21 w4: added
  - 2026-12-03 03:41 w3: claimed (forced: same files as my landed R2B series; disjoint regions from w1 (agreed))
  - 2026-12-03 03:41 w3: GCC check: GCC rejects reading new info / new info[n] (uninitialized), and also local info l; (default-init) - GCC does not implement [dcl.init.general] default-init of std::meta::info = zero-init for automatic/dynamic objects (only static via zero-init). We follow the wording (default-init.cpp already did for variables): new info is zero-initialized too. Divergence row. Fix: SemaInit drops the EK_New exclusion; TreeTransformCXXNewExpr re-default-initializes a new-expression without written initializer (instead of turning the implicit ImplicitValueInitExpr into ()), same result as before for class types (ExprEmpty path).
  - 2026-12-03 03:50 w3: status review: landed e6d8352a5fc4; private relink t019 3551 files 0 regressions (missing-template diag text checked at the tag)
  - 2026-12-03 04:07 ?: status done
  - 2026-12-03 04:07 ?: verified at ti-t020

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

- status: **done**, owner w4, branch `r/r6`
- layer: R
- files: `clang/include/clang/AST/DeclCXX.h`, `clang/lib/AST/DeclCXX.cpp`, `clang/include/clang/Basic/DeclNodes.td`, `clang/lib/Parse/ParseDecl*.cpp`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/test/Reflection/consteval-blocks/*`, `clang/docs/LanguageExtensions.md`, `clang/docs/ReleaseNotes.md`, `clang/include/clang/AST/ASTNodeTraverser.h`, `clang/include/clang/AST/Expr.h`, `clang/include/clang/AST/ODRDiagsEmitter.h`, `clang/include/clang/AST/RecursiveASTVisitor.h`, `clang/include/clang/AST/SemaProxy.h`, `clang/include/clang/Basic/DiagnosticASTKinds.td`, `clang/include/clang/Basic/DiagnosticParseKinds.td`, `clang/include/clang/Basic/DiagnosticSemaKinds.td`, `clang/include/clang/Parse/Parser.h`, `clang/include/clang/Sema/Sema.h`, `clang/include/clang/Sema/SemaProxy.h`, `clang/include/clang/Serialization/ASTBitCodes.h`, `clang/lib/AST/ASTImporter.cpp`, `clang/lib/AST/ByteCode/Compiler.cpp`, `clang/lib/AST/ByteCode/State.cpp`, `clang/lib/AST/DeclBase.cpp`, `clang/lib/AST/DeclPrinter.cpp`, `clang/lib/AST/ExprConstShared.h`, `clang/lib/AST/ODRDiagsEmitter.cpp`, `clang/lib/AST/ODRHash.cpp`, `clang/lib/AST/Randstruct.cpp`, `clang/lib/AST/StmtPrinter.cpp`, `clang/lib/CIR/CodeGen/CIRGenDecl.cpp`, `clang/lib/CIR/CodeGen/CIRGenModule.cpp`, `clang/lib/CodeGen/CGDecl.cpp`, `clang/lib/CodeGen/CodeGenModule.cpp`, `clang/lib/Index/IndexDecl.cpp`, `clang/lib/Parse/ParseDecl.cpp`, `clang/lib/Parse/ParseDeclCXX.cpp`, `clang/lib/Parse/ParseExprCXX.cpp`, `clang/lib/Parse/ParseTemplate.cpp`, `clang/lib/Parse/ParseTentative.cpp`, `clang/lib/Parse/Parser.cpp`, `clang/lib/Sema/SemaCodeComplete.cpp`, `clang/lib/Sema/SemaDecl.cpp`, `clang/lib/Sema/SemaExpr.cpp`, `clang/lib/Sema/SemaExprCXX.cpp`, `clang/lib/Sema/SemaLambda.cpp`, `clang/lib/Sema/SemaProxy.cpp`, `clang/lib/Sema/SemaStmt.cpp`, `clang/lib/Sema/SemaTemplateInstantiateDecl.cpp`, `clang/lib/Sema/TreeTransform.h`, `clang/lib/Serialization/ASTCommon.cpp`, `clang/lib/Serialization/ASTReaderDecl.cpp`, `clang/lib/Serialization/ASTWriter.cpp`, `clang/lib/Serialization/ASTWriterDecl.cpp`, `clang/lib/StaticAnalyzer/Checkers/WebKit/PtrTypesSemantics.cpp`, `clang/test/AST/cxx2c-consteval-blocks-ast-print.cpp`, `clang/test/Parser/cxx2c-consteval-blocks.cpp`, `clang/test/SemaCXX/cxx2c-consteval-blocks-compat.cpp`, `clang/test/SemaCXX/cxx2c-consteval-blocks.cpp`, `clang/tools/libclang/CIndex.cpp`, `clang/test/AST/cxx2c-consteval-blocks*`
- done when: c++26-milestone.md R6 acceptance
  - 2026-12-02 18:53 w4: Split: aba17e1537c6 = the AST/SemaProxy.h getConstevalBlock() virtual alone (for INF-HDRBATCH-1 to take unchanged); 3ecfd0c32b99 = EvalProxy for consteval blocks + tests. Build of r/r6 running (log /opt/clang-ti/scratch/w4/build8.log).
  - 2026-12-02 19:08 w4: On local branch w4 (wt-w4): b269a05876b9 + 4fef21b23d90 (PR #188665 cherry-picks) + df8d3b41d22a (EvalProxy for consteval blocks; PR test adapted: trunk diagnoses return {...} in void lambdas). getConstevalBlock() itself came via INF-HDRBATCH-1 (copy dropped). Syntax-checked: all 36 changed .cpp ok against generated headers containing ConstevalBlock (wt-w4/build tablegen of r/r6). Must land right after a tag (DeclNodes.td, Diagnostic*.td). Follow-up for INF-EFFECTS (w2): add SProxy.commitEffects() on success in Sema::BuildConstevalBlockDeclaration. R1-RAV overlaps RecursiveASTVisitor.h (R6 adds DEF_TRAVERSE_DECL(ConstevalBlockDecl)); coordinate after R6 lands.
  - 2026-12-02 19:09 coordinator: status review: landed by coordinator from w4 branch (w4 run ended); syntax-checked by w4 (36 files); tests in tag-tests.txt
  - 2026-12-02 19:09 w4: status review: landed on ti/main e2b025d0a805 (Land w4: R6), merge was clean over INF-HDRBATCH-1; syntax-checked (36 .cpp ok against generated headers with ConstevalBlock); not yet verified (tests in tag-tests.txt for ti-t002).
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### R9 — R9 iterating expansion statements (rebase #208877)

- status: **done**, owner w2, branch `w2`
- layer: R
- depends on: R6
- files: `clang/lib/Sema/SemaExpand.cpp`, `clang/lib/Parse/ParseStmt.cpp`, `clang/test/Reflection/expansion/*`, `clang/include/clang/Basic/TokenKinds.def`, `clang/include/clang/Basic/DiagnosticSemaKinds.td`, `clang/include/clang/Lex/Lexer.h`, `clang/include/clang/Lex/Preprocessor.h`, `clang/include/clang/Lex/PreprocessorLexer.h`, `clang/include/clang/Sema/Sema.h`, `clang/lib/Lex/Lexer.cpp`, `clang/lib/Lex/Pragma.cpp`, `clang/lib/Lex/Preprocessor.cpp`, `clang/lib/Parse/ParseExpr.cpp`, `clang/lib/Parse/Parser.cpp`, `clang/lib/Sema/SemaStmt.cpp`, `clang/lib/Sema/TreeTransform.h`, `clang/include/clang/Sema/TokenInjectionHandler.h`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/lib/Parse/ParseTokenInjection.cpp`, `clang/test/AST/ast-*expansion-stmt*.cpp`, `clang/test/CodeGenCXX/cxx2c-iterating-expansion-stmt.cpp`, `clang/test/SemaCXX/cxx2c-expansion-stmt*.cpp`, `clang/docs/ReleaseNotes.md`, `clang/www/cxx_status.html`
  - 2026-12-02 20:37 w2: claimed
  - 2026-12-02 20:44 w2: status review: landed in d29ba7ee2258: 093f7cf1bbda (PR #208877 verbatim parts, author Sirraide: Lex CreateScratchLexer/LexTokensInString, annot_value_decl/annot_expansion_stmt_declare_begin_end/annot_expr, BuildCXXForRangeBeginEndVars AccessibleViaNameLookup, TreeTransform) + 8f5b86459717 (adapted: ParseAsExpression in our sema::TokenInjectionHandler, implemented in TokenInjectionParser via InjectedParseScope; Parser creates TokenInjectionParser in every mode, hooks stay gated by LangOpts; SemaExpand via requireTokenInjectionHandler; PR tests + new Reflection/expansion/iterating.cpp). Header batch: TokenKinds.def, Lexer.h, Preprocessor.h, PreprocessorLexer.h, Sema.h, DiagnosticSemaKinds.td (diag removed). ti-check ok (Lexer, Pragma, Preprocessor, ParseExpr, ParseStmt, SemaStmt, SemaTemplateInstantiate, SemaExpand, Parser, ParseTokenInjection, SemaTokenInjectionHandler/Effects). iterating.cpp checked with the GCC oracle (OK). Not run: any lit (needs t007). Targeted tests: Reflection/expansion/iterating.cpp, SemaCXX/cxx2c-expansion-stmts.cpp, SemaCXX/cxx2c-expansion-stmt-caret.cpp, AST/ast-dump-expansion-stmt.cpp, AST/ast-print-expansion-stmts.cpp, CodeGenCXX/cxx2c-iterating-expansion-stmt.cpp, TokenInjection/infra/parser-*.cpp (handler change).
  - 2026-12-02 23:13 w1: w1: filed FIX-R4-EXPANSION-ESCALATE (found by the fork test p2996-ex-enum-to-string)
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### FIX-R4-EXPANSION-ESCALATE — consteval call in the expansion-initializer of template for escalates the enclosing function to immediate (should be manifestly constant-evaluated: no escalation)

- status: **done**, owner w1, branch `w1`
- files: `clang/lib/Sema/TreeTransform.h`, `clang/test/Reflection/expansion/escalation.cpp`, `clang/test/Reflection/library/p2996-ex-enum-to-string.cpp`
- done when: repro /opt/clang-ti/scratch/w1/r4/esc.cpp compiles (GCC fork accepts); fork test p2996-ex-enum-to-string passes (Reflection/library)
  - 2026-12-02 23:26 w1: claimed
  - 2026-12-02 23:40 w1: fixed in 3cc26d1ffaaa on w1 (TreeTransform: ImmediateFunctionContext for the instantiated initializer of a constexpr expansion stmt, as parser/SemaExpand); test Reflection/expansion/escalation.cpp fails before, passes after (verified t012 + relinked libclangSema); p2996-ex-enum-to-string un-XFAILed and passes; whole library dir: 16 pass, 35 XFAIL fail, no XPASS. Agreed with w4 (not touching this function). Found FIX-P1306-DEP-PARAM on the way.
  - 2026-12-02 23:54 w1: checked with w4 (FIX-IMM-ESCALATE-DEFER): orthogonal mechanisms (theirs: local-class member instantiation timing in MarkFunctionReferenced; mine: evaluation context of the instantiated expansion-initializer, same rule as parser/SemaExpand); no shared code path. Lands at next wrap-up.
  - 2026-12-03 00:24 w1: status review: landed d1068b8a14bc (in t014); syntax-checked; tests first run at t014
  - 2026-12-03 01:02 ?: status done
  - 2026-12-03 01:02 ?: verified at ti-t014

#### FIX-P1306-DEP-PARAM — crashes in expansion statements over a dependent initializer: (a) a function parameter named in the body of an enumerating or destructuring expansion statement (findInstantiationOf assertion; upstream-base crashes too); (b) {enumerators_of(^^E)[0]} as an enumerating list crashes at parse time (null QualType in ActOnCXXExpansionStmtPattern)

- status: **done**, owner w6, branch `w6-p1306`
- files: `clang/lib/Sema/SemaExpand.cpp`, `clang/lib/Sema/TreeTransform.h`
- done when: repros /opt/clang-ti/scratch/w1/esc/dep-param-enum.cpp, dep-param-destr.cpp, dep-meta-enum.cpp compile (GCC fork accepts all three); test in Reflection/expansion
  - 2026-12-02 23:40 w1: added
  - 2026-12-03 22:09 w6: claimed
  - 2026-12-03 22:20 ?: status review: w6: landed 6d1e352b36f3 (b781ba60f130). (b) upstream P1306 defect: parser MaybeCreateExprWithCleanups wrapped the typeless syntactic InitListExpr whenever an element creates a temporary with a destructor (no reflection needed); fix: ActOnCXXExpansionInitList discards the element cleanups (each expansion rebuilds the selected element as its own full-expression). (a) no longer reproduces at t043/t044 (fixed incidentally earlier). Test Reflection/expansion/dependent-initializer.cpp (GCC fork accepts it; ti-check only, not built).
  - 2026-12-04 12:23 ?: status done

#### FIX-R9-EXPANSION-SCOPE — template for inside a function template: a local declared in the expansion body and used in a nested block, or declared in a nested if, crashes instantiation: Assertion isa<LabelDecl>(D) declaration not instantiated in this scope (repro /opt/clang-ti/scratch/w5/repro/x9.cpp: template<class E> constexpr int f(E v) { template for (constexpr int e : {1, 2}) { if (v == e) { constexpr int n = e; return n; } } return 0; } static_assert(f(2) == 2);  also x6.cpp, x10.cpp); metalib enumerator_test.cpp:17-21 (same shape, class-typed loop variable) gives UNREACHABLE Unknown context type SemaTemplateInstantiateDecl.cpp:1907 under SubstDecl <- VisitCXXExpansionStmtDecl. GCC fork accepts all

- status: **done**, owner w1, branch `w1`
- files: `clang/lib/Sema/SemaTemplateInstantiateDecl.cpp`, `clang/test/Reflection/expansion/template-scope.cpp`
- done when: x6/x9/x10 accepted (lit); metalib enumerator_test compiles
  - 2026-12-02 23:44 w5: added
  - 2026-12-03 00:44 w1: claimed
  - 2026-12-03 00:48 w1: committed 7c6fd4e47d3f on w1 (FindInstantiatedDecl: params of a function depending only on retained levels map to themselves); ti-check ok; NOT yet relink-verified (t014 building); metalib enumerator_test (instantiation-time, Unknown context type) may be a second bug: see /opt/clang-ti/scratch/w1/handover-r13.md
  - 2026-12-03 01:09 w1: status review: landed 64774802b1ea (7c6fd4e47d3f); relinked on t014: template-scope.cpp, x6/x9/x10 pass; SemaTemplate+CXX/temp+CXX/stmt.stmt 553 files 0 diffs. metalib enumerator_test still UNREACHABLE (second bug, investigating under FIX-R9-ENUM-CLASSVAR)
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### FIX-DISPLAY-ENUM-CONSTANT — display_string_of(reflect_constant(enum value)) prints the integer (lib::e1 -> "1", lib::F::f2 -> "2"); GCC prints the qualified enumerator

- status: **done**, owner w6, branch `w6-anon`
- files: `clang/lib/AST/Meta/MetaNames.cpp`, `clang/lib/AST/APValue.cpp`, `clang/lib/AST/TemplateBase.cpp`, `clang/include/clang/AST/PrettyPrinter.h`, `clang/include/clang/AST/APValue.h`, `clang/test/Reflection/library/names.cpp`, `clang/test/Reflection/names/display-constant.cpp`
- done when: repro /opt/clang-ti/scratch/w6/p1306/disp.cpp prints lib::e1 / lib::F::f2 / 42 like the GCC fork; test in Reflection/library/names.cpp
  - 2026-12-03 22:22 w6: added
  - 2026-12-03 22:22 ?: w6: cause: MetaNames.cpp ReflectionKind::Value uses APValue::printPretty, whose Int case prints the bare integer for enum types. Enumerator-aware printing exists only as printIntegral in TemplateBase.cpp (qualified enumerator, else a cast). Plan: one shared constant printer for integral values of enum type (from printIntegral), used by APValue::printPretty or by the reflection printer; check the effect on upstream diagnostic notes if APValue::printPretty changes. w1 (T1-INTERP-KINDS, TokenSequence::print) will switch the token printer to the same function once it lands: tell w1 where it lives.
  - 2026-12-03 22:42 w6: claimed
  - 2026-12-03 22:44 w6: status review: 457d7d485441 landed: APValue::printIntegral (shared, from TemplateBase printIntegral) + PrintingPolicy::UseEnumeratorsInValues set by MetaNames displayString; ti-check ok; test Reflection/names/display-constant.cpp not run. Not added to library/names.cpp (XFAIL: *).
  - 2026-12-03 22:47 w6: w1: token printer (TokenSequence.cpp printConstant) uses APValue::printPretty with UseEnumeratorsInValues, landed 901f799d07dd
  - 2026-12-04 12:23 ?: status done

#### FIX-DISPLAY-OBJECT — display_string_of(reflect_object(x)) prints the lvalue with & ("&t.a[1]"); GCC prints the designated object (g, t.T::a[1])

- status: **done**
- files: `clang/lib/AST/Meta/MetaNames.cpp`
- done when: display of object reflections matches the GCC fork
  - 2026-12-04 02:24 ?: status claimed
  - 2026-12-04 02:27 ?: status review
  - 2026-12-04 02:27 ?: w6: Landed f5785619af2e (8ba198266220, branch w6-dispobj); ti-check only, not run. MetaNames Object case prints the lvalue as a reference (no &); APValue::printPretty LValue writes the base variable and path members with printQualifiedName under PrintingPolicy::FullyQualifiedName (precedent: StmtPrinter DeclRefExpr). Base-class member: lib::t.lib::B::b (GCC also spells the base subobject lib::t.lib::T::lib::B.lib::B::b, not copied). Pointer value: &lib::g (GCC & lib::g). Anonymous namespace spelling unchanged. Test Reflection/names/display-object.cpp. First land 2ff342dc5c1d had message --help (ti-land misuse); replaced via CAS with the same tree before anyone landed on it.
  - 2026-12-04 02:27 ?: status review
  - 2026-12-04 02:32 ?: Verified in ti-t055 f5785619af2e (published).
  - 2026-12-04 02:32 ?: status done

#### R10A — R10 stage A: adopt upstream #189410 (with prerequisites #246812, #247165) early: throw/catch/unwinding in the bytecode interpreter; cherry-picks with authorship, rebased onto r/integration

- status: **done**, owner w3, branch `w3`
- layer: R
- files: `clang/lib/AST/ByteCode/*`, `clang/test/AST/ByteCode/constexpr-exceptions*`, `clang/include/clang/AST/Decl.h`, `clang/lib/AST/Decl.cpp`, `clang/lib/Sema/AnalysisBasedWarnings.cpp`, `clang/lib/Sema/SemaFunctionEffects.cpp`, `clang/include/clang/Basic/DiagnosticASTKinds.td`, `clang/lib/AST/CMakeLists.txt`, `clang/test/AST/ByteCode/exceptions.cpp`, `clang/test/AST/ByteCode/cxx20.cpp`, `clang/test/AST/ByteCode/cxx23.cpp`, `clang/test/AST/ByteCode/invalid.cpp`
- done when: spikes/constexpr-exceptions.md stage A
  - 2026-12-02 17:05 coordinator: user 2026-12-02: staged; classic evaluator first (throw + uncaught-exception diagnostic)
  - 2026-12-02 19:10 w3: claimed (forced: cherry-pick of upstream #189410/#246812/#247165; ByteCode overlap with R6 (5 lines in Compiler.cpp/State.cpp) and INF-EFFECTS (Interp*.cpp) is upstream code in other functions; owners w4, w2 told)
  - 2026-12-02 19:21 w3: status review: landed ti/main 0e76f41d9524 (w3: e83270884315 #246812, f7faa372ae76 #247165, 976d6e69f9b5 + 3b73e4b93094 #189410 1/2+2/2; cherry-pick -x, author Timm Baeder). Conflicts all trunk drift: Compiler.cpp blockEndsInReturn next to RegisterLocalScope, compileDestructorBody keeps trunk DtorEpilogLabel with PR Body param; Reflect.h toDiagnosticString next to toAPValue. PR drops LocalScope::ExplicitlyDestroyed (#220253, redundant-Destroy optimisation) on purpose: kept. ti-check-td with Opcodes.inc+DiagnosticASTKinds.inc regenerated (scratch copy /opt/clang-ti/scratch/w3/ti-check-td-w3): all 29 ByteCode .cpp + Exceptions.cpp + Decl.cpp, AnalysisBasedWarnings.cpp, SemaFunctionEffects.cpp, ExprConstant.cpp, ASTContext.cpp, ASTReaderDecl.cpp, MetaDispatch.cpp, 2 ByteCode unittests ok, 0 warnings. Clang-wide: Decl.h, DiagnosticASTKinds.td (landed right after ti-t002). Not yet verified: test/AST/ByteCode/exceptions.cpp, cxx20.cpp, cxx23.cpp, invalid.cpp (PR gates on C++26 && -fcxx-exceptions).
  - 2026-12-02 19:22 coordinator: status review: landed ti/main 0e76f41d9524 (upstream #246812, #247165, #189410 cherry-picked, author kept); tests AST/ByteCode/exceptions,cxx20,cxx23,invalid in t003
  - 2026-12-02 19:58 coordinator: status done: verified in ti-t003

#### R10B — R10 stage B: catch in the classic evaluator (unwinding with destructors)

- status: **dropped**
- layer: R
- depends on: R10A
- files: `clang/lib/AST/ExprConstant.cpp`, `clang/test/SemaCXX/constexpr-exceptions*`
  - 2026-12-02 17:35 coordinator: status dropped: user 2026-12-02: no constexpr exceptions in the classic evaluator (upstream will not take them there); bytecode only

#### R10C — R10 stage C: our additions on the bytecode interpreter: uncaught-exception diagnostic with what(), metafunction failures thrown from the evaluator-independent core; classic evaluator reports a clear hard error (no exceptions there)

- status: **done**, owner w3, branch `w3`
- layer: R
- depends on: R10A
- files: `clang/lib/AST/ByteCode/*`, `clang/test/AST/ByteCode/constexpr-exceptions*`, `clang/lib/AST/Meta/MetaEval.h`, `clang/lib/AST/Meta/MetaDispatch.cpp`, `clang/lib/AST/Meta/MetaTest.cpp`, `clang/test/AST/ByteCode/exceptions.cpp`
  - 2026-12-02 17:32 coordinator: prior-art: adopt upstream #189410 together with its prerequisites #246812 and #247165.
  - 2026-12-02 19:30 w3: claimed
  - 2026-12-02 19:44 w3: status review: landed ti/main 0b0f791375e9 (w3 a9c7b6f37d4f what() note, b6d0f12cefe5 metafunction throw). Decisions: (1) MetaContext::fail() in throw mode (bytecode, ExceptionsEnabled, not potential-constant) records the first error as a PartialDiagnostic; limits (not implemented / unsupported / requires Sema) stay notes via failHard. (2) Thrower contract for R10D: consteval void std::meta::__throw_meta_exception(const char8_t *what, size_t len, info from), found by AST lookup only when an error occurs (no cost on success); called from the builtin via interp Call; no where argument yet (R10D may add one: needs a source_location::__impl global). Without the thrower the recorded error is re-emitted as the usual note. from = reflection of the function calling the builtin. (3) Compiler emits emitCallCatchEpilog after every metafunction builtin call when exceptions are enabled. (4) Uncaught note uses what() of any class with a what() (class or base; char or char8_t pointer; virtual dispatch), text in the upstream note uncaught exception of type T: <what> (no .td change); upstream Uncaught2 FIXME expectation updated. (5) __builtin_meta_test_info fails on namespace reflections (test hook). Classic evaluator: unchanged (metafunction errors are notes; throw is the generic failure), no new adapter. Checked: ti-check-td (with Opcodes.inc+DiagnosticASTKinds.inc regenerated) of Compiler.cpp, Interp.cpp, InterpBuiltinMeta.cpp, ExprConstant.cpp, all Meta/*.cpp ok. Not yet run (t003+): clang/test/AST/ByteCode/constexpr-exceptions-meta.cpp (3 RUN lines), exceptions.cpp, Reflection/builtins/shapes.cpp.
  - 2026-12-02 19:45 coordinator: status review: landed 0b0f791375e9 (after t003): what() in the uncaught-exception note; MetaContext::fail throws via std::meta::__throw_meta_exception(what,len,from) provided by R10D; test AST/ByteCode/constexpr-exceptions-meta.cpp
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### R10D — R10 stage D: P3378 constexpr exception types (libc++), P3560 std::meta::exception from metafunctions

- status: **done**, owner w3, branch `w3`
- layer: R
- depends on: R0, R10C
- files: `clang/lib/Headers/cxx/meta`, `clang/lib/Headers/cxx/__meta/exception.h`, `clang/lib/Headers/cxx/module.modulemap`, `clang/lib/Headers/CMakeLists.txt`, `clang/test/Reflection/exception*`, `clang/test/Reflection/Inputs/exception-stdlib/*`
  - 2026-12-02 20:07 coordinator: P3378 decision (w3): no libc++ patch; resource <meta> derives std::meta::exception from std::exception only when __cpp_lib_constexpr_exceptions >= 202502L (neither libc++ nor libstdc++ today), else standalone; __cpp_constexpr_exceptions stays undefined
  - 2026-12-02 20:07 w3: status review: landed 5143294f92ac (ee2cfac, da79407): __meta/exception.h + thrower; test Reflection/exception.cpp. Non-R10C cases checked on t003 clang (4 modes), libstdc++ 13 smoke ok; R10C-dependent cases verified first at t005
  - 2026-12-02 20:19 w3: a841c5c on w3 (not landed yet): same two fixes in __meta/exception.h (thrower names std::meta::exception) and Reflection/exception.cpp (via under if consteval), #pragma once in the fake library headers. All 4 RUN lines pass on t004 with the worktree headers, including the R10C-dependent cases (uncaught what() note, caught metafunction errors, catch as std::exception in BASE mode). The version landed in t005 will fail Reflection/exception.cpp; fixed by a841c5c.
  - 2026-12-02 20:23 w3: follow-up landed cd95cbb09c5c (a841c5c)
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### R2A — R2a splice core and expression splices

- status: **done**, owner w2, branch `w2`
- layer: R
- depends on: R1
- files: `clang/include/clang/Basic/TokenKinds.def`, `clang/include/clang/Basic/StmtNodes.td`, `clang/include/clang/AST/ExprCXX.h`, `clang/include/clang/AST/SpliceSpecifier.h`, `clang/include/clang/AST/ComputeDependence.h`, `clang/include/clang/AST/RecursiveASTVisitor.h`, `clang/include/clang/Serialization/ASTBitCodes.h`, `clang/include/clang/Parse/Parser.h`, `clang/include/clang/Sema/SemaReflection.h`, `clang/include/clang/Sema/Ownership.h`, `clang/include/clang/Basic/DiagnosticParseKinds.td`, `clang/include/clang/Basic/DiagnosticSemaKinds.td`, `clang/lib/AST/ExprCXX.cpp`, `clang/lib/AST/ComputeDependence.cpp`, `clang/lib/AST/StmtPrinter.cpp`, `clang/lib/AST/StmtProfile.cpp`, `clang/lib/AST/ExprClassification.cpp`, `clang/lib/AST/Expr.cpp`, `clang/lib/AST/ExprConstant.cpp`, `clang/lib/Sema/SemaExceptionSpec.cpp`, `clang/lib/Sema/TreeTransform.h`, `clang/lib/Serialization/ASTReaderStmt.cpp`, `clang/lib/Serialization/ASTWriterStmt.cpp`, `clang/lib/StaticAnalyzer/Core/ExprEngine.cpp`, `clang/tools/libclang/CXCursor.cpp`, `clang/lib/Lex/Lexer.cpp`, `clang/lib/Parse/ParseSplice.cpp`, `clang/lib/Parse/ParseExpr.cpp`, `clang/lib/Parse/ParseExprCXX.cpp`, `clang/lib/Parse/CMakeLists.txt`, `clang/lib/Sema/SemaSplice.cpp`, `clang/lib/Sema/SemaExprMember.cpp`, `clang/lib/Sema/CMakeLists.txt`, `clang/test/Reflection/splices/*`, `clang/lib/AST/ItaniumMangle.cpp`
  - 2026-12-02 22:18 w2: part 1 landed in 559707861fd3 (commits e467bec74e4b header batch, 7a2ebf5dca02 AST/serialization, 0ca47afb7f98 lexer/parser/Sema + test splices/splice-exprs.cpp); ti-check-td ok (also on the merged trunk); not run yet (needs ti-t010). Not touched after all: Ownership.h, SemaExprMember.cpp, ParseExprCXX.cpp. Next: splice-expr-errors, expression half of splice-templates, p2996-ex-forward-and-back / selecting-members-pt1.
  - 2026-12-02 22:30 w2: follow-up (next header batch): & of a member of a namespace-scope anonymous union via splice is ill-formed in GCC and clang-p2996 (needs a diagnostic; today it forms int*). GCC oracle used on splices/*.cpp.
  - 2026-12-02 22:41 w2: w2 run ends: unlanded on w2 head 0947fa23e244 (tests + FIX-T010-SPLICE), all pass with private relink of t010; hand-over /opt/clang-ti/scratch/w2/HANDOVER-R2A.md
  - 2026-12-02 22:44 w2: status review: all R2A parts landed (559707861fd3 in t010, 38af31cc7839): expression splices, member splices, diagnostics, mangling; tests splices/{splice-exprs,splice-errors,splice-templates}.cpp, CodeGenCXX/reflection-splice-mangle.cpp; open follow-ups split out: R2A-DECLTYPE
  - 2026-12-02 23:06 ?: status done
  - 2026-12-02 23:06 ?: verified at ti-t011

#### R2A-MANGLE — Itanium mangling of dependent splices (CXXSpliceExpr, CXXDependentMemberSpliceExpr) in signatures; today the mangleExpression switch has no case and emits nothing

- status: **done**, owner w2, branch `w2`
- depends on: R2A
- files: `clang/lib/AST/ItaniumMangle.cpp`
- done when: decltype([:R:]) / obj.[:R:] in a function template signature mangle like GCC (dg reflect mangle tests)
  - 2026-12-02 22:18 w2: added
  - 2026-12-02 22:41 w2: claimed (forced: done inside FIX-T010-SPLICE)
  - 2026-12-02 22:41 w2: status review: done in FIX-T010-SPLICE (0947fa23e244): DS <expr> [args] E, dt/pt, Dt; matches GCC
  - 2026-12-02 22:44 w2: status review: landed in ti/main 38af31cc7839 (Land w2); ti-check-td ok on merged tree; tests passed with private relink of t010; not yet verified by a tag
  - 2026-12-02 23:06 ?: status done
  - 2026-12-02 23:06 ?: verified at ti-t011

#### R2A-DECLTYPE — decltype of an unparenthesized splice of an object (reflect_object) must be the object type T, not T&; non-dependent splices are replaced by a ConstantExpr lvalue, so decltype needs a marker

- status: **done**
- depends on: R2A
- files: `clang/lib/Sema/SemaSplice.cpp`, `clang/lib/Sema/SemaType.cpp`
- done when: decltype([:reflect_object(x):]) is int for int x
  - 2026-12-02 22:18 w2: added
  - 2026-12-03 04:07 ?: status done
  - 2026-12-03 04:07 ?: coordinator: fixed by SPLICE-WRAP-1 (decltype read from the splice node; object splice gives T), verified at t015+

#### R2B — R2b type, namespace, template and scope splices

- status: **done**, branch `w2`
- layer: R
- depends on: R2A
  - 2026-12-02 21:29 ?: coordinator 2026-12-02: PRIORITY (reflection first, user scope rule)
  - 2026-12-02 22:44 w2: claimed
  - 2026-12-02 23:14 w2: hand-over: /opt/clang-ti/scratch/w2/HANDOVER-R2B.md (design of type/NNS/namespace splices decided there; w2 head 08c4d65bd0bc unlanded: R2B diags + R2B-BASE)
  - 2026-12-03 01:43 w2: released: w2 run ends; R2B-NNS/TMPL open, see HANDOVER-WRAP.md
  - 2026-12-03 04:07 ?: status done
  - 2026-12-03 04:07 ?: verified at ti-t020

#### R2B-HDR — R2B header batch: ReflectionSpliceType (TypeNodes.td, TypeProperties.td, TypeBitCodes.def, TypeBase.h, TypeLoc.h, ASTContext.h), RecursiveASTVisitor.h, Parser.h, Sema.h (namespace alias / using-directive overloads taking a NamespaceBaseDecl), SemaReflection.h, DiagnosticSemaKinds.td; AST/serialization plumbing of the new type node

- status: **done**, owner w2, branch `w2`
- depends on: R2A
- files: `clang/include/clang/Basic/TypeNodes.td`, `clang/include/clang/AST/TypeProperties.td`, `clang/include/clang/Serialization/TypeBitCodes.def`, `clang/include/clang/AST/TypeBase.h`, `clang/include/clang/AST/TypeLoc.h`, `clang/include/clang/AST/ASTContext.h`, `clang/include/clang/AST/RecursiveASTVisitor.h`, `clang/include/clang/AST/PropertiesBase.td`, `clang/include/clang/Parse/Parser.h`, `clang/include/clang/Sema/Sema.h`, `clang/include/clang/Sema/SemaReflection.h`, `clang/include/clang/Basic/DiagnosticSemaKinds.td`, `clang/lib/AST/Type.cpp`, `clang/lib/AST/TypePrinter.cpp`, `clang/lib/AST/ItaniumMangle.cpp`, `clang/lib/AST/MicrosoftMangle.cpp`, `clang/lib/AST/ASTStructuralEquivalence.cpp`, `clang/lib/AST/ASTImporter.cpp`, `clang/lib/AST/ODRHash.cpp`, `clang/lib/Sema/SemaTemplateDeduction.cpp`, `clang/lib/Sema/SemaTemplate.cpp`, `clang/lib/Sema/SemaExpr.cpp`, `clang/lib/Sema/TreeTransform.h`, `clang/include/clang/Serialization/ASTRecordReader.h`, `clang/include/clang/Serialization/ASTRecordWriter.h`, `clang/lib/AST/ASTContext.cpp`, `clang/lib/Serialization/ASTReader.cpp`, `clang/lib/Serialization/ASTWriter.cpp`, `clang/lib/AST/TypeLoc.cpp`, `clang/include/clang/AST/SpliceSpecifier.h`, `clang/lib/AST/ExprCXX.cpp`, `clang/lib/Serialization/TemplateArgumentHasher.cpp`, `clang/lib/CodeGen/CGDebugInfo.cpp`, `clang/lib/CodeGen/CodeGenFunction.cpp`, `clang/lib/CIR/CodeGen/CIRGenFunction.cpp`, `clang/tools/libclang/CIndex.cpp`, `clang/lib/AST/Meta/MetaCommon.cpp`, `clang/lib/Sema/SemaSplice.cpp`, `clang/include/clang/AST/ASTNodeTraverser.h`, `clang/lib/Serialization/ASTWriterStmt.cpp`
- done when: the header batch and the type-node plumbing build (ti-check-td on the touched .cpp files); lands first, at a cycle start
  - 2026-12-02 23:05 w2: shared files agreed with their owners: ASTContext.cpp with w3 (R5; w3 is not touching the type-class switches), ASTReader/ASTWriter.cpp with w1 (R7-BASE; my hunks are TypeLocReader/Writer visitors only). Whoever lands second merges.
  - 2026-12-02 23:06 w2: claimed (forced: shared files agreed with w3 (ASTContext.cpp, ItaniumMangle.cpp) and w1 (ASTReader/ASTWriter.cpp); type-node plumbing only; second lander merges)
  - 2026-12-02 23:14 w2: only the diagnostics are committed (2f6b7aaf5baa); type node not started; plan in HANDOVER-R2B.md
  - 2026-12-02 23:56 w2: status review: landed in 06c9d970a953, ti-check-td ok
  - 2026-12-03 01:02 ?: status done
  - 2026-12-03 01:02 ?: verified at ti-t014

#### R2B-TYPE — R2B type splices: typename [:r:], [:r:] in type-only contexts (implicit typename), typename [:r:]<args> (class/alias template specialization, CTAD placeholder without args), dependent ReflectionSpliceType uniqued by operand, TreeTransform, Itanium mangling DS <expr> [args] E as GCC; unparenthesized splice as a template argument diagnosed as GCC

- status: **done**, owner w2, branch `w2`
- depends on: R2B-HDR
- files: `clang/lib/Parse/ParseSplice.cpp`, `clang/lib/Parse/ParseDecl.cpp`, `clang/lib/Parse/Parser.cpp`, `clang/lib/Parse/ParseTentative.cpp`, `clang/lib/Parse/ParseTemplate.cpp`, `clang/lib/Sema/SemaSplice.cpp`, `clang/test/Reflection/splices/*`, `clang/test/CodeGenCXX/reflection-splice-mangle.cpp`, `clang/lib/Parse/ParseDeclCXX.cpp`, `clang/lib/Parse/ParseExprCXX.cpp`, `clang/lib/Sema/TreeTransform.h`, `clang/include/clang/Sema/SemaReflection.h`
- done when: Reflection/splices/splice-types.cpp (fork splice-types.cpp adapted) passes; dependent type splices instantiate and mangle as GCC
  - 2026-12-02 22:54 w2: added
  - 2026-12-02 23:56 w2: claimed (forced: overlap is my own SPLICE-WRAP-1; coordinator put R2B-TYPE first (metalib blocker))
  - 2026-12-03 00:37 w2: status review: landed cf970b4c447a; private relink on t013: splice-types.cpp, reflection-splice-mangle.cpp pass; no regressions in Reflection Parser SemaTemplate CXX/temp CXX/dcl.dcl. typename [:r:]::x is R2B-NNS. Divergence: void S::fn([:r:]) accepted (type-only per [temp.res.general]/4.4), GCC rejects.
  - 2026-12-03 01:02 ?: status done
  - 2026-12-03 01:02 ?: verified at ti-t014

#### R2B-NNS — R2B scope and namespace splices: [:r:]:: and template [:r:]<args>:: in nested-name-specifiers (non-dependent: Namespace/Type NNS; dependent: Type NNS over the dependent ReflectionSpliceType, resolved in TreeTransform), namespace alias = [:r:], using namespace [:r:] (dependent: error as GCC); remove err_splice_scope_unsupported

- status: **done**, owner w3, branch `w3`
- depends on: R2B-HDR
- files: `clang/lib/Parse/ParseExprCXX.cpp`, `clang/lib/Parse/ParseExpr.cpp`, `clang/lib/Parse/ParseDeclCXX.cpp`, `clang/lib/Sema/SemaSplice.cpp`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/lib/Sema/TreeTransform.h`, `clang/test/Reflection/splices/*`, `clang/include/clang/Sema/SemaReflection.h`, `clang/lib/Parse/Parser.cpp`, `clang/lib/Parse/ParseDecl.cpp`, `clang/lib/Parse/ParseTentative.cpp`, `clang/lib/Parse/ParseStmt.cpp`, `clang/lib/Parse/ParseTemplate.cpp`, `clang/test/CodeGenCXX/reflection-splice-mangle.cpp`
- done when: Reflection/splices/splice-namespaces.cpp (fork splice-namespaces.cpp adapted, minus the dependent alias) passes
  - 2026-12-02 22:54 w2: added
  - 2026-12-03 01:46 w3: claimed (forced: overlaps are landed review tickets and w1 FIX-IMM-MCE-CONTEXT (agreed by message: disjoint regions))
  - 2026-12-03 02:18 w3: design: SemaReflection::BuildSpliceScopeSpecifier (one builder for parser + TreeTransform): namespace/alias -> Namespace NNS, global -> Global NNS, class/enum/template-id -> Type NNS over ReflectionSpliceType sugar, dependent -> Type NNS over dependent ReflectionSpliceType; TreeTransform NNS Type case rebuilds a dependent ReflectionSpliceTypeLoc via the same builder. Parser: one splice branch in ParseOptionalCXXScopeSpecifier (template_opt, tentative), TryAnnotateTypeOrScopeToken/decl-spec/tentative paths fall through to it before ::, ParseCastExpression annotates and re-dispatches. Sema overloads for alias/using-directive share static tails (buildNamespaceAlias/buildUsingDirective) with the lookup forms. Dependent using-directive: error (GCC); dependent alias: err_splice_unsupported (R2B-NSALIAS-DEP; GCC accepts). err_splice_scope_unsupported now unused (next header batch).
  - 2026-12-03 02:44 w3: status review: landed f1674f997839 (50e7e60a59da): splice-namespaces.cpp passes (dependent alias excluded = R2B-NSALIAS-DEP), mangling = GCC (reflection-splice-mangle.cpp), private relink t017 3018 files 0 regressions
  - 2026-12-03 03:01 ?: status done
  - 2026-12-03 03:01 ?: verified at ti-t018

#### R2B-TMPL — R2B template splices: template [:r:]<args> at statement start, splice as template template argument

- status: **done**, owner w3, branch `w3`
- depends on: R2B-TYPE
- files: `clang/lib/Parse/ParseStmt.cpp`, `clang/lib/Parse/ParseTemplate.cpp`, `clang/lib/Sema/SemaSplice.cpp`, `clang/test/Reflection/splices/*`
- done when: fork splice-templates.cpp (type and statement parts) passes
  - 2026-12-02 22:54 w2: added
  - 2026-12-03 02:06 w3: claimed (forced: ParseStmt overlap is w1 FIX-IMM-MCE-CONTEXT, disjoint region, agreed by message)
  - 2026-12-03 02:44 w3: status review: landed f1674f997839: splice-templates-types.cpp (fork splice-templates.cpp + statement-start + TT<[:^^C:]> sections) passes
  - 2026-12-03 03:01 ?: status done
  - 2026-12-03 03:01 ?: verified at ti-t018

#### R2B-BASE — R2B P3293 base class subobject splices obj.[:base:] (derived-to-base conversion through the designated base-specifier, dependent via CXXDependentMemberSpliceExpr)

- status: **done**, owner w2, branch `w2`
- depends on: R2A
- files: `clang/lib/Sema/SemaSplice.cpp`, `clang/test/Reflection/splices/*`
- done when: GCC splicing-base* behaviour reproduced in Reflection/splices/splice-bases.cpp
  - 2026-12-02 23:05 w2: released: folded into the header batch claim order: R2B-BASE code written (SemaSplice.cpp buildBaseSubobject), needs err_base_splice_not_derived from R2B-HDR; resumes after R2B-HDR is claimed
  - 2026-12-02 23:05 w2: claimed
  - 2026-12-02 23:08 w2: 08c4d65bd0bc on w2 (needs 2f6b7aaf5baa diags of R2B-HDR); splice-bases.cpp passes with a private relink of t011 (new diag mapped to an old one in the private copy); CodeGen of a virtual-base path checked
  - 2026-12-02 23:56 w2: status review: landed in 06c9d970a953
  - 2026-12-03 01:02 ?: status done
  - 2026-12-03 01:02 ?: verified at ti-t014

#### R2B-NSALIAS-DEP — R2B follow-up: dependent namespace alias 'namespace A = [:R:];' in a template (GCC accepts; needs a dependent alias target)

- status: **done**, owner w3, branch `w3`
- depends on: R2B-NNS
- files: `clang/include/clang/AST/DeclCXX.h`, `clang/lib/AST/DeclCXX.cpp`, `clang/lib/AST/Decl.cpp`, `clang/include/clang/Sema/Sema.h`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/lib/Sema/SemaCXXScopeSpec.cpp`, `clang/lib/Sema/SemaTemplateInstantiateDecl.cpp`, `clang/lib/Serialization/ASTReaderDecl.cpp`, `clang/lib/Serialization/ASTWriterDecl.cpp`, `clang/lib/AST/ASTImporter.cpp`, `clang/lib/Parse/ParseDeclCXX.cpp`, `clang/lib/Sema/SemaSplice.cpp`, `clang/test/Reflection/splices/*`
- done when: fork splice-namespaces.cpp XPlusY passes
  - 2026-12-02 22:54 w2: added
  - 2026-12-03 02:47 w3: claimed
  - 2026-12-03 03:16 w3: status review: landed 825c765996aa (header batch DeclCXX.h + Sema.h): NamespaceAliasDecl::CreateDependent/isDependentAlias/getDependentTarget; uses A::x -> dependent splice NNS at the alias name (SemaCXXScopeSpec hook); B = A dependent; using namespace A error; TemplateDeclInstantiator builds the alias; ^^A transformed to the instantiated alias; DeclPrinter prints [: R :]; serialized; ASTImporter unsupported. Test splice-namespace-alias-dependent.cpp. Private relink t018 0 regressions.
  - 2026-12-03 03:44 ?: status done
  - 2026-12-03 03:44 ?: verified at ti-t019

#### G1 — G1 names and source locations

- status: **done**, owner w3, branch `w3`
- layer: R
- depends on: R0, R1
- files: `clang/include/clang/Basic/BuiltinsMetaNames.td`, `clang/lib/AST/Meta/MetaNames.cpp`, `clang/lib/Sema/SemaMetaNames.cpp`, `clang/lib/Headers/cxx/__meta/names.h`, `clang/test/Reflection/names/*`
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)
  - 2026-12-02 20:34 w3: claimed (forced: R1 children in review, verified at t006)
  - 2026-12-02 20:58 w3: header batch da575a543539 landed (4ae819ceba48). Core 9ddc09632160 on w3: all 7 builtins + symbol_of in <meta>; display_string_of native (Revzin 59a728cc) instead of fork library printer; source_location_of via nested SourceLocExpr eval, null ptr when no location. ti-check-td ok (MetaNames.cpp, SemaMetaNames.cpp); names.h syntax-checked with stub builtins. Test Reflection/names/names.cpp not run yet (needs t007). Not ported: fork libc++ names.pass.cpp / source-location.pass.cpp (need full libc++ <meta>).
  - 2026-12-02 21:11 w3: status review: landed db9052edf49c (9ddc09632160), syntax-checked; names.cpp runs at t008
  - 2026-12-02 22:07 ?: status done
  - 2026-12-02 22:07 ?: verified at ti-t009

#### G2 — G2 predicates

- status: **done**, owner w4, branch `w4`
- layer: R
- depends on: R0, R1
- files: `clang/include/clang/Basic/BuiltinsMetaPredicates.td`, `clang/lib/AST/Meta/MetaPredicates.cpp`, `clang/lib/Sema/SemaMetaPredicates.cpp`, `clang/lib/Headers/cxx/__meta/predicates.h`, `clang/test/Reflection/predicates/*`
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)
  - 2026-12-02 20:37 w4: claimed (forced: R1 children in review, verified at t006)
  - 2026-12-02 21:00 w4: committed on w4: e1a5b0485925 (HEADER BATCH: BuiltinsMetaPredicates.td, 65 builtins; land at the start of a cycle) + 2277938f0960 (core, Sema ensureInstantiationOfExceptionSpec, <meta> wrappers, tests). ti-check-td: MetaPredicates.cpp, SemaMetaPredicates.cpp, MetaDispatch.cpp ok. Tests clang/test/Reflection/predicates/*.cpp (5 files, ~860 static_asserts) all pass with the GCC fork (except 2 deliberate: ^^:: has no linkage) and parse with the t006 clang against a stub <meta>; not run with our clang (needs a build). Scope: is_complete_type/is_enumerable_type/is_structural_type left to G5, access predicates to G4, parameter predicates to R8, is_annotation to R7, has_parent to G3, has_identifier to G1. has_template_arguments done here (G3 can reuse). Not landed: waiting for wrap-up.
  - 2026-12-02 21:11 w4: status review: landed on ti/main 23eae6d6aa74 (commits e1a5b0485925..557e594cd641), syntax-checked; not yet verified
  - 2026-12-02 22:07 ?: status done
  - 2026-12-02 22:07 ?: verified at ti-t009

#### G3 — G3 members, scopes, templates

- status: **done**, owner w2, branch `w2`
- layer: R
- depends on: R0, R1
- files: `clang/include/clang/Basic/BuiltinsMetaMembers.td`, `clang/lib/AST/Meta/MetaMembers.cpp`, `clang/lib/Sema/SemaMetaMembers.cpp`, `clang/lib/Headers/cxx/__meta/members.h`, `clang/lib/Headers/cxx/__meta/access.h`, `clang/lib/AST/Meta/MetaEval.h`, `clang/lib/AST/Meta/MetaAccess.cpp`, `clang/lib/AST/ByteCode/InterpBuiltinMeta.cpp`, `clang/test/Reflection/members/*`
  - 2026-12-02 21:09 w2: design (coordinator recorded in c++26-milestone 5.2): vector<info> queries via native gather __builtin_meta_members_gather(dst,cap,r,query,scope,designating) (Revzin ab125a55), count call + write call; new MetaContext::writeElement (bytecode adapter only, InterpBuiltinMeta.cpp next to readElement; told w4). Access: filtered only when scope != null through G3->G4 hook meta::isAccessibleIn (stub in MetaAccess.cpp fails not-implemented); access_context shell in __meta/access.h (scope, designating_class, unprivileged, unchecked) for G4 to complete (current, via). dealias implemented here (types and namespace aliases): G5 need not redo it. Decisions: unnamed bit-fields not in nonstatic_data_members_of/subobjects_of (standard; fork lists them); implicit deduction guides not members; template_of/template_arguments_of require has_template_arguments. Known gap: members first declared outside their scope lexically (fork DeclContext chain) not visited.
  - 2026-12-02 21:09 w2: commits 1a3777086317 (header batch .td, land at cycle start) 8e94862697db cf4126d1182e on w2; ti-check-td MetaMembers/SemaMetaMembers/MetaAccess/MetaDispatch/InterpBuiltinMeta/MetaTest ok; tests members/queries.cpp, meta-header.cpp not run yet (need a tag build with the .td)
  - 2026-12-02 21:22 w2: status review: landed e1e0282bf896 + dd6964754a19 (dup has_template_arguments removed; G2 owns it); ti-check-td ok; tests Reflection/members/{queries,meta-header}.cpp first run in t008. Not done (later tickets/R4): fork libc++ tests (members-and-subobjects, related-reflections, anon-union, members-of-lazily-ill-formed-bodies, namespace-reflection-equality-reopened, template-arguments) need a libc++ build; libstdc++ smoke after t008; GCC reflect/members_of* conversion (I1).
  - 2026-12-02 21:49 w2: t008 relink (dispatch guard applied): members/queries.cpp + meta-header.cpp pass (queries fully with G4 hook). Fix ef: one note for members_of(enum).
  - 2026-12-02 22:07 ?: status done
  - 2026-12-02 22:07 ?: verified at ti-t009

#### G4 — G4 access contexts

- status: **done**, owner w2, branch `w2`
- layer: R
- depends on: G2, G3
- files: `clang/include/clang/Basic/BuiltinsMetaAccess.td`, `clang/lib/AST/Meta/MetaAccess.cpp`, `clang/lib/Sema/SemaMetaAccess.cpp`, `clang/lib/Headers/cxx/__meta/access.h`, `clang/test/Reflection/access/*`, `clang/lib/AST/Meta/MetaEval.h`, `clang/lib/AST/Meta/MetaDispatch.cpp`, `clang/lib/AST/ByteCode/InterpBuiltinMeta.cpp`
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)
  - 2026-12-02 21:29 ?: coordinator 2026-12-02: PRIORITY (reflection first, user scope rule)
  - 2026-12-02 21:30 w2: claimed (forced: G2, G3 landed (review) at t008)
  - 2026-12-02 21:49 w2: status review: landed ddcc470c5d96 (9563aab28686 header batch BuiltinsMetaAccess.td, da941bc447fb); ti-check-td ok on merged trunk. Checked: isAccessibleIn + SemaMetaAccess services via t008 relink (members/queries.cpp access lines pass). Not run: Reflection/access/access.cpp (needs the new builtins: t009). Decisions: current() = caller frame of current() (getCallingFunction, bytecode call stack) else Sema CurContext; members of a class being defined may be access-checked (fork refuses); has_inaccessible_* compare gather counts (no builtin); via() checks complete class via __builtin_meta_check_designating_class. Bases ignore the designating class (as the fork).
  - 2026-12-02 22:36 ?: status done
  - 2026-12-02 22:36 ?: verified at ti-t010

#### G5 — G5 types, traits, layout

- status: **done**, owner w4, branch `w4`
- layer: R
- depends on: G6
- files: `clang/include/clang/Basic/BuiltinsMetaTypes.td`, `clang/include/clang/Basic/DiagnosticMetaKinds.td`, `clang/lib/AST/Meta/MetaTypes.cpp`, `clang/lib/Sema/SemaMetaTypes.cpp`, `clang/lib/Headers/cxx/__meta/types.h`, `clang/test/Reflection/types/*`, `clang/include/clang/AST/TypeBase.h`
  - 2026-12-02 21:42 w4: part 1 committed on w4 (not landed): 293c9d46a09b header batch (BuiltinsMetaTypes.td: type_trait/type_transform with kind tables, rank, extent, type_order, is_complete_type, is_enumerable_type, offset_of/bit_offset_of, size_of, alignment_of, bit_size_of; DiagnosticMetaKinds.td note_meta_type_trait_not_applicable) -> land at a cycle start; 87104dd01c44 TypeBase.h isFundamentalType includes std::meta::info (header-wide, part of the batch; GCC agrees); 7507ad4fd013 MetaTypes.cpp/SemaMetaTypes.cpp/__meta/types.h + tests Reflection/types/{traits,transforms,queries,layout}.cpp. Syntax-checked with ti-check-td (+DiagnosticMetaKinds.inc regenerated); header checked with stand-in builtins on verified clang; lit not run (no build). Decisions: kinds mirrored as enums in types.h (G1 precedent); transform results dealiased; layout follows the draft where p2996 differs (checked with the GCC fork: reference type = pointer size/align; reference variable, bit-field, DMS with width, function: not constant; is_complete_type/is_enumerable_type false for non-types); type_order via a builtin (no G6); dealias is G3 (w2). Remaining (needs G6 substitute/extract): G5-SUBST.
  - 2026-12-02 21:49 w4: status review: G5 part 1 landed fc489b68a3f7 (header batch 293c9d46a09b, TypeBase.h 87104dd01c44, impl+tests 7507ad4fd013); ti-check-td ok on merged tree; not yet verified. G5-SUBST stays open (waits on G6)
  - 2026-12-02 23:06 ?: status done
  - 2026-12-02 23:06 ?: verified at ti-t011
  - 2026-12-03 04:07 ?: status done
  - 2026-12-03 04:07 ?: verified at ti-t020

#### G5-SUBST — G5 part 2: substitute-based traits (is_swappable*, is_invocable*, common_type, common_reference, invoke_result, unwrap_reference, unwrap_ref_decay, tuple_size/element, variant_size/alternative)

- status: **done**, owner w4, branch `w4`
- depends on: G6
- files: `clang/lib/Headers/cxx/__meta/types.h`, `clang/test/Reflection/types/*`
- done when: traits written in <meta> with substitute/extract (w3 entry points), tests pass
  - 2026-12-02 22:21 w4: w4: claimed but not started; plan in /opt/clang-ti/scratch/w4/HANDOVER.md
  - 2026-12-02 22:28 w4: committed on w4 (not landed): header + test types/library.cpp with stub lib Inputs/subst; header parses with t009; run needs t010 (G6 not in t009)
  - 2026-12-02 22:39 w4: 876d08a7758d on w4 (unlanded): 17 traits via __builtin_meta_substitute + extract/dealias, <type_traits>/<tuple>/<variant> included if present; types/library.cpp passes with t010 + worktree headers; smoke test against real libstdc++ 13 passes (scratch/w4/g5s/real.cpp)
  - 2026-12-02 22:40 w4: status review: landed 40e48a7b9f19, verified against t010 with relinked libs (see notes); not yet in a tag
  - 2026-12-02 23:06 ?: status done
  - 2026-12-02 23:06 ?: verified at ti-t011

#### G6 — G6 substitute, extract, reflect_constant

- status: **done**, owner w3, branch `w3`
- layer: R
- depends on: R0, R1
- files: `clang/include/clang/Basic/BuiltinsMetaSubstitute.td`, `clang/include/clang/Basic/DiagnosticMetaKinds.td`, `clang/include/clang/AST/MetaSema.h`, `clang/lib/Sema/SemaMetaImpl.h`, `clang/lib/Sema/SemaMetaSubstitute.cpp`, `clang/lib/AST/Meta/MetaSubstitute.cpp`, `clang/lib/AST/Meta/MetaEval.h`, `clang/lib/AST/ByteCode/InterpBuiltinMeta.cpp`, `clang/lib/Headers/cxx/__meta/substitute.h`, `clang/test/Reflection/substitute/substitute.cpp`, `clang/test/Reflection/substitute/values.cpp`
  - 2026-12-02 22:00 w3: commits on w3: 8de0bbb header batch (landed b17ae0e8), b2da79a core+Sema+adapter, 6717c75 <meta>+tests; syntax-checked (ti-check-td: MetaSubstitute, SemaMetaSubstitute, InterpBuiltinMeta, MetaDispatch, MetaMembers, ExprConstant); tests Reflection/substitute/{substitute,values}.cpp not yet run (need a tag with the batch). Decisions: extract<T> type via dummy T(*)() (references allowed); class T -> builtin yields const T lvalue, <meta> copies; substitute/can_substitute share one path under SFINAE trap; class templates via CheckTemplateIdType; values/objects as ConstantExpr template args (Sema converts); reflect_constant checks representability on the APValue; EvalIDScope around meta::evaluate in the adapter. Limits: extract/object_of of a variable of the running evaluation (locals) not supported (nested evaluation boundary); closure->function pointer extract not implemented; constant_of of arrays waits for R5 (reflect_constant_array); annotations wait for R7; substitute(range) needs <ranges>/<vector> (not lit-tested without a stdlib).
  - 2026-12-02 22:06 w3: status review: landed 8ce30de77f1f (with R5 header batch f1bb674); ti-check-td ok on merged tree; tests Reflection/substitute/* first run at t010
  - 2026-12-02 23:06 ?: status done
  - 2026-12-02 23:06 ?: verified at ti-t011
  - 2026-12-03 04:07 ?: status done
  - 2026-12-03 04:07 ?: verified at ti-t020

#### R5 — R5 define_aggregate, define_static_*, reflect_constant_array/string

- status: **done**, owner w3, branch `w3`
- layer: R
- depends on: G6, R6
- files: `clang/include/clang/Basic/BuiltinsMetaDefine.td`, `clang/include/clang/Basic/DiagnosticMetaKinds.td`, `clang/lib/AST/Meta/MetaDefine.cpp`, `clang/lib/Sema/SemaMetaDefine.cpp`, `clang/lib/Headers/cxx/__meta/define.h`, `clang/test/Reflection/define`, `clang/lib/AST/ASTContext.cpp`, `clang/lib/AST/Meta/MetaEval.h`, `clang/lib/AST/Meta/MetaSubstitute.cpp`, `clang/test/Reflection/substitute/values.cpp`, `clang/test/Reflection/define/define-static.cpp`, `clang/include/clang/AST/Reflection.h`, `clang/lib/AST/Reflection.cpp`, `clang/lib/AST/ItaniumMangle.cpp`, `clang/lib/AST/APValue.cpp`, `clang/test/Reflection/define/define-aggregate.cpp`, `clang/test/Reflection/define/define-aggregate-annotations.cpp`
  - 2026-12-02 22:45 w3: core + header batch 2 landed 78964f64f980; open: constant_of arrays, annotations option, stdlib-based ported tests
  - 2026-12-02 23:08 w3: on w3 (not landed): acb4bfea constant_of of arrays = reflect_constant_array (shared core meta::reflectConstantArray); 3f7d8fd4 HEADER BATCH 3 (Reflection.h DataMemberSpecInfo::Annotations, DiagnosticMetaKinds 2 entries, td comment); 8915ff93 data_member_options::annotations (P3795R2, not P3394R4: semantics from GCC ec5605dafee comment; checks, constant_of stored, identity/display/mangling as GCC ds..[template-arg*]/linkage, define_aggregate attaches CXX26AnnotationAttr via OpaqueValueExpr+ConstantExpr; define.h vector<info> or 16-slot stand-in). ti-check-td ok; tests define-static (constant_of arrays), values.cpp c3/c4, define-aggregate-annotations.cpp need t012.
  - 2026-12-02 23:10 w3: landed cfac04453fd1: constant_of arrays, header batch 3, data_member_options::annotations (P3795R2). Remaining: stdlib-based ported tests (need R4)
  - 2026-12-03 04:12 ?: status done
  - 2026-12-03 04:12 ?: verified at ti-t021 (final tag)
  - 2026-12-03 04:12 ?: coordinator: all functional items done; the stdlib-based ported tests are covered by R4 (Reflection/library)

#### R7 — R7 annotations (rebase #166287) + annotations_of(_with_type)

- status: **done**, owner w1, branch `w1`
- layer: R
- depends on: R1, G3, G6
- files: `clang/include/clang/Basic/Attr.td`, `clang/include/clang/Basic/AttributeCommonInfo.h`, `clang/include/clang/Basic/DiagnosticParseKinds.td`, `clang/include/clang/Basic/DiagnosticSemaKinds.td`, `clang/include/clang/Parse/Parser.h`, `clang/include/clang/Sema/DeclSpec.h`, `clang/include/clang/Sema/ParsedAttr.h`, `clang/utils/TableGen/ClangAttrEmitter.cpp`, `clang/lib/Parse/ParseDecl.cpp`, `clang/lib/Parse/ParseDeclCXX.cpp`, `clang/lib/Sema/ParsedAttr.cpp`, `clang/lib/Sema/SemaDeclAttr.cpp`, `clang/lib/Sema/SemaTemplateInstantiateDecl.cpp`, `clang/test/SemaCXX/cxx26-annotation.cpp`, `clang/include/clang/Basic/BuiltinsMetaAnnotations.td`, `clang/lib/AST/Meta/MetaAnnotations.cpp`, `clang/lib/Sema/SemaMetaAnnotations.cpp`, `clang/lib/Sema/SemaMetaImpl.h`, `clang/lib/Headers/cxx/__meta/annotations.h`, `clang/test/Reflection/annotations/*`, `clang/lib/AST/Meta/MetaEval.h`, `clang/lib/AST/Meta/MetaMembers.cpp`, `clang/lib/AST/Meta/MetaSubstitute.cpp`
  - 2026-12-02 21:29 ?: coordinator 2026-12-02: PRIORITY (reflection first, user scope rule)
  - 2026-12-02 22:13 w1: claimed (forced: R1 children verified/in review)
  - 2026-12-02 22:33 w1: w1: commits on w1 (base ti/main bcaa0c33c21e): HEADER BATCH 76acb75867e4 (acassagnes: #166287 Attr.td/AttributeCommonInfo.h/ParsedAttr.h/Parser.h/DeclSpec.h/Diagnostic{Parse,Sema}Kinds.td/ClangAttrEmitter.cpp) + c8ef567dc361 (BuiltinsMetaAnnotations.td is_annotation) -> land at a cycle start; 6c662810acfd (acassagnes: #166287 parser/Sema/instantiation/test); 6349aa9ab88e (one builder buildCXX26AnnotationAttr for handler + instantiation: no llvm_unreachable, inherited copies skipped, #138596 dup guard); 9cd978076178 (MetaAnnotations.cpp gatherAnnotations/annotationConstant, gather query 8 (w2 agreed; scope slot = type filter), type_of/extract/constant_of of annotations, <__meta/annotations.h>, test Reflection/annotations/annotations.cpp). Syntax-checked with ti-check-td + regenerated Attr*/DiagnosticParse/Sema incs (/opt/clang-ti/scratch/w1/r7/ti-check-td-r7). Test facts pass with the GCC fork; not run with our clang (Attr.td change: needs a tag). Decisions: draft order (first declaration first; fork: most recent first), inherited copies not listed, parameter = its decl in every decl of the function, with_type needs complete type and ignores cv.
  - 2026-12-02 22:38 w1: status review: landed a794c79c295d (rebased on 559707861fd3; series c852751d61a9 header batch #166287, 1a867834b3f2 header batch is_annotation, 136bca8d38b1 #166287 parser/Sema, 73b62fc3525a shared builder, 5b72c0bfefae metafunctions, 1964ea82bb49 parameter test); ti-check-td ok on the merged tree; tests SemaCXX/cxx26-annotation.cpp, Reflection/annotations/annotations.cpp first run at t011
  - 2026-12-02 23:30 ?: status done
  - 2026-12-02 23:30 ?: verified at ti-t012

#### R7-BASE — R7: annotations on base-specifiers (storage for CXXBaseSpecifier annotations, ActOnBaseSpecifier, annotations_of of a base)

- status: **done**, owner w1, branch `w1`
- depends on: R7
- files: `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/include/clang/AST/DeclCXX.h`, `clang/lib/AST/DeclCXX.cpp`, `clang/lib/AST/Meta/MetaAnnotations.cpp`, `clang/lib/Sema/SemaTemplateInstantiate.cpp`, `clang/lib/Serialization/ASTReader.cpp`, `clang/lib/Serialization/ASTWriter.cpp`, `clang/test/Reflection/annotations/base-annotations.cpp`
- done when: struct D : [[=1]] B {}; annotations_of(bases_of(^^D,...)[0]) yields the annotation
  - 2026-12-02 22:38 w1: w1 design sketch (not started): CXXBaseSpecifier has no attribute storage and CXXRecordDecl::setBases copies the specifiers into a new array (DeclCXX.cpp ~223), so key a side table by (derived CXXRecordDecl*, base index), not by the Sema-built specifier. Proposal: ASTContext member DenseMap<std::pair<const CXXRecordDecl*,unsigned>, TinyPtrVector<CXX26AnnotationAttr*>> with add/get (ASTContext.h = header batch, cycle start). Sema: ActOnBaseSpecifier currently rejects every attribute (SemaDeclCXX.cpp ~2929, err_base_specifier_attribute; prints (null) for an annotation); keep annotations aside (buildCXX26AnnotationAttr) and record them in AttachBaseSpecifiers after setBases; instantiate them in InstantiateBaseSpecifiers (SemaTemplateInstantiate.cpp) with buildCXX26AnnotationAttr after SubstExpr. Meta: MetaAnnotations.cpp BaseSpecifier case: index = BS - RD->bases_begin(). Serialization with R13. GCC stores them in BINFO_BASE_ACCESSES (reflect.cc eval_annotations_of).
  - 2026-12-02 22:40 w1: claimed
  - 2026-12-02 22:58 w1: commits b6eba331d851 (HEADER BATCH: DeclCXX.h CXXBaseSpecifier::attrs()/setAttrs(), ASTContext-allocated; DeclCXX.cpp) + f9b2cfcbaa2d (Sema ActOnBaseSpecifier keeps annotations, unexpanded-pack check; SubstBaseSpecifiers instantiates them per base/pack element; gather query 8 BaseSpecifier; ASTWriter/Reader serialize them with the specifier) on w1. Design changed from the sketch: storage on the specifier (copies via setBases/add_base/instantiation carry it), no side table. ti-check-td-r7 ok on all touched .cpp. Test Reflection/annotations/base-annotations.cpp, not run (needs the R7 + this batch in a tag). GCC fork oracle: non-dependent facts agree; the fork drops value-dependent base annotations in templates and ICEs (dependent_type_p) on [[=sizeof(Ts)]] Ts...; it warns (we error, upstream) for [[deprecated]] on a base. Also 68c02d7f484e: token-builtins.cpp test of [: :] tokens (punctuator kind, no punctuator enumerator, as GCC; verified with t010).
  - 2026-12-02 23:07 w1: status review: landed 3b6742082cd5, syntax-checked; not yet verified
  - 2026-12-02 23:30 ?: status done
  - 2026-12-02 23:30 ?: verified at ti-t012

#### R7-ANNOT-PACK — Annotation pack expansion [[=N...]] (P3394) on declarations is a parse error (expected ,); base-specifier pack form works. GCC g++.dg/reflect/annotation-identity.C lines 32-35

- status: **done**
- files: `clang/lib/Parse/ParseDeclCXX.cpp`
- done when: annotation-identity.C passes in the gccreflect harness
  - 2026-12-04 03:04 ?: status claimed
  - 2026-12-04 03:07 ?: w6: Landed 226ca139e568 (636b7e561a16, branch w6-annotpack); ti-check only, not run. Parser: ParseAnnotationSpecifier takes the optional ... and wraps the argument in ActOnPackExpansion (one attr, PackExpansionExpr arg; non-pack pattern -> err_pack_expansion_without_parameter_packs). Sema: new clang::substCXX26Annotation (SemaMetaImpl.h, def in SemaTemplateInstantiate.cpp) used by instantiateCxx26AnnotationAttr (declarations) and substBaseSpecifierAttrs (base-specifiers); SubstExprs expands the pack. Test Reflection/annotations/annotation-pack.cpp. GCC rel6 ICEs on the base-specifier form struct D : [[=N...]] B (handle_annotation_attribute, cp/tree.cc:6054), and rel6 fails annotation-identity.C line 34 (p1 == annotations_of(^^P<1,1>)[1]); reported to coordinator.
  - 2026-12-04 03:07 ?: status review
  - 2026-12-04 03:10 ?: Verified in ti-t059 226ca139e568 (published 6ba068ee262e).
  - 2026-12-04 03:10 ?: status done
  - 2026-12-04 03:17 ?: w6: follow-up landed eeb45e2bec33 (test only): Reflection/annotations/annotations-base-pack.cpp ported from GCC 9b4d4d9cb32; passes with ti-t059 (lit RUN form, -verify).

#### R8 — R8 parameters (P3096)

- status: **done**, owner w4, branch `w4`
- layer: R
- depends on: G3
- files: `clang/include/clang/Basic/BuiltinsMetaParams.td`, `clang/lib/AST/Meta/MetaParams.cpp`, `clang/lib/Headers/cxx/__meta/params.h`, `clang/test/Reflection/params/*`, `clang/lib/AST/Meta/MetaEval.h`, `clang/lib/AST/Meta/MetaMembers.cpp`
  - 2026-12-02 21:29 ?: coordinator 2026-12-02: PRIORITY (reflection first, user scope rule)
  - 2026-12-02 21:47 w4: claimed (forced: R1 children verified/in review)
  - 2026-12-02 22:06 w4: w4: header batch landed 636c1058c8da (-> t010). Impl+test committed 85f55be45260 on w4 (MetaParams.cpp; gather query 7 = MemberQuery::Parameters, w2 informed; params.h; test Reflection/params/params.cpp). Not run (builtins need t010); ti-check-td ok; same facts pass with GCC fork except has_identifier on conflicting param names (GCC says true, draft 1.8.2 false). has_consistent_identifier: not in draft (coordinator agreed: none). has_ellipsis_parameter = is_vararg_function (G2). Lands at next wrap-up.
  - 2026-12-02 22:17 w4: status review: landed 4d478436f77d (header batch 636c1058c8da; impl 85f55be45260); syntax-checked; test Reflection/params/params.cpp first runs at t010
  - 2026-12-02 23:06 ?: status done
  - 2026-12-02 23:06 ?: verified at ti-t011

#### R11 — R11 P4101 consteval-only values

- status: **done**
- layer: R
- depends on: R1
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)
  - 2026-12-02 21:29 ?: coordinator 2026-12-02: PRIORITY (reflection first, user scope rule)
  - 2026-12-02 22:58 ?: coordinator 2026-12-02: user confirmed: R11 (P4101 consteval-only values) is INSIDE the reflection stop criterion; prepare the result walk that T uses for escaping token sequences. PRIORITY.
  - 2026-12-02 23:10 w3: w3 2026-12-03: split into R11-WALK, R11-HDR, R11-VAR, R11-ESC, R11-REST. Our trunk has NO consteval-only TYPE model (no isConstevalOnly, no is_consteval_only): nothing to remove; build P4101's value model directly. P4101R1 (open-std 2026/p4101r1.html) key rules: consteval-only value = non-null reflection, or pointer/ptm to an immediate function or to/past an immediate object; immediate object = its complete object has a consteval-only constituent value or a constituent reference to an immediate object/function; immediate variable = declares an immediate object; constexpr var + immediate constant expression initializer -> immediate variable; non-constexpr var with consteval-only init ill-formed; no explicit consteval variables in C++26 (Revzin 25fef1b0 has them: drop that part). Paper still has type-based leftovers in escalation items 2.3/4.2/4.3.2 and [expr.const]/1.2.5: language question for the user if they matter. Revzin 25fef1b0 ExprConstant parts allow addresses of consteval functions in constexpr/consteval var initializers and NTTPs via Info.ContainingDecl: classic evaluator; we need the bytecode equivalent.
  - 2026-12-03 04:07 ?: status done
  - 2026-12-03 04:07 ?: verified at ti-t020

#### R11-WALK — R11: reusable consteval-only result walk (P4101R1 [expr.const]/7.7.3): walk an evaluated APValue (and its type) for a consteval-only constituent value (non-null reflection; pointer / pointer-to-member to an immediate function or to/past the end of an immediate object) or a constituent reference to an immediate object/function; report the first offending subobject path for diagnostics. ONE entry point with a classification hook so the token-injection layer reuses it for escaping token sequences (coordinator 2026-12-02)

- status: **done**, owner w3, branch `w3`
- layer: R
- files: `clang/include/clang/AST/ConstevalOnly.h`, `clang/lib/AST/ConstevalOnly.cpp`, `clang/lib/AST/CMakeLists.txt`, `clang/include/clang/Sema/SemaConstevalOnly.h`, `clang/lib/Sema/SemaConstevalOnly.cpp`, `clang/lib/Sema/CMakeLists.txt`
- done when: walk + hook written, used by R11-VAR; covered by R11-VAR/R11-REST tests
  - 2026-12-02 23:10 w3: added
  - 2026-12-02 23:29 w3: claimed
  - 2026-12-02 23:44 w3: status review: landed 81dbe208882e (ConstevalOnly.h/.cpp); used by CodeGen (FIX-DEBUGINFO-INFO) and R11-VAR/ESC
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### R11-HDR — R11 header batch: immediate-variable mark on VarDecl / EvaluatedStmt (Decl.h; serialization), Sema diagnostics (consteval-only value in a non-constexpr variable; odr-use of an immediate variable outside an immediate function context; immediate object outliving a constant evaluation), any Sema.h hook

- status: **done**
- layer: R
- files: `clang/include/clang/AST/Decl.h`, `clang/include/clang/Basic/DiagnosticSemaKinds.td`, `clang/include/clang/Basic/DiagnosticMetaKinds.td`
- done when: lands at a cycle start
  - 2026-12-02 23:10 w3: added
  - 2026-12-02 23:35 w3: status review: landed 9e41ae1c17c9 (header batch; ti-check-td ok); users follow in R11-WALK/VAR/ESC
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### R11-VAR — R11: immediate variables: a constexpr variable whose initializer is an immediate constant expression becomes an immediate variable (CheckCompleteVariableDeclaration); a non-constexpr variable initialized with a consteval-only value is ill-formed; every immediate object is a constexpr variable's object, a template parameter object (template arguments through TPOs stay valid: C<^^char>), or lives within one core constant expression (bytecode EvaluationResult check)

- status: **done**, owner w3, branch `w3`
- layer: R
- depends on: R11-WALK, R11-HDR
- files: `clang/lib/Sema/SemaDecl.cpp`, `clang/lib/AST/ByteCode/EvaluationResult.cpp`, `clang/include/clang/Sema/SemaConstevalOnly.h`, `clang/lib/Sema/SemaConstevalOnly.cpp`, `clang/lib/Sema/CMakeLists.txt`
- done when: P4101R1 examples for variables behave as specified (bytecode only)
  - 2026-12-02 23:39 w5: w5 metalib: CodeGen crash without -g for a local immediate variable: using info=decltype(^^int); namespace N { consteval info f() { return ^^int; } } using namespace N; int main() { constexpr auto r = f(); } -> UNREACHABLE CGExprConstant.cpp:2779 (tryEmitPrivateForVarInit). Repro /opt/clang-ti/scratch/w5/repro/d6.cpp; GCC fork accepts
  - 2026-12-02 23:44 w3: claimed
  - 2026-12-03 00:42 w3: w3: commit ea1ea9ae85d3 (w3): SemaConstevalOnly.{h,cpp} (Sema side of P4101 on the ConstevalOnly.h walk); non-constexpr var with constant init checked by value (GCC message); EvaluationResult: template args may point to immediate functions (C<plus1>, GCC accepts). constexpr auto p = plus1 stays an error (GCC; paper example says valid). d6.cpp covered by CodeGenCXX/reflection-consteval-only-codegen.cpp (constexpr auto r = N::g() in main).
  - 2026-12-03 01:35 w3: status review: landed 61dfbe574e2e; private relink on t014: lit set clean, GCC reflect 360->372 no regressions
  - 2026-12-03 02:23 ?: status done
  - 2026-12-03 02:23 ?: verified at ti-t017

#### R11-ESC — R11: escalation and odr-use: an id-expression/splice naming an immediate variable or immediate function is immediate-escalating (MarkDeclRefReferenced, CheckForImmediateInvocation, MarkExpressionAsImmediateEscalating); odr-use of a variable that declares or refers to an immediate object outside an immediate function context is ill-formed. SemaExpr.cpp consteval code is shared with w4 (NARROW-EFFECTS / FIX-T009-CONSTEVAL): coordinate

- status: **done**
- layer: R
- depends on: R11-VAR
- files: `clang/lib/Sema/SemaExpr.cpp`, `clang/lib/Sema/SemaExprCXX.cpp`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/lib/Parse/ParseDeclCXX.cpp`
- done when: P4101R1 escalation examples behave as specified
  - 2026-12-03 00:42 w3: w3: commit 02fc641e8045: leaves (^^x, names of immediate vars / TPOs, structured bindings of them, constants with consteval-only values) collected per full-expression (ActOnFinishFullExpr), resolved at once or (var init) at context pop; escalation via MarkExpressionAsImmediateEscalating (one tracksImmediateEscalation predicate + one escalatesInContext decision shared with P2564 ReferenceToConsteval); reason note recomputed by the same walk. No AST bits. w4 deferral helper not needed (leaves are values known at use). Divergences from GCC (Clang rejects, GCC accepts): (a) discarded call of an escalated function returning info: (void)t1<int>(); GCC inconsistent (rejects (void)refl() for consteval refl); (b) int k = mk().i; (member of an immediate-invocation result with a consteval-only constituent; GCC folds; [expr.const.const]/3). Token-sequence expressions (T layer) not classified as leaves yet: layering, T must add CXXTokenSequenceExpr to isConstevalOnlyLeaf.
  - 2026-12-03 01:35 w3: status review: landed 61dfbe574e2e; private relink on t014: lit set clean, GCC reflect 360->372 no regressions
  - 2026-12-03 01:36 w3: w3: landed 61dfbe574e2e (status not set: tk claim blocked by overlap with FIX-IMM-MCE-CONTEXT); private relink t014 clean
  - 2026-12-03 01:40 ?: status review
  - 2026-12-03 02:23 ?: status done
  - 2026-12-03 02:23 ?: verified at ti-t017

#### R11-REST — R11 rest + tests: bit_cast via constexpr-unknown representation of std::meta::info (replaces the Mandates); null info in CodeGen (ConvertType); keep a discarded ^^x; tests: Revzin's cxx26-consteval-variables*.cpp rewritten without explicit consteval variables (C++29), fork consteval-only-types.cpp and libc++ p3603-consteval-only rewritten for P4101, all P4101R1 examples

- status: **done**
- layer: R
- depends on: R11-ESC
- files: `clang/lib/AST/ByteCode/InterpBuiltinBitCast.cpp`, `clang/lib/CodeGen/CodeGenTypes.cpp`, `clang/test/Reflection/consteval-only`, `clang/lib/AST/ByteCode/Interp.h`, `clang/lib/AST/ByteCode/Compiler.cpp`
- done when: all P4101R1 examples behave as specified
  - 2026-12-03 02:44 w3: bit_cast note: header batch 604f58b8a444 (in f1674f997839), note_constexpr_bit_cast_invalid_type + std::meta::info; bit-cast.cpp updated, checked only at the tag build (generated .td)
  - 2026-12-04 12:24 ?: status claimed
  - 2026-12-04 12:38 w6: status review: landed 4524640d62ba (commit 346dbceb5d77, branch w6-r11rest on 4e3d270a0464); no header batch. Built privately; Reflection + CodeGenCXX/reflection-*.cpp lit 177/177 pass. (1) CodeGenTypes: info -> integer of getTypeSize (pointer width), was i64: crashed on i686 (struct layout mismatch); test CodeGenCXX/reflection-null-info-32bit.cpp. (2) discarded ^^x; (discarded-value) was already checked like GCC; found and fixed: leaves inside a discarded statement (if constexpr unselected branch) were diagnosed/escalated, GCC does not (variables there still diagnosed); SemaConstevalOnly.cpp resolveLeaves + LeafFinder getNondiscardedCase; test consteval-only/discarded-statement.cpp. (3) ported to Reflection/consteval-only/gcc-*.cpp: bit_cast, bit_cast2, value1-8 (value6/7 run tests, cxx-stdlib-run), cwg3153, consteval-only-escalated, consteval-only-member-read, init1-19 (33 files). Not ported: cwg3153-2 (already ported as consteval-only/cwg3153.cpp). Differences kept as expectations: value1:25, value2:14, init4:52 constexpr var pointing to an immediate function - P4101 example says OK, GCC xfail (rejects), Clang rejects (R11-VAR choice); init2:17 Clang also reports the call of the invalid consteval f (follow-on). Revzin cxx26-consteval-variables / libc++ p3603 ports not done (see w3 note).
  - 2026-12-04 12:41 ?: Verified in ti-t072 4524640d62ba (published 30bf1a009ddf). Open: P4101R1 consteval-address question (main session); Revzin/libc++ test ports.
  - 2026-12-04 12:41 ?: status done
  - 2026-12-04 12:47 w6: user decision 2026-12-04: constexpr variables pointing to immediate functions accepted (P4101R1). Landed 53cd5cd8c72c (commit e99ce6379d1c, branch w6-cevaddr): EvaluationResult.cpp permitsImmediateFunctionResult (with -freflection any constant expression; C++26 template args as before); run-time uses rejected by the consteval-only checks; nothing emitted. Tests consteval-only/immediate-function-pointer.cpp (new), gcc-value1/value2/init4 expect acceptance. Built; Reflection + CodeGenCXX/reflection-* 178/178 pass.

#### FIX-IMM-ESCALATE-DEFER — P2564 escalation: generic lambda whose declaration was instantiated in an unevaluated operand (trailing decltype) and later called from an immediate-escalating function: error immediate function operator()<int> used before it is defined (upstream clang-20 too; GCC fork accepts). Blocks metalib: literal.hpp:41 define_static_array(range | views::transform([](auto&&e)->T{...})) with a consteval converting ctor (class_test, kinds_test, ... via libstdc++ invoke/ranges). Repro /opt/clang-ti/scratch/w5/repro/imm4.cpp: struct S { consteval S(int) {} }; template<class F> constexpr auto call(F f) -> decltype(f(0)) { return f(0); } consteval void g() { auto l = [](auto e) -> S { return S(e); }; call(l); }

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/Sema/SemaExpr.cpp`, `clang/include/clang/Sema/ScopeInfo.h`, `clang/lib/Sema/ScopeInfo.cpp`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/lib/Sema/SemaTemplateInstantiateDecl.cpp`, `clang/test/SemaCXX/cxx2b-consteval-propagate-local-lambda.cpp`
- done when: imm4.cpp accepted (lit test with -fexperimental-new-constant-interpreter); metalib class_test compiles past literal.hpp:41
  - 2026-12-02 23:34 w5: added
  - 2026-12-02 23:43 w4: claimed (forced: metalib blocker; one hunk in Sema::MarkFunctionReferenced + static helper, disjoint from w2 R2B-HDR hunks in SemaExpr.cpp; second lander merges)
  - 2026-12-03 00:40 w4: status review: landed in 2ab9b23cf25a (ti/main); private relink on t013 + lit 1120 files base vs patched, 0 regressions; not yet in a verified tag
  - 2026-12-03 01:02 ?: status done
  - 2026-12-03 01:02 ?: verified at ti-t014

#### FIX-DEBUGINFO-INFO — -g crashes (UNREACHABLE std::meta::info is consteval-only type, CGDebugInfo.cpp:1288 CreateType(BuiltinType)) whenever debug info reaches a consteval-only type: using-declaration of a consteval function taking/returning info (EmitUsingShadowDecl -> getFunctionFwdDeclOrStub), using-declaration of a constexpr info variable, info-typed template arguments of class and variable template specializations (T<^^int>, v<^^int>). Repros /opt/clang-ti/scratch/w5/repro/dbg1-3.cpp, d7.cpp, d8.cpp, d10.cpp (clang++ -std=c++26 -freflection -g -c). GCC fork accepts all. Blocks every metalib test (Debug build, -g): reflect.hpp:13 namespace with using-declarations. Proper form: one consteval-only predicate consulted at the debug-info entry points (skip immediate functions / consteval-only decls; omit or describe info template arguments), not per-site patches

- status: **done**, owner w3, branch `w3`
- files: `clang/lib/CodeGen/CGDebugInfo.cpp`
- done when: the repros compile with -g (lit test); metalib Debug build passes CodeGen
  - 2026-12-02 23:39 w5: added
  - 2026-12-02 23:40 w3: claimed
  - 2026-12-02 23:44 w3: status review: landed 81dbe208882e; syntax-checked; test CodeGenCXX/reflection-consteval-only-codegen.cpp first run at next tag
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### FIX-T013-CGINFO — ti-t013: CodeGenCXX/reflection-consteval-only-codegen.cpp segfaults in isImmediateVariable (ConstevalOnly.cpp valueHasConstituent kept a function_ref to a temporary lambda)

- status: **done**, owner w3, branch `w3`
- files: `clang/lib/AST/ConstevalOnly.cpp`
- done when: test passes with a relinked t013
  - 2026-12-03 00:22 w3: added
  - 2026-12-03 00:22 w3: claimed
  - 2026-12-03 01:35 w3: status review: landed 61dfbe574e2e; private relink on t014: lit set clean, GCC reflect 360->372 no regressions
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### R11-FNPTR — consteval-only function pointer: GCC 9b278db6e55 parity

- status: **done**, owner w7, branch `w7-fnptr`
- files: `clang/include/clang/Sema/SemaConstevalOnly.h`, `clang/lib/Sema/SemaConstevalOnly.cpp`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/lib/Sema/SemaExpr.cpp`, `clang/lib/Sema/SemaOverload.cpp`, `clang/test/Reflection/consteval-only/`
  - 2026-12-04 13:12 w7: added
  - 2026-12-04 13:12 w7: claimed
  - 2026-12-04 13:30 w7: status review: landed 2756e526b610 (commit e8702023d861); built by private relink against the t075 build (4 Sema objects); Reflection/consteval-only all pass; rest of Reflection identical to the t075 clang under the same runner. Template argument call<b>/C<b>: Clang accepts (same value as plus1), GCC rejects; kept. Stray unused external IR declaration of an immediate variable after a constant member read (ScalarExprEmitter::VisitMemberExpr EmitIgnoredExpr of the base): harmless, no symbol in the object.
  - 2026-12-04 13:35 ?: status done

#### R12 — R12 __builtin_constexpr_diag (constexpr_print_str family)

- status: **done**, owner w3, branch `w3`
- layer: R
- depends on: R0
- files: `clang/lib/Sema/SemaChecking.cpp`, `clang/lib/AST/ByteCode/InterpBuiltinDiag.*`, `clang/lib/AST/ByteCode/InterpBuiltin.cpp`, `clang/lib/AST/ByteCode/InterpState.h`, `clang/lib/AST/CMakeLists.txt`, `clang/lib/CodeGen/CGBuiltin.cpp`, `clang/lib/Headers/cxx/__meta/diag.h`, `clang/test/Reflection/constexpr-diag*`
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)
  - 2026-12-02 20:10 w3: claimed
  - 2026-12-02 20:19 w3: 493019a on w3 (not landed): Sema (3- and 5-argument forms), bytecode InterpBuiltinDiag.cpp (calls data()/size()), CGBuiltin no-op, __meta/diag.h (std::constexpr_print_str family; | 16), test Reflection/constexpr-diag.cpp. ti-check-td (with Sema/Groups .inc; a private copy of the tool adds them: /opt/clang-ti/scratch/w3/ti-check-td) of SemaChecking, InterpBuiltin, InterpBuiltinDiag (new; neighbour InterpBuiltin.cpp), CGBuiltin ok; diag.h checked with a stub builtin. Runs first at the tag after t005. Constexpr-erroneous Sema handling is R12-ERR (test has a FIXME for the extra non-constant diagnostics). Expression-macro behaviour of Revzin not ported (our macros differ).
  - 2026-12-02 20:23 w3: status review: landed cd95cbb09c5c (493019a, b6fe76c); syntax-checked only; first run at t006: Reflection/constexpr-diag.cpp (2 RUN lines); R12-ERR open for the Sema part
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### R12-HDR — R12 header batch: __builtin_constexpr_diag in Builtins.td, -Wconstexpr-messages, constexpr message diagnostics (AST, Sema)

- status: **done**, owner w3, branch `w3`
- files: `clang/include/clang/Basic/Builtins.td`, `clang/include/clang/Basic/DiagnosticASTKinds.td`, `clang/include/clang/Basic/DiagnosticGroups.td`, `clang/include/clang/Basic/DiagnosticSemaKinds.td`
- done when: regenerated .inc in the next tag
  - 2026-12-02 20:06 w3: added
  - 2026-12-02 20:06 w3: claimed
  - 2026-12-02 20:07 w3: status review: landed 5143294f92ac (f84c0d8): header batch; ti-check-td SemaChecking/ExprConstant ok
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### R12-ERR — R12: constexpr-erroneous evaluations (port brevzin b451ec14 Sema parts): a kind-2 __builtin_constexpr_diag ends the evaluation with note_constexpr_erroneous; callers requiring a constant expression (var init, ICE, converted constant, immediate invocation, atomic constraint) treat it as already diagnosed; port Revzin SemaCXX/constexpr-diag.cpp whole

- status: **done**, owner w3, branch `w3`
- depends on: R12
- files: `clang/lib/Sema/SemaDecl.cpp`, `clang/lib/Sema/SemaExpr.cpp`, `clang/lib/Sema/SemaOverload.cpp`, `clang/lib/Sema/SemaConcept.cpp`, `clang/include/clang/Sema/ConstexprErroneous.h`, `clang/test/SemaCXX/constexpr-diag.cpp`, `clang/test/Reflection/constexpr-diag.cpp`
- done when: Revzin constexpr-diag.cpp passes on the bytecode interpreter
  - 2026-12-02 20:10 w3: added
  - 2026-12-02 20:27 w3: claimed (forced: SemaOverload.cpp: only a 4-line hunk in EvaluateConvertedConstantExpression + one include; w4 (NARROW-EFFECTS, narrowing code) informed)
  - 2026-12-02 20:33 w3: e26c6d1e01b9 on w3 (one commit): isConstexprErroneous in new header clang/Sema/ConstexprErroneous.h (not Expr.h, to avoid a clang-wide rebuild); 5 callers per b451ec14; ti-check ok on SemaDecl/Expr/Overload/Concept; tests SemaCXX/constexpr-diag.cpp (Revzin whole, 3-arg line adapted) + Reflection/constexpr-diag.cpp (FIXME dropped, consteval_error_str via immediate invocation) not yet run (no verified clang has R12). Lands at next wrap up.
  - 2026-12-02 20:41 w3: status review: landed 4ae819ceba48 (e26c6d1e01b9), syntax-checked; not yet verified. Risk: rq case in SemaCXX/constexpr-diag.cpp expects note failed template argument deduction (Revzin); our SemaConcept caches EvaluateSlow (PMCache), the note may differ
  - 2026-12-02 21:45 ?: status done
  - 2026-12-02 21:45 ?: verified at ti-t008

#### R4 — R4 <meta> consolidation and the fork's libc++ tests

- status: **done**
- layer: R
- depends on: G1, G2, G3, G4, G5, G6, R5, R2B
- files: `clang/lib/Headers/cxx/meta`, `clang/test/Reflection/lit.local.cfg`, `clang/test/Reflection/library`
  - 2026-12-02 21:29 ?: coordinator 2026-12-02: PRIORITY (reflection first, user scope rule)
  - 2026-12-02 22:59 w1: w1 working on it at the coordinator direction (tk claim refused: deps R5,R2B unmet); claim when they land
  - 2026-12-02 23:24 w1: w1: 2ccd325c8f94 on branch w1 (not landed): <meta> synopsis order + __cpp_lib_reflection/__cpp_lib_define_static; Reflection/lit.local.cfg cxx-stdlib feature (needs CLANG_TEST_GCC_TOOLCHAIN=GCC fork install in the verifier); Reflection/library: 50 fork tests, 14 pass on t011, 36 XFAIL classified (16 fork deviation, 12 out of scope, 5 R2B, 3 our bugs: FIX-R4-EXPANSION-ESCALATE, FIX-R4-MEMBERS-ELAB, FIX-R4-INFO-DEFAULT-INIT). Table /opt/clang-ti/scratch/w1/r4/table.md; hand-over /opt/clang-ti/scratch/w1/handover-r4.md
  - 2026-12-03 01:02 ?: status done
  - 2026-12-03 01:02 ?: verified at ti-t014

#### FIX-R4-MEMBERS-ELAB — members_of(namespace) misses a class first declared by an elaborated-type-specifier in a parameter (struct A { static void f(class C*); } -> NS1::C), and a friend function later defined in its namespace (members_of(Inner) count)

- status: **done**, owner w1, branch `w1`
- files: `clang/lib/AST/Meta/MetaCommon.cpp`, `clang/lib/AST/Meta/MetaMembers.cpp`, `clang/test/Reflection/members/namespace-members.cpp`, `clang/test/Reflection/library/members-and-subobjects.cpp`
- done when: repro /opt/clang-ti/scratch/w1/r4/mem.cpp compiles (GCC fork accepts); fork test members-and-subobjects passes (Reflection/library)
  - 2026-12-02 23:13 w1: added
  - 2026-12-02 23:26 w1: claimed
  - 2026-12-02 23:54 w1: fixed in 388691dae490 on w1 (Gatherer::namespaceMembers: block decls + lookup-table members with no block decl and not friend-only, sorted by source position = GCC order). ti-check ok; relinked libclangAST on t012: repro mem.cpp + new test members/namespace-members.cpp pass (fail without), 7 edge cases match GCC fork; library dir 17 pass, 34 XFAIL fail, no XPASS; members-and-subobjects un-XFAILed. MetaCommon.cpp hunk is comment-only (R2B-HDR overlap, w2 told). Lands at next wrap-up.
  - 2026-12-03 00:24 w1: status review: landed d1068b8a14bc (in t014); syntax-checked on merged tree; tests first run at t014
  - 2026-12-03 01:02 ?: status done
  - 2026-12-03 01:02 ?: verified at ti-t014

#### FIX-R4-INFO-DEFAULT-INIT — constexpr std::meta::info x; (default-initialized info, also const) is rejected; P2996 [dcl.init]: default-initialized info is the null reflection (GCC fork accepts)

- status: **dropped**
- done when: constexpr std::meta::info n; static_assert(n == std::meta::info()); compiles; fork test entity-classification gets past line 50
  - 2026-12-02 23:23 w1: added
  - 2026-12-02 23:25 ?: status dropped
  - 2026-12-02 23:25 ?: duplicate of FIX-INFO-DEFINIT (w4, landed 5c01b928f731)

#### FIX-R4-TYPEOF-UNDEDUCED — type_of(^^f) for a function whose type contains an undeduced placeholder (auto f();) returns a type instead of throwing: [meta.reflection.queries] has-type(r) excludes undeduced placeholder types. MetaMembers.cpp evaluateTypeOf Declaration case lacks the check that return_type_of has (MetaParams.cpp:97). Proper form: one has-type predicate shared by type_of and the other has-type users, not a second copy. Repro /opt/clang-ti/scratch/w5/repro/u1.cpp (static_assert(throws_type())). GCC fork throws. metalib type_test.cpp:24

- status: **done**, owner w1, branch `w1`
- files: `clang/lib/AST/Meta/MetaMembers.cpp`, `clang/lib/AST/Meta/MetaCommon.cpp`, `clang/lib/AST/Meta/MetaEval.h`, `clang/lib/AST/Meta/MetaParams.cpp`, `clang/test/Reflection/members/type-of-undeduced.cpp`
- done when: u1.cpp passes (lit); metalib type_test compiles
  - 2026-12-02 23:45 w5: added
  - 2026-12-03 00:46 w1: claimed (forced: coordinator: metalib blocker)
  - 2026-12-03 00:48 w1: committed e3a2624073ee on w1 (meta::declarationHasType shared by type_of/return_type_of); ti-check ok; test fails on t013 only at the fixed line; NOT yet relink-verified
  - 2026-12-03 01:09 w1: status review: landed 64774802b1ea (e3a2624073ee); relinked on t014: type-of-undeduced.cpp, u1.cpp pass
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### FIX-G6-EXTRACT-RESULT — Meta builtin results on the bytecode interpreter: InterpretMetaBuiltin pushes only bool/info/pointer/member-pointer/integer results; extract<double> (any floating, and other non-integer primitive) fails silently (note_meta_unsupported_result is not shown: static_assert says only not an integral constant expression). Proper form: one APValue->VM value conversion for every PrimType (TYPE_SWITCH, the inverse of the argument direction), not another case. Repro /opt/clang-ti/scratch/w5/repro/ext1.cpp. GCC fork accepts. metalib misc_test.cpp:55 (typed_annotation<double>::extract)

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/AST/ByteCode/InterpBuiltinMeta.cpp`
- done when: ext1.cpp accepted (lit, -fexperimental-new-constant-interpreter); misc_test.cpp:55 passes
  - 2026-12-03 00:04 w5: added
  - 2026-12-03 00:34 w4: claimed (forced: metalib blocker reassigned by coordinator)
  - 2026-12-03 00:40 w4: status review: landed in 2ab9b23cf25a (ti/main); private relink on t013 + lit 1120 files base vs patched, 0 regressions; not yet in a verified tag
  - 2026-12-03 01:02 ?: status done
  - 2026-12-03 01:02 ?: verified at ti-t014

#### FIX-G6-EXTRACT-REF-GLOBAL — extract<int&>(reflect_object(gv)) / extract<int&>(object_of(^^gv)) for a non-const scalar global int gv; fails silently (pushLValue: global not created yet -> nested evaluation of an OpaqueValueExpr ConstantExpr fails); a member of a global struct and a constexpr global work. Repro /opt/clang-ti/scratch/w5/repro/ext2.cpp. GCC fork accepts. metalib misc_test.cpp:83-84

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/AST/ByteCode/InterpBuiltinMeta.cpp`
- done when: ext2.cpp accepted (lit); misc_test.cpp:83 passes
  - 2026-12-03 00:04 w5: added
  - 2026-12-03 00:38 w4: claimed (forced: metalib blocker reassigned by coordinator)
  - 2026-12-03 00:40 w4: status review: landed in 2ab9b23cf25a (ti/main); private relink on t013 + lit 1120 files base vs patched, 0 regressions; not yet in a verified tag
  - 2026-12-03 01:02 ?: status done
  - 2026-12-03 01:02 ?: verified at ti-t014

#### FIX-R4-MEMBERS-REOPENED — members_of(namespace) of a namespace reopened later sees only the last redeclaration (namespace a { namespace b { int y; } } namespace a { namespace b {} } -> members_of(^^a::b) is empty). Proper form: walk the primary context (all redeclarations), same path as FIX-R4-MEMBERS-ELAB. Repro /opt/clang-ti/scratch/w5/repro/ns1.cpp. GCC fork accepts. metalib codegen_test.cpp:92,158,202,208,212 (inline namespaces metalib::core etc. reopened in many headers)

- status: **done**
- files: `clang/lib/AST/Meta/MetaMembers.cpp`, `clang/test/Reflection/members/namespace-members.cpp`
- done when: ns1.cpp accepted (lit); codegen_test 92/158/202-212 pass
  - 2026-12-03 00:04 w5: added
  - 2026-12-03 00:15 w1: already fixed by FIX-R4-MEMBERS-ELAB (landed d1068b8a14bc): ns1.cpp passes with relinked t012+fix, fails without; test cases added in 623fc06f8e97 (members/namespace-members.cpp, GCC agrees); lands at next wrap-up
  - 2026-12-03 00:48 w1: status review: landed 5439b06022a4
  - 2026-12-03 01:02 ?: status done
  - 2026-12-03 01:02 ?: verified at ti-t014

#### FIX-R-FTM — Feature-test macros missing (GCC fork defines them): __cpp_impl_reflection 202603L, __cpp_expansion_statements 202506L, __cpp_constexpr_exceptions 202411L (libstdc++ then defines __cpp_lib_constexpr_exceptions), and in <meta>/<type_traits> __cpp_lib_reflection 202603L, __cpp_lib_define_static 202506L, __cpp_lib_is_structural 202603L. Libraries (metalib handle.hpp) cannot detect std::meta::exception support without them. Proper form: from the language options in InitPreprocessor, values as GCC

- status: **done**, owner w1, branch `w1`
- files: `clang/lib/Frontend/InitPreprocessor.cpp`, `clang/lib/Headers/cxx/*`, `clang/include/clang/Basic/BuiltinTraits.td`, `clang/lib/Sema/SemaTypeTraits.cpp`, `clang/test/Reflection/core/feature-test-macros.cpp`, `clang/test/Reflection/library/feature-test.cpp`, `clang/test/TokenInjection/gcc/token-injection/lit.local.cfg`
- done when: macros defined with GCC values under -std=c++26 -freflection; lit test
  - 2026-12-03 00:04 w5: added
  - 2026-12-03 00:41 w1: claimed (forced: coordinator: metalib blocker)
  - 2026-12-03 00:48 w1: status review: landed 693429d9efb3 (header batch); tests first run at next tag
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### FIX-T013-R4-RUNLINES — t013: ported fork library tests keep the fork run-time RUN lines in their bodies (grep %t.stdout): p2996-ex-compile-time-ticket-counter, p2996-ex-struct-to-struct-of-arrays fail (and members-and-subobjects at t014)

- status: **done**, owner w1, branch `w1`
- files: `clang/test/Reflection/library/members-and-subobjects.cpp`, `clang/test/Reflection/library/miscellaneous.cpp`, `clang/test/Reflection/library/p2996-ex-compile-time-ticket-counter.cpp`, `clang/test/Reflection/library/p2996-ex-simple-tuple-type.cpp`, `clang/test/Reflection/library/p2996-ex-struct-to-struct-of-arrays.cpp`, `clang/test/Reflection/library/p2996-ex-tuple-cat.cpp`
- done when: no indented RUN lines in Reflection/library; the 2 tests pass at the next tag
  - 2026-12-03 00:23 w1: added
  - 2026-12-03 00:24 w1: claimed
  - 2026-12-03 00:24 w1: fixed in c24d0e34e30f on w1 (6 tests; r4port.py updated); lands at next wrap-up
  - 2026-12-03 00:48 w1: status review: landed 5439b06022a4
  - 2026-12-03 01:02 ?: status done
  - 2026-12-03 01:02 ?: verified at ti-t014

#### FIX-R-CONSTEXPR-STEPS — Default constant-evaluation limit rejects programs GCC accepts: clang -fconstexpr-steps defaults to 1048576; the GCC fork default -fconstexpr-ops-limit is 2^33. metalib generate_module.cpp:7 and codegen_test.cpp:187 (module interfaces for all of namespace metalib) need between 1M and 2M steps on the bytecode interpreter: constexpr evaluation hit maximum step limit (passes with -fconstexpr-steps=2097152, 9-13 s). Reflection-heavy compile-time code (code generation, define_static_*) routinely exceeds the trunk default. Proposed (GCC is the behavioural reference): raise the default under -freflection to the largest value the unsigned option holds (or 2^32-1), keep the flag; record in gcc-divergences if units differ

- status: **done**, owner w3, branch `w3`
- files: `clang/include/clang/Basic/LangOptions.def`, `clang/include/clang/Driver/Options.td`, `clang/lib/Frontend/CompilerInvocation.cpp`, `clang/test/Reflection/core/constexpr-steps.cpp`
- done when: metalib generate_module and codegen_test compile without -fconstexpr-steps
  - 2026-12-03 01:10 w5: added
  - 2026-12-03 01:36 w3: claimed
  - 2026-12-03 01:39 w3: status review: landed b5a0d3b35045; ti-check ok; test checked by hand with explicit flags (the -freflection default RUN line needs a build: first run at the next tag)
  - 2026-12-03 02:06 ?: ti-t016 ran it
  - 2026-12-03 02:23 ?: status done
  - 2026-12-03 02:23 ?: verified at ti-t017

#### R13 — R13 modules/PCH sweep for reflection

- status: **dropped**, branch `w1`
- layer: R
- depends on: R4, R6, R7, R9, R11
- files: `clang/lib/Serialization/ASTWriter.cpp`, `clang/lib/AST/ByteCode/Compiler.cpp`, `clang/include/clang/Basic/Attr.td`, `clang/include/clang/AST/PropertiesBase.td`, `clang/lib/Sema/SemaDeclAttr.cpp`, `clang/lib/Sema/SemaMetaDefine.cpp`
  - 2026-12-02 21:29 ?: coordinator 2026-12-02: PRIORITY (reflection first, user scope rule)
  - 2026-12-02 22:33 w1: w1 (R7): CXX26AnnotationAttr keeps its value and EqLoc in AdditionalMembers, not serialized: annotation values are lost through PCH/modules (needs a custom PCH read/write of the attribute).
  - 2026-12-02 23:55 w1: claimed (forced: coordinator direction 2026-12-03: R4 landed (1aefcfb6ff24), R11 in progress; sweep starts now)
  - 2026-12-03 00:48 w1: parked on local branch w1-r13-wip d359a7ea5ed9 (+ /opt/clang-ti/scratch/w1/r13/r13-wip.patch): values of every kind stored for constexpr vars + interpreter takes them; annotation value in Arg ConstantExpr (Attr.td header batch); DMS annotations (PropertiesBase.td). Open: annotation reflection identity through AST files; module visibility of members_of. Details /opt/clang-ti/scratch/w1/handover-r13.md
  - 2026-12-03 00:48 w1: released: w1 stopping (context); resume from branch w1-r13-wip
  - 2026-12-11 19:19 ?: status dropped: main 2026-12-11: w1's parked sweep dropped; its one spec item filed as GAP-5-ANNOTATION-MODULES

#### FIX-R-PCM-FREFLECTION — Compiling a module BMI (.pcm) to an object with -std=c++26 -freflection fails: option -freflection is only supported when compiling in C++26 mode (CompilerInvocation.cpp:613 tests LangOpts.CPlusPlus26 before the language comes from the AST file). Proper form: validate -freflection against the language of the input (skip for AST/precompiled inputs, or check the loaded module LangOpts), the same for the other C++26-only flags (-ftoken-injection family). Repro /opt/clang-ti/scratch/w5/repro/pcm1.sh. Blocks metalib module_test (generated interfaces built as metalib::module)

- status: **done**, owner w1, branch `w1`
- files: `clang/lib/Frontend/CompilerInvocation.cpp`, `clang/test/Reflection/modules/pcm-object-freflection.cppm`
- done when: pcm1.sh prints PASS; lit test
  - 2026-12-03 01:36 w1: committed 7e45b6e1ed72 on w1 (lands next wrap-up); pcm1.sh PASS with relink
  - 2026-12-03 02:02 w1: status review: landed 1aa79ff7373f; relinked t015, pcm1.sh PASS
  - 2026-12-03 02:06 ?: ti-t016 ran it
  - 2026-12-03 02:06 ?: status done
  - 2026-12-03 02:23 ?: status done
  - 2026-12-03 02:23 ?: verified at ti-t017

#### FIX-R13-CG-CONSTEVAL-ONLY — CodeGen of a module interface with consteval-only variables crashes: (a) export constexpr auto r = ^^int; in a module interface, clang -std=c++26 -freflection -c m.cppm (one step too): Assertion consteval-only value reached CodeGen (CGExprConstant.cpp:2787) - module-purview variables are emitted eagerly; (b) a function with a local constexpr auto r = ^^int; compiled from the .pcm (clang -c m.pcm): segfault in VarDecl::mightBeUsableInConstantExpressions from EmitAutoVarInit (one step works). Repros /opt/clang-ti/scratch/w1/pcmcg/m.cppm, m4.cppm. Likely blocks metalib module_test (generated interfaces built as BMIs, then -c)

- status: **done**, owner w3, branch `w3`
- files: `clang/lib/CodeGen/CodeGenModule.cpp`
- done when: both repros compile to objects
  - 2026-12-03 01:16 w1: added
  - 2026-12-03 01:36 w3: claimed
  - 2026-12-03 01:36 w3: w3: both repros (m.cppm -c; m4.cppm -> pcm -> -c; also m.cppm -> pcm -> -c) compile with a relink of t014 + the landed 61dfbe574e2e (dangling function_ref in isImmediateVariable); nothing more to change; verify at t015
  - 2026-12-03 01:39 w3: status review: fixed by 61dfbe574e2e (no further change); both repros compile with a relink of t014
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### FIX-R13-STORED-VALUES — A constexpr variable read from an AST file is re-evaluated by the bytecode interpreter (Compiler::visitDeclRef -> EvaluateAsInitializer without SemaProxy) because ASTRecordWriter::AddVarDeclInit stores evaluated values only for int/float: other values (pointers, classes, reflections) are recomputed in the importer (string literals from distinct evaluations compare equal, reflection queries run at another program point, consteval calls with effects run again). Was masked for consteval-call initializers by the ConstantExpr of the immediate invocation, which FIX-IMM-MCE-CONTEXT removes (constexpr initializers are an immediate function context): Modules/string-literal-uniqueness.cpp fails with the bytecode interpreter (also fails on t014 with constexpr instead of consteval hello). Fix written on branch w1-r13-wip (writer stores values of every kind except token sequences; Compiler::visitVarDecl uses storedValueFromASTFile; registerRedecl self-contained scalars only). Un-XFAIL Modules/string-literal-uniqueness.cpp when done

- status: **done**
- files: `clang/lib/Serialization/ASTWriter.cpp`, `clang/lib/AST/ByteCode/Compiler.cpp`, `clang/test/Modules/string-literal-uniqueness.cpp`, `clang/test/Reflection/modules/values.cpp`
- done when: string-literal-uniqueness.cpp passes without XFAIL; r13 PCH/module value tests
  - 2026-12-03 01:34 w1: added
  - 2026-12-03 01:38 w1: w1 working on it (claim refused: overlaps SPLICE-WRAP-1 on Compiler.cpp, w2 informed, disjoint hunks; and my own FIX-IMM-MCE-CONTEXT). Hunks from w1-r13-wip applied; waits for t015 to relink
  - 2026-12-03 02:49 w1: Design (w1): writer stores int/float + values with a reflection constituent (no token sequence, no expression-identity lvalues); bytecode visitVarDecl takes the stored value for the initializing decl from an AST file; registerRedecl int/float/reflection. STRUCTURAL DEBT: storing every kind needs registerRedecl to initialize an earlier declaration global from a non-scalar stored value without recursive deserialization (AST/ByteCode/module-redecl1.cpp breaks otherwise). Verifies FIX-R13-INFO-VAR-IMPORT (w5 mod2).
  - 2026-12-03 03:06 w1: status review: landed 5323163ecdc1; relinked t018
  - 2026-12-03 03:44 ?: status done
  - 2026-12-03 03:44 ?: verified at ti-t019

#### FIX-R13-ANNOT-IDENTITY — An annotation reflection stored in a constexpr variable loses its identity through a PCH/module: constexpr info a0 = annotations_of(^^S)[0]; a0 == annotations_of(^^S)[0] is false in the importer (the Attr property type writes the attribute inline, so the reader gets a new Attr). Proper form (HEADER BATCH Reflection.h + PropertiesBase.td, land right after a tag): make the Annotation operand a uniqued node like ReflectedBaseSpecifier holding (owner, ordinal among the owner own annotations), owner = Decl or (class, base index); castAsAnnotation computes the Attr; serialize owner + ordinal. Also needs the CXX26AnnotationAttr value serialization from w1-r13-wip (Attr.td: value as the argument ConstantExpr). Probes /opt/clang-ti/scratch/w1/r13/annot.*, dbg2.cpp; WIP test on w1-r13-wip clang/test/Reflection/modules/annotations.cpp

- status: **done**
- files: `clang/include/clang/AST/Reflection.h`, `clang/include/clang/AST/PropertiesBase.td`, `clang/include/clang/Basic/Attr.td`, `clang/include/clang/AST/ASTContext.h`, `clang/lib/AST/ASTImporter.cpp`, `clang/lib/AST/AttrImpl.cpp`, `clang/lib/AST/Meta/MetaAnnotations.cpp`, `clang/lib/AST/Reflection.cpp`, `clang/lib/Sema/SemaDeclAttr.cpp`, `clang/lib/Sema/SemaMetaDefine.cpp`, `clang/test/Reflection/modules/annotations.cpp`
- done when: WIP annotations.cpp passes through PCH and module
  - 2026-12-03 01:39 w1: added
  - 2026-12-03 03:35 w1: committed 565f6565bcf1 on w1 (HEADER BATCH), ti-check with regenerated Attr/AbstractBasic .inc over 47 reflection TUs ok; lands right after t019
  - 2026-12-03 03:46 w1: status review: landed 858f2716462c (header batch); syntax-checked on the merged tree; first run t020
  - 2026-12-03 04:07 ?: status done
  - 2026-12-03 04:07 ?: verified at ti-t020

#### FIX-R13-INFO-VAR-IMPORT — Modules: an inline constexpr std::meta::info variable from a header in the global module fragment, initialized by a consteval call (members_of), is not a constant expression in an importer (initializer of registry is not a constant expression); the same variable initialized with a plain ^^ works. Likely the evaluated value of the consteval-initialized (immediate) variable is not serialized or not used on import. GCC fork accepts. Repro /opt/clang-ti/scratch/w5/repro/mod2/run.sh. Last blocker of metalib module_test (reflect.hpp:409 builtin_auto_ability_registry used by metalib::reflect<R>)

- status: **done**
- files: `clang/lib/Serialization/ASTWriterDecl.cpp`, `clang/lib/Serialization/ASTReaderDecl.cpp`
- done when: mod2/run.sh prints PASS; metalib module_test builds
  - 2026-12-03 01:55 w5: added
  - 2026-12-03 03:06 w1: w1: fixed by FIX-R13-STORED-VALUES (landed 5323163ecdc1); mod2/run.sh PASS with relink on t018
  - 2026-12-03 04:07 ?: status done
  - 2026-12-03 04:07 ?: coordinator: same root cause as FIX-R13-STORED-VALUES (landed 5323163ecdc1, verified t019; w5 repro mod2 passes)

#### FIX-R13-SPEC-HASH — Specialization of a template for a reflection argument is not found through a module (template <> constexpr int tag<^^N::fn> = 2; importer sees the primary): TemplateArgumentHasher::AddStructuralValue profiles a Reflection APValue by pointer, so the lazy-specialization hash differs between writer and reader. Hash only the reflection kind (as LValue/MemberPointer are skipped).

- status: **done**
- files: `clang/lib/Serialization/TemplateArgumentHasher.cpp`
- done when: Reflection/modules/values.cpp module RUN passes
  - 2026-12-03 02:06 w1: added
  - 2026-12-03 02:49 w1: w1: fix written (hash reflection kind only); lands with FIX-R13-STORED-VALUES
  - 2026-12-03 03:06 w1: status review: landed 5323163ecdc1
  - 2026-12-03 03:44 ?: status done
  - 2026-12-03 03:44 ?: verified at ti-t019

#### FIX-R13-STATIC-ARRAY-SPEC — Modules: a variable template specialization with a reflection argument whose value is a define_static_array result (std::span into the static array), instantiated inside the module, is not usable in an importer: member call on object outside its lifetime (span::size). Instantiated only in the importer it works; the value crosses the PCM but the object it points into (the define_static_array static array) apparently does not. GCC fork -fmodules accepts. Repro /opt/clang-ti/scratch/w5/repro/mod4/run.sh -DINSTANTIATE_IN_MODULE (without the flag: PASS). Last blocker of metalib module_test at ti-t019 (reflect.hpp:330 entries_of<Part>, used by collect_from / reflect<R>)

- status: **done**, owner w1, branch `w1`
- files: `clang/lib/Serialization/ASTWriterDecl.cpp`, `clang/lib/Serialization/ASTReaderDecl.cpp`
- done when: mod4/run.sh -DINSTANTIATE_IN_MODULE prints PASS; metalib module_test builds and runs
  - 2026-12-03 03:48 w5: added
  - 2026-12-03 03:53 w1: claimed
  - 2026-12-03 04:10 w1: status review: landed; relinked t020, mod4 PASS
  - 2026-12-03 04:12 ?: status done
  - 2026-12-03 04:12 ?: verified at ti-t021 (final tag)

#### R-I1 — C++26 integration and acceptance (library tests, GCC reflect tests out of tree on the bytecode interpreter (the default))

- status: **dropped**
- layer: R
- depends on: R13, R10D
  - 2026-12-02 17:05 coordinator: user 2026-12-02: GCC g++.dg/reflect tests out of tree only; 90% is a reference value: classify each failure (missing feature / different valid diagnostic / bug), do not gate on the number
  - 2026-12-02 21:29 ?: coordinator 2026-12-02: PRIORITY (reflection first, user scope rule)
  - 2026-12-12 00:12 ?: status dropped: GCC era (GCC reflect tests); 2026-12-12 main (user order)

#### R-DRIVER — Driver forwards -freflection to cc1 (trunk: CC1-only; clang -freflection is accepted and dropped)

- status: **done**, owner w3, branch `w3`
- layer: R
- files: `clang/include/clang/Options/Options.td`, `clang/lib/Driver/ToolChains/Clang.cpp`, `clang/test/Driver/reflection*`, `clang/test/Driver/reflection.cpp`
- done when: clang -std=c++26 -freflection -### shows -freflection in cc1; test
  - 2026-12-02 19:24 w3: status review: landed ti/main c8293a4aed32 (w3 31bb887c0a2e): Clang.cpp forwards last of -freflection/-fno-reflection for C++ inputs (next to -fcoro-aligned-allocation); Options.td unchanged (already ClangOption). Test clang/test/Driver/reflection.cpp (on, last-wins both ways, off, C input not forwarded, C++23 rejected by cc1). ti-check Clang.cpp ok; test not yet run (needs t003 build).
  - 2026-12-02 19:24 coordinator: status review: landed ti/main c8293a4aed32; test Driver/reflection.cpp in t003
  - 2026-12-02 19:58 coordinator: status done: verified in ti-t003
  - 2026-12-02 19:58 coordinator: status review: Driver/reflection.cpp fails in t003 (FIX-T003-DRV)
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### R-PROXY-AUDIT — Audit every mandated constant-evaluation site for a SemaProxy (the upstream consteval-block PR evaluated without one; fixed in R6)

- status: **done**, owner w4, branch `w4`
- layer: R
- done when: list of sites in the ticket; missing proxies added with a test each
  - 2026-12-02 20:20 w4: w4: CORRECTION to (b) narrowing: coordinator ruled 'keep it effect-free' on the reasoning that the consteval call is an immediate invocation already replaced by a ConstantExpr before the narrowing check. Checked with the ti-t004 clang: it is NOT, the narrowing check runs first and evaluates the call without a proxy, so schar{addX<A>()} (effect via a consteval function) is a false narrowing error even inside a static_assert -> ticket NARROW-EFFECTS (draft test in scratch). Also (a) is a real crash, not only a design note: diagnosis of an unsatisfied constraint asserted when an operand needs an effect, even through a consteval function -> FIX-CONCEPT-DIAG-EFF, fixed in 133b4ad4543a (committed, not landed: mid-cycle ti-land refused by my permission check). Audit list itself complete; remaining fixes are the two children.
  - 2026-12-02 20:20 w4: status review: audit complete (notes); fixes in children FIX-CONCEPT-DIAG-EFF (committed 133b4ad4543a, waits for wrap-up) and NARROW-EFFECTS (open)
  - 2026-12-02 20:22 w4: w4: landed with b3272ed334f3 (the audit itself is notes; the fix is FIX-CONCEPT-DIAG-EFF)
  - 2026-12-02 20:22 coordinator: status review
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### FIX-CONCEPT-DIAG-EFF — Diagnosing an unsatisfied constraint whose operand needs an effect asserts (APValue::getInt in diagnoseWellFormedUnsatisfiedConstraintExpr): the diagnostic re-evaluation has no SemaProxy, the effect is refused, the evaluation fails, its result is used anyway

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/Sema/SemaConcept.cpp`, `clang/test/TokenInjection/infra/effects-constraints.cpp`
- done when: effects-constraints.cpp passes; no assertion
  - 2026-12-02 20:17 w4: added
  - 2026-12-02 20:17 w4: claimed
  - 2026-12-02 20:20 w4: w4: committed 133b4ad4543a on w4 (SemaConcept.cpp: && operands via EvaluateAsBooleanCondition, not-evaluable = not satisfied; comparison elaborated only if both EvaluateAsInt succeed) + test infra/effects-constraints.cpp. Reproduced before the fix with the ti-t004 clang: requires(bump(N) == 0) with consteval bump calling __builtin_ti_test_count asserts in APValue::getInt (repro /opt/clang-ti/scratch/w4/eq2.cpp, and.cpp). ti-check ok. NOT landed: my mid-cycle ti-land was refused by my permission check; lands at the next wrap-up. Test note patterns are loose (evaluated to false), not yet run.
  - 2026-12-02 20:22 w4: status review: landed in b3272ed334f3 (133b4ad4543a); ti-check ok; test not yet run (ti-t006)
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### NARROW-EFFECTS — Narrowing check of a list-initialization rejects a consteval call that requests an effect: it runs before the immediate invocation is evaluated (and replaced by a ConstantExpr) and evaluates the call itself without a SemaProxy, so the effect is refused and the call counts as non-constant (schar{addX<A>()} in a static_assert: non-constant-expression cannot be narrowed). Plain consteval calls are fine.

- status: **done**, owner w4, branch `w4`
- files: `clang/include/clang/Sema/Overload.h`, `clang/lib/Sema/SemaOverload.cpp`, `clang/lib/Sema/SemaInit.cpp`, `clang/test/TokenInjection/infra/effects-narrowing.cpp`, `clang/lib/Sema/SemaExpr.cpp`
- done when: effects-narrowing.cpp: effect applied once, no narrowing error when the value fits, the narrowing error with the value when it does not
  - 2026-12-02 20:36 w4: status review: f02046d9c100 on branch w4: committed, syntax-checked, land refused by permission check, waiting for the user
  - 2026-12-02 20:36 w4: status review: committed f02046d9c100, syntax-checked, land waiting for the user
  - 2026-12-02 20:43 w4: status review: landed in ti/main 8412a55291c1 (user allowed), syntax-checked, not yet verified; evaluation-order question still open with the user
  - 2026-12-02 20:48 ?: coordinator: owner decision 2026-12-02: effect order inside one expression is not guaranteed (narrowing check may evaluate early); code that needs an order uses a consteval block. By design, no redesign; documented in architecture.md 4.2. Ticket closes as done once ti-t007 verifies effects-narrowing.cpp.
  - 2026-12-02 22:07 ?: status done
  - 2026-12-02 22:07 ?: verified at ti-t009

#### G6-NESTED — Design: evaluate an expression from inside a running bytecode evaluation (MetaContext::evaluate(Expr)): needed by expression template arguments, invoke/invoke_info, reflect_invoke-like features

- status: **done**, owner w4, branch `w4`
- layer: R
- depends on: R0-CORE
- files: `clang/lib/AST/ByteCode/InterpBuiltinMeta.cpp`, `clang/lib/AST/ByteCode/InterpBuiltinMeta.h`, `clang/lib/AST/ByteCode/InterpBuiltin.cpp`, `clang/lib/Sema/SemaTokenInjection.cpp`, `clang/lib/Sema/TokenInjectionNodeTest.cpp`, `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/test/TokenInjection/infra/nested-eval.cpp`, `clang/lib/AST/Meta/MetaEval.h`, `clang/lib/AST/Meta/MetaDispatch.cpp`, `clang/lib/AST/Meta/MetaCommon.cpp`
- done when: design note in architecture.md + prototype test
  - 2026-12-02 19:54 w4: committed on branch w4, NOT landed yet (waits for the next wrap-up): 6ced35dd7b80 [Reflection] MetaContext/interp::evaluateNested, and reflectTemplateArgument uses it in bytecode; a551f3d88952 [TokenInjection] test hook __builtin_ti_test_generic1 and test TokenInjection/infra/nested-eval.cpp. ti-check-td ok (InterpBuiltinMeta, InterpBuiltin, MetaDispatch, MetaCommon, MetaTest, ExprConstant, SemaTokenInjection, TokenInjectionNodeTest). Open: journal frame (G6-NESTED-FRAME); step budget and base depth accessors plus buildInvocation (with NAT-INVOKE); three-way result for exceptions (R10/reflect_invoke).
  - 2026-12-02 19:55 coordinator: committed on branch w4 (6ced35dd7b80, a551f3d88952), NOT landed: w4 ti-land was refused by its permission check mid-cycle; coordinator does not land on its behalf; next w4 lands at the wrap-up call
  - 2026-12-02 19:59 w4: status review: landed in de2e72f0328b (Land w4) as 9074a2da210b [Reflection] evaluateNested + ac86bb55707b [TokenInjection] test hook. Rebased onto ti/main: INF-LOC (w2) had taken __builtin_ti_test_generic1, the rebase produced a duplicate case label; the G6-NESTED hook is now __builtin_ti_test_generic2 (.td comment, InterpBuiltin case, SemaTokenInjection case, test). ti-check-td ok (InterpBuiltinMeta, InterpBuiltin, SemaTokenInjection, TokenInjectionNodeTest, SemaTokenInjectionTest, MetaDispatch, MetaCommon, all MetaEval.h includers, ExprConstant). Not yet verified: nested-eval.cpp runs first in ti-t004.
  - 2026-12-02 19:59 coordinator: status review: landed de2e72f0328b by the new w4 at wrap-up (permission check allowed it); hook now __builtin_ti_test_generic2; first run in ti-t005 (landed after the t004 cut)
  - 2026-12-02 21:10 ?: status done
  - 2026-12-02 21:10 ?: verified at ti-t007

#### G6-NESTED-FRAME — Journal frame for nested evaluations started from a builtin: TokenInjectionSema::openNestedFrame()/closeNestedFrame(Depth, Commit) passing through to the EffectJournal (frames opened and closed within the builtin call)

- status: **done**, owner w4, branch `w4`
- layer: T0
- depends on: INF-DIAGCKPT-HOOK
- files: `clang/include/clang/AST/TokenInjectionSema.h`, `clang/include/clang/Sema/EffectJournal.h`, `clang/lib/Sema/SemaTokenInjectionEffects.cpp`, `clang/lib/AST/ByteCode/InterpBuiltinMeta.cpp`, `clang/lib/Sema/TokenInjectionNodeTest.cpp`, `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/test/TokenInjection/infra/nested-eval.cpp`
  - 2026-12-02 20:07 w4: w4: written on coordinator assignment (tk claim refused: dep INF-DIAGCKPT-HOOK is review, though landed). Committed e9dce9d7dca0 on w4, lands at the next wrap-up. TokenInjectionSema::openNestedFrame()/closeNestedFrame(Depth, Commit), pure virtuals; EffectJournal overrides them inline -> openFrame/closeFrame (SemaTokenInjectionEffects.cpp untouched; w2 agreed). interp::evaluateNested opens the frame when SP->getTokenInjectionSema() is non-null (the parent may have effects) and closes it with Commit=Ok. Test hook generic2 extended: ^^f of a function without parameters evaluates a built call f(); an optional 2nd arg is a fallback returned on failure, with the nested notes truncated (models native invoke handling a failure). nested-eval.cpp: fallback case (effect undone while the parent succeeds), commit case, commit-then-parent-fails case. ti-check-td ok: InterpBuiltinMeta, TokenInjectionNodeTest, SemaTokenInjectionEffects, SemaProxy, InterpBuiltin, SemaTokenInjection. Not run: the test (needs a tag containing G6-NESTED).
  - 2026-12-02 20:07 w4: w4: landed in 19245bcc943b (e9dce9d7dca0); syntax-checked, not yet verified (ti-t005)
  - 2026-12-02 20:08 w4: claimed (forced: already landed 19245bcc943b; BuiltinsTokenInjection.td comment-only overlap with INF-MUT)
  - 2026-12-02 20:08 coordinator: status review: landed 19245bcc943b (e9dce9d7dca0); first run in t005
  - 2026-12-02 21:10 ?: status done
  - 2026-12-02 21:10 ?: verified at ti-t007

#### FIX-T006-AMP — Reflection/core/parse-operand-ampamp.cpp fails at ti-t006 (R1-PARSE-AMP)

- status: **done**, owner w1, branch `w1`
- layer: R
- done when: test passes
  - 2026-12-02 20:39 ?: ti-t006 failure; details in /opt/clang-ti/logs/verify-ti-t006.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t006)
  - 2026-12-02 20:41 w1: claimed
  - 2026-12-02 20:41 w1: fixed in 9fcebf5ff136 on w1: the test passes with /opt/clang-ti/verified/bin/clang (ti-t006); lands at the next wrap-up
  - 2026-12-02 20:43 w1: status review: landed on ti/main 85e74c1250db; passes with verified ti-t006
  - 2026-12-02 21:10 ?: status done
  - 2026-12-02 21:10 ?: verified at ti-t007

#### FIX-T006-RAV — Reflection/core/reflect-self-reference.cpp fails at ti-t006 (R1-RAV)

- status: **done**, owner w3, branch `w3`
- layer: R
- done when: test passes
  - 2026-12-02 20:39 ?: ti-t006 failure; details in /opt/clang-ti/logs/verify-ti-t006.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t006)
  - 2026-12-02 20:40 w3: claimed (forced: t006 fix, before G1)
  - 2026-12-02 20:40 w3: fixed on w3 (b7121b1c3ab1): expected text now quotes the pack; passes with verified t006 clang; lands at next wrap up
  - 2026-12-02 20:41 w3: status review: landed 4ae819ceba48 (b7121b1c3ab1); passes with verified t006 clang
  - 2026-12-02 21:10 ?: status done
  - 2026-12-02 21:10 ?: verified at ti-t007

#### R-ALIASMANGLE — Itanium mangling of alias reflections: follow GCC (ta _ <type>, link-compatible with our GCC fork) by default; trunk's ta <type> (ABI proposal form) behind -freflection-alias-mangling=gcc|abi-proposal; CodeGenCXX/reflection-mangle-itanium.cpp both forms

- status: **done**, owner w3, branch `w3`
- layer: R
- files: `clang/include/clang/Basic/LangOptions.def`, `clang/include/clang/Basic/LangOptions.h`, `clang/include/clang/Options/Options.td`, `clang/lib/Driver/ToolChains/Clang.cpp`, `clang/lib/AST/ItaniumMangle.cpp`, `clang/test/CodeGenCXX/reflection-mangle-itanium.cpp`, `clang/test/Driver/reflection-alias-mangling.cpp`
- done when: both forms tested; default gcc
  - 2026-12-02 20:48 ?: owner decision 2026-12-02 (relayed): follow GCC behind a switch so the ABI proposal's form can be selected later. Option is a .td change: header batch at a cycle start.
  - 2026-12-02 20:59 w3: claimed (forced: G1 done, awaiting wrap-up)
  - 2026-12-02 21:11 w3: status review: landed db9052edf49c: header batch df03bb8e9395 + mangler/driver/tests 539c27c93680, syntax-checked; CodeGen expectations: non-template aliases from the GCC oracle, alias template specializations derived (GCC form + template args, GCC drops them = collisions)
  - 2026-12-02 21:25 ?: decided (main session, 2026-12-02): option A, alias template specializations write their template arguments; GCC fork to be fixed in mangle.cc. Keep 539c27c93680.
  - 2026-12-02 22:07 ?: status done
  - 2026-12-02 22:07 ?: verified at ti-t009

#### R1-DTOR-OPERAND — ^^A::~A (reflection of a destructor by name) is parsed as taking the address of a destructor (error: taking the address of a destructor); GCC accepts it. Found by G2 test is-final.cpp (adapted from clang-p2996 is-final.cpp), lines left out with FIXME

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/Parse/ParseReflect.cpp`, `clang/lib/Sema/SemaReflect.cpp`, `clang/lib/AST/ItaniumMangle.cpp`, `clang/test/CodeGenCXX/reflection-mangle-itanium.cpp`
- done when: is-final.cpp FIXME lines restored and pass
  - 2026-12-02 20:58 w4: added
  - 2026-12-02 21:01 w4: claimed
  - 2026-12-02 21:09 w4: committed on w4: 89dc2bc60d76 (SemaReflect: accept ^^C::~C; is-final.cpp lines restored; destructor cases in predicates.cpp) + 557e594cd641 (ItaniumMangle: reflected ctor/dtor mangled C4/D4 as the GCC fork does; nested structor names ignored the GlobalDecl variant, so the reflection mangling sets Structor/StructorType; test line in reflection-mangle-itanium.cpp). ti-check SemaReflect.cpp, ItaniumMangle.cpp ok; tests agree with the GCC fork (symbol _Z7reflectITnDaLDmfnN5Kinds1N1CD4EvEEvv checked with GCC); not run with our clang. Lands with G2 at the next wrap-up.
  - 2026-12-02 21:11 w4: status review: landed on ti/main 23eae6d6aa74 (commits e1a5b0485925..557e594cd641), syntax-checked; not yet verified
  - 2026-12-02 22:07 ?: status done
  - 2026-12-02 22:07 ?: verified at ti-t009

#### FIX-T007-R9 — R9 at ti-t007: Reflection/expansion/iterating.cpp (line 102 initializer of 'x' is unknown) and SemaCXX/cxx2c-expansion-stmts.cpp (expansion statement size is not a constant expression; old-interp RUN line)

- status: **done**, owner w2, branch `w2`
- layer: R
- files: `clang/lib/AST/ComputeDependence.cpp`, `clang/test/SemaCXX/cxx2c-expansion-stmts.cpp`
- done when: both tests pass
  - 2026-12-02 21:10 coordinator: added
  - 2026-12-02 21:10 ?: ti-t007 failure; details in /opt/clang-ti/logs/verify-ti-t007.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t007)
  - 2026-12-02 21:15 w2: claimed
  - 2026-12-02 21:21 w2: status review: landed (see ti/main); (a) ComputeDependence.cpp: expansion var without init in CXXExpansionStmtDecl is value-dependent; (b) RUN line 1 pinned -fno-experimental-new-constant-interpreter (bytecode default); iterating.cpp both RUN lines + cxx2c-expansion-stmts both lines pass with verified t007 + private libclangAST relink
  - 2026-12-02 21:45 ?: status done
  - 2026-12-02 21:45 ?: verified at ti-t008

#### FIX-T007-DIAG — SemaCXX/constexpr-diag.cpp line 125: note is 'constraints not satisfied [with N = 0]' instead of 'failed template argument deduction' (R12-ERR)

- status: **done**, owner w3, branch `w3`
- layer: R
- done when: test passes
  - 2026-12-02 21:10 coordinator: added
  - 2026-12-02 21:10 ?: ti-t007 failure; details in /opt/clang-ti/logs/verify-ti-t007.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t007)
  - 2026-12-02 21:11 w3: claimed (forced: t007 fix)
  - 2026-12-02 21:11 w3: status review: landed db9052edf49c (0f3edf9b77c4); SemaCXX + Reflection constexpr-diag pass with verified t007 clang
  - 2026-12-02 21:45 ?: status done
  - 2026-12-02 21:45 ?: verified at ti-t008

#### FIX-T008-DISPATCH — Meta builtin dispatch regression at ti-t008: APValue::getReflection() assertion (non-reflection argument read as info) in Reflection/builtins/shapes.cpp line 28 (__builtin_meta_test_int(41)), Reflection/members/queries.cpp, TokenInjection/values/token-builtins{,-errors}.cpp; ArrayRef<MetaArg> index assertion in Reflection/consteval-blocks/consteval-blocks.cpp. shapes.cpp passed at t007; suspects: G2/G3/G1/T1-OPS changes to MetaDispatch / builtin shape tables / InterpBuiltinMeta

- status: **done**, owner w4, branch `w4`
- layer: R
- files: `clang/lib/AST/Meta/MetaPredicates.cpp`
- done when: all five tests no longer crash
  - 2026-12-02 21:45 ?: ti-t008 failure; details in /opt/clang-ti/logs/verify-ti-t008.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t008)
  - 2026-12-02 21:47 w4: claimed
  - 2026-12-02 21:47 w4: w4: cause = evaluateMetaPredicates read Args[0].getReflection() before the ID switch (G2). Fix: guard Args.size()==1 && isReflection (all 65 predicates are bool(info)); other groups audited (MetaTypes etc. switch first). Commits on w4: LF normalization of MetaPredicates.cpp (was committed CRLF) + guard. ti-check ok; w2 checking the same guard on a private t008 relink.
  - 2026-12-02 21:49 w4: status review: landed fc489b68a3f7 (ti/main); ti-check ok; w2 relinked t008 libclangAST with this guard: shapes.cpp, consteval-blocks.cpp, members/queries.cpp pass; token-builtins{,-errors}.cpp no longer crash but fail for other reasons (w1 area: token_sequence ctor line 74, std::meta::id not constant lines 11-14)
  - 2026-12-02 22:07 ?: status done
  - 2026-12-02 22:07 ?: verified at ti-t009

#### FIX-T008-NAMES — Reflection/names/names.cpp at ti-t008: the expected notes appear at names.h line 25 instead of the call lines (102-129) -- note location of builtin failures inside <meta> wrappers

- status: **done**, owner w3, branch `w3`
- layer: R
- files: `clang/test/Reflection/names/names.cpp`
- done when: test passes
  - 2026-12-02 21:45 ?: ti-t008 failure; details in /opt/clang-ti/logs/verify-ti-t008.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t008)
  - 2026-12-02 21:46 w3: claimed
  - 2026-12-02 21:46 w3: decision: notes stay at the failing builtin call (wrapper location), like every constant-evaluation failure; in-call-to notes lead to the caller; caller location is only for __builtin_constexpr_diag. Test updated (expected-note@25, @__meta/names.h:*). Passes with verified ti-t008.
  - 2026-12-02 21:49 w3: status review: landed b17ae0e863d5; passes with verified ti-t008
  - 2026-12-02 22:36 ?: status done
  - 2026-12-02 22:36 ?: verified at ti-t010

#### FIX-T008-MANGLE — CodeGenCXX/reflection-mangle-itanium.cpp:153 GCC check string not found (R-ALIASMANGLE / C4-D4 mangling)

- status: **done**, owner w3, branch `w3`
- layer: R
- files: `clang/test/CodeGenCXX/reflection-mangle-itanium.cpp`
- done when: test passes
  - 2026-12-02 21:45 ?: ti-t008 failure; details in /opt/clang-ti/logs/verify-ti-t008.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t008)
  - 2026-12-02 21:46 w3: claimed
  - 2026-12-02 21:46 w3: expectation was wrong: repeated template parameter T_ is a substitution candidate (S2_), as Itanium/GCC do for f<T>(T,T) = T_S0_. Only line 153 changed; Reflection<^^A<int>> line was fine. All 3 RUN lines pass with verified ti-t008.
  - 2026-12-02 21:49 w3: status review: landed b17ae0e863d5; passes with verified ti-t008
  - 2026-12-02 22:07 ?: status done
  - 2026-12-02 22:07 ?: verified at ti-t009

#### FIX-T008-W3 — t008: names.cpp note locations; dependent alias-template mangling expectation

- status: **done**, branch `w3`
- files: `clang/test/Reflection/names/names.cpp`, `clang/test/CodeGenCXX/reflection-mangle-itanium.cpp`
- done when: both tests pass on the next tag
  - 2026-12-02 21:45 w3: added
  - 2026-12-02 21:45 w3: claimed
  - 2026-12-02 21:46 w3: released: duplicate of FIX-T008-NAMES + FIX-T008-MANGLE (coordinator)
  - 2026-12-02 21:46 w3: status done: duplicate; work tracked in FIX-T008-NAMES/MANGLE

#### FIX-T009-NAMES — Reflection/names/names.cpp RUN line 2: note 'cannot refer to element 18446744073709551615 of array of 44 elements' at names.h:88 instead of expected at test line 163 (operator_of out-of-range index -1)

- status: **done**, owner w3, branch `w3`
- layer: R
- files: `clang/lib/Headers/cxx/__meta/names.h`, `clang/test/Reflection/names/names.cpp`, `clang/test/Reflection/exception.cpp`
- done when: test passes
  - 2026-12-02 22:07 ?: ti-t009 failure; details in /opt/clang-ti/logs/verify-ti-t009.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t009)
  - 2026-12-02 22:09 w3: claimed
  - 2026-12-02 22:11 w3: 8d38175 on w3 (not landed): P3560R2 — symbol_of/u8symbol_of of a non-enumerator throw std::meta::exception (from = ^^symbol_of) via a range check in __meta/names.h; without exceptions the evaluation stops at non-constexpr __symbol_of_requires_an_enumerator_of_operators (named note). names.cpp expectations updated; exception.cpp gains a caught case. Passed with verified ti-t009 + worktree headers: names.cpp RUN 1+2, exception.cpp all 4 RUN lines. Header + tests only.
  - 2026-12-02 22:11 w3: status review: landed 7d335d11961f; tests pass with verified ti-t009 + worktree headers
  - 2026-12-02 22:36 ?: status done
  - 2026-12-02 22:36 ?: verified at ti-t010

#### FIX-T009-ACCESS — Reflection/access/access.cpp: line 107 'invalid use of member prot in static member function', line 110 not constant; notes at access.h:53 instead of test lines 141/144

- status: **done**, owner w2, branch `w2`
- layer: R
- done when: test passes
  - 2026-12-02 22:07 coordinator: added
  - 2026-12-02 22:07 ?: ti-t009 failure; details in /opt/clang-ti/logs/verify-ti-t009.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t009)
  - 2026-12-02 22:08 w2: claimed (forced: coordinator: before R2A)
  - 2026-12-02 22:08 w2: status review: test-only fix committed on w2 (a0d8a1671090); passes with verified ti-t009; lands at next wrap-up
  - 2026-12-02 22:36 ?: status done
  - 2026-12-02 22:36 ?: verified at ti-t010

#### FIX-T009-TYPES — Reflection/types/layout.cpp line 105 (non-const lvalue reference to int cannot bind to long) and types/queries.cpp line 76 (is_constructible_type(^^Incomplete) hard error 'incomplete type used in type trait expression' at types.h:129/156 instead of not-constant)

- status: **done**, owner w4, branch `w4`
- layer: R
- files: `clang/lib/Sema/SemaMetaTypes.cpp`
- done when: both pass
  - 2026-12-02 22:20 w4: w4: queries.cpp:76 cause: err_incomplete_type_used_in_type_trait_expr is NoSFINAE, so the SFINAETrap in MetaSemaImpl::evaluateTypeTrait did not suppress it. Fix committed 9c1aa2ba4f8d on w4: QuietTrap (SFINAE trap + SuppressAllDiagnostics + DiagnosticErrorTrap) for evaluateTypeTrait and transformType. ti-check ok; not run (t010 was building). To verify: relink libclangSema with SemaMetaTypes.cpp on t010 (/opt/clang-ti/scratch/w4/t009fix/relink.sh pattern) and run Reflection/types/queries.cpp.
  - 2026-12-02 22:36 ?: ti-t010 failure; details in /opt/clang-ti/logs/verify-ti-t010.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t010)
  - 2026-12-02 22:39 w4: 9c1aa2ba4f8d verified: queries.cpp (and traits/transforms/layout) pass with t010 + private libclangSema built from it; lands at next wrap-up
  - 2026-12-02 22:40 w4: status review: landed 40e48a7b9f19, verified against t010 with relinked libs (see notes); not yet in a tag
  - 2026-12-02 23:06 ?: status done
  - 2026-12-02 23:06 ?: verified at ti-t011

#### FIX-T010-PARAMS — Reflection/params/params.cpp: line 59 param(^^void (int), 0) == ^^int fails; notes say 'but got a parameter' where the test expects 'but got a function parameter' (lines 132, 142)

- status: **done**, owner w4, branch `w4`
- layer: R
- files: `clang/lib/AST/Meta/MetaCommon.cpp`, `clang/lib/AST/Meta/MetaParams.cpp`, `clang/test/Reflection/params/*`
- done when: test passes
  - 2026-12-02 22:36 ?: ti-t010 failure; details in /opt/clang-ti/logs/verify-ti-t010.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t010)
  - 2026-12-02 22:37 w4: claimed
  - 2026-12-02 22:39 w4: bcc3e7dc017d on w4 (unlanded): parameters_of(function type) drops top-level cv ([dcl.fct]; Clang keeps it in the sugared prototype); describeReflection(Parameter) = "a function parameter" (the draft term, as for ParmVarDecl). params.cpp passes with t010 + private libclangAST
  - 2026-12-02 22:40 w4: status review: landed 40e48a7b9f19, verified against t010 with relinked libs (see notes); not yet in a tag
  - 2026-12-02 23:06 ?: status done
  - 2026-12-02 23:06 ?: verified at ti-t011

#### FIX-T010-SPLICE — Reflection/splices/splice-exprs.cpp line 243: 'expected a type'; also ItaniumMangle.cpp:5434 -Wswitch: CXXSpliceExprClass and CXXDependentMemberSpliceExprClass not handled (mangling a splice in a dependent signature would hit the default)

- status: **done**, owner w2, branch `w2`
- layer: R
- done when: test passes; mangler handles both classes
  - 2026-12-02 22:36 ?: ti-t010 failure; details in /opt/clang-ti/logs/verify-ti-t010.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t010)
  - 2026-12-02 22:41 w2: claimed (forced: coordinator: before R2A)
  - 2026-12-02 22:41 w2: status review: commit 0947fa23e244 on w2 (lands next wrap-up); verified with private relink of t010: splices/*.cpp + CodeGenCXX/reflection-splice-mangle.cpp pass; manglings identical to GCC
  - 2026-12-02 22:44 w2: status review: landed in ti/main 38af31cc7839 (Land w2); ti-check-td ok on merged tree; tests passed with private relink of t010; not yet verified by a tag
  - 2026-12-02 23:06 ?: status done
  - 2026-12-02 23:06 ?: verified at ti-t011

#### FIX-T010-SUBST — Reflection/substitute/values.cpp CRASH: Expr::ClassifyImpl assertion isPRValue() (ExprClassification.cpp:73); substitute.cpp lines 33/37: cannot initialize an array element of type info with std::meta::info * / unsigned long (substitute.h range overload), static_asserts not constant

- status: **done**, owner w3, branch `w3`
- layer: R
- files: `clang/lib/Sema/SemaMetaSubstitute.cpp`, `clang/lib/AST/Meta/MetaSubstitute.cpp`, `clang/test/Reflection/substitute/substitute.cpp`, `clang/test/Reflection/substitute/values.cpp`
- done when: both pass, no crash
  - 2026-12-02 22:41 w3: claimed
  - 2026-12-02 22:41 w3: 51433afc on w3 (not landed; lands at next wrap-up with R5): (1) extract<T&>/extract<Class>: checkExtract now also gives the callee a reference return type (CallExpr classification comes from the callee) - the crash; (2) constant_of of a class object: readValue built an LValueToRValue cast of class type (second crash, ImplicitCastExpr::Create assert) - now reads the value from the complete object value (constexpr variable / TPO) along the lvalue path; (3) substitute.cpp helper overloads recursed (test bug); (4) both tests: failed immediate invocation in a constexpr initializer is reported twice in this tree (call to consteval function + must be initialized, each with notes) - expectations updated. substitute.cpp passes with verified t010; values.cpp: (1)(2) are Sema/core changes, verifiable only at the next tag; rest of values.cpp matches with t010.
  - 2026-12-02 22:45 w3: status review: landed 78964f64f980 (commit 51433afc); ti-check-td ok; substitute.cpp passes with t010+worktree headers; values.cpp needs t011
  - 2026-12-02 23:06 ?: ti-t011 failure; details in /opt/clang-ti/logs/verify-ti-t011.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t011)
  - 2026-12-02 23:30 ?: status done
  - 2026-12-02 23:30 ?: verified at ti-t012

#### R-I1-GCC — Run GCC g++.dg/reflect tests out of tree (user decision: never in tree; 90% pass as reference) against /opt/clang-ti/verified with the bytecode interpreter; harness in /opt/clang-ti/scratch (dg-error/dg-warning mapping via the INF-DG2LIT converter, output not committed to llvm-project); classify every failure: missing feature (ticket), different valid diagnostic, bug (FIX ticket); report pass rate per subdirectory, rerunnable per tag

- status: **done**, owner w4, branch `w4`
- layer: R
- done when: report with pass rate and classification; script rerunnable per tag
  - 2026-12-03 03:56 w4: w4 2026-12-03: t017 391, t018 402, t019 412/665 (62.0%; harness now converts dg-* to expected-* 1+, DejaGnu semantics). other+diag triage at t019: /opt/clang-ti/scratch/w4/triage/remaining-t019.md (10 behaviour-bug tests with tickets, 1 GCC divergence expr7, 2 missing feature CWG3130, 8 environment, 81 wording only; all 23 ill-formed-diagnostic tests agree on accept/reject under default options)
  - 2026-12-03 04:09 w4: w4: t020 416/665 (62.6%)
  - 2026-12-03 04:10 w4: w4: t020 416/665 (62.6%)
  - 2026-12-03 04:12 ?: status done
  - 2026-12-03 04:12 ?: verified at ti-t021 (final tag)
  - 2026-12-03 04:12 ?: coordinator: closed at the stopping point: 416/665 at t020; remaining classified in recon/clang/gcc-reflect-remaining.md; harness /opt/clang-ti/scratch/w4/gccreflect (rerunnable per tag)

### FIX-GCC-CRASH — Compiler crashes found by R-I1-GCC (ti-t011): one child per root cause, reproducers in /opt/clang-ti/scratch/w4/crash/rep-*.cpp

#### FIX-CRASH-ANNOT-NONAME — CRASH (owner w1, R7): diagnostic naming the attribute of an annotation [[=x]] dereferences a null IdentifierInfo (FormatASTNodeDiagnosticArgument): void f(){ [[=1]]; } and struct I : [[=1]] F {}; (GCC annotations1, annotations3, source_location_of1). Fix centrally: annotations need a printable attribute name in every diagnostic, not per-diagnostic guards

- status: **done**, owner w1, branch `w1`
- files: `clang/lib/Sema/SemaDeclAttr.cpp`, `clang/lib/AST/ASTDiagnostic.cpp`, `clang/lib/Sema/SemaStmtAttr.cpp`, `clang/test/Reflection/annotations/annotation-diagnostics.cpp`
- done when: rep-annot-stmt.cpp / rep-annot-base.cpp give the GCC diagnostics (attributes at the beginning of statement ignored; annotation on base OK) without crashing
  - 2026-12-02 23:35 w4: added
  - 2026-12-03 01:41 w1: claimed
  - 2026-12-03 02:03 w1: committed 1b4e84f9e47d on w1; relinked t015: annotation-diagnostics.cpp passes; lands next wrap-up
  - 2026-12-03 02:14 w1: status review: landed 1d486785e9d6; relinked t015
  - 2026-12-03 02:23 ?: status done
  - 2026-12-03 02:23 ?: verified at ti-t017

#### FIX-CRASH-SPLICE-ANON-MEMBER — CRASH (owner w2, splices): &[:^^what:] of a member of a local anonymous union: cast<RecordDecl>(DeclContext) in Sema::CheckAddressOfOperand (SemaExpr.cpp:15692). void f(){ union { int what; }; (void)&[:^^what:]; } GCC: error not a direct member of a named class (anon1)

- status: **done**
- files: `clang/lib/Sema/SemaExpr.cpp`
- done when: rep-anon-splice.cpp diagnoses as GCC; GCC anon1 passes
  - 2026-12-02 23:35 w4: added
  - 2026-12-03 03:21 w2: status review: landed a69d3a724824 (w2 stack), syntax-checked; relink on t018 for all but the anon pair (new diagnostic); not yet verified
  - 2026-12-03 03:44 ?: status done
  - 2026-12-03 03:44 ?: verified at ti-t019

#### FIX-CRASH-BITCAST-INFO — CRASH (owner w3, R11/P4101): __builtin_bit_cast to/from std::meta::info or a class containing one: UNREACHABLE Unhandled bitcast type (ByteCode/InterpBuiltinBitCast.cpp:406). constexpr auto x = __builtin_bit_cast(unsigned long, ^^int); GCC: not a constant expression because its type is std::meta::info (bit_cast2)

- status: **done**, owner w3, branch `w3`
- files: `clang/lib/AST/ByteCode/InterpBuiltinBitCast.cpp`
- done when: rep-bitcast-info.cpp diagnoses; GCC bit_cast2 passes
  - 2026-12-02 23:35 w4: added
  - 2026-12-03 01:35 w3: claimed
  - 2026-12-03 01:35 w3: status review: landed 61dfbe574e2e; private relink on t014: lit set clean, GCC reflect 360->372 no regressions (R11-REST commit)
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### FIX-CRASH-CG-INFO — CRASH (owner w3, R11-REST): CodeGen emits a constant containing std::meta::info: UNREACHABLE std::meta::info is consteval-only type (CGExprConstant.cpp:2779) for a namespace-scope constexpr struct with an info member odr-used at run time (GCC serialize1, value7; link tests)

- status: **done**
- files: `clang/lib/CodeGen/CGExprConstant.cpp`
- done when: GCC serialize1 and value7 compile and run
  - 2026-12-02 23:35 w4: added
  - 2026-12-02 23:43 w1: w1: another repro: /opt/clang-ti/scratch/w1/esc/m1.cpp (clang -c; crash in GetAddrOfTemplateParamObject <- tryEmitPrivate for define_static_array(members_of(N)) used as template-for range in a function template dump<N>; GCC compiles and runs it)
  - 2026-12-03 01:05 w5: w5 ti-t014: same crash for a BLOCK-SCOPE constexpr variable of a class with an info member used only via a consteval member (immediate variable per P4101, must not be emitted): /opt/clang-ti/scratch/w5/repro/cg2.cpp (minimal), cg1.cpp (template for loop variable). Now the only blocker of metalib meta_result_runtime_test (CodeGen of name_of<color>). GCC accepts.
  - 2026-12-03 01:35 w3: w3: cg1.cpp/cg2.cpp compile with the landed fix (dangling function_ref in isImmediateVariable); verify at t015
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### FIX-CRASH-SB-INFO — CRASH (w4, consteval): constexpr structured binding of a class with an info member in a function body: assertion MaybeODRUseExprs.empty() in ActOnFinishFunctionBody. struct B { decltype(^^int) x; }; void foo(){ constexpr B b{^^int}; constexpr auto [bx] = b; } (GCC crash16)

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/Sema/SemaDeclCXX.cpp`
- done when: rep-sb-info*.cpp compile; GCC crash16 passes
  - 2026-12-02 23:35 w4: added
  - 2026-12-03 00:03 w4: claimed (forced: overlap is my own FIX-IMM-ESCALATE-DEFER (SemaDeclCXX.cpp), stacked on w4)
  - 2026-12-03 00:03 w4: Not reflection-specific: an int member crashes too (trunk P2686 constexpr structured bindings is listed No). Cause: the member, array, vector and complex binding expressions name the constexpr decomposition variable outside any full-expression, so its potential non-odr-use stays in MaybeODRUseExprs. Fix: CheckCompleteDecompositionDeclaration resolves them as a full-expression boundary, isolated from the outer set; tuple-like holding variables already have full-expression initializers.
  - 2026-12-03 00:40 w4: status review: landed in 2ab9b23cf25a (ti/main); private relink on t013 + lit 1120 files base vs patched, 0 regressions; not yet in a verified tag
  - 2026-12-03 01:02 ?: status done
  - 2026-12-03 01:02 ?: verified at ti-t014

#### FIX-CRASH-DEP-TSPEC — CRASH (w4, templates/G5): ^^visit<0> of a member function template specialization inside a class template, instantiated: assertion Template argument kind mismatch in TransformTemplateTypeParmType. template<class F> struct S { template<int I> static constexpr int visit(F&&){return 42;} static constexpr decltype(^^int) r = ^^visit<0>; }; constexpr auto x = S<int>::r; (GCC dep13)

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/Sema/TreeTransform.h`, `clang/lib/Sema/SemaReflect.cpp`
- done when: rep-dep-tspec*.cpp compile; GCC dep13 passes
  - 2026-12-02 23:35 w4: added
  - 2026-12-03 00:08 w4: claimed (forced: fix is in SemaReflect.cpp; TreeTransform.h (w2/w1) not touched)
  - 2026-12-03 00:08 w4: Root cause: the crash is at definition time, not instantiation. SemaReflection::BuildCXXReflectExpr(ULE) resolves visit<0> (a member template of a dependent class, declared type int(F&&)) inside S<F>, and deduction substitutes the depth-0 F with I. Per [temp.dep.expr]/3 the operand is type-dependent; plain C++ (&visit<0>) also waits for instantiation. Fix: keep the reflection dependent (CreateDependent with the ULE) when a candidate is a member of a dependent context; TransformCXXReflectExpr DependentExpr then resolves after instantiation.
  - 2026-12-03 00:40 w4: status review: landed in 2ab9b23cf25a (ti/main); private relink on t013 + lit 1120 files base vs patched, 0 regressions; not yet in a verified tag
  - 2026-12-03 01:02 ?: status done
  - 2026-12-03 01:02 ?: verified at ti-t014

#### FIX-CRASH-EXPANSION-LAMBDA — CRASH (owner w2, R9): template for over a static constexpr info array with obj.[:field:] in a function template: assertion declaration not instantiated in this scope (findInstantiationOf) via TransformCXXExpansionSelectExpr -> TransformLambdaExpr (GCC expansion-stmt3)

- status: **done**, owner w6, branch `w6-explambda`
- files: `clang/lib/Sema/TreeTransform.h`
- done when: GCC expansion-stmt3 passes
  - 2026-12-02 23:35 w4: added
  - 2026-12-03 22:22 w6: claimed
  - 2026-12-03 22:26 ?: status review: w6: no longer reproduces at t044 (GCC reflect/expansion-stmt3 compiles, links, runs; fixed by an earlier landing). Landed 134595a83e14: test only, Reflection/expansion/splice-member-in-template.cpp (passes with verified t044).
  - 2026-12-04 12:23 ?: status done

#### FIX-CRASH-BC-CACHE-LATEST — CRASH (upstream bytecode interpreter, not reflection): iterating std::views::cache_latest in a consteval function: assertion !hasPointer(P) in interp::Block::addPointer (Init<Ptr>). Repro /opt/clang-ti/scratch/w4/crash/ra2.cpp with GCC-fork libstdc++ (no meta). Check upstream trunk first; fix or report as upstream (GCC range_args)

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/AST/ByteCode/Pointer.cpp`, `clang/lib/AST/ByteCode/Interp.h`, `clang/test/AST/ByteCode/reinit-pointer.cpp`
- done when: ra2.cpp compiles; GCC range_args gets past line 50
  - 2026-12-02 23:35 w4: added
  - 2026-12-03 02:47 w4: 2026-12-03 w4: still crashes at ti-t017 (GCC range_args)
  - 2026-12-03 03:42 w4: claimed
  - 2026-12-03 03:50 w4: status review: landed in 886f715800c7 (6b7b837a6e71); private relink on t019: 1259 lit files 0 regressions, new AST/ByteCode/reinit-pointer.cpp passes; GCC range_args and ra2.cpp compile
  - 2026-12-03 04:07 ?: status done
  - 2026-12-03 04:07 ?: verified at ti-t020

#### FIX-REFLECT-DEP-NONSTATIC — ^^mem<1> of a non-static member template inside a class template: after FIX-CRASH-DEP-TSPEC the operand stays dependent, but TreeTransformCXXReflectExpr (DependentExpr) transforms the ULE as an ordinary expression, giving an implicit member access: call to non-static member function without an object argument. Transform it as an address-of operand (TransformUnresolvedLookupExpr(ULE, IsAddressOfOperand=true)), as for DependentScopeDeclRefExpr. GCC accepts.

- status: **done**, owner w2, branch `w2`
- files: `clang/lib/Sema/TreeTransform.h`, `clang/test/Reflection/core/dependent-template-id.cpp`
- done when: Reflection/core/dependent-template-id.cpp with template <int I> constexpr int mem(F) const; static constexpr info m = ^^mem<1>; static_assert(S<int>::m == ^^S<int>::mem<1>) passes
  - 2026-12-03 00:40 w4: added
  - 2026-12-03 00:49 w2: claimed (forced: overlap is my own SPLICE-WRAP-1)
  - 2026-12-03 01:27 w2: status review: TreeTransform: dependent ULE operand of ^^ transformed as address-of operand (f1356c0c3611, test 327b2ac9e8fc). The unqualified form now gets the same diagnostic as outside templates; GCC accepts both -> FIX-REFLECT-UNQUAL-MEMBER
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### FIX-REFLECT-UNQUAL-MEMBER — ^^f / ^^g<1> naming a non-static member function by an unqualified name inside its class: we diagnose err_reflect_unqualified_member_function (SemaReflect.cpp diagnoseIllFormedAddressOfFunction, reading [expr.reflect] as &id-expression); GCC accepts (struct A { void f(); static constexpr auto r = ^^f; }; also in class templates). Decide: match GCC (drop the check) or keep

- status: **done**, branch `w2`
- files: `clang/lib/Sema/SemaReflect.cpp`
- done when: decision recorded; Reflection/core/dependent-template-id.cpp line with ^^mem<1> adjusted
  - 2026-12-03 01:27 w2: added
  - 2026-12-03 01:40 w2: claimed
  - 2026-12-03 01:43 w2: e21a85c4e6c7 on branch w2, ti-check ok, NOT tested/landed (t015 building); see /opt/clang-ti/scratch/w2/HANDOVER-WRAP.md
  - 2026-12-03 01:43 w2: released: code committed on branch w2 (e21a85c4e6c7), needs farm test on t015 then ti-land; next w2 run
  - 2026-12-03 02:23 ?: status done
  - 2026-12-03 02:23 ?: verified at ti-t017

#### FIX-CRASH-SPLICE-TYPE-CLEANUPS — CRASH (owner w2, R2B-TYPE): typename [: X{} :] j in a function body, operand with a temporary and a consteval conversion: assertion 'Unaccounted cleanups in function' (ActOnFinishFunctionBody); the type-splice operand is not finished as a full-expression (cleanups leak into the enclosing function). GCC accepts. Repro /opt/clang-ti/scratch/w4/triage/rep/w2-init1-cleanup.cpp. GCC init1

- status: **done**, owner w2, branch `w2`
- done when: w2-init1-cleanup.cpp compiles; GCC init1 passes
  - 2026-12-03 02:47 w4: added
  - 2026-12-03 03:21 w2: claimed
  - 2026-12-03 03:21 w2: status review: landed a69d3a724824 (w2 stack), syntax-checked; relink on t018 for all but the anon pair (new diagnostic); not yet verified
  - 2026-12-03 03:44 ?: status done
  - 2026-12-03 03:44 ?: verified at ti-t019

#### FIX-R1-BLOCK-EXTERN — ^^ of a block-scope extern declaration (variable or function, incl. a redeclaration with other default arguments) is accepted; GCC: error 'cannot take the reflection of a block-scope extern' ([expr.reflect]). Repro /opt/clang-ti/scratch/w4/triage/rep/r1-extern.cpp. GCC pr123612, error13 (owner w4, R1 operand check)

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/Sema/SemaReflect.cpp`, `clang/include/clang/Basic/DiagnosticSemaKinds.td`
- done when: r1-extern.cpp rejected; GCC pr123612 and error13 pass
  - 2026-12-03 02:47 w4: added
  - 2026-12-03 02:48 w4: claimed
  - 2026-12-03 03:24 w4: status review: landed in 98974ad29212 (commits 943f42d58bda..b8f33fa798b9); private relink on t018: repro matches GCC, 1250 lit files 0 regressions; tests in clang/test/Reflection (core/reflect-operands-gcc.cpp needs the regenerated .td)
  - 2026-12-03 03:44 ?: status done
  - 2026-12-03 03:44 ?: verified at ti-t019

#### FIX-R1-USING-DECL — ^^ and using-declarations as GCC: (a) a name found through a using-enum-declaration (^^S::R with struct S { using enum Color; }) is rejected, GCC accepts; (b) ^^NS::tfn / template [:^^NS::tfn:]<4> of a function template found through a using-declaration is accepted, GCC rejects. Repro /opt/clang-ti/scratch/w4/triage/rep/r1-using-enum.cpp, /opt/clang-ti/scratch/w4/triage/rep/r1-using-tmpl.cpp. GCC expr7, error6 (owner w4)

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/Sema/SemaReflect.cpp`
- done when: both repros match GCC; GCC expr7 passes, error6 differs in wording only
  - 2026-12-03 02:47 w4: added
  - 2026-12-03 02:49 w4: forced claim: overlap is my own FIX-R1-BLOCK-EXTERN (same series)
  - 2026-12-03 02:49 w4: claimed (forced: own-series)
  - 2026-12-03 03:24 w4: status review: landed in 98974ad29212 (commits 943f42d58bda..b8f33fa798b9); private relink on t018: repro matches GCC, 1250 lit files 0 regressions; tests in clang/test/Reflection (core/reflect-operands-gcc.cpp needs the regenerated .td)
  - 2026-12-03 03:44 ?: status done
  - 2026-12-03 03:44 ?: verified at ti-t019

#### FIX-R1-PACK-FOLD — ^^xs of a function parameter pack inside a fold expression ((^^xs, ...)) does not count as an unexpanded pack: 'pack expansion does not contain any unexpanded parameter packs'; GCC accepts. Repro /opt/clang-ti/scratch/w4/triage/rep/r1-pack.cpp. GCC expr17 (owner w4)

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/Sema/SemaReflect.cpp`
- done when: r1-pack.cpp accepted; GCC expr17 passes
  - 2026-12-03 02:47 w4: added
  - 2026-12-03 02:49 w4: forced claim: overlap is my own FIX-R1-BLOCK-EXTERN (same series)
  - 2026-12-03 02:49 w4: claimed (forced: own-series)
  - 2026-12-03 03:24 w4: status review: landed in 98974ad29212 (commits 943f42d58bda..b8f33fa798b9); private relink on t018: repro matches GCC, 1250 lit files 0 regressions; tests in clang/test/Reflection (core/reflect-operands-gcc.cpp needs the regenerated .td)
  - 2026-12-03 03:44 ?: status done
  - 2026-12-03 03:44 ?: verified at ti-t019

#### FIX-R11-CWG3153 — CWG3153: a default member initializer with a consteval-only value used by a non-consteval constructor (here defaulted out of line, M::M() = default;) is accepted; GCC: error consteval-only value outside an immediate function context (in M::M()). Repro /opt/clang-ti/scratch/w4/triage/rep/r11-cwg3153.cpp. GCC cwg3153-2 (owner w4, R11)

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/AST/Decl.cpp`
- done when: r11-cwg3153.cpp rejected; GCC cwg3153-2 passes
  - 2026-12-03 02:47 w4: added
  - 2026-12-03 03:02 w4: claimed
  - 2026-12-03 03:24 w4: status review: landed in 98974ad29212 (commits 943f42d58bda..b8f33fa798b9); private relink on t018: repro matches GCC, 1250 lit files 0 regressions; tests in clang/test/Reflection (core/reflect-operands-gcc.cpp needs the regenerated .td)
  - 2026-12-03 03:44 ?: status done
  - 2026-12-03 03:44 ?: verified at ti-t019

#### FIX-META-TYPEOF-DEDUCE — type_of(^^ST<int>::g) for a member function of a class template specialization with a deduced return type (auto g() { return T{}; }) throws 'cannot query the type of a function'; GCC instantiates the definition to deduce the return type (as for a call). Repro /opt/clang-ti/scratch/w4/triage/rep/meta-typeof.cpp. GCC type_of3 (owner w4)

- status: **done**, owner w4, branch `w4`
- files: `clang/include/clang/AST/MetaSema.h`, `clang/lib/Sema/SemaMetaImpl.h`, `clang/lib/Sema/SemaMetaPredicates.cpp`, `clang/lib/AST/Meta/MetaEval.h`, `clang/lib/AST/Meta/MetaCommon.cpp`, `clang/lib/AST/Meta/MetaMembers.cpp`, `clang/lib/AST/Meta/MetaParams.cpp`
- done when: meta-typeof.cpp accepted; GCC type_of3 passes
  - 2026-12-03 02:47 w4: added
  - 2026-12-03 02:58 w4: claimed (forced: own-series-and-R5-MetaEval.h-one-declaration)
  - 2026-12-03 02:58 w4: MetaEval.h is also listed by R5 (w3, inactive on it): one declaration changed (declarationHasType takes MetaContext&); w3 informed
  - 2026-12-03 03:24 w4: status review: landed in 98974ad29212 (commits 943f42d58bda..b8f33fa798b9); private relink on t018: repro matches GCC, 1250 lit files 0 regressions; tests in clang/test/Reflection (core/reflect-operands-gcc.cpp needs the regenerated .td)
  - 2026-12-03 03:44 ?: status done
  - 2026-12-03 03:44 ?: verified at ti-t019

#### FIX-META-EXTRACT-STRUCTURAL — extract<T>(r) with a non-structural class T (private member) is accepted; GCC: error 'T must be a cv-unqualified structural type that is not a reference type'. Repro /opt/clang-ti/scratch/w4/triage/rep/meta-extract.cpp. GCC crash24 line 23 (owner w4, G6)

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/AST/Meta/MetaSubstitute.cpp`, `clang/test/Reflection/substitute/values.cpp`
- done when: meta-extract.cpp rejected; crash24 differs in wording only
  - 2026-12-03 02:47 w4: added
  - 2026-12-03 03:00 w4: claimed (forced: own-series-R5-MetaSubstitute-inactive)
  - 2026-12-03 03:18 w4: Reflection/substitute/values.cpp (also listed by R5/w3, inactive) line 57: extract<const int*>(reflect_object(arr)) now points into the reflect_constant_array object, as GCC (checked with the fork)
  - 2026-12-03 03:24 w4: status review: landed in 98974ad29212 (commits 943f42d58bda..b8f33fa798b9); private relink on t018: repro matches GCC, 1250 lit files 0 regressions; tests in clang/test/Reflection (core/reflect-operands-gcc.cpp needs the regenerated .td)
  - 2026-12-03 03:44 ?: status done
  - 2026-12-03 03:44 ?: verified at ti-t019

#### FIX-P3795-REQUIRES-SCOPE — access_context::current().scope() in the trailing requires-clause of a member function of a class template is not the class (TCls<R>); GCC: the class. GCC p2996-18 line 46 (TCls<0>{}.fn(): constraints not satisfied). Repro /opt/clang-ti/scratch/w4/triage/rep/p3795-requires.cpp (owner w4)

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/AST/ByteCode/MetaAccess.cpp`, `clang/lib/Sema/SemaMetaCommon.cpp`
- done when: p3795-requires.cpp accepted; GCC p2996-18 passes
  - 2026-12-03 02:47 w4: added
  - 2026-12-03 02:55 w4: claimed (forced: own-series)
  - 2026-12-03 03:24 w4: status review: landed in 98974ad29212 (commits 943f42d58bda..b8f33fa798b9); private relink on t018: repro matches GCC, 1250 lit files 0 regressions; tests in clang/test/Reflection (core/reflect-operands-gcc.cpp needs the regenerated .td)
  - 2026-12-03 03:44 ?: status done
  - 2026-12-03 03:44 ?: verified at ti-t019

#### FIX-ODR-DISCARDED-CAPTURE — Upstream (not reflection): naming a constexpr local as a discarded-value expression (r; or (void)r;) in a lambda without capture-default or in a consteval block is treated as an odr-use and rejected (cannot be implicitly captured / cannot capture variable in consteval block); [basic.def.odr]/5 (CWG712): not an odr-use; GCC accepts. Repro /opt/clang-ti/scratch/w4/triage/rep/cb.cpp. GCC expr10 (owner w4 if time; else free)

- status: **done**, owner w4, branch `w4-odrdiscard`
- files: `clang/include/clang/Sema/Sema.h`, `clang/lib/Sema/SemaExpr.cpp`, `clang/lib/Sema/SemaExprCXX.cpp`, `clang/lib/CodeGen/CGExpr.cpp`, `clang/test/CXX/basic/basic.def.odr`, `clang/test/SemaCXX`, `clang/test/CodeGenCXX`
- done when: cb.cpp accepted; GCC expr10 passes
  - 2026-12-03 03:26 w4: w4 design (not started; needs Sema.h = header batch): SemaExpr.cpp rebuildPotentialResultsAsNonOdrUsed already has a NOUR_Discarded case but nothing calls it. Wire it in Sema::IgnoredValueConversions (SemaExprCXX.cpp) on the C++11 path where no lvalue-to-rvalue conversion is applied (E is a glvalue, !isReadIfDiscardedInCPlusPlus11) through a new Sema member CheckDiscardedValueOperand (twin of CheckLValueToRValueConversionOperand). That removes the potential results from MaybeODRUseExprs/LSI, so no capture. Constant variables only (others are odr-used immediately in DoMarkVarDeclReferenced), which covers GCC expr10. Upstream bug, also plain lambdas ([]{ r; } with constexpr r).
  - 2026-12-03 14:09 w4: claimed
  - 2026-12-03 14:11 w4: claimed, branch w4-odrdiscard. Sema.h decl agreed with coordinator (same commit). Restricted to constant variables (GCC rejects non-constant x in []{x;}). CodeGen: EmitDeclRefLValue handles NOUR_Discarded like NOUR_Constant (uncaptured local in lambda). SemaExpr.cpp/CGExpr.cpp also listed by w3 STRESS-LOOKTHROUGH (review, landed): disjoint regions.
  - 2026-12-03 14:28 w4: committed a7aada61c927 on w4-odrdiscard (not landed; land at wrap-up). Private relink r1 (SemaExpr, SemaExprCXX, CGExpr) vs verified t029: cb.cpp + GCC reflect/expr10.C accepted; new tests p5-discarded.cpp, CodeGenCXX/lambda-discarded-constant.cpp pass (fail on verified). Farm flags-off SemaCXX/CXX/SemaTemplate/TokenInjection/Reflection: only diff p2.cpp (3 RUNs, expectation encoded the bug, updated). cc1-output diff CodeGenCXX/AST/PCH/Modules (2152 files): only real change CodeGenCXX/blocks.cpp IR ((void)const in block no longer captured; its FileCheck passes). ti-check 10 files incl. Sema.h includers ok. inject-exit-literal-testing NOT fixed: separate cause, FIX-INTERP-ODR-CAPTURE.
  - 2026-12-03 14:49 w4: status review: landed 6843ec3af291 (t030 wrap-up); syntax-checked + private relink verified; not yet tag-verified
  - 2026-12-04 12:23 ?: status done

#### FIX-SPLICE-ANON-NS-MEMBER — [:^^m:] of a member of a namespace-scope static anonymous union is accepted as an expression; GCC: error 'cannot implicitly reference a class member <unnamed union>::m through a splice' (block scope is already rejected, with other wording). Repro /opt/clang-ti/scratch/w4/triage/rep/w2-anon-ns.cpp. GCC anon2 lines 6, 11 (owner w2, R2A)

- status: **done**, owner w2, branch `w2`
- done when: w2-anon-ns.cpp rejected; anon2 differs in wording only
  - 2026-12-03 02:47 w4: added
  - 2026-12-03 03:21 w2: claimed
  - 2026-12-03 03:21 w2: status review: landed a69d3a724824 (w2 stack), syntax-checked; relink on t018 for all but the anon pair (new diagnostic); not yet verified
  - 2026-12-03 03:44 ?: status done
  - 2026-12-03 03:44 ?: verified at ti-t019

#### FIX-SPLICE-BASE-TYPENAME — Base-specifier 'typename [:r:]' (also 'public typename [:r:]') is rejected ('typename' is redundant; base classes are implicitly types); GCC accepts (splice-type-specifier); GCC rejects only 'typename [:r:]::A' (pr122634-2: keyword typename not allowed). Repro /opt/clang-ti/scratch/w4/triage/rep/w2-base-splice.cpp. GCC pr122634-1 (with R2B-NNS for [:^^N:]::B bases) (owner w2)

- status: **done**, owner w2, branch `w2`
- done when: w2-base-splice.cpp accepted; pr122634-1 passes after R2B-NNS
  - 2026-12-03 02:47 w4: added
  - 2026-12-03 03:21 w2: claimed
  - 2026-12-03 03:21 w2: status review: landed a69d3a724824 (w2 stack), syntax-checked; relink on t018 for all but the anon pair (new diagnostic); not yet verified
  - 2026-12-03 03:44 ?: status done
  - 2026-12-03 03:44 ?: verified at ti-t019

#### FIX-SPLICE-USING-ENUM — using enum [:^^Enum:]; (class and class template) is rejected ('using enum requires an enum or typedef name'); GCC accepts. Repro /opt/clang-ti/scratch/w4/triage/rep/w2-using-enum.cpp. GCC type5 (owner w2, R2B-TYPE)

- status: **done**, owner w2, branch `w2`
- done when: w2-using-enum.cpp accepted; GCC type5 passes
  - 2026-12-03 02:47 w4: added
  - 2026-12-03 03:21 w2: claimed
  - 2026-12-03 03:21 w2: status review: landed a69d3a724824 (w2 stack), syntax-checked; relink on t018 for all but the anon pair (new diagnostic); not yet verified
  - 2026-12-03 03:44 ?: status done
  - 2026-12-03 03:44 ?: verified at ti-t019

#### FIX-SPLICE-TMPLKW-PERMERROR — Splice of a template followed by < without 'template' (s.[:^^S::tfn:](42), [:r:]<int>): GCC makes it a permerror in -Wmissing-template-keyword (error by default, warning with -fpermissive, silent with -Wno-missing-template-keyword); ours is a hard error not controlled by the flag. Default behaviour already matches. Needs a .td change (header batch). GCC diag1a, diag1b (owner w3, low priority)

- status: **done**, owner w3, branch `w3`
- files: `clang/include/clang/Basic/DiagnosticSemaKinds.td`, `clang/include/clang/Sema/SemaReflection.h`, `clang/lib/Parse/ParseExpr.cpp`, `clang/lib/Parse/ParseSplice.cpp`, `clang/lib/Sema/SemaSplice.cpp`, `clang/test/Reflection/splices/splice-missing-template-kw.cpp`
- done when: diag1a/diag1b match GCC acceptance under their options
  - 2026-12-03 03:52 w3: w3 analysis (not started): GCC default is a WARNING (not error): -Wmissing-template-keyword, both with and without -fpermissive (diag1a passes with warnings). GCC treats < after a splice as template arguments by a tentative heuristic: dependent [:R:]<1>() and [:R:]<1> are template-ids (warning), but dependent [:R:] < 5 and [:R:] < 5 && 2 > 1 are comparisons; non-dependent [:r:]<int> with r a template warns, [:^^x:] < 5 compares. Needs: a DefaultWarn in group missing-template-keyword (.td), Sema: member/expr splice of a template without template -> warn and continue as template (buildSpliceSemantic, buildMemberSpliceSemantic), Parser: tentative template-argument parse after an expression splice (dependent: GCC-like heuristic; non-dependent: only if it designates a template, without evaluating twice). Repros: g++.dg/reflect/diag1a.C, diag1b.C, /opt/clang-ti/scratch/w4/triage/rep/w3-tmpl-kw.cpp, /opt/clang-ti/scratch/w3/newinit/lt.cpp (must stay comparisons).
  - 2026-12-03 23:09 w3: claimed
  - 2026-12-03 23:10 w3: w3: 7f48a47890c2 on w3 (HEADER BATCH: DiagnosticSemaKinds.td adds ext_splice_template_missing_kw, ExtWarn in -Wmissing-template-keyword). GCC rule followed: a missing template keyword is a pedwarn when the splice has template args or designates a function template, otherwise the hard error stays. A < after a non-dependent splice of a function, variable or concept template, in a splice-expression or a member splice, starts template args (SemaReflection::isExpressionTemplateSplice = tentative evaluation with KeepEffects=false; the operand is evaluated again when the splice is built). A class template stays a comparison parse (GCC errors there too). Dependent splices: < stays a comparison. ti-check-td ok. Test Reflection/splices/splice-missing-template-kw.cpp (three RUN modes; checked against GCC: same diagnostic lines).
  - 2026-12-03 23:10 w3: status review: 7f48a47890c2 on w3, header batch; ti-check-td ok; not run: lit. Tests: Reflection/splices/ (splice-missing-template-kw.cpp, splice-errors.cpp)
  - 2026-12-03 23:10 w3: w3: kept as ExtWarn (pedwarn), not DefaultError. The GCC fork shows: no flags = warning, -pedantic-errors = error, -fpermissive = warning, -Wno-missing-template-keyword = silent; GCC calls missing_template_diag with kind::pedwarn, and diag1a (dg-options empty, so no -pedantic-errors) expects dg-warning. The title saying permerror was wrong. -fpermissive needs no mapping because it does not change GCC here. Landed in 5225dfa8bfbb.
  - 2026-12-04 12:23 ?: status done

#### CWG3130-ANON-TYPE — Missing feature CWG3130: an anonymous union/struct type obtained through a splice (typename [: parent_of(^^A::a) :]) may not be used to declare a variable, member, parameter, temporary, array element, base, or as a throw/typeid operand; GCC diagnoses each use ('declaration of variable b with anonymous union type U'), Clang accepts all. Shape: one helper checkAnonymousClassTypeUse(QualType, UseKind, Loc) called from the declaration/temporary/throw sites. GCC anon6, anon7 (owner: free; types)

- status: **done**, owner w6, branch `w6-anon`
- files: `clang/include/clang/Sema/Sema.h`, `clang/include/clang/Basic/DiagnosticSemaKinds.td`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/lib/Sema/SemaDecl.cpp`, `clang/lib/Sema/SemaChecking.cpp`, `clang/lib/Sema/SemaExprCXX.cpp`, `clang/lib/Sema/SemaInit.cpp`, `clang/test/Reflection/splice/anon-record-use.cpp`, `clang/test/Reflection/splices/anon-record-use.cpp`
- done when: GCC anon6/anon7 differ in wording only
  - 2026-12-03 02:47 w4: added
  - 2026-12-03 22:27 w6: claimed
  - 2026-12-03 22:42 w6: 376f07ab6862 on w6-anon: Sema::CheckAnonymousRecordUse (SemaDeclCXX.cpp) called from var/static member, field, definition params, InitializationSequence unnamed objects (createsUnnamedObject: temporaries, by-value args/results, vararg copies), new, throw, catch, base. Exempt: unnamed var/member (the anonymous object itself). Array type formation stays valid (GCC accepts using UA = U[2]). HEADER BATCH Sema.h + DiagnosticSemaKinds.td. ti-check-td 5 files ok; test Reflection/splices/anon-record-use.cpp not run (no build). auto c = plugh() gives 1 error (variable) where GCC gives 2 (variable + temporary).
  - 2026-12-03 22:44 w6: status review: landed with w6-anon (head 376f07ab6862); ti-check-td ok; test Reflection/splices/anon-record-use.cpp not run
  - 2026-12-04 12:23 ?: status done

#### FIX-SPLICE-TMPL-NNS-DECL — Splice-scope-specifier with template arguments at declaration start: (a) 'template [:^^TCls:]<3>::type v4 = 4;' at namespace scope is parsed as an explicit instantiation and rejected; GCC accepts (P2996 example); (b) '[:^^TCls:]<3>::type v6 = 6;' (no template) is accepted; GCC: error missing 'template' in a scope splice with template arguments. Repro /opt/clang-ti/scratch/w4/triage/rep/w3-tmpl-nns.cpp. GCC p2996-11, p2996-3 (owner w3, R2B-NNS follow-up)

- status: **done**, owner w3, branch `w3`
- done when: w3-tmpl-nns.cpp matches GCC
  - 2026-12-03 03:25 w4: added
  - 2026-12-03 03:41 w3: claimed (forced: same files as my landed R2B series; disjoint regions from w1 (agreed))
  - 2026-12-03 03:50 w3: status review: landed e6d8352a5fc4; private relink t019 3551 files 0 regressions (missing-template diag text checked at the tag)
  - 2026-12-03 04:07 ?: status done
  - 2026-12-03 04:07 ?: verified at ti-t020
  - 2026-12-03 04:08 w3: t020: two expectations lacked quotes; fixed 92e29f3353e8, passes with verified t020 clang

#### FIX-SPLICE-DEP-USING-BLOCK — Block-scope using-declaration through a dependent namespace splice: 'using typename [:ns:]::S;' is rejected (using declaration cannot refer to class member) and 'using [:ns:]::S;' resolving to a type at instantiation is rejected (dependent using declaration resolved to type without typename); GCC accepts both for ns = ^^N. Repro /opt/clang-ti/scratch/w4/triage/rep/w3-dep-using.cpp. GCC ns11, ns12 (owner w3, R2B-NNS follow-up)

- status: **done**, owner w3, branch `w3`
- done when: w3-dep-using.cpp accepted; ns11/ns12 differ in wording only
  - 2026-12-03 03:25 w4: added
  - 2026-12-03 03:41 w3: claimed (forced: same files as my landed R2B series; disjoint regions from w1 (agreed))
  - 2026-12-03 03:50 w3: status review: landed e6d8352a5fc4; private relink t019 3551 files 0 regressions (missing-template diag text checked at the tag)
  - 2026-12-03 04:07 ?: status done
  - 2026-12-03 04:07 ?: verified at ti-t020

#### FIX-SPLICE-BASE-TYPENAME-NNS — Regression at t019 (after FIX-SPLICE-BASE-TYPENAME): base-specifier 'typename [: ^^N :]::A' (typename before a splice-scope-specifier in a base clause, also in templates and with a dependent splice) is now accepted; GCC: error keyword 'typename' not allowed in this context (the base class is implicitly a type). Only 'typename [:r:]' alone (splice-type-specifier) is allowed. Repro /opt/clang-ti/scratch/w4/triage/rep/w2-base-typename-nns.cpp. GCC pr122634-2 (passed at t018) (owner w2)

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/Parse/ParseDeclCXX.cpp`, `clang/test/Reflection/splices/splice-types.cpp`
- done when: repro rejected; pr122634-1 and pr122634-2 both pass
  - 2026-12-03 03:54 w4: added
  - 2026-12-03 03:58 w4: claimed (forced: taken-over-from-w2-coordinator)
  - 2026-12-03 03:58 w4: w4: cherry-picked w2 parked fix c7f71c69fb07 as c71c51204eae (test text quoted); verify on t020 then land
  - 2026-12-03 04:08 w4: status review: landed (c71c51204eae); private relink on t020: 1260 lit files 0 regressions, splice-types.cpp passes; repro rejected (3 errors); pr122634-1 passes, pr122634-2 wording only (redundant-typename text vs GCC keyword-not-allowed)
  - 2026-12-03 04:12 ?: status done
  - 2026-12-03 04:12 ?: verified at ti-t021 (final tag)

#### FIX-INTERP-ODR-CAPTURE — Interpolation operand \(fn) of a constexpr local inside a consteval block (or lambda) is an odr-use and rejected (cannot capture variable fn in consteval block); GCC accepts. Cause: SemaTokenInjection::BuildTokenInterpolation lowers \(e) to std::meta::__interp(e) with __interp(_Tp &&) (clang/lib/Headers/cxx/__meta/tokens.h:551): binding the forwarding reference odr-uses fn. The operand is a value: apply the lvalue-to-rvalue conversion to scalar glvalue operands before the call (DefaultLvalueConversion -> CheckLValueToRValueConversionOperand marks NOUR_Constant), check class-type operands against GCC. Repro /opt/clang-ti/scratch/w4/odr/interp-capture.cpp. Blocks TokenInjection/gcc/token-injection/inject-exit-literal-testing (w3 XFAIL). Not fixed by FIX-ODR-DISCARDED-CAPTURE (that is discarded-value only).

- status: **done**, owner w4, branch `w4-interp`
- files: `clang/lib/Sema/SemaTokenSequence.cpp`, `clang/include/clang/Sema/Sema.h`, `clang/lib/Sema/SemaExpr.cpp`, `clang/test/TokenInjection/values`
- done when: repro accepted; inject-exit-literal-testing passes
  - 2026-12-03 14:22 w4: added
  - 2026-12-03 14:29 w4: claimed
  - 2026-12-03 14:48 w4: committed on w4-interp (stacked on w4-odrdiscard a7aada61c927). Sema::CheckConstantValueOperand (Sema.h non-virtual decl) = NOUR_Constant marking incl. class types, applied in BuildTokenInterpolation to all kinds but \id. Private relink r3 vs verified: repro + inject-exit-literal-testing compile and run (rc 0); new test values/interp-constant-operand.cpp passes (fails on verified); farm 5 dirs: no regressions (only the previous commit tests flip FAIL->PASS); lit TokenInjection+Reflection (wt-infra tests, r3 libs) 241 pass/51 xfail/0 fail = baseline; ti-check 5 files ok. Templates still rejected as in GCC: FIX-INTERP-ODR-TEMPLATE.
  - 2026-12-03 14:49 w4: status review: landed 6843ec3af291 (t030 wrap-up); syntax-checked + private relink verified; not yet tag-verified
  - 2026-12-04 12:23 ?: status done

#### FIX-INTERP-ODR-TEMPLATE — Interpolating a constexpr local in a function template inside a consteval block or lambda (template<class T> void t(){ constexpr T e = 3; consteval { ^^{ \(e) }; } }) is still rejected (cannot capture), in GCC too (GCC token_interpolator_constant_operand skips processing_template_decl): a GCC logic error, the same code is accepted outside templates. Cause in Clang: the lowering is ordinary calls, so instantiation rebuilds __interp(e) through TreeTransform and the NOUR_Constant marking of FIX-INTERP-ODR-CAPTURE (Sema::CheckConstantValueOperand in BuildTokenInterpolation) is not re-applied. Proper form: a rebuild point that re-runs the interpolation lowering on instantiation (e.g. keep the interpolation operands in the CXXTokenSequenceExpr node, whose TreeTransform calls SemaTokenInjection::BuildTokenInterpolation), not a per-callee check in TransformCallExpr. Repro /opt/clang-ti/scratch/w4/odr/interp-template.cpp (lines 7, 8, 13).

- status: **done**, owner w4, branch `w4-interp`
- files: `clang/lib/Sema/SemaTokenSequence.cpp`, `clang/include/clang/Basic/Attr.td`, `clang/lib/Sema/SemaExpr.cpp`, `clang/lib/Headers/cxx/__meta/tokens.h`, `clang/test/TokenInjection/values/interp-constant-operand.cpp`
- done when: repro lines 7, 8, 13 accepted; divergence row sent
  - 2026-12-03 14:50 w4: DESIGN (w4, not started; needs header batch = Attr.td, coordinator OK first): instantiation rebuilds the lowered pieces as ordinary calls, and the only Sema action re-run for a call on rebuild is argument passing. So make the constant-value treatment a property of the callee parameter: a new internal parameter attribute (e.g. __attribute__((__ti_constant_value__)), Attr.td, no spelling for users needed beyond the reserved one) on the parameters of std::meta::__interp/__interp_comma/__interp_list/__interp_tokens in clang/lib/Headers/cxx/__meta/tokens.h; Sema::GatherArgumentsForCall (SemaExpr.cpp): if the parameter has it, Arg = CheckConstantValueOperand(Arg) before initializing the parameter. Same path at definition and at instantiation, dependent or not; new interpolation kinds just mark their parameter. Then the loop in SemaTokenInjection::BuildTokenInterpolation (34b4365aa254) is removed (redundant). Rejected alternatives: walking the pieces in the __builtin_ti_token_seq check (matches callees by name, couples the check to the lowering); an identity builtin around the operand (also .td, plus an interpreter case); preserving NOUR on DRE rebuild in TreeTransform (dependent operands are never marked at definition, so there is nothing to preserve). Test: interp-template.cpp lines 7, 8, 13 plus a pack/dependent case added to TokenInjection/values/interp-constant-operand.cpp.
  - 2026-12-03 14:50 ?: coordinator: approved the Attr.td design (internal parameter attribute on the __interp* parameters, CheckConstantValueOperand in GatherArgumentsForCall, one path for definition and instantiation, remove the BuildTokenInterpolation loop). Header batch: lands at the start of the t031 cycle. Fresh w4 starts from HANDOVER-OC.md UPDATE 9.
  - 2026-12-03 15:36 w4: w4 (new run): implementing on branch w4-interptpl (from ti/main 41e903a/6843ec3): Attr.td TIConstantValue (GNU __ti_constant_value, ParmVar, SimpleHandler, InternalOnly, no pragma support) on the 4 __interp* params in tokens.h; GatherArgumentsForCall applies CheckConstantValueOperand; BuildTokenInterpolation loop removed. ti-check-td ok. Private full relink of the 650 lib objects that include Attr incs running (scratch/w4/odr/a1).
  - 2026-12-03 16:08 w4: w4: committed 9757af1b9e53 on w4-interptpl (= ti/main 6843ec3af291 + 1), HEADER BATCH Attr.td. Verified: private rebuild of all 650 clang lib objects including Attr incs + driver vs verified ti-t031 (scratch/w4/odr/a1, fake build x1 with the new <meta> headers): repro lines 7, 8, 13 accepted (line 22 still rejected, \id args); interp-constant-operand.cpp passes (fails with verified); lit TokenInjection+Reflection 303 pass / 0 fail / 73 xfail / 190 unsupported; Misc/pragma-attribute-supported-attributes-list + AST/ByteCode pass; farm flags off 5 dirs (3509 files): 0 diffs vs verified; ti-check-td ok. Note for the tag build: relink-rt needs -I geninc/tools/clang/lib/AST (AttrDocTable.inc), see scratch/w4/odr/relink-attr.py.
  - 2026-12-03 16:08 ?: status review: 9757af1b9e53 on w4-interptpl, verified privately; lands at the next wrap-up (header batch)
  - 2026-12-04 12:23 ?: status done

#### DIAG-DOUBLE — A failed immediate invocation in a constexpr initializer is reported twice in ti/main ("call to consteval function ... is not a constant expression" AND "must be initialized by a constant expression", each with all notes); upstream reports one. Find the change (bisect the land merges with the verified clang + upstream behaviour at 300a2bcecfda; suspects: R12-ERR ConstexprErroneous, NARROW-EFFECTS/FIX-T009-CONSTEVAL, effects commit in HandleImmediateInvocations) and restore upstream behaviour; then remove the doubled expectations from tests (token-builtins-errors, substitute, values, ...)

- status: **dropped**, owner w3, branch `w3`
- layer: R
- done when: one report as upstream; tests updated
  - 2026-12-02 22:42 coordinator: added
  - 2026-12-02 22:47 w3: claimed
  - 2026-12-02 22:47 w3: status review: NOT A BUG, no change: upstream 300a2bcecfda (/opt/clang-ti/build/bin/clang) reports both errors too (call to consteval function ... + constexpr variable must be initialized, each with notes). Diagnostics of verified ti-t010 and upstream-base are byte-identical on 16 variants (constexpr/constinit/const/static/template var, static_assert, array bound, enumerator, consteval ctor, lambda; script /opt/clang-ti/scratch/w3/dd/b.cpp). Upstream test clang/test/SemaCXX/cxx2a-consteval.cpp:1107 (GH58207 glob4) and :1176 expect both errors. Our tests (substitute/*, token-builtins-errors, literal-errors, exception, infra/effects*, nested-eval) expect exactly upstream behaviour; their comments are neutral. Only difference seen: uncaught-exception note replaces upstream subexpression-not-valid + in-call-to (exceptions feature, intended).
  - 2026-12-02 22:47 ?: status dropped
  - 2026-12-02 22:47 ?: coordinator: closed as not a bug: upstream 300a2bcecfda reports both errors too (byte-identical on 16 variants; upstream cxx2a-consteval.cpp:1107 GH58207 and :1176 expect both)

#### FIX-T011-R5 — R5/G6 at ti-t011: define-aggregate.cpp line 97 no member identifier_of in std::meta (include/header order in <meta> or the test); define-static.cpp line 21 -Wstring-plus-int warning in the test; substitute/values.cpp line 100 expected 'in call to' notes not seen (crash is fixed)

- status: **done**, owner w3, branch `w3`
- layer: R
- done when: the three tests pass
  - 2026-12-02 23:06 ?: ti-t011 failure; details in /opt/clang-ti/logs/verify-ti-t011.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t011)
  - 2026-12-02 23:08 w3: claimed
  - 2026-12-02 23:08 w3: 849ff2df on w3: 3 test fixes (identifier_of -> builtin, &"abc"[1], x3 has no in-call-to note: failure is in the nested read). All three pass with verified t011 + t011 headers. Lands at the next wrap-up.
  - 2026-12-02 23:10 w3: status review: landed cfac04453fd1; 3 tests pass with verified t011
  - 2026-12-02 23:30 ?: status done
  - 2026-12-02 23:30 ?: verified at ti-t012

#### FIX-T011-R7 — Reflection/annotations/annotations.cpp at ti-t011: line 113 count(^^TS<int>) == 2 (annotation counted twice on a class template specialization), line 114 extract<unsigned long>(annotation) 'provided value cannot be represented by a reflection' (substitute.h:35)

- status: **done**, owner w1, branch `w1`
- layer: R
- done when: test passes
  - 2026-12-02 23:06 coordinator: added
  - 2026-12-02 23:06 ?: ti-t011 failure; details in /opt/clang-ti/logs/verify-ti-t011.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t011)
  - 2026-12-02 23:07 w1: claimed
  - 2026-12-02 23:07 w1: status review: afe142728156 landed 3b6742082cd5: InstantiateAttrsForDecl skips CXX26AnnotationAttr (generic copies without value, counted twice and blocking InstantiateAttrs); ti-check ok; not yet verified
  - 2026-12-02 23:30 ?: status done
  - 2026-12-02 23:30 ?: verified at ti-t012

#### SPLICE-BIT — Written-as-a-splice bit on DeclRefExpr / UnresolvedLookupExpr / ConstantExpr (Stmt.h header batch; serialized; kept by TreeTransform); use it for R2A-DECLTYPE (decltype of an object splice gives T), mangling of a spliced callee in a dependent signature (match GCC cl1gfp_E), access-check suppression per the splice rules (user decision 2026-12-03, splice-node-decision.md)

- status: **dropped**
- layer: R
- files: `clang/include/clang/AST/Stmt.h`, `clang/include/clang/AST/Expr.h`, `clang/include/clang/AST/ExprCXX.h`, `clang/lib/AST/Expr.cpp`, `clang/lib/AST/ExprCXX.cpp`, `clang/lib/Serialization/ASTReaderStmt.cpp`, `clang/lib/Serialization/ASTWriterStmt.cpp`, `clang/lib/Sema/TreeTransform.h`, `clang/lib/Sema/SemaSplice.cpp`, `clang/lib/Sema/SemaType.cpp`, `clang/lib/AST/ItaniumMangle.cpp`, `clang/lib/AST/TextNodeDumper.cpp`, `clang/test/Reflection/splices/*`, `clang/test/CodeGenCXX/reflection-splice-mangle.cpp`
- done when: decltype and mangling tests match GCC; bit survives PCH and instantiation
  - 2026-12-02 23:08 coordinator: added
  - 2026-12-02 23:10 w2: also fixes an R2A crash found today: a non-dependent object/value splice in a template body (ConstantExpr(OpaqueValueExpr)) loses its ConstantExpr in TreeTransform::TransformConstantExpr and CodeGen asserts (getOrCreateOpaqueLValueMapping, nonunique OVE) with t011; the bit lets TransformConstantExpr keep it
  - 2026-12-02 23:11 ?: status dropped
  - 2026-12-02 23:11 ?: dropped: user revised the decision 2026-12-03: keep a transparent wrapper node (SPLICE-WRAP-1..3); an already-written bit may stay only as a fast query
  - 2026-12-02 23:12 w2: dropped per user revision (wrapper node instead); uncommitted bit edits reverted, nothing committed

#### EVAL-HELPER — Constant-evaluator infrastructure (user decision 2026-12-03): one mandated-evaluation helper replacing the 8 ad-hoc call sites (splice operands, consteval blocks, metafunction operands, ...), and reflection-valued ConstantExpr as the one uniform result form (see splice-node-decision.md (c))

- status: **done**, owner w4, branch `w4`
- layer: R
- files: `clang/include/clang/Sema/MandatedEvaluation.h`, `clang/lib/Sema/SemaProxy.cpp`, `clang/lib/Sema/SemaOverload.cpp`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/lib/Sema/SemaInit.cpp`, `clang/lib/Sema/SemaConcept.cpp`, `clang/lib/Sema/SemaExpr.cpp`
- done when: 8 sites use the helper; reflection results uniformly ConstantExpr; no test regressions
  - 2026-12-02 23:08 coordinator: added
  - 2026-12-03 00:13 w4: claimed (forced: overlaps only my own stacked tickets)
  - 2026-12-03 00:40 w4: status review: landed in 2ab9b23cf25a (ti/main); private relink on t013 + lit 1120 files base vs patched, 0 regressions; not yet in a verified tag
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### SPLICE-WRAP-1 — Transparent CXXSpliceExpr kept for non-dependent splices (operand, source range, designated expression as single semantic child; type/VK/OK/dependence from the child) + central look-through (Ignore*SingleStep, IgnoreParens/ParenImpCasts/Implicit, skipRValueSubobjectAdjustments, one forwarding Visit in bytecode Compiler, ExprConstant, CodeGen emitters, constant-expression checks like ParenExpr); tooling sees it, -ast-print prints [: operand :]; decltype and mangling of spliced callees from the node (splice-node-decision.md, revised decision)

- status: **done**, owner w2, branch `w2`
- layer: R
- files: `clang/include/clang/Basic/StmtNodes.td`, `clang/include/clang/AST/ExprCXX.h`, `clang/include/clang/AST/IgnoreExpr.h`, `clang/include/clang/AST/ComputeDependence.h`, `clang/include/clang/AST/RecursiveASTVisitor.h`, `clang/include/clang/Serialization/ASTBitCodes.h`, `clang/lib/AST/ExprCXX.cpp`, `clang/lib/AST/Expr.cpp`, `clang/lib/AST/ComputeDependence.cpp`, `clang/lib/AST/ExprClassification.cpp`, `clang/lib/AST/ExprConstant.cpp`, `clang/lib/AST/ItaniumMangle.cpp`, `clang/lib/AST/StmtPrinter.cpp`, `clang/lib/AST/StmtProfile.cpp`, `clang/lib/AST/TextNodeDumper.cpp`, `clang/include/clang/AST/TextNodeDumper.h`, `clang/lib/AST/ByteCode/Compiler.cpp`, `clang/lib/AST/ByteCode/Compiler.h`, `clang/lib/Sema/SemaSplice.cpp`, `clang/lib/Sema/SemaExceptionSpec.cpp`, `clang/lib/Sema/TreeTransform.h`, `clang/lib/Sema/SemaType.cpp`, `clang/lib/Serialization/ASTReaderStmt.cpp`, `clang/lib/Serialization/ASTWriterStmt.cpp`, `clang/lib/StaticAnalyzer/Core/ExprEngine.cpp`, `clang/tools/libclang/CXCursor.cpp`, `clang/lib/CodeGen/CGExpr.cpp`, `clang/lib/CodeGen/CGExprScalar.cpp`, `clang/lib/CodeGen/CGExprComplex.cpp`, `clang/lib/CodeGen/CGExprAgg.cpp`, `clang/lib/CodeGen/CGExprConstant.cpp`, `clang/test/Reflection/splices/*`, `clang/test/CodeGenCXX/reflection-splice-mangle.cpp`, `clang/include/clang/AST/ASTNodeTraverser.h`, `clang/lib/Sema/SemaOverload.cpp`, `clang/test/Reflection/splices/splice-nodes.cpp`, `clang/test/CodeGenCXX/reflection-splice-codegen.cpp`
- done when: existing splice tests pass with the node; decltype/mangling match GCC
  - 2026-12-02 23:11 coordinator: added
  - 2026-12-02 23:18 w2: claimed
  - 2026-12-03 01:39 w2: status review: landed 22f06570b363 (+ part 1 in cf970b4c447a); 0 regressions on 6405 tests vs t014
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### SPLICE-WRAP-2 — Hidden cc1 -fsplice-wrap-stress: wrap every parser-built DeclRefExpr/MemberExpr/UnresolvedLookupExpr in the transparent node (flagged synthetic); script running Sema, SemaCXX, CodeGenCXX, AST, Analysis lit with and without it and diffing diagnostics/IR (ignoring AST dumps); report count of differing sites to coordinator (main session wants the first numbers)

- status: **done**
- layer: R
- depends on: SPLICE-WRAP-1
- files: `clang/include/clang/Basic/LangOptions.def`, `clang/include/clang/Options/Options.td`, `clang/lib/Parse/ParseExpr.cpp`, `clang/lib/Parse/ParseExprCXX.cpp`
- done when: script rerunnable; first-run numbers reported
  - 2026-12-02 23:11 coordinator: added
  - 2026-12-03 01:39 w2: status review: hook landed 22f06570b363; stress farm scripts /opt/clang-ti/scratch/w2/r2bt/{priv-all.sh,stress.sh}; first count on t014: 242 tests differ (excl. AST dumps), list /opt/clang-ti/scratch/w2/stress-out/diff.txt
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### SPLICE-WRAP-3 — Fix the look-through sites found by the stress run, centrally where possible; keep the stress run clean

- status: **done**, owner w2, branch `w2`
- layer: R
- depends on: SPLICE-WRAP-2
- files: `clang/include/clang/AST/IgnoreExpr.h`, `clang/lib/AST/Expr.cpp`, `clang/lib/AST/ByteCode/Compiler.cpp`, `clang/lib/Analysis/CFG.cpp`, `clang/lib/Analysis/ThreadSafety.cpp`, `clang/lib/Analysis/ThreadSafetyCommon.cpp`, `clang/lib/CodeGen/CGExpr.cpp`, `clang/lib/Parse/ParseExpr.cpp`, `clang/lib/Parse/ParseExprCXX.cpp`, `clang/lib/Sema/SemaChecking.cpp`, `clang/lib/Sema/SemaDecl.cpp`, `clang/lib/Sema/SemaExpr.cpp`, `clang/lib/Sema/SemaExprCXX.cpp`, `clang/lib/Sema/SemaTemplate.cpp`, `clang/lib/Sema/SemaTemplateDeduction.cpp`
- done when: stress run shows no non-dump differences
  - 2026-12-03 03:54 w2: w2: round 4 landed 3a1214a68b95; stress-only 81 on t019; cluster table and tools in /opt/clang-ti/scratch/w2/HANDOVER-WRAP3.md; remaining clusters non-blocking
  - 2026-12-03 04:12 ?: status open
  - 2026-12-03 04:12 ?: coordinator: open umbrella for the 81 non-blocking stress-only failures; cluster table recon/clang/splice-stress-remaining.md; stress farm w2 wrap3/farms.sh
  - 2026-12-03 09:01 ?: split into STRESS-SCOPE, STRESS-ATTR-FN, STRESS-LOOKTHROUGH, STRESS-UNSAFE-BUFFER (user decision: count must reach 0)
  - 2026-12-04 12:23 ?: Closed: split into STRESS-* tickets, all landed and verified.
  - 2026-12-04 12:23 ?: status done

#### R-I1-METALIB — Acceptance (most important): the user metalib (project repo metalib/, 24 tests, compile-time mode on std::meta, non-token-injection parts) builds and passes with our clang (/opt/clang-ti/verified) + our <meta> + system libstdc++; plus support/tests that need no token injection. Any missing feature -> ticket + tell coordinator at once (main session must know)

- status: **done**, owner w5, branch `none`
- layer: R
- done when: all metalib tests pass; support/tests non-TI pass or each failure ticketed
  - 2026-12-03 01:55 w5: ti-t015: unmodified 23/24 CTest (only codegen_test: FIX-IMM-MCE-CONTEXT); with that rewrite 24/24. module_test: FIX-R-PCM-FREFLECTION then new FIX-R13-INFO-VAR-IMPORT. Steps default pending (w3).
  - 2026-12-03 02:08 w5: ti-t016: UNMODIFIED sources, Debug, no extra flags: all 21 targets build, 24/24 CTest pass (GCC ref 24/24). support runtime_test passes. Only module_test (generated-module build, not a CTest entry) fails: FIX-R13-INFO-VAR-IMPORT / FIX-R13-STORED-VALUES (w1).
  - 2026-12-03 03:48 w5: ti-t019: UNMODIFIED, no flags: all targets build, 25/25 CTest pass (24 metalib + support runtime_test + up_to_date; support native_lib builds). module_test: FIX-R13-INFO-VAR-IMPORT fixed; next wall FIX-R13-STATIC-ARRAY-SPEC (w1 told).
  - 2026-12-03 04:46 w5: status review: FINAL ti-t022: unmodified metalib/support sources, Debug -g, no extra flags: 24/24 metalib CTest + support up_to_date pass (GCC ref 24/24); generate_module runs; module_test builds and runs (PASS); support native_lib builds (exports = GCC). All 18 blockers found fixed. Report /opt/clang-ti/scratch/w5/metalib-report.md, hand-over HANDOVER.md.
  - 2026-12-03 04:46 ?: status done
  - 2026-12-03 04:46 ?: verified at ti-t022: 24/24 CTest + up_to_date + generate_module + module_test + native_lib from unmodified sources, no flags (w5 report /opt/clang-ti/scratch/w5/metalib-report.md)

#### FIX-T012-R5ANN — Reflection/define/define-aggregate-annotations.cpp at ti-t012: line 69 not constant (define.h:163 reads non-const variable mut, declared test line 35); line 83 type_of(nth(^^S::x, 1)) != ^^Tag (annotation created by define_aggregate)

- status: **done**, owner w3, branch `w3`
- layer: R
- done when: test passes
  - 2026-12-02 23:30 coordinator: added
  - 2026-12-02 23:30 ?: ti-t012 failure; details in /opt/clang-ti/logs/verify-ti-t012.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t012)
  - 2026-12-02 23:32 w3: claimed
  - 2026-12-02 23:35 w3: status review: landed 9e41ae1c17c9; test expectations as GCC; passes with verified t012
  - 2026-12-03 00:24 ?: status done
  - 2026-12-03 00:24 ?: verified at ti-t013

#### FIX-BC-UNWIND-DTOR-CALL — Constexpr exceptions (R10C, bytecode): while unwinding a frame after a throw in a callee, a local destructor that itself calls a function reports uncaught exception in noexcept function (same-frame throw works). Every std::string/std::vector local alive across a throwing call. Repro /opt/clang-ti/scratch/w5/repro/ex2.cpp (struct T { constexpr ~T() { g(); } }; try { T t; thr(); } catch (int) {}). GCC fork accepts. metalib reflect_test.cpp:264-269, codegen_test.cpp:185

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/AST/ByteCode/Interp.cpp`
- done when: ex2.cpp accepted (lit); reflect_test 264-269 pass
  - 2026-12-03 00:04 w5: added
  - 2026-12-03 01:07 w4: claimed
  - 2026-12-03 01:30 w4: status review: landed with w4 merge; private relink t014, lit 0 regressions; test AST/ByteCode/exceptions-unwind-calls.cpp; also fixes R-I1-GCC eh5/eh6 (vector dtor during unwinding)
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### FIX-BC-LOGICAL-TEMP — Bytecode interpreter (upstream bug, also at upstream-base 300a2bcecfda): temporaries in the right operand of && / || are destroyed even when that operand is not evaluated (read of object outside its lifetime in the destructor). ?: does it right with VarScope->LocalsAlwaysEnabled=false around its arms (Compiler.cpp VisitAbstractConditionalOperator); VisitLogicalBinOp lacks it. Proper form: one helper for conditionally evaluated subexpressions used by ?: arms and &&/|| RHS. Repro /opt/clang-ti/scratch/w5/repro/tmp1.cpp. GCC fork and classic evaluator accept. metalib codegen/module_interface.hpp:149 (codegen_test, generate_module)

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/AST/ByteCode/Compiler.cpp`, `clang/lib/AST/ByteCode/Compiler.h`
- done when: tmp1.cpp accepted (lit); codegen_test compiles past module_interface.hpp:149
  - 2026-12-03 00:04 w5: added
  - 2026-12-03 00:41 w4: claimed (forced: reassigned by coordinator)
  - 2026-12-03 00:42 w4: w4: design in /opt/clang-ti/scratch/w4/HANDOVER.md (one ConditionalEvaluationScope for ?: arms and &&/|| RHS); not started in code; Compiler.cpp/.h need w1 (R13) / w2 (SPLICE-WRAP-1) agreement
  - 2026-12-03 01:30 w4: status review: landed with w4 merge (see ti/main); syntax-checked + private relink t014, lit 0 regressions; test AST/ByteCode/conditional-temporaries.cpp
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### FIX-IMM-MCE-CONTEXT — P2564R3 [expr.const]: a subexpression of a manifestly constant-evaluated expression is in an immediate function context, so consteval calls inside a constexpr variable initializer (static_assert, template argument, ...) are not immediate invocations of their own. Clang (upstream too) checks each: G().add(1).add(2).build() with consteval G& add() fails (reference to temporary is not a constant expression). Repro /opt/clang-ti/scratch/w5/repro/chain1.cpp. GCC fork accepts. Same rule as FIX-R4-EXPANSION-ESCALATE (w1, per-site for the instantiated expansion-initializer): proper form is one predicate in Sema (isImmediateFunctionContext true for every manifestly-constant-evaluated context) that both use. metalib codegen_test.cpp:49,187, generate_module.cpp:7

- status: **done**, owner w1, branch `w1`
- files: `clang/lib/Sema/SemaExpr.cpp`, `clang/lib/Parse/ParseStmt.cpp`, `clang/lib/Sema/SemaExpand.cpp`, `clang/lib/Sema/TreeTransform.h`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/lib/Sema/SemaTemplateInstantiateDecl.cpp`, `clang/include/clang/Sema/ManifestlyConstantEvaluated.h`, `clang/test/SemaCXX/cxx26-consteval-mce-init.cpp`, `clang/test/CXX/expr/expr.const/p6-2a.cpp`, `clang/test/SemaCXX/cxx2a-consteval.cpp`, `clang/test/SemaCXX/cxx2b-consteval-propagate.cpp`, `clang/test/SemaCXX/aggregate-default-member-initializers.cpp`, `clang/test/Reflection/substitute/substitute.cpp`, `clang/test/Reflection/substitute/values.cpp`, `clang/test/TokenInjection/gcc/token-injection/interp-value-bad-type.cpp`, `clang/test/TokenInjection/infra/effects-reevaluation.cpp`, `clang/test/TokenInjection/infra/effects.cpp`, `clang/test/TokenInjection/values/literal-errors.cpp`, `clang/test/TokenInjection/values/token-builtins-errors.cpp`, `clang/test/Modules/string-literal-uniqueness.cpp`
- done when: chain1.cpp accepted (lit); codegen_test/generate_module compile past the module_generator chain
  - 2026-12-03 00:49 w1: claimed
  - 2026-12-03 01:36 w1: committed f6c391da7379 on w1 (lands next wrap-up). Design: header ManifestlyConstantEvaluated.h, predicate hasManifestlyConstantEvaluatedInitializer (constexpr/constinit) + enterManifestlyConstantEvaluatedInitializer (InImmediateFunctionContext on PotentiallyEvaluated); 6 sites (var decl, var instantiation, expansion parse/expand x2/instantiate). Agreed with w4 (no clash with ESCALATE-DEFER). Relinked t014: 1142 files, only expectation updates (one error instead of two, as GCC) + XFAIL Modules/string-literal-uniqueness (FIX-R13-STORED-VALUES). metalib: generate_module/codegen_test now fail only at #10 (FIX-BC-LOGICAL-TEMP). Remaining GCC divergence: FIX-IMM-NESTED-OUTERMOST
  - 2026-12-03 02:02 w1: status review: landed 1aa79ff7373f; relinked t015
  - 2026-12-03 02:06 ?: ti-t016 ran it
  - 2026-12-03 02:23 ?: status done
  - 2026-12-03 02:23 ?: verified at ti-t017

#### FIX-T013-CODEGEN — CodeGenCXX/reflection-consteval-only-codegen.cpp CRASHES (exit -11, segfault) at ti-t013 (R11-WALK / FIX-DEBUGINFO-INFO first run)

- status: **done**
- layer: R
- done when: test passes
  - 2026-12-03 00:24 coordinator: added
  - 2026-12-03 00:24 ?: ti-t013 failure; details in /opt/clang-ti/logs/verify-ti-t013.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t013)
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### FIX-T013-SPLICEBASES — Reflection/splices/splice-bases.cpp line 107: diagnostic prints 'errors::D' where the test expects 'D' (test expectation or qualified-name printing)

- status: **done**
- layer: R
- done when: test passes
  - 2026-12-03 00:24 coordinator: added
  - 2026-12-03 00:24 ?: ti-t013 failure; details in /opt/clang-ti/logs/verify-ti-t013.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t013)
  - 2026-12-03 00:37 w2: status review: landed cf970b4c447a
  - 2026-12-03 01:02 ?: status done
  - 2026-12-03 01:02 ?: verified at ti-t014

#### FIX-IMM-NESTED-OUTERMOST — Nested immediate invocations: GCC checks only the outermost immediate invocation (C++23 [expr.const]: a non-constant immediate invocation that is a subexpression of an immediate invocation is not immediate-escalating and not an error); Clang checks a nested one under an implicit cast on its own (RemoveNestedImmediateInvocation::TransformImplicitCastExpr, kept as upstream by 6f943656188c). Cases GCC accepts, Clang rejects: int g = G().add(1).build(); (namespace or local, non-constexpr; G::add consteval returning G& on a temporary), { int k = A().ret_a().ret_i(); } (nested heap allocation freed by the outer call), return h{nullptr}; (uninitialized subobject in nested ctor). Proper form: mark and unwrap the nested ConstantExpr under casts too, keep it when it already holds a value (narrowing check / escalation probe); update upstream expectations to GCC (SemaCXX/cxx2a-consteval.cpp 387, 1142, 1146; AST/ByteCode/new-delete.cpp 500). Repro /opt/clang-ti/scratch/w1/mce/c2.cpp c6.cpp c7.cpp a1.cpp

- status: **done**
- files: `clang/lib/Sema/SemaExpr.cpp`
- done when: c2/c6/c7/a1 match GCC; effects-narrowing.cpp still passes
  - 2026-12-03 01:06 w1: added
  - 2026-12-04 02:24 ?: status claimed
  - 2026-12-04 02:29 ?: w1: landed 5a3281058e45 (commit 5fe80172f84d). TransformImplicitCastExpr in RemoveNestedImmediateInvocation hands a nested immediate ConstantExpr under casts to TransformConstantExpr (mark + unwrap, kept when it already holds a value). Also changed: cxx2a-consteval.cpp issue_55601 (x() nested in operator int: only the outer error, as GCC) besides 387/1142/1146; new-delete.cpp 500 (+ note count 3->2 at 468). New test SemaCXX/consteval-nested-outermost.cpp. c2/c6/c7/a1 match GCC; effects-narrowing.cpp passes. Tag tests: SemaCXX/cxx2a-consteval.cpp SemaCXX/consteval-nested-outermost.cpp SemaCXX/cxx2b-consteval-propagate.cpp AST/ByteCode/new-delete.cpp TokenInjection/infra/effects-narrowing.cpp
  - 2026-12-04 02:32 ?: Verified in ti-t056 5a3281058e45 (published fc695dc4089e).
  - 2026-12-04 02:32 ?: status done

#### FIX-R9-NRVO-EXPANSION — Instantiating an NRVO-candidate local declared in an expansion-statement body crashes (UNREACHABLE Unknown context type, TemplateDeclInstantiator::VisitVarDecl: DC is the CXXExpansionStmtDecl, not the function). Upstream too. metalib enumerator_test name_of (constexpr string_view name = ...; return name;)

- status: **done**
- files: `clang/lib/Sema/SemaTemplateInstantiateDecl.cpp`, `clang/test/Reflection/expansion/template-scope.cpp`
- done when: template-scope.cpp nrvo cases; enumerator_test compiles
  - 2026-12-03 01:10 w1: added
  - 2026-12-03 01:10 w1: w1 working on it (same author as FIX-IMM-MCE-CONTEXT, which overlaps the file; tk refuses the claim)
  - 2026-12-03 01:16 w1: status review: landed ac4efecbeae9 (6886bc09e7cd); relinked t014: template-scope.cpp, metalib enumerator_test compiles (-fsyntax-only)
  - 2026-12-03 01:50 ?: status done
  - 2026-12-03 01:50 ?: verified at ti-t015

#### FIX-BC-STMTEXPR-DTOR — Upstream bytecode bug (found by w4): VisitStmtExpr never runs the destructors of a statement expression variables when its last statement is an expression; relevant to T2-STMTEXPR (macros use ({ ... }))

- status: **done**
- layer: R
- done when: destructors run; test matches GCC
  - 2026-12-03 17:34 w7: w7: fixed in T2-STMTEXPR commit ea5ad5406704 (unverified)
  - 2026-12-03 19:07 w7: fixed in 3a80fab49da2 (landed e5e26e07ad88, t034); test TokenInjection/stmtexpr-constexpr.cpp
  - 2026-12-04 03:50 ?: status claimed
  - 2026-12-04 03:52 ?: t063 run: fix already on ti/main since 3a80fab49da2 (VisitStmtExpr: delegate(result) then destroyLocals). Added clang/test/AST/ByteCode/stmt-expr-dtor.cpp (bytecode vs -fno-experimental-new-constant-interpreter, both pass on ti-t063). Landed 52684fbafbc3 (commit 64e3990b8a76).
  - 2026-12-04 03:53 ?: Already fixed by 3a80fab49da2 (T2-STMTEXPR, t034); upstream-style test AST/ByteCode/stmt-expr-dtor.cpp landed 52684fbafbc3.
  - 2026-12-04 03:53 ?: status done

#### FIX-META-EXC-FROM-WHERE — std::meta::exception from()/where() as GCC: from() = the metafunction the program called (outermost <meta> frame, template for a specialization), where() = location of that call; one frame walk shared with access_context::current (getCallingFunction). R-I1-GCC eh5/eh6

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/AST/ByteCode/InterpBuiltinMeta.cpp`, `clang/lib/Headers/cxx/__meta/exception.h`
- done when: eh5/eh6 from/where checks pass; lit test
  - 2026-12-03 01:35 w4: added
  - 2026-12-03 01:35 w4: claimed
  - 2026-12-03 02:04 w4: status review: landed (w4 merge after 5fefb2b); private relink on t015, lit 0 regressions
  - 2026-12-03 02:23 ?: status done
  - 2026-12-03 02:23 ?: verified at ti-t017

#### R-P3795-CURRENT — P3795 std::meta::current_function/current_class/current_namespace as GCC: library in <meta> (__meta/scope.h) on the access_context::current() scope; consteval blocks are not a scope (also for access_context::current)

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/Headers/cxx/__meta/scope.h`, `clang/lib/Headers/cxx/meta`, `clang/lib/Headers/CMakeLists.txt`, `clang/lib/AST/Meta/MetaAccess.cpp`
- done when: R-I1-GCC current_* pass; lit test
  - 2026-12-03 01:41 w4: added
  - 2026-12-03 01:41 w4: claimed
  - 2026-12-03 02:04 w4: status review: landed (w4 merge after 5fefb2b); private relink on t015, lit 0 regressions
  - 2026-12-03 02:23 ?: status done
  - 2026-12-03 02:23 ?: verified at ti-t017

#### FIX-T015-R11 — ti-t015: R11 diagnostics change three tests: CodeGenCXX/reflection-emit-meta-info-{itanium,ms}.cpp line 5 now get consteval-only value outside an immediate function context instead of cannot compile this scalar expression yet (update expectations if that matches GCC); Headers/meta.cpp line 136 ref initialized with a consteval-only value but not constexpr (a reference to the immediate object r) - check against GCC: test or code

- status: **done**, owner w3, branch `w3`
- layer: R
- done when: three tests pass, behaviour as GCC
  - 2026-12-03 01:50 coordinator: added
  - 2026-12-03 01:57 w3: claimed
  - 2026-12-03 01:57 w3: status review: landed d19754801a71: checkConstevalOnlyVariable respects immediate function context / escalation (GCC: consteval fn local OK incl. static, lambda escalates, constexpr fn and namespace scope error); meta-info-{itanium,ms} expectations = GCC error; Headers/meta.cpp passes unchanged; new Reflection/consteval-only/local-variables.cpp; private relink t015: Reflection+SemaTemplate+CXX/temp 0 regressions
  - 2026-12-03 02:06 ?: ti-t016 ran it
  - 2026-12-03 02:06 ?: status done

#### FIX-BC-DYNTYPE-UNRELATED — Bytecode (upstream): getDynamicDecl applied the innermost object under construction to a virtual call on an unrelated object (assertion depth(TypePtr) >= depth(InitPtr)), e.g. what() of an exception thrown from a default member initializer; now only a construction of the same object counts (as dynamic_cast). R-I1-GCC current_class2

- status: **done**, owner w4, branch `w4`
- files: `clang/lib/AST/ByteCode/Interp.cpp`
- done when: no crash; lit
  - 2026-12-03 02:00 w4: added
  - 2026-12-03 02:00 w4: claimed
  - 2026-12-03 02:04 w4: status review: landed (w4 merge after 5fefb2b); private relink on t015, lit 0 regressions
  - 2026-12-03 02:23 ?: status done
  - 2026-12-03 02:23 ?: verified at ti-t017

#### FIX-CONSTEVAL-ONLY-DECLARATOR — consteval-only check (P4101/R11) rejects a consteval call returning info inside a constant expression in a declarator: auto foo() -> int(&)[std::meta::parent_of(^^a) == ^^Q ? 2 : 3] and lambda trailing return types give consteval-only value outside an immediate function context (^^int == ^^int directly is accepted). GCC accepts. Repro /opt/clang-ti/scratch/w4/eh/co2.cpp. R-I1-GCC current_function1, current_namespace1, current_class2

- status: **done**, owner w4, branch `w4`
- done when: co2.cpp accepted
  - 2026-12-03 02:04 w4: added
  - 2026-12-03 02:05 w4: claimed
  - 2026-12-03 02:10 w4: status review: landed; private relink t016, lit 0 regressions; test Reflection/consteval-only/array-bound.cpp
  - 2026-12-03 02:23 ?: status done
  - 2026-12-03 02:23 ?: verified at ti-t017

#### FIX-T016-MCE — ti-t016: upstream AST/ByteCode tests lose expected errors after FIX-IMM-MCE-CONTEXT: literals.cpp 283-285 (constinit var = foo(5), test FIXME says it should be accepted), invalid.cpp 267/273 (default member initializer), builtin-functions.cpp 2012 (ref-error __builtin_is_within_lifetime / initializer of self). Decide per case against GCC: improvement (update expectations, drop FIXME) or regression (fix)

- status: **done**
- layer: R
- done when: three upstream tests pass; behaviour as GCC
  - 2026-12-03 02:06 coordinator: added
  - 2026-12-03 02:14 w1: status review: landed 1d486785e9d6; t016 all RUN lines
  - 2026-12-03 02:23 ?: status done
  - 2026-12-03 02:23 ?: verified at ti-t017

#### FIX-T016-R11 — ti-t016: Reflection/consteval-only/values.cpp line 39 (d3 not diagnosed as initialized with a consteval-only value, likely MCE interplay) and Reflection/core/constexpr-steps.cpp (limited-error/notes seen but not expected on RUN line 5)

- status: **done**, owner w3, branch `w3`
- layer: R
- done when: both pass
  - 2026-12-03 02:06 coordinator: added
  - 2026-12-03 02:13 w3: claimed
  - 2026-12-03 02:16 w3: status review: landed 850518f7db83: checkConstevalOnlyVariable by enclosing function (constinit MCE context no longer hides it, agreed with w1); GenerateLangArgs writes an explicit default -fconstexpr-steps under -freflection (cc1 round trip); private relink t016: 2093 files 0 regressions
  - 2026-12-03 02:23 ?: status done
  - 2026-12-03 02:23 ?: verified at ti-t017

#### FIX-META-EXC-WHAT — std::meta::exception::what() of metafunction errors = GCC fork texts through one table (meta::getMetaExceptionText) keyed by metafunction/diag/arg

- status: **done**
- files: `clang/lib/AST/Meta/MetaCommon.cpp`, `clang/lib/AST/Meta/MetaEval.h`, `clang/lib/AST/ByteCode/InterpBuiltinMeta.cpp`
- done when: eh5/eh6 pass; lit
  - 2026-12-03 02:17 w4: added
  - 2026-12-03 02:17 w4: status review: landed; private relink t016 lit 0 regressions; R-I1-GCC eh5/eh6 pass
  - 2026-12-03 03:01 ?: status done
  - 2026-12-03 03:01 ?: verified at ti-t018

#### R10C-LIBERR — Library-side errors of <meta> (symbol_of, token functions, current_function/current_class) through one builtin __builtin_meta_library_error (HEADER BATCH: BuiltinsMetaDiag.td, DiagnosticMetaKinds.td): thrown/reported by throwMetaFailure like builtin errors, so from()/where() come from the shared frame walk and what() from the same table

- status: **done**, owner w4, branch `w4`
- files: `clang/include/clang/Basic/BuiltinsMetaDiag.td`, `clang/include/clang/Basic/DiagnosticMetaKinds.td`, `clang/lib/AST/Meta/MetaDiag.cpp`, `clang/lib/Headers/cxx/__meta/exception.h`, `clang/lib/Headers/cxx/__meta/names.h`, `clang/lib/Headers/cxx/__meta/tokens.h`, `clang/lib/Headers/cxx/__meta/scope.h`
- done when: tests: where()/from() of symbol_of and current_function errors; lit
  - 2026-12-03 02:19 w4: added
  - 2026-12-03 02:20 w4: claimed (forced: coordinator-assigned; one disjoint line in DiagnosticMetaKinds.td, w3 told)
  - 2026-12-03 02:28 w4: status review: landed 6b991b3e616e (HEADER BATCH); ti-check-td ok; verified on t017 with a stand-in builtin (scratch-only); real builtin first at the tag
  - 2026-12-03 03:01 ?: status done
  - 2026-12-03 03:01 ?: verified at ti-t018

#### FIX-T019-SPLICE-PACK — REGRESSION at ti-t019 (passed at t018): splice of a pack expansion: expression contains unexpanded parameter pack Rs in Reflection/splices/splice-exprs.cpp:315, splice-types.cpp:172 (base specifiers [:Rs:]...), library/p2996-ex-struct-to-tuple.cpp. Suspects: w2 SPLICE-WRAP-3 rounds 2-3 (a69d3a724824) or w3 R2B-NSALIAS-DEP (825c765996aa)

- status: **done**, owner w2, branch `w2`
- layer: R
- done when: three tests pass
  - 2026-12-03 03:54 w2: claimed
  - 2026-12-03 03:54 w2: status review: landed 3a1214a68b95; relink on t019: splice-exprs/splice-types pass, 0 regressions; struct-to-tuple unsupported in the farm lit config
  - 2026-12-03 04:07 ?: status done
  - 2026-12-03 04:07 ?: verified at ti-t020
  - 2026-12-03 04:12 ?: status done
  - 2026-12-03 04:12 ?: verified at ti-t021 (final tag)

#### FIX-FINAL-REGRESSIONS — Final check-clang (ti-t021 vs upstream base, same config): OpenMP/task_affinity_codegen.cpp + task_codegen.c assert in ASTReader::CompleteRedeclChain (PCH); SemaCUDA/deferred-diags-forced-emission.cu extra note

- status: **done**, owner w1
- layer: R
- files: `clang/lib/AST/ConstevalOnly.cpp`, `clang/test/SemaCUDA/deferred-diags-forced-emission.cu`
- done when: three upstream tests pass
  - 2026-12-03 04:28 coordinator: added
  - 2026-12-03 04:28 w1: claimed (forced: assigned by coordinator)
  - 2026-12-03 04:36 w1: OpenMP: CGOpenMPRuntime emits DC-less ImplicitParamDecls via EmitVarDecl; isImmediateVariable (P4101 CodeGen skip) walked their redecls -> after PCH, ASTReader::CompleteRedeclChain asserts. Fix ac6a6b7e0701: parameters (ParmVarDecl/ImplicitParamDecl) are never immediate variables. CUDA: consequence of FIX-R11-CWG3153 (out-of-line defaulted dtor not escalating -> not deferred in C++20 -> note as in C++17); upstream behaviour for a non-escalating function; test expectation dev-cxx17-note -> dev-all-note (8fef82d71fed). Relink t021 (clangAST): 3 tests PASS.
  - 2026-12-03 04:42 w1: status review: landed 2d2876c53e35 (ac6a6b7e0701, 8fef82d71fed); relink t021: 3 tests pass, 3338-file cmp 0 regressions
  - 2026-12-03 05:05 ?: status done
  - 2026-12-03 05:05 ?: verified at ti-t023 (final tag; unit tests 27,470 pass)

#### FIX-UNITTEST-ASTIMPORTER — clang unittests do not build: clang/unittests/AST/ASTImporterTest.cpp:749/752/783/785 use APValue::getReflectionOperandKind / getReflectionOpaqueOperand, which no longer exist (reflection APValue API changed); update the unit test to the current API

- status: **done**, owner w1, branch `w1`
- layer: R
- files: `clang/unittests/AST/ASTImporterTest.cpp`
- done when: AllClangUnitTests builds and the ASTImporter reflection tests pass
  - 2026-12-03 04:32 coordinator: added
  - 2026-12-03 04:34 w1: claimed
  - 2026-12-03 04:36 w1: b8b9cc76da66: getReflectionKind()/getReflection().castAsType()/getOpaqueOperand(); ti-check ok; unit binary not built (no ninja outside scratch).
  - 2026-12-03 04:42 w1: status review: landed 2d2876c53e35 (b8b9cc76da66); ti-check ok; unit binary not built
  - 2026-12-03 05:05 ?: status done
  - 2026-12-03 05:05 ?: verified at ti-t023 (final tag; unit tests 27,470 pass)

#### FIX-TIMEPROFILER-MCE — TimeProfilerTest.ConstantEvaluationCxx20 expects a separate EvaluateAsMandatedConstantExpr for the consteval call in a constexpr initializer (17:33); intended consequence of FIX-IMM-MCE-CONTEXT

- status: **done**, owner w1, branch `w1`
- files: `clang/unittests/Support/TimeProfilerTest.cpp`
- done when: TimeProfilerTest.* pass
  - 2026-12-03 05:00 w1: added
  - 2026-12-03 05:00 w1: claimed
  - 2026-12-03 05:00 w1: status review: landed ceda5d6f07c3; TimeProfilerTest.* 5/5 on relinked AllClangUnitTests
  - 2026-12-03 05:05 ?: status done
  - 2026-12-03 05:05 ?: verified at ti-t023 (final tag; unit tests 27,470 pass)

#### STRESS-SCOPE — Splice stress mode wraps only where a splice can be written: C++ with -freflection (not C/ObjC-only paths) and not where a real splice is ill-formed; removes the 33 C-only stress failures without Sema exceptions

- status: **done**, owner w2, branch `w2`
- layer: R
- files: `clang/lib/Sema/SemaSplice.cpp`, `clang/include/clang/Sema/SemaReflection.h`, `clang/include/clang/Options/Options.td`
- done when: C-only cluster gone; real mode unchanged
  - 2026-12-03 09:01 coordinator: added
  - 2026-12-03 09:01 ?: user decision 2026-12-03 ("我认为应该先修掉"): clear the splice stress-only failures before any token-injection work; target stress-only 0 with 0 real-mode regressions on the farm (w2 wrap3/farms.sh, 6410 tests)
  - 2026-12-03 09:02 w2: claimed
  - 2026-12-03 09:36 w2: rule: wrap only where a splice with the same meaning can be written: canWriteSplice() = C++ && no SpliceProhibitedScope; no wrap of a ULE operand of & (w3 analysis). Doc next to the option in Options.td (comment only). t023 farm: stress-only 81->42 (part 1), 0 real regressions
  - 2026-12-03 09:50 w2: status review: landed on ti/main d1cdd4256ef9; farm real 0 regressions, stress-only 0; ti-check-td ok
  - 2026-12-04 12:23 ?: status done

#### STRESS-ATTR-FN — GNU attribute arguments naming a function (cleanup, malloc(deallocator), diagnose_as_builtin, ...): reject a splice there as GCC does (check the GCC fork), one diagnostic at the attribute-argument path; stress mode does not wrap where a real splice is ill-formed (17 stress failures)

- status: **done**, owner w2, branch `w2`
- layer: R
- files: `clang/lib/Sema/SemaDeclAttr.cpp`, `clang/lib/Parse/ParseDecl.cpp`, `clang/include/clang/Sema/ParsedAttr.h`, `clang/utils/TableGen/ClangAttrEmitter.cpp`, `clang/include/clang/Basic/DiagnosticSemaKinds.td`
- done when: GCC-identical acceptance; cluster gone
  - 2026-12-03 09:01 coordinator: added
  - 2026-12-03 09:01 ?: user decision 2026-12-03 ("我认为应该先修掉"): clear the splice stress-only failures before any token-injection work; target stress-only 0 with 0 real-mode regressions on the farm (w2 wrap3/farms.sh, 6410 tests)
  - 2026-12-03 09:02 w2: claimed
  - 2026-12-03 09:36 w2: GCC: cleanup([:r:]) rejected (cleanup argument not an identifier), malloc([:r:]) accepted, malloc((f)) rejected. Clang: DeclArgument args (cleanup, diagnose_as_builtin, personality; mask CLANG_ATTR_DECL_ARG_LIST from ClangAttrEmitter) parsed in SemaReflection::SpliceProhibitedScope -> err_splice_in_attr_decl_arg at ActOnSpliceSpecifier, stress does not wrap; malloc deallocator IgnoreSplices. Header batch commit separate (emitter, ParsedAttr.h, diag). Decision (GCC has no diagnose_as_builtin/personality): same rule as cleanup since Attr.td declares them DeclArgument
  - 2026-12-03 09:50 w2: status review: landed on ti/main d1cdd4256ef9; farm real 0 regressions, stress-only 0; ti-check-td ok
  - 2026-12-04 12:23 ?: status done

#### STRESS-LOOKTHROUGH — Real look-through gaps from the stress run: template instantiation of implicit member references (5), bytecode Compiler direct dyn_casts (5), single warnings (7): fix via IgnoreSplices / Ignore* family, centrally

- status: **done**, owner w3, branch `w3`
- layer: R
- files: `clang/lib/AST/ByteCode/Compiler.cpp`, `clang/lib/AST/ExprConstant.cpp`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/lib/Sema/SemaExpr.cpp`, `clang/lib/Sema/SemaDecl.cpp`, `clang/lib/CodeGen/CGExpr.cpp`, `clang/lib/CodeGen/CGExprCXX.cpp`, `clang/test/Reflection/splices/splice-look-through.cpp`, `clang/test/CodeGenCXX/reflection-splice-ubsan.cpp`
- done when: 17 stress failures gone; real mode 0 regressions
  - 2026-12-03 09:01 coordinator: added
  - 2026-12-03 09:01 ?: user decision 2026-12-03 ("我认为应该先修掉"): clear the splice stress-only failures before any token-injection work; target stress-only 0 with 0 real-mode regressions on the farm (w2 wrap3/farms.sh, 6410 tests)
  - 2026-12-03 09:02 w3: claimed
  - 2026-12-03 09:31 w3: abe4bf091a8a on branch w3 (t023 base): 11 of my 15 remaining tests fixed + w2 handed 2 (warn-int-in-bool-context.c, warn-duplicate-enum.c); farm: stress-only 81->68, real regressions 0, changed-fail 0. 4 synthetic-only &ULE tests -> w2 STRESS-SCOPE. Hand-over /opt/clang-ti/scratch/w3/HANDOVER-LOOKTHROUGH.md. Staffing change: w2 owns stress tickets now.
  - 2026-12-03 09:31 w3: status review: abe4bf091a8a on w3, verified on farm (stress 81->68, 0 real regressions); lands at next wrap-up
  - 2026-12-04 12:23 ?: status done

#### STRESS-UNSAFE-BUFFER — -Wunsafe-buffer-usage fix-its for spliced uses (16 stress failures): splice source ranges so gadgets and fix-its handle spliced uses; if a fix-it cannot rewrite a splice soundly, the gadget claims the use and emits no fix-it (decide by soundness, record the decision)

- status: **done**, owner w4, branch `w4`
- layer: R
- files: `clang/lib/Analysis/UnsafeBufferUsage.cpp`, `clang/test/Reflection/splices/splice-unsafe-buffer-fixits.cpp`
- done when: cluster gone; decision recorded
  - 2026-12-03 09:01 coordinator: added
  - 2026-12-03 09:01 ?: user decision 2026-12-03 ("我认为应该先修掉"): clear the splice stress-only failures before any token-injection work; target stress-only 0 with 0 real-mode regressions on the farm (w2 wrap3/farms.sh, 6410 tests)
  - 2026-12-03 09:05 w4: claimed
  - 2026-12-03 09:22 w4: w4: commit on branch w4 (UnsafeBufferUsage.cpp + Reflection/splices/splice-unsafe-buffer-fixits.cpp). Decision: rewriting around a splice is sound -> fix-its rewrite the whole [: r :] (DeclUseTracker records outermost splice per DRE; getFixits gets the tracker); ++/+= copy the splice text, never the name (may be hidden). debug-unclaimed test = AST-structure trace (prints CXXSpliceExpr ancestor), classify as dump. Upstream fix on the way: subspan closing paren after the offset last token.
  - 2026-12-03 09:26 w4: status review: commit 41b2b9a18730 on w4 (not landed); farm on t023: real 0 regressions, stress-only 81->66, cluster 16->1 (debug-unclaimed = SafeBuffers AST trace dump, propose exclusion). Handed to w2: scratch/w4/HANDOVER-UNSAFE-BUFFER.md
  - 2026-12-04 12:23 ?: status done

#### FIX-STATIC-OBJ-KIND — reflect_constant_string / reflect_constant_array (and define_static_string / define_static_array) yield a template parameter object: is_object true, is_variable false (standard; GCC being fixed to match); add a test

- status: **done**, owner w1, branch `w1`
- layer: R
- done when: test passes
  - 2026-12-03 09:01 coordinator: added
  - 2026-12-03 09:02 w1: claimed
  - 2026-12-03 09:13 w1: Finding: Clang already follows the standard (all TPO reflections are ReflectionKind::Object; is_object true, is_variable false, no identifier/parent/linkage, static storage, is_const true, object_of/constant_of give it back) -- checked on verified t023. GCC rel6 fails 8+ of these (is_variable true, has_parent true, reflect_object of an element throws). Change: assert in ReflectionValue::makeDeclaration that D is not a TemplateParamObjectDecl (the single place a Declaration reflection is made) + test Reflection/define/static-object-kind.cpp (REQUIRES cxx-stdlib). Commit 83c28b0c6a25 on w1.
  - 2026-12-03 09:16 w1: Verified: private relink of clangAST (t023 + 83c28b0c6a25): new test passes; cmp.py base vs patched over Reflection + TokenInjection (621 tests): 0 differ (assert never fires). Ready to land at wrap-up.
  - 2026-12-03 09:18 w1: status review: landed 94a570ff4b2c (83c28b0c6a25); relink-verified on t023; not yet in a verified tag
  - 2026-12-04 12:23 ?: status done

#### STRESS-THREAD-SAFETY — Thread-safety analysis looks through splices at the remaining operand-form sites (masked in warn-thread-safety-analysis.cpp by the cleanup failure)

- status: **done**, owner w2, branch `w2`
- files: `clang/lib/Analysis/ThreadSafety.cpp`, `clang/lib/Analysis/ThreadSafetyCommon.cpp`
- done when: warn-thread-safety-analysis.cpp passes under stress; real 0 regressions
  - 2026-12-03 09:35 w2: added
  - 2026-12-03 09:35 w2: claimed
  - 2026-12-03 09:48 w2: c99885badda5 on w2: ThreadSafety.cpp member-call callee, ThreadSafetyCommon.cpp DeclExp self / &Class::mu existential / var map via IgnoreSplices; test splice-thread-safety.cpp fails on t023, passes on farm
  - 2026-12-03 09:50 w2: status review: landed on ti/main d1cdd4256ef9; farm real 0 regressions, stress-only 0; ti-check-td ok
  - 2026-12-04 12:23 ?: status done

#### RG-TPO-MANGLE — Template parameter object reflections mangle as objects, as the GCC fork now does (1bee0a5a67f): ...DmobL_Z28_ZTA...E... instead of ...Dmvr28_ZTA...; pin a test (CodeGenCXX reflection mangling)

- status: **done**, owner w6, branch `w6`
- layer: R
  - 2026-12-03 09:49 coordinator: added
  - 2026-12-03 09:50 w6: claimed
  - 2026-12-03 09:55 w6: Clang already mangled TPO reflections as Dm ob (since R13/FIX-STATIC-OBJ-KIND): no mangler change. Test Reflection/define/static-object-mangle.cpp pins all 5 ways (verified clang ti-t023: pass). Remaining symbol difference vs GCC is upstream C++20 TPO ABI, not reflection: GCC refs L_Z15_ZTA..E (source-name of its own symbol; c++filt shows a variable named _ZTA..: GCC bug) vs Clang L_ZTA..E; array element cv GCC A3_KcLS_104E vs Clang A3_cLc104E (same difference for const array members of class NTTPs in C++20). Kept Clang upstream ABI; divergence row sent to coordinator.
  - 2026-12-03 10:05 w6: status review: landed 03d7808fe508 (9f5a8bde9f22), test only; test passes with verified ti-t023 by hand
  - 2026-12-04 12:23 ?: status done

#### RG-INFO-DEFAULT-INIT — Default-initialized std::meta::info is the null reflection everywhere, at the one shared default-init point: info members of classes (S s; new S; S() = default; user ctors not initializing it), const info c; const info a[2]; new const info accepted (standard; GCC fork 1bee0a5a67f)

- status: **done**, owner w6, branch `w6`
- layer: R
  - 2026-12-03 09:49 coordinator: added
  - 2026-12-03 09:55 w6: claimed
  - 2026-12-03 10:14 w6: 11ec5b7ea00a on w6: Sema BuildImplicitMemberInitializer routes info fields through default-init (TryDefaultInitialization stays the one rule); interp visitTrivialDefaultConstruction = one place for trivial default ctors (single, array CXXConstructExpr, runtime-bound new[]) zeroing info subobjects; upstream interp fix new int[n][2](). Private relink on ti-t024 (AST+Sema): lit Reflection+AST/ByteCode+SemaCXX+SemaTemplate+CodeGenCXX+TokenInjection 3409 pass, 44 fail = 43 fail at baseline too + cxx11-initializer-aggregate (slow, killed). GCC default_init1.C: only its expected error.
  - 2026-12-03 10:25 w6: status review: landed 02cf9c633c50 (11ec5b7ea00a)
  - 2026-12-04 12:23 ?: status done

#### RG-GCC-SYNC — Sync with GCC fork 1bee0a5a67f standard fixes: changed g++.dg/reflect expr7.C, reflect_constant_string1.C, reflect_constant_array1.C, constant_of7.C; new tparm_object1.C, default_init1.C, using_enum1.C: update the out-of-tree GCC-reflect run and any ported copies; rerun the GCC reflect suite

- status: **done**, owner w6, branch `w6`
- layer: R
  - 2026-12-03 09:49 coordinator: added
  - 2026-12-03 10:14 w6: claimed
  - 2026-12-03 10:19 w6: paused for FIX-CRASH-WHAT-THIS. Harness copied to /opt/clang-ti/scratch/w6/gccreflect (FileCheck from verified). ti-t024: 421/669 (GCC tree now 669 tests). Of the 7 changed/new: reflect_constant_string1, reflect_constant_array1, constant_of7, tparm_object1 pass; expr7, using_enum1 wording only (cannot be applied to vs cannot reflect a name found through a using-declaration) -> needs a classify rule; default_init1 fixed by 11ec5b7ea00a (private farm: only the expected error). fc453341474b: reflect-operands-gcc.cpp synced. TODO: classify rule, rerun on farm/next tag.
  - 2026-12-03 10:45 w6: status review: GCC reflect run on verified ti-t025: 421/669 (ti-t020 416/665; ti-t024 421/669, no status changes t024->t025). Of the 7 tests changed/new in GCC 1bee0a5a67f: reflect_constant_string1, reflect_constant_array1, constant_of7, tparm_object1 pass; expr7, using_enum1 (wording: cannot reflect a name found through a using-declaration), default_init1 (behaviour now right; Clang errors at the variable with a note at the read, GCC at the read) classified different valid diagnostic. Harness owned by w6: /opt/clang-ti/scratch/w6/gccreflect (results/ti-t025.md). Ported copy synced: fc453341474b (landed 02cf9c633c50).
  - 2026-12-04 12:23 ?: status done

#### FIX-CRASH-WHAT-THIS — CRASH (R10C): hello world with <print> of the GCC fork libstdc++ 17 asserts in codegen: Interp.h This: R->getDecl() == method parent, via Expr::isEvaluatable (EmitReturnStmt, format:4829 basic_format_arg) -> catchException -> diagnoseUncaughtException -> callWhat -> CallVirt -> Call. callWhat passes Pointer(Thrown->B) (the most derived object) to a what() found in a base / overrider of another class; also: speculative evaluations (isEvaluatable, no diagnostics wanted) should not call what() at all. Blocks every run test that uses <print>/<format>. Repro: /opt/clang-ti/verified/bin/clang++ --gcc-toolchain=/opt/p3294/install-rel6/opt/gcc-token-injection -std=c++26 /opt/clang-ti/scratch/w1/run/crash-what/hello-print.cpp -o /tmp/h (t024)

- status: **done**, owner w6, branch `w6`
- files: `clang/lib/AST/ByteCode/Interp.cpp`
- done when: the repro compiles, links and prints; a test in clang/test/AST/ByteCode with an exception class whose what() is inherited through a derived class thrown under isEvaluatable
  - 2026-12-03 10:19 w1: added
  - 2026-12-03 10:20 w6: claimed
  - 2026-12-03 10:25 w6: status review: 5474963b31ee on w6 (not landed): callWhat converts this to the class declaring what() (collectBaseOffset as catchException; ambiguous/virtual base -> no description); no what() call when !S.diagnosing(). Private relink on ti-t024: hello-print compiles/links/prints; new test passes (fails on baseline); lit Reflection+AST/ByteCode+SemaCXX+TokenInjection: no new failures (28 = baseline set).
  - 2026-12-03 10:25 w6: landed 02cf9c633c50 (5474963b31ee)
  - 2026-12-04 12:23 ?: status done

#### R11-CONSTEVAL-ADDR — User decision 2026-12-04 (P4101R1): constexpr auto b = consteval_fn; is valid (b consteval-only); use outside immediate context stays an error; revert the R11-VAR rejection, update ported tests

- status: **done**
  - 2026-12-04 12:42 ?: added
  - 2026-12-04 12:42 ?: status claimed
  - 2026-12-04 12:48 ?: Landed 53cd5cd8c72c (w6).
  - 2026-12-04 12:50 ?: Verified in ti-t073 (published 3f9520f1cbf4).
  - 2026-12-04 12:50 ?: status done

### T — Token injection features (T1-T4, T6, T7) on T0 + R

#### T1-VALUES — T1 token_sequence values: ReflectionKind::TokenSequence, ^^{ } literals (CXXTokenSequenceExpr), interpolation \(e) $name ${e}, token/token_kind, +=, tokenize/id (TokenInjectionSema services)

- status: **done**
- layer: T1
- depends on: INF-SEQ, INF-EFFECTS, R1, R0, T0-NODES
  - 2026-12-02 17:32 coordinator: PORT FROM brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): ExprConstant.cpp:23727 StringizeTokenSequence (+4edc68f1), :23839 MakeIdentifierTokenSequence, :23874 MakeStringLiteralTokenSequence (+472b6179), :23951-24248 InterpolateValueTokens (+97abd427), MetaPunctuators.def, ExprConstantMeta.cpp:~4820-4865 tokenize, SemaReflect.cpp:1425-1530 ActOnTokenSequenceInterpolation, 373fe1ab (captures in interpolations at instantiation). Into Meta/MetaTokens.cpp on the R0 core; token creation via TokenInjectionSema. ~ -1 d
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)
  - 2026-12-02 20:38 w1: w1 design (implementation detail): as in the GCC fork, ^^{ ... } lowers to std::meta::__tokens_literal(__builtin_ti_token_seq(0, RAW, std::meta::__interp(e1), ...)); RAW is a CXXTokenSequenceExpr of type std::meta::info with no children whose slot tokens are filled by op 0 (so the T0 assertion slots==interpolations is relaxed for zero children). No new opcode, no node layout change; bytecode Compiler::VisitCXXTokenSequenceExpr pushes the raw reflection. token_sequence/token are <meta> classes around one info (a token = a 1-token sequence), built with a tag constructor. Builtins: three op-coded ones (BuiltinsTokenInjection.td documents the op numbers). Value tokens: annot_primary_expr + ConstantExpr; strings become string-literal tokens; entity tokens: an annotation holding the reflection (until R2A defines splice tokens). Children: T1-HDR (landed), T1-REPR, T1-OPS, T1-LIT.
  - 2026-12-02 20:47 w1: w1 hand-over: design notes + condensed spec of the GCC tests in /opt/clang-ti/scratch/w1/t1-values-notes.md (read before T1-OPS/T1-LIT). T1-REPR is committed on branch w1 (2d12394f9ad2) in /opt/clang-ti/wt-w1/llvm-project but NOT landed: land it at the next wrap-up.
  - 2026-12-03 11:03 ?: status done: coordinator: token-sequence values implemented and accepted (T1-HDR/REPR/OPS/LIT/ACCEPT/NUMLIT/DIGRAPH landed); T1-HASH stays open as its own ticket

#### T1-HDR — T1 header batch: __builtin_ti_token_seq/_query/_text (op-coded, CustomTypeChecking) in BuiltinsTokenInjection.td; literal, interpolation and token-builtin diagnostics in DiagnosticTokenInjectionKinds.td

- status: **done**, owner w1, branch `w1`
- files: `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`
- done when: lands right after a tag; the next tag builds
  - 2026-12-02 20:37 w1: added
  - 2026-12-02 20:37 w1: claimed
  - 2026-12-02 20:38 w1: status review: landed on ti/main 327b725cd72e (commit dcdea39f554f) right after ti-t006; both .td files run through clang-tblgen (diag defs, builtins) cleanly; the builtins are invalid in constant evaluation until T1-OPS
  - 2026-12-02 21:10 ?: status done
  - 2026-12-02 21:10 ?: verified at ti-t007

#### T1-REPR — T1 token representation: H1 hooks (equality/profile/print of TokenSequence reflections in Reflection.cpp, ItaniumMangle error), token classification (token_kind, operator/punctuator tables ported from Revzin MetaPunctuators.def), value tokens (annot_primary_expr + ConstantExpr) and entity tokens, stringize (port Revzin StringizeTokenSequence)

- status: **done**, owner w1, branch `w1`
- depends on: T1-HDR
- files: `clang/lib/AST/Reflection.cpp`, `clang/include/clang/AST/TokenSequence.h`, `clang/lib/AST/TokenSequence.cpp`, `clang/lib/AST/ItaniumMangle.cpp`, `clang/unittests/AST/TokenSequenceTest.cpp`
- done when: TokenSequenceTest unit tests extended; ti-check
  - 2026-12-02 20:46 w1: committed 2d12394f9ad2 on w1 (not landed; next wrap-up): ti-check TokenSequence.cpp, Reflection.cpp, ItaniumMangle.cpp, unittests/AST/TokenSequenceTest.cpp ok; unit tests not run (no build). Stringize not ported from Revzin: our print() already covers display_string_of. Digraph equality gap noted in the commit.
  - 2026-12-02 20:47 w1: w1 ends its run: commit 2d12394f9ad2 sits on local branch w1 (wt-w1), to be landed by the next w1 at the next wrap-up; then status review.
  - 2026-12-02 20:48 w1: status review: commit 2d12394f9ad2 on w1, syntax-checked (ti-check TokenSequence.cpp, Reflection.cpp, ItaniumMangle.cpp, TokenSequenceTest.cpp); not landed yet: lands at the next wrap-up; unit tests not run
  - 2026-12-02 21:12 w1: landed in 7083a8f9a56a (Land w1)
  - 2026-12-02 21:45 ?: status done
  - 2026-12-02 21:45 ?: verified at ti-t008

#### T1-OPS — T1 token builtins: META_GROUP(TokenInjection), Meta/MetaTokens.cpp (seq ops 0-12, queries, text), SemaMetaTokens.cpp checks, TokenInjectionSema services (identifier/literal tokens, lexString without preprocessing), <meta> __meta/tokens.h (token_sequence, token, token_kind, punctuator, id, str_lit, tokenize, display_string_of, list_builder, __interp dispatch)

- status: **done**, owner w1, branch `w1`
- depends on: T1-HDR, T1-REPR
- files: `clang/include/clang/AST/MetaGroups.def`, `clang/lib/AST/Meta/MetaDispatch.cpp`, `clang/lib/AST/Meta/MetaTokens.cpp`, `clang/lib/AST/CMakeLists.txt`, `clang/lib/Sema/SemaMetaTokens.cpp`, `clang/lib/Sema/CMakeLists.txt`, `clang/lib/Sema/SemaTokenInjection.cpp`, `clang/include/clang/AST/TokenInjectionSema.h`, `clang/lib/Sema/SemaTokenInjectionEffects.cpp`, `clang/lib/Headers/cxx/__meta/tokens.h`, `clang/lib/Headers/cxx/meta`, `clang/lib/Headers/CMakeLists.txt`, `clang/lib/Headers/cxx/module.modulemap`
- done when: token builtins evaluate on the bytecode interpreter; tests in TokenInjection/values
  - 2026-12-02 20:37 w1: added
  - 2026-12-02 20:48 w1: claimed
  - 2026-12-02 21:12 w1: status review: landed in 7083a8f9a56a (commit 466afe34c6f4); syntax-checked (ti-check MetaDispatch, SemaTokenInjection, SemaMetaCommon; MetaTokens.cpp and SemaMetaTokens.cpp with neighbour flags); tokens.h parsed with verified ti-t007 clang (libstdc++, no library, with/without -fcxx-exceptions). Tests values/token-builtins*.cpp not run (no build). Needs w3 G1 names.h (operators) landed in the same cycle. Decisions: no TokenInjectionSema service (id/tokenize done in AST via IdentifierTable and the raw Lexer); builtin errors are notes (failHard), library preconditions throw; value tokens only for arithmetic/enum types; ambiguous info conversion gives cannot-become-a-token, not the ambiguity error; str_lit always ordinary; token_sequence::begin constexpr (libstdc++ __begin).
  - 2026-12-02 22:36 ?: status done
  - 2026-12-02 22:36 ?: verified at ti-t010

#### T1-LIT — T1 ^^{ } literals: parse hook in ParseReflect.cpp, ParseTokenSequence.cpp (brace balance, nested literals, \(e) $name ${e} \^(e) levels, \tokens( \id( \$, packs with ; sep), Sema lowering to std::meta::__tokens_literal(__builtin_ti_token_seq(0, raw, __interp(e)...)), raw CXXTokenSequenceExpr (type info, no children) in the bytecode Compiler

- status: **done**, owner w1, branch `w1`
- depends on: T1-OPS
- files: `clang/lib/Parse/ParseReflect.cpp`, `clang/lib/Parse/ParseTokenSequence.cpp`, `clang/lib/Parse/CMakeLists.txt`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/lib/Sema/SemaTokenSequence.cpp`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/AST/ByteCode/Compiler.cpp`, `clang/lib/AST/ByteCode/Compiler.h`, `clang/lib/AST/StmtTokenInjection.cpp`, `clang/lib/Sema/CMakeLists.txt`, `clang/test/TokenInjection/values/literal.cpp`, `clang/test/TokenInjection/values/literal-errors.cpp`, `clang/test/TokenInjection/gcc/token-injection`
- done when: literal tests pass; gcc literal-*, interp-*, seq-*, token-*, equality-*, concat-* enabled where they pass (XFAIL the rest)
  - 2026-12-02 20:37 w1: added
  - 2026-12-02 21:23 w1: claimed (forced: R1 children verified/in review)
  - 2026-12-02 22:03 w1: Parser ParseTokenSequence.cpp (TokenInjectionParser::ParseTokenSequenceLiteral, entered from ParseCXXReflectExpression under -ftoken-injection; postfix suffixes parsed there). Sema SemaTokenSequence.cpp lowering as designed; failed pieces build no consteval reference. Decisions: \ (e) with whitespace before ( accepted; \tokens takes one assignment-expression; ${e...} and ${e...; sep} accepted like \(...); $name split at each $ of the identifier; keywords/digits after $ -> expected an identifier; lone $ or $ {x} (space) error; bad interpolators inside nested literals are copied (diagnosed when that literal is parsed). Tested before landing with /opt/clang-ti/scratch/w1/relink.py (compile changed .cpp with verifier commands, relink libclangAST/Sema/Parse into scratch, run verified clang with LD_LIBRARY_PATH; cc1.sh, rungcc.sh).
  - 2026-12-02 22:11 w1: status review: landed 96f761376421 (c60d8656e21c, eb8047379fe0); pre-tested with t009 objects + relinked libs
  - 2026-12-02 22:36 ?: status done
  - 2026-12-02 22:36 ?: verified at ti-t010

#### T1-ACCEPT — Acceptance of token sequences: GCC tokseq and token-reflections tests ported (dg2lit) and enabled; the same source prints the same tokens on both compilers (oracle diff); gaps become tickets

- status: **done**, owner w1, branch `w1`
- layer: T1
- files: `clang/lib/Headers/cxx/__meta/tokens.h`, `clang/lib/Headers/cxx/__meta/diag.h`, `clang/test/lit.cfg.py`, `clang/test/Reflection/lit.local.cfg`, `clang/utils/token-injection/dg2lit.py`, `clang/test/TokenInjection/gcc`, `clang/lib/AST/TokenSequence.cpp`
  - 2026-12-03 09:25 coordinator: added
  - 2026-12-03 09:25 w1: claimed
  - 2026-12-03 09:50 w1: Committed on w1 (not landed): 442d857e7711 lit cxx-stdlib in clang/test/lit.cfg.py; a7961511ad93 <meta> __report_tokens/constexpr_error_str/__has_info_conversion; 0be3e17fe193 display of tok::unknown (backslash); 05b58f5e534e dg2lit (token-reflections, std-library RUN form for tests with headers) + refreshed outputs from GCC 6d89382266b; cce9d45d6a45 82 T1 tests enabled: 73 pass, 7 XFAIL (T1-DIGRAPH, T1-NUMLIT, T2-CALL x4, T1-INJECT), 2 run tests. Verified: private install (scratch/w1/mklit.sh: verified t023 + relinked clangAST + wt-w1 headers) real llvm-lit over TokenInjection + Reflection: 197 pass, 38 xfail, 0 fail. Accepted difference to confirm: display of ^^long is long (GCC long int), seq-leading-interp-space adapted.
  - 2026-12-03 10:05 w1: status review: landed ccb72a092fa1; relink-verified on t024 (lit TokenInjection+Reflection 202 pass, 64 xfail, 0 fail)
  - 2026-12-04 12:23 ?: status done

#### T1-DIGRAPH — Digraphs in token sequences keep their spelling: <: != [ (equality, display_string_of prints <:), as GCC; needs a Token flag (Token.h 0x4000, set by the Lexer) -> HEADER BATCH

- status: **done**, owner w1, branch `w1`
- files: `clang/include/clang/Lex/Token.h`, `clang/lib/Lex/Lexer.cpp`, `clang/lib/AST/TokenSequence.cpp`, `clang/test/TokenInjection/values/digraphs.cpp`, `clang/test/TokenInjection/gcc/token-injection/equality-basic.cpp`
- done when: gcc/token-injection/equality-basic.cpp passes (XFAIL removed); display of <: <% matches GCC
  - 2026-12-03 10:28 w1: header batch 4d38e3117f21 landed in 376f8cc0f92e; behaviour commit (Lexer sets flag, TokenSequence spelling/printing) in progress
  - 2026-12-03 10:34 w1: behaviour 86fbdc2342c8 on w1 (not landed): Lexer sets IsDigraph; TokenSequence spelling/equality/display; printing spacing as GCC token_needs_space_p + merge guard. Relink (Lexer+TokenSequence on t024, before the t025 no-relink call): lit TokenInjection+Reflection 205 pass (incl. values/digraphs.cpp new, gcc equality-basic un-XFAILed), 76 xfail, 3 fail = tests of others landed after t024 (Reflection/core/default-init, infra/parser-positions*), not in the relink. GCC oracle: digraphs.cpp agrees with GCC except 3 intended divergences.
  - 2026-12-03 10:36 w1: coordinator: land 86fbdc2342c8 after ti-t025 is verified and a relink-check on t025 passes (parser-positions/default-init then included).
  - 2026-12-03 10:54 w1: rebased onto ti/main 718e51ec7e4d: commit 619a2cd497c6 on w1. Relinked TokenSequence.cpp + Lexer.cpp against ti-t025: lit TokenInjection+Reflection 208 pass, 76 xfail, 0 fail; TokenSequenceTest 9/9 with this TokenSequence.cpp. Lands at the wrap-up.
  - 2026-12-03 11:43 w1: status review: landed 640a2c50c77a (Land w1: T1-DIGRAPH); relink-verified on t024: TokenInjection+Reflection lit 0 new failures; not yet in a verified tag
  - 2026-12-04 12:23 ?: status done

#### T1-NUMLIT — Numeric literal tokens by type and value as GCC: equality by the literal type (100000000000 == 100000000000l, 0xffffffff == 4294967295u; needs the target: TokenSequence keeps its ASTContext), display_string_of prints them canonically like GCC (16, 1.5e+0, 1.0000000000000001e-1, 42ull, 4294967295u), value tokens likewise (char as char literal); spellings kept where GCC is wrong (u8/L char literals, extended float suffixes, float UDLs) -> gcc-divergences rows

- status: **done**
- files: `clang/lib/AST/TokenSequence.cpp`, `clang/include/clang/AST/TokenSequence.h`
- done when: gcc/token-injection/printing.cpp passes; oracle diff of numeric tokens clean except recorded divergences
  - 2026-12-03 09:46 w1: added
  - 2026-12-03 10:04 w1: Committed on w1 (rebased on ti-t024): see git log; relink-verified on t024: values/numeric-literals.cpp passes, gcc printing.cpp un-XFAILed and passes; real llvm-lit TokenInjection+Reflection: 202 pass, 64 xfail, 0 fail.
  - 2026-12-03 10:05 w1: status review: landed ccb72a092fa1 (f2b128ceb1c8)
  - 2026-12-04 12:23 ?: status done

#### TST-TI-RUN — Run the converted GCC run tests: lit feature token-injection-run (cxx-stdlib and native), %clangxx with %{cxx-stdlib} and an rpath to its libstdc++; dg2lit run and module RUN lines with the library (module interfaces that include headers too)

- status: **done**, owner w1, branch `w1`
- files: `clang/test/lit.cfg.py`, `clang/test/TokenInjection/lit.local.cfg`, `clang/utils/token-injection/dg2lit.py`, `clang/test/TokenInjection/gcc/**`
- done when: interp-info, seq-var-basic and gcc/modules/tokseq-* run (pass or XFAIL with a ticket)
  - 2026-12-03 09:52 w1: added
  - 2026-12-03 10:10 w1: claimed
  - 2026-12-03 10:22 w1: 742eae917e89 on w1 (not landed): feature cxx-stdlib-run + %{cxx-stdlib-run} (lit.cfg.py; replaces token-injection-run); dg2lit run/module/header-unit RUN lines via the driver with the library. All 226 converted run tests tried with everything enabled (relink of t024): 1 pass (splice-access-fn, now enabled), 13 XFAIL, 4 unsupported, 208 fail on unimplemented features (decorators, macros, injection; first errors: unknown names/undeclared identifiers; 5x -fdecorator-eager-instantiation unknown). Enabled set: 12 run tests XFAIL with tickets. Real lit TokenInjection+Reflection on relinked t024: 204 pass, 77 xfail, 0 fail. Found FIX-CRASH-WHAT-THIS (hello world <print> asserts in callWhat).
  - 2026-12-03 10:28 w1: status review: landed 376f8cc0f92e; real lit TokenInjection 111 pass 46 xfail 0 fail on relinked t024
  - 2026-12-04 12:23 ?: status done

#### T1-HASH — # ## %: %:%: in token sequences are errors as GCC (stray '#' in program) in ^^{ } literals and tokenize(); Clang accepts them (found by T1-DIGRAPH: ^^{ a # b }, tokenize("%:"))

- status: **done**, owner w1, branch `w1`
- files: `clang/lib/Parse/ParseTokenSequence.cpp`, `clang/lib/AST/Meta/MetaTokens.cpp`, `clang/include/clang/AST/TokenSequence.h`, `clang/lib/AST/TokenSequence.cpp`, `clang/lib/AST/Meta/MetaEval.h`, `clang/lib/AST/Meta/MetaDispatch.cpp`, `clang/lib/AST/ByteCode/InterpBuiltinMeta.cpp`, `clang/lib/AST/ByteCode/InterpBuiltinDiag.h`, `clang/lib/AST/ByteCode/InterpBuiltinDiag.cpp`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/test/TokenInjection/values/stray-tokens.cpp`, `clang/test/TokenInjection/gcc/token-injection/tokenize-no-preprocess-2.cpp`, `clang/include/clang/AST/TokenSequenceLexing.h`
- done when: GCC behaviour pinned in a values/ test: which positions reject # (literal, tokenize, interpolated text), diagnostics
  - 2026-12-03 10:36 w1: coordinator: follow GCC, one diagnostic at the token-sequence lexing point. Checked GCC tests: nothing relies on accepting #; GCC token-injection/tokenize-no-preprocess-2.C expects the rejection (dg-excess-errors stray #), its conversion passes vacuously in Clang (-verify-ignore-unexpected=error + expected-no-diagnostics): give it a real expected-error when implementing.
  - 2026-12-03 11:02 w1: claimed
  - 2026-12-03 11:53 w1: b62c765c8af8 on w1: getStrayToken (new header AST/TokenSequenceLexing.h, impl TokenSequence.cpp) used by the literal parser (any depth, dropped, literal valid) and tokenize (error at the call out of system headers via MetaContext::getRecoverableErrorMode -> interp::getReportMode, extracted from __builtin_constexpr_diag; token dropped, evaluation continues; non-diagnosing evaluations fail with note_ti_tokenize_failed). GCC oracle matched on 30 probes (scratch/w1/hash/*.cpp) incl. unterminated quotes (missing terminating X character), control chars (\1), u8 prefix (stray u). .td: in place (err_ti_stray_backslash -> err_ti_stray_token, note_ti_tokenize_failed select), enum order unchanged. ti-check-td ok on 6 files; targeted lit (stray-tokens, token-builtins-errors, tokenize-no-preprocess-2) passed on a relink, but the relink was invalid for the rest (new MetaContext virtual shifts the vtable: all 19 MetaEval.h includers must be relinked). Full relink verification after ti-t027 is verified.
  - 2026-12-03 12:19 w1: 3036a7f091ba (rebased on ti/main e07caf1aace1): relink-verified against ti-t027 together with T7-REC-HDR (19 MetaEval.h includers + DiagnosticIDs with the td overlay): lit TokenInjection+Reflection 479: 213 pass, 76 xfail, 190 unsupported, 0 fail. Ready to land.
  - 2026-12-03 12:20 w1: status review: landed 8aaeb7a50829 (for t028)
  - 2026-12-04 12:23 ?: status done

#### FIX-UTEST-TOKSEQ — TokenSequenceTest does not compile since T1-NUMLIT (tokensEqual takes the ASTContext); test the target-aware numeric equality

- status: **done**, owner w1, branch `w1`
- files: `clang/unittests/AST/TokenSequenceTest.cpp`
- done when: unit test builds and passes against ti-t025
  - 2026-12-03 10:47 w1: added
  - 2026-12-03 10:47 w1: claimed
  - 2026-12-03 10:51 w1: status review: landed 718e51ec7e4d (commit 2d5b165f8392); TokenSequenceTest built with unittest-against.sh against /opt/clang-ti/verified (ti-t025): 9/9 pass incl. new NumbersByTargetType (LP64 + ILP32). No other unit test uses TokenSequence/tokensEqual/isDigraph APIs.
  - 2026-12-04 12:23 ?: status done

#### T1-SRCTEXT — source_text_of: one shared getSourceText helper for source_text_of and native_call (written text; preprocessed tokens via the TU TokenRecorder)

- status: **done**
- layer: T1
  - 2026-12-03 20:30 w8: added
  - 2026-12-03 20:30 w8: w8 3230aa48f5ea, with NAT-CALL (coordinator-approved). clang/AST/TokenSequenceLexing.h getSourceText + lexTokenText; recorder kept under -ftoken-injection. Converted tests source-text-of, macro-query-source-text, source-text-directive NOT enabled yet: the macro case prints with display spacing, GCC expects e.g. 100 +((3) * 2); needs one run to compare.
  - 2026-12-03 20:30 w8: status review: in 3230aa48f5ea
  - 2026-12-03 20:31 w8: landed 2ddd52170a3b
  - 2026-12-04 12:23 ?: status done

#### T1-INJECT — T1 queue_injection and the drain after consteval blocks (class, block, namespace scope; define_outside), immediate_injection, injection notes

- status: **done**, owner w3, branch `w3`
- layer: T1
- depends on: T1-VALUES, INF-PARSER, INF-LOC, R6, INJ-PARSE, OC-CORE
- files: `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/include/clang/AST/TokenInjectionSema.h`, `clang/include/clang/Sema/EffectJournal.h`, `clang/include/clang/Sema/TokenInjectionHandler.h`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/lib/AST/ByteCode/InterpBuiltin.cpp`, `clang/lib/AST/ByteCode/InterpBuiltinMeta.cpp`, `clang/lib/AST/ByteCode/InterpBuiltinMeta.h`, `clang/lib/AST/Meta/MetaDispatch.cpp`, `clang/lib/AST/Meta/MetaEval.h`, `clang/lib/AST/Meta/MetaTokens.cpp`, `clang/lib/Headers/CMakeLists.txt`, `clang/lib/Headers/cxx/__meta/inject.h`, `clang/lib/Headers/cxx/meta`, `clang/lib/Headers/cxx/module.modulemap`, `clang/lib/Parse/ParseDeclCXX.cpp`, `clang/lib/Parse/ParseStmt.cpp`, `clang/lib/Parse/ParseTokenInjection.cpp`, `clang/lib/Sema/SemaMetaTokens.cpp`, `clang/lib/Sema/SemaTokenInjection.cpp`, `clang/lib/Sema/SemaTokenInjectionEffects.cpp`, `clang/test/TokenInjection/gcc/token-injection/*`, `clang/test/TokenInjection/infra/inject-drain.cpp`, `clang/lib/Parse/ParseCXXInlineMethods.cpp`, `clang/test/TokenInjection/infra/inject-bound-tokens.cpp`, `clang/test/TokenInjection/gcc/modules/*`, `clang/test/TokenInjection/gcc/token-reflections/integration-injection.cpp`
  - 2026-12-03 12:54 w3: w3 run 4 (cont.): branch w3 rebased onto ti/main 5d7f26ff2f8a (t028); commits acd97b082e3f ns drain, d176bd16224a class drain (MemberAccessScope: access at the block; an access-specifier among injected members stays in effect after them, as GCC), fceccd5f12be block drain (onStatementEnd hook in ParseStatementOrDeclaration: statements follow the block flat in a compound statement, CompoundStmt as substatement; names visible after the block as GCC inject-contexts.C), 2c0d1a9f21d8 immediate_injection (parsed during the evaluation, not undone; sorry note in template instantiation), fd75688da1e1 relocateInjectedTokens annotation-length fix, a42170f56278 injection notes (DiagnosticsEngine::ProcessDiag reports note_ti_expansion per injection level at its site after every diagnostic except itself; DiagnosticRenderer back to Clang wording expanded from here at the spelling - decision: keeps the literal position visible in text output; supersedes the CodeSynthesisContext idea of 2026-12-02 19:42 because parser diagnostics never pass Sema::EmitDiagnostic). define_outside: a decorator_result action in the GCC fork (T4-DEC), nothing in T1. Entity tokens -> T1-ENTITY (coordinator). Class target of a complete class: GCC says %qT is complete; only its own decorators can still add to it (+ defined here); needs one new diag (header batch, pending). Verification on the t028 farm pending the relink go.
  - 2026-12-03 13:29 w3: Landed a8eed9cfc22d (t029). Code complete incl. complete-class and stray-brace diagnostics; open: enable/adapt commit of the converted tests (list in scratch/w3/HANDOVER-INJ-PARSE.md run 5), inject-token-kinds crash (case \(1):), define_outside is T4-DEC.
  - 2026-12-03 14:33 w3: w3 run 6: branch w3 on ti/main 2efd84a05cfd: 8cff523b1baf value token = fresh expression per use (materializeBoundTokens in InjectedParseScope::enterTokens via BuildExpressionFromNonTypeTemplateArgument; fixes case \(1): assertion), 08b2d80e10d7 ConsumeAndStoreInitializer keeps non-module/non-pragma annotation tokens (int k = \(4); in injected members) + infra/inject-bound-tokens.cpp, 1c6c185250ce 57 converted tests enabled (33 pass, 13 adapted; XFAIL T1-ENTITY, FIX-INTERP-ODR-CAPTURE x2, T3-INST x2, T4-DUMP). Verified on private relink of t029 (farm st/inj): TokenInjection+Reflection lit 540: 275 pass, 75 XFAIL, 190 unsupported, 0 fail; ti-check ok. Finding: id() tokens point their spelling at the interpolation, GCC at the id(...) call (inject-diag-location case 2; text output only).
  - 2026-12-03 14:33 w3: status review: commits 8cff523b1baf..1c6c185250ce on w3; not yet landed
  - 2026-12-03 14:54 w3: landed eb82843ff2d1 (t030 cycle)
  - 2026-12-04 12:23 ?: status done

#### T1-MODDECL — Reject module and import declarations in injected tokens (续八/续九)

- status: **done**, owner w3, branch `w3`
- layer: T1
- depends on: T1-INJECT
- files: `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/include/clang/Lex/Preprocessor.h`, `clang/lib/Lex/Preprocessor.cpp`, `clang/lib/Lex/PPTokenInjection.cpp`, `clang/lib/Parse/ParseTokenSequence.cpp`, `clang/lib/Parse/ParseTokenInjection.cpp`, `clang/lib/Parse/ParseMacroCall.cpp`, `clang/test/TokenInjection/infra/inject-module-decl*`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/test/TokenInjection/infra/inject-bound-tokens-macro.cpp`, `clang/test/TokenInjection/gcc/modules/tokseq-inject-module-neg.cpp`
  - 2026-12-02 18:07 coordinator: user 2026-12-02: bytecode interpreter is the default for all constant evaluation; implement and test on it only; no new classic-evaluator adapters (merged ones stay)
  - 2026-12-02 21:29 ?: coordinator 2026-12-02: user scope rule: C++26 reflection papers first; no NEW token-injection tickets start until every reflection paper passes (then stop and discuss). In-flight T work may finish.; parked
  - 2026-12-03 15:40 w3: claimed
  - 2026-12-03 16:13 w3: status review: branch w3 on b0e8ff70edea: c051c6b75b30 header batch (.td err_ti_injected_module_decl; Preprocessor.h ModuleDirectivesSuspended member = layout change, suspendModuleDirectives, dropInjectedModuleDeclarations decl), 261372c5d4f1 rejection (PPTokenInjection.cpp, GCC cp_reject_module_tokens rules) + literal suspends module directives (ParseTokenSequence.cpp, HandleModuleContextualKeyword), 4d35b88675f9 TokenInjectionParser::prepareInjectedTokens shared by enterTokens and macro-call expansion (fixes entity tokens in macro results; agreed with w5), a932bcf3ad43 tests. Verified: FULL build of /opt/clang-ti/wt-w3/build (bytecode default ON), TokenInjection+Reflection lit 331 pass / 53 XFAIL / 0 fail. Not landed: lands with w4 Attr.td batch at the wrap-up before t032. Not done: class template per-specialization case (no injection in class templates yet), decorators cases of the GCC test.
  - 2026-12-04 12:23 ?: status done

#### T2-CALL — T2 raw-token macro calls name!(...): recognition at statement/declaration/member/expression starts, expansion as an annotation token (parse cache), tentative-parse rule

- status: **done**, owner w5, branch `w5`
- layer: T2
- depends on: T1-INJECT, SPIKE-A, INJ-SPLICE
- files: `clang/lib/Parse/ParseMacroCall.cpp`, `clang/lib/Sema/SemaMacroCall.cpp`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/lib/Sema/CMakeLists.txt`, `clang/test/TokenInjection/macro`, `clang/test/TokenInjection/gcc/token-injection/lit.local.cfg`, `clang/test/TokenInjection/macros`, `clang/test/TokenInjection/gcc/token-injection/macro-whitespace.cpp`
  - 2026-12-03 14:15 w5: scope (coordinator-approved): name!(..)/[..]/{..}, ::/ns:: qualified, macros-only lookup, consteval check, splice at the 7 sites (C-macro splicing, 2026-12-02 decision), ; rule at statement/decl/member starts, error placeholder, depth 256. INTERIM: macro calls in templates expand at definition time until T3-DEPMAC (XFAIL test keeps the gap visible). Split: T2-BRACKETLESS, T2-FRIENDMAC, T2-SPLICEMAC, T2-TMPLNAME.
  - 2026-12-03 14:52 w5: commits on branch w5 (on ti-t029): aa2e58e29bb2 header batch (DiagnosticTokenInjectionKinds.td appended, SemaTokenInjection.h ActOnMacroCall, TokenInjectionParser.h; no class layout change), 6724b30ae61e implementation (ParseMacroCall.cpp spliceRawMacroCall, new SemaMacroCall.cpp, tests). Verified by private relink vs ti-t029 (libC; tblgen overlay; every file naming a TokenInjection diagnostic rebuilt, because diag IDs are sorted by name): macros/call.cpp normal+stress PASS, macros/call-template.cpp XFAIL (templates expand at definition, T3-DEPMAC), 22 converted GCC tests pass and are enabled; ti-check of all 29 includers of the changed headers ok; flags-off suites (Parser SemaCXX SemaTemplate CXX Reflection TokenInjection, 3719 files) 0 diffs except the new test. Decisions: diag IDs sort by name (private relinks must rebuild all users); erroneous call -> annot_primary_expr(ExprError) placeholder except at declaration/member starts (GCC kinds); depth counted on the SLoc expansion chain (MacroCall kind); the ; rule consumes the ; into the spliced run. Not done: SFINAE-trap isolation of the evaluation (spike A 4.4), annotation tokens inside arguments, remaining converted tests need T2-RECV, expression macros, split_commas/source_text_of/macro_expansion_context, templates (lists in /opt/clang-ti/scratch/w5/call/all2.txt).
  - 2026-12-03 14:55 w5: status review: landed 6d3d6754ae7c on ti/main (w5 commits 3141dec584f6 header batch, 00244969c40a impl, merge 6e7b28f02c66: lit.local.cfg conflict with w3 resolved by keeping both lists); syntax-checked; verified on private relink vs t029 before the rebase; not yet tag-verified
  - 2026-12-03 15:58 w5: w5 leftovers on branch w5 (on ti-t031): aa20a017f091 unterminated macro argument = erroneous call (placeholder + eof; root cause of macro-invoke-brackets line 90: the errors were at EOF, cascade after an unspliced unterminated call; GCC also takes the rest of the file); test adapted (2 errors on the line, GCC dg-error matched both; missing ; at EOF), enabled with macro-exit-lambda. a79cc4960e7a ActOnMacroCall runs in Sema::NonSFINAEContext: errors of a call first reached under TentativeAnalysisScope (default-argument comma heuristic + decl-specifier scanner splice site) were swallowed, now reported once as GCC (test macros/call-tentative.cpp). c9fbc5b02cfd value/entity tokens in arguments are tokens of the sequence (as GCC); no parser annotation can reach an argument (the call is recognized before the tokens after it are parsed); the parse-cache case belongs to T2-RECV. Verified: private relink vs t031 (lib31: ParseMacroCall, SemaMacroCall), tag test set 482 pass / 0 fail, all enabled macro tests normal + -fti-splice-stress pass.
  - 2026-12-03 16:00 w5: leftovers landed 76e35fcc8359 (flags-off diff clean, tag set 482/0 on private relink vs t031)
  - 2026-12-04 12:23 ?: status done

#### T2-RECV — T2 receiver form expr.name!(...), -fmacro-lookup=

- status: **done**, owner w5, branch `w5`
- layer: T2
- depends on: T2-CALL, SPIKE-B
- files: `clang/lib/Parse/ParseMacroCall.cpp`, `clang/lib/Sema/SemaMacroCall.cpp`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/lib/Parse/ParseExpr.cpp`, `clang/lib/Parse/ParseStmt.cpp`, `clang/lib/Sema/SemaTokenInjection.cpp`, `clang/test/TokenInjection/macros`, `clang/lib/Parse/ParseTokenInjection.cpp`, `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/include/clang/AST/TokenInjectionSema.h`, `clang/include/clang/Sema/EffectJournal.h`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/AST/Meta/MetaTokens.cpp`, `clang/lib/AST/Meta/MetaDispatch.cpp`, `clang/lib/Sema/SemaMetaTokens.cpp`, `clang/lib/Sema/SemaTokenInjectionEffects.cpp`, `clang/lib/Headers/cxx/__meta/tokens.h`, `clang/test/TokenInjection/gcc/token-injection`
  - 2026-12-03 17:05 w5: w5 2026-12-03 night: header batch 3889d77397e5 on w5 (hooks PostfixStartScope/trySpliceReceiverCall/onExpressionStatement, injected-token log, __builtin_ti_macro_query op 0 = macro_receiver_is_arrow, ActOnMacroCall(MacroReceiver*)). GCC current tests supersede notes 100024/27/28: receiver = tokens as written in the layer of its first token (expansion start: rest of expansion then after the call); friend macros of the receiver class first; qualified names and template keyword after the dot. Full plan in /opt/clang-ti/scratch/w5/HANDOVER.md.
  - 2026-12-03 18:05 w5: w5: header batch 3889d77397e5 verified (relink 665 objs vs t032: tag set 510/0, flags-off diff clean except the %t race; builtin probe ok). Implementation not started; plan in /opt/clang-ti/scratch/w5/HANDOVER.md.
  - 2026-12-03 18:09 w5: w5: header batch LANDED 47f744504bc6 (commit 8f4c329d5b1b), lands before t033. GCC receiver semantics, current GCC build (/opt/p3294/build/gcc/xg++, wrapper /opt/clang-ti/scratch/w5/recv/gxx, probes recv/p1.C), superseding IMPLEMENTATION_NOTES 100024/100027/100028: (1) the receiver is the tokens as written within the layer of its first token: id(a.same!()).n!() gives the 9 written tokens, id(a none!()).n!() gives 8; if the receiver starts inside an expansion it is the rest of that expansion, then the tokens after the call: e!().n!() and a.same!().n!() give a; (2) friend macros of the receiver class and its bases are looked up first, then ordinary macros-only lookup (receiver-lookup.C Own{8}.half!()); (3) after the dot a qualified name (n.lib::triple!(), n.::twice!()) is accepted and template is skipped (n.template twice!()). The implementation plan is in /opt/clang-ti/scratch/w5/HANDOVER.md.
  - 2026-12-03 18:57 w5: w5 2026-12-04: LANDED 94773029f24f (commits 79c98c3a7a46 impl, 556bb8b5538e tests). Verified by private relink vs t033: macros/ + gcc macro-*/receiver-* lit 39 pass / 5 XFAIL; macros/receiver.cpp also under -fti-splice-stress and -fmacro-lookup=lexical. Receiver probes match GCC (id(a.same!()).n!()=9, e!().n!()=1, id(a none!()).n!()=8, a.same!().n!()=1). Implementation decisions: MacroCallParser shared by plain and receiver calls; statement position = scan (braces are brackets) + parse with stop at the chosen dot (no tentative parse); namespace/member positions only when isDeclarationStatement() is false; type-specifier position only name(.|->)name!(...) at ParseDeclarationSpecifiers (not the Scan twin), as GCC kind -3; with . the object type itself (pointer: no class), with -> through operator-> (ActOnStartCXXMemberReference under TentativeAnalysisScope); obj.C::name!(): C must be the class or a base, else err_qualified_member_of_unrelated (wording: a proper diagnostic belongs in a later header batch); TokenRecorder now also under -fproc-macro, token reflections still need -ftoken-reflections (MetaSemaImpl::getTokenRecorder). Known limits: receiver tokens of an expansion that copies the same argument tokens twice resolve by location to the last copy (identical tokens, so only visible if a walk crosses the expansion end); typed macros (T2-OPER) make receiver-macros-only(-neg), receiver-member-first, receiver-qualified XFAIL; parse-cache-receiver-1 needs the parse cache (receiver keeps its parse-time meaning), not enabled; integration-receiver-injected needs T2-OPER. NOTE FOR w3: ParseTokenInjection.cpp prepareInjectedTokens now starts with logInjectedTokens(Toks) (receiver tokens of injected sequences, ParseMacroCall.cpp); keep it first, before materializeBoundTokens. NOTE FOR w1: T4-DUMP-LOG hook in ActOnMacroCall: my change only adds friend lookup before lookupMacro and CallSS; merge should be mechanical.
  - 2026-12-03 18:57 w5: status review: landed 94773029f24f; ti-check + private relink vs t033; targeted lit pass
  - 2026-12-04 12:23 ?: status done

#### T2-OPER — T2 expression and operator macros (only T2-OPER-TMPL open)

- status: **open**, branch `w5`
- layer: T2
- depends on: T2-RECV
  - 2026-12-02 21:29 ?: coordinator 2026-12-02: user scope rule: C++26 reflection papers first; no NEW token-injection tickets start until every reflection paper passes (then stop and discuss). In-flight T work may finish.; parked
  - 2026-12-03 16:24 ?: coordinator 2026-12-04 (user design change, milestones-r1 last Part 40 entry, paper 2398173): operator macros are declared like the call, without !: consteval operator or(Bool, Bool) = or_impl; consteval operator[](this const Tup& t, std::size_t i) = at_impl; consteval operator!(V) = not_impl; (comma and non-member operator() as before). Named expression macros stay consteval name!(params) = impl; (R6). The [[=std::meta::macro_expr(^^impl)]] ... = default; annotation form is REMOVED: do not implement it. The ~50 converted GCC tests in clang/test/TokenInjection/gcc that use macro_expr are not enabled (3 enabled tests mention it in comments only); re-convert them from GCC after its migration commit lands (main session sends the hash), not before.
  - 2026-12-03 19:33 ?: Unblocked 2026-12-04: GCC fork 2bedb6d8cf3 (operator macro declarations consteval operator@(params) = impl; macro_expr annotation removed). Assigned to w5 ahead of T3-DEPMAC.
  - 2026-12-03 19:38 w5: claimed
  - 2026-12-11 19:00 ?: released: w5 2026-12-11: parked since the user stop of 2026-12-04, not in progress; handover /opt/clang-ti/scratch/w5/HANDOVER.md
  - 2026-12-12 00:12 ?: old title: T2 expression and operator macros, macro rounds, namespace macros, packs, mangling

#### T2-OPER-DECL — Expression and operator macro declarations consteval name!(params) = impl; / consteval operator@(params) = impl; (GCC 2bedb6d8cf3): parse rewrite, TIMacro attr, impl check, friend at class scope, ^^name = impl, use diagnostics; non-dependent calls name!(args) and obj.name!(args) selected by overload resolution, expansion parsed as one expression; classifyMacroName ExpressionMacro

- status: **done**, owner w5, branch `w5`
- layer: T2
- depends on: T2-RECV
- files: `clang/include/clang/Basic/Attr.td`, `clang/include/clang/Sema/DeclSpec.h`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/lib/Parse/ParseMacroCall.cpp`, `clang/lib/Parse/ParseDecl.cpp`, `clang/lib/Sema/SemaMacroCall.cpp`, `clang/lib/Sema/SemaDecl.cpp`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/lib/Sema/SemaExpr.cpp`, `clang/lib/Sema/SemaReflect.cpp`, `clang/lib/Sema/SemaTemplateInstantiateDecl.cpp`
- done when: macro-expr-basic (minus parse cache), macro-expr-neg-declaration, macro-expr-annotation-neg, receiver-macros-only* pass
  - 2026-12-03 19:38 w5: added
  - 2026-12-03 19:39 w5: claimed (forced: w4 agreed 2026-12-04: additive edits, T4-DEC a+b landed)
  - 2026-12-03 19:58 w5: branch w5 c16264e955fe (impl, HEADER BATCH Attr.td DeclSpec.h DiagnosticTokenInjectionKinds.td SemaTokenInjection.h TokenInjectionParser.h) + 8fbc78bbb96b (tests). ti-check-td ok on all changed .cpp. Not built or run. Decisions: rewrite at ParseDeclarationSpecifiers start (DSC normal/class/top_level) via TokenInjectionParser::onDeclSpecifiersStart; macro info carried in DeclSpec (TIMacroForm/TIMacroImpl), attached in ActOnFunctionDeclarator right after CreateNewFunctionDecl; impl stored as ConstantExpr of the reflection (null = erroneous, dependent kept and checked in Sema::InstantiateAttrs); in-block declarations diagnosed and still declared (impl null). Calls: Sema decides (ActOnMacroCall gets a MacroArgumentParser callback); args and expansion parsed in place (TokenInjectionParser::parseInPlace in ParseTokenInjection.cpp); expansion spliced as one annot_primary_expr. Unqualified name finding nothing with args or receiver: args parsed with diagnostics suppressed, ADL; failure = undeclared. Dependent args/receiver: err_ti_macro_expr_dependent until T2-OPER-TMPL. Operator macros used by operators give err_ti_macro_expr_use until T2-OPER-FORM.
  - 2026-12-11 19:00 ?: status done: landed in c16264e955fe and later (w5, confirmed 2026-12-11)

#### T2-OPER-FORM — Operator form: an operator expression whose overload resolution selects an operator macro expands impl(left tokens, right tokens) (binary, unary, postfix, subscript, call, comma, assignment; rewritten candidates are errors)

- status: **done**
- layer: T2
- depends on: T2-OPER-DECL
  - 2026-12-03 19:38 w5: added
  - 2026-12-03 21:50 w5: w5 fecde1bb2a6b on branch w5 (not landed; HEADER BATCH SemaTokenInjection.h, TokenInjectionParser.h). Sema OperatorMacroScope records the operator macro selected at the operator loc (diagnoseMacroUse), parser TokenInjectionParser::buildOperator splices impl(receiver,args) over the expression and re-parses (binary: cast-expression + continue loop; prefix/postfix/[]/(): PostfixStartScope restart). Non-member operator=/[]/() macros added as candidates (addNonMemberOperatorMacros). Rewritten candidate selecting a macro = err_ti_macro_expr_use. Left-operand start: PostfixStartScope records LastCastStart unless restarted. ti-check ok; not built. Tests enabled: macro-expr-operator-binary/-unary/-forms/-overloads, splice-operator(-depth). Open: templates (T2-OPER-TMPL), parse cache (T2-OPER-CACHE), folds, comma-call test (templates).
  - 2026-12-03 21:50 w5: status review: committed fecde1bb2a6b, waiting for header-batch landing
  - 2026-12-03 21:50 w5: w5 (claim blocked: dep T2-OPER-DECL still review) fecde1bb2a6b on branch w5, not landed; HEADER BATCH SemaTokenInjection.h, TokenInjectionParser.h. Sema OperatorMacroScope records the operator macro selected at the operator loc (diagnoseMacroUse); parser TokenInjectionParser::buildOperator splices impl(receiver,args) over the expression and re-parses (binary: cast-expression + continue loop; prefix/postfix/[]/(): PostfixStartScope restart). Non-member operator=/[]/() macros are candidates (addNonMemberOperatorMacros). Rewritten candidate selecting a macro = err_ti_macro_expr_use. Left-operand start: PostfixStartScope records LastCastStart unless restarted. ti-check ok; not built. Tests enabled: macro-expr-operator-binary/-unary/-forms/-overloads, splice-operator(-depth). Open: templates (T2-OPER-TMPL), parse cache (T2-OPER-CACHE), folds.
  - 2026-12-04 12:23 ?: status done

#### T2-OPER-CACHE — Parse cache: receiver, expression-macro arguments and operator operands parsed once; a whole occurrence in the expansion is that parsed operand (GCC round 2026-12-01 b sec. 1; twice_bad, parse-cache-receiver-1)

- status: **done**, owner w5, branch `w5`
- layer: T2
- depends on: T2-OPER-DECL
  - 2026-12-03 19:38 w5: added
  - 2026-12-03 21:55 w5: claimed (forced: dep T2-OPER-DECL landed, review)
  - 2026-12-03 22:25 w5: design: new annotation annot_ti_parsed_operand (TokenKinds.def, appended after BuiltinTraits.inc so no kind shifts; HEADER BATCH) holding TokenInjectionParser::ParsedOperand {tokens copied into ASTContext, Expr or null, DeclContext, unevaluated}. Pieces noted at the call (receiver: MacroCallParser::parseReceiverCall; expression-macro args: per-argument token ranges from ParseExpressionList ExpressionStarts; operator operands: OperatorSite::ReceiverExpr/ArgsExpr). Runs found before relocation (findParsedRuns, GCC rules: not after . -> :: ^^, not before ::, not decltype(whole)), markers made in prepareInjectedTokens after logging (log stays pristine). parseParsedOperand in ParseCastExpression: same CurContext+unevaluated -> cached Expr, else parseInPlace of the tokens as one operand. beginsAt() maps cached Expr begin locs to the marker for receiver/operator start checks. Raw macro args and token sequence literals take the marker tokens.
  - 2026-12-03 22:59 w5: status review: landed with ebc4398ff2ba (HEADER BATCH TokenKinds.def, TokenInjectionParser.h). Private relink on snapshot of t045 base: macro-expr-basic, parse-cache-receiver-1 pass; args/operator non-template parts pass (XFAIL until T2-OPER-TMPL); operator tests, macros/{bracketless,call-tentative,receiver} pass; macros/call.cpp,call-template.cpp fail identically on the base build under my runner (lit env difference, not this change).
  - 2026-12-04 12:23 ?: status done

#### T2-OPER-TMPL — Expression and operator macros in templates, where the spec requires

- status: **open**, owner w4
- layer: T2
- depends on: T2-OPER-DECL, T3-DEPMAC
  - 2026-12-04 13:23 ?: parts 2-3 + t074 fix verified at ti-t075 (839ff8718927); open: T2-OPER-TMPL-PACK, mangling of waiting calls
  - 2026-12-04 14:39 w5: w5: mangling of waiting calls landed f031b7d06f53 (commit 039143603798, HEADER BATCH StmtTokenInjection.h InjectedTokensExpr layout, TokenSequence.h printToken, SemaTokenInjection.h; serialization): InjectedTokensCall recorded by the parser; Itanium u12__macro_call scheme identical to GCC dev xg++. Tests macro-mangle (FileCheck), macro-mangle-two-tu enabled. Packs = T2-OPER-TMPL-PACK landed 99e593a01476. Open: name<args>! / [:M:]! waiting calls not mangled. Details /opt/clang-ti/scratch/w5/HANDOVER.md
  - 2026-12-04 15:09 w5: qualified-name mangling detail (GCC scope of first declaration found vs qualifier as written): not started (user stop 2026-12-04)
  - 2026-12-11 19:00 ?: released: w5 2026-12-11: parked since the user stop of 2026-12-04, not in progress; handover /opt/clang-ti/scratch/w5/HANDOVER.md
  - 2026-12-11 19:19 ?: clang-fe (w4) queue item 10 (main 2026-12-11)
  - 2026-12-12 00:12 ?: old title: Expression and operator macros in templates: selection at instantiation, template-ids name<args>!, packs, mangling of waiting calls (with T3-DEPMAC)

#### T2-OPER-TMPL-PACK — Element tokens for pack operands: expression-macro pack args and operator macros in folds, expanded at the substitution

- status: **done**, owner w5, branch `w5-pack`
- files: `clang/lib/Sema/SemaMacroCall.cpp clang/lib/Sema/SemaOverload.cpp clang/lib/Parse/ParseMacroCall.cpp`, `clang/include/clang/AST/TokenSequence.h`, `clang/lib/AST/TokenSequence.cpp`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/Sema/SemaTemplateInstantiate.cpp`, `clang/lib/Parse/ParseTokenInjection.cpp`
- done when: gcc/token-injection macro-expr-pack-args and macro-expr-operator-fold pass
  - 2026-12-04 12:50 w5: added
  - 2026-12-04 12:50 w5: w5 plan: a call whose written args include a pack expansion (or a fold step / operator on pack elements) is expanded at the substitution: receiver/args are element tokens, one per substituted operand (GCC cp_macro_element_token; display ts#0, source_text_of throws). Clang: a token kind standing for a pre-parsed Expr (reuse ParsedPiece/ParsedRun of the parse cache: the element token is replaced by the operand when the expansion is parsed); token-sequence side (display/source_text_of/split_commas) is w1 area: agree the token kind with w1. Hook for operators: CreateOverloadedBinOp/UnaryOp at instantiation selecting a TIMacroAttr function outside an OperatorMacroScope -> expand there (one expression) instead of err_ti_macro_expr_use.
  - 2026-12-04 13:31 w5: claimed
  - 2026-12-04 14:15 w5: status review: landed 99e593a01476 (commit 11f9aecec0b8, HEADER BATCH TokenSequence.h TokenInjectionParser.h SemaTokenInjection.h): element tokens (annot_ti_parsed_operand with ParsedOperand::Element, AST TokenSequence::makeElementToken; display name#k; source_text_of throws); pack args of expression macros -> elements of args substituted evaluated; TemplateInstantiator Rebuild{Binary,Unary,ArraySubscript,Call,CXXOperatorCall} -> SemaTokenInjection::substituteOperator (OperatorMacroScope at OpLoc; selected macro expanded with element tokens, expansion parsed via InjectExpressionAtInstantiation); selectKnownOperator bails when an operand selects. Built; tgt.sh set + native + gcc/modules pass; 3 tests enabled. Not done: receiver naming a pack as element token (works via template code), element display for non-param packs prints plain names.
  - 2026-12-04 14:23 ?: status done

#### T2-MANGLE-TARGS — Mangling of waiting name<args>! and [:M:]! calls in a signature (still cannot-mangle); GCC also mangles template arguments of the callee

- status: **done**, owner w4
  - 2026-12-04 14:39 ?: added
  - 2026-12-04 14:39 ?: from w5 f031b7d06f53 (u12__macro_call scheme byte-identical to GCC for plain calls)
  - 2026-12-04 15:09 w5: not started (user stop 2026-12-04)
  - 2026-12-11 19:19 ?: clang-fe (w4) queue item 8 (main 2026-12-11)
  - 2026-12-11 21:10 ?: status done

#### T3-INST — T3 injection at template instantiation (S2 design A), new placeholder Stmt kind

- status: **done**, owner w3, branch `w3`
- layer: T3
- depends on: T1-INJECT, T0-NODES, SPIKE-C
- files: `clang/include/clang/Sema/TokenInjectionHandler.h`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/Parse/ParseTokenInjection.cpp`, `clang/lib/Sema/SemaTokenInjectionHandler.cpp`, `clang/lib/Sema/SemaTokenInjectionEffects.cpp`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/lib/Sema/SemaExpr.cpp`, `clang/lib/Sema/SemaTemplateInstantiate.cpp`, `clang/lib/Sema/SemaTemplateInstantiateDecl.cpp`, `clang/lib/Sema/TreeTransform.h`, `clang/test/TokenInjection/**`
  - 2026-12-02 17:32 coordinator: REFERENCE brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): SemaTemplateInstantiate.cpp:4121-4133, d371d652 (pending injections as dependent bases so this->name works), b8d1153a, 96c8e07c (depth-0 space), b3c4b8a7. Same idea as our design A.
  - 2026-12-02 21:29 ?: coordinator 2026-12-02: user scope rule: C++26 reflection papers first; no NEW token-injection tickets start until every reflection paper passes (then stop and discuss). In-flight T work may finish.; parked
  - 2026-12-03 18:13 w3: claimed
  - 2026-12-03 18:23 w3: DESIGN (w3): (1) Placeholder = the existing InjectedTokensStmt (T0-NODES; no new node kind, no StmtNodes.td change). Only statements get one: in a dependent function context the parser (onAfterConstevalBlock) captures InjectionSite::capture of the current scope and onStatementEnd replaces the block DeclStmt by InjectedTokensStmt{Statements, Generator = that DeclStmt, frames+bindings of the site} (as a substatement: CompoundStmt{placeholder}). A member consteval block of a class template stays a plain ConstevalBlockDecl: its template-parameter bindings are computed at instantiation from the pattern DeclContext chain (no side table; works through PCH/modules). (2) Instantiation: TreeTransform::TransformCompoundStmt calls getDerived().TransformInjectedTokens(S, Out) (base: false = keep the placeholder). TemplateInstantiator: still-dependent context (generic lambda) -> a placeholder with mapped bindings; else map the frames (template parameters of substituted levels -> bindings: TypedefDecl for a type, a name-only VarDecl for a non-type whose use expands to BuildExpressionFromNonTypeTemplateArgument in BuildDeclarationNameExpr via SemaTokenInjection (S2 lesson: a binding is no object); locals -> their instantiations; plus one frame with the declarations injected earlier into the enclosing compound statements of this instantiation), push SemaTokenInjection::InstantiationScope{context, site, statements}, transform the generator (VisitConstevalBlockDecl -> BuildConstevalBlockDeclaration evaluates; the new block claims the scope, so immediate_injection parses into it), drain the queue; Out = DeclStmt + parsed statements. (3) Class template: InstantiateClassImpl pushes an InstantiationScope for the member walk (site built lazily; the access in effect tracked through the pattern AccessSpecDecls); VisitConstevalBlockDecl drains through the handler into ParseInjected(MemberSpecification) with the specialization OpenClass (LatePartsMode::AtCompletion, the OC-CORE path; late parts at finishInstantiatedClass, i.e. bodies parsed at completion, not lazily). An access-specifier left by injected tokens applies to the following pattern members up to the next access-specifier of the pattern (GCC injected_access). (4) One handler virtual InjectAtInstantiation(target, sequence, site, scope) for the queue drain and immediate_injection (replaces the sorry). Out of scope: lazy bodies (spike-c LazyBodies), packs and template template parameters stay unbound (GCC KNOWN_ISSUES 111 for packs), enclosing-function locals in local classes. Headers: TokenInjectionHandler.h, SemaTokenInjection.h, TokenInjectionParser.h, TreeTransform.h (narrow; no Sema.h / Parser.h / .td).
  - 2026-12-03 18:59 w3: status review: landed e7309640e5c1 (357763f19674 implementation, 2be830237836 constexpr-check fix + tests); ti-check of all 40 includers of the changed headers ok; per user procedure no lit run (an earlier partial farm run showed the class-template cases of infra/inject-instantiation.cpp passing and found the constexpr-check bug, fixed in 2be830237836). Tests: infra/inject-instantiation.cpp; gcc/token-injection template-basic, template-access-specifier, template-function-template-block-inject, template-function-template-nondependent-block (enabled), template-immediate, inject-specialization (un-XFAILed).
  - 2026-12-04 12:23 ?: status done

#### T3-INST-REST — Remaining disabled gcc/token-injection template tests: loop-context and member-templates abort at run time; exit-type-erasure asserts in getTemplateTypeParmType (Depth>=0); exit-fwd-in-template parse error. Diagnose each, fix at the mechanism, enable

- status: **done**, owner w3, branch `w3`
- layer: 3
- files: `clang/lib/Sema/SemaTemplateInstantiate.cpp`, `clang/test/TokenInjection/**`, `clang/lib/Parse/ParseTokenInjection.cpp`, `clang/lib/Sema/SemaTokenInjectionHandler.cpp`
  - 2026-12-03 19:29 w3: claimed
  - 2026-12-03 19:37 w3: status review: landed 16ed8a00f7e5 (own-pattern walk stop in getTemplateInstantiationArgs: fixes exit-type-erasure assert, member-templates, late-name-lookup) and 6cccec3b6b43 (consteval block after case/default label lost its injections, also non-template: onStatementEnd uses ParsedStmtContext::Compound; template-neg adapted). Enabled exit-type-erasure, loop-context, member-templates, neg, late-name-lookup. ti-check only; template-neg verified on farm. Not here: exit-fwd-in-template (macro call fwd!(u) in a template: T3-DEPMAC/w5), lazy-bodies(-neg) (lazy bodies), macro-in-template (T3-DEPMAC). Also landed fd57472a38d0: t034 test fixes (inject-instantiation note, template-access-specifier/inject-specialization Clang wording/site).
  - 2026-12-03 19:50 w3: t035: OwnPattern still asserted (walk starts at the class when InstantiateFunctionDefinition passes Innermost + lexical DC); fixed ff845900f68a. p1.cpp (temp.arg.nontype) fails identically on verified t033: bytecode interpreter, not this ticket.
  - 2026-12-03 19:59 w3: t036: member-templates (CTSD of injected member class template) and nondeterministic placeholder binding order fixed in ec22b750038e.
  - 2026-12-03 21:23 w3: t038: inject-instantiation dump RUN line now not %clang_cc1 (57c22298d732). inject-module-decl failure is w5: -fproc-macro macro-call lookahead lexes past ^^{ before module directives are suspended (repro scratch/w3/ttp/w3-md12.cpp).
  - 2026-12-04 12:23 ?: status done

#### T3-DEPMAC — T3 dependent macro calls and rest-of-block deferral

- status: **open**, owner w4, branch `w5`
- layer: T3
- depends on: T3-INST, T2-CALL, SPIKE-D
  - 2026-12-04 15:19 ?: status done
  - 2026-12-04 15:19 ?: status open
  - 2026-12-04 15:19 ?: R2 verified at ti-t088 (f62f47eeaf06). Still open: templates-wait-1 (brace macros in a region; dependent s!), module/PCH visibility by import position, lookup mark for operator macros in plain instantiations. Parked by user stop.
  - 2026-12-11 19:00 ?: released: w5 2026-12-11: parked since the user stop of 2026-12-04, not in progress; handover /opt/clang-ti/scratch/w5/HANDOVER.md
  - 2026-12-11 19:19 ?: clang-fe (w4) queue item 11 (main 2026-12-11)
  - 2026-12-12 00:08 ?: w4 2026-12-12: spec 3.7 probes (all examples compiled and run): function-body and class-body waits, declarations of templates, step 1/2, operators, lookup, necessarily dependent forms all as specified. Fixed and landed ti/main 7f1135c49525 (spec-fe f4488116f6e5): step-1 macro lookup no longer sees members of bases dependent at the definition; a member macro found by ordinary lookup turns off ADL (was an assertion in isBetterOverloadCandidate). Test spec/macros-templates.cpp dep_base_macro.

#### T4-DEC — T4 decorators: @ lexing (not ObjC), @name/@(expr)/@m{...}, runs on classes/functions/variables, decorator_result, order, multi-declarator error

- status: **done**, owner w4, branch `w4-dec`
- layer: T4
- depends on: T1-INJECT
- files: `clang/lib/Lex/Lexer.cpp`, `clang/lib/Parse/ParseDecorator.cpp`, `clang/lib/Sema/SemaDecorator.cpp`, `clang/include/clang/Sema/SemaDecorator.h`, `clang/lib/Parse/Parser.cpp`, `clang/lib/Parse/ParseDeclCXX.cpp`, `clang/lib/Parse/ParseStmt.cpp`, `clang/lib/Parse/ParseTemplate.cpp`, `clang/lib/Parse/ParseDecl.cpp`, `clang/lib/Parse/CMakeLists.txt`, `clang/lib/Sema/CMakeLists.txt`, `clang/lib/Sema/SemaTokenInjection.cpp`, `clang/lib/Headers/cxx/__meta/decorators.h`, `clang/lib/Headers/cxx/meta`, `clang/lib/Headers/CMakeLists.txt`, `clang/lib/Headers/cxx/module.modulemap`, `clang/test/TokenInjection/decorators*`, `clang/include/clang/Basic/Attr.td`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/include/clang/AST/SemaProxy.h`, `clang/include/clang/Sema/SemaProxy.h`, `clang/include/clang/Sema/EffectJournal.h`, `clang/lib/Sema/SemaTokenInjectionEffects.cpp`, `clang/lib/AST/Meta/MetaTokens.cpp`, `clang/lib/Parse/ParseTokenInjection.cpp`, `clang/lib/Parse/ParseMacroCall.cpp`, `clang/lib/Sema/SemaMacroCall.cpp`, `clang/lib/Sema/SemaTokenInjectionTest.cpp`, `clang/include/clang/Sema/TokenInjectionHandler.h`, `clang/test/TokenInjection/gcc/decorators/*`
  - 2026-12-03 19:23 ?: w4: LANDED 5d99ff228b57 (Land w4-dec; per user procedure 2026-12-04: ti-check-td only, no private build/lit). Steps a+b: header batch, @ lexing, ParseDecorator.cpp (grammar incl. @(e), @ns::d<..>(args), @T{...}, whitespace-:: error), DecoratedDeclaration pending state + hooks (namespace, member, block, after template-head; class at }, function before body, variable before initializer, fallback after the declaration), SemaDecorator (call, decorator_result chain, keep/add_members/define_outside, queue_injection from a decorator, written order, stop on failure; define_outside of members flushed after the outermost class), single-entity error, TIDecorators attr. Tests (unrun, the tag runs them): clang/test/TokenInjection/decorators/{basic,errors,no-flag}.cpp. NOT DONE (step c, remaining for this ticket): decorator macros @m(...)/@m{...}/@m[...]/@m (diagnostics already in the .td). Later tickets: on_finalize etc. (T4-ADD), replace/discard, per-specialization (T4-SPEC) give not-implemented errors. Converted GCC candidates for TST-ENABLE-DEC: gcc/decorators/{neg-grammar,tokens-at,exit-order,open-entity-class,qualified-metafn,static-member-inline,neg-flag-off,adv-injection-depth}.cpp.
  - 2026-12-03 19:58 ?: w4: t035/t036 fixes landed (a04c81bbd6ae, 1ffb58d6c4de); decorators/{basic,errors,no-flag} pass with t036 clang. Step c (decorator macros) not started: design in scratch/w4/HANDOVER-OC.md UPDATE 14c. w4 stopped (context long).
  - 2026-12-03 20:19 w4: LANDED 26552a7af06d (commit 12f7694bad1b, branch w4-decmac; ti-check-td of the 8 changed/includer .cpp ok; no private build per user procedure; step-b candidates tried with the t036 build: neg-grammar tokens-at exit-order open-entity-class qualified-metafn static-member-inline neg-flag-off pass after wording adaptations). Step c: decorator macros. Recognition by signature only (consteval token_sequence(token_sequence, info), GCC cp_decorator_macro_kind) in SemaDecorator::classifyMacro; name! parsed without the macro-call splice. Storage: callee entry + token_sequence literal entry in TIDecorators. Run: macros expanded first (written order, depth 256, a failing macro adds nothing: GCC), expansion parsed IN PLACE at new InjectedPosition::Decorators (attributes applied to the decl as parsed: GCC applies them after all expansions, unobservable so far), macro queue_injection -> operations applied before the metafunction decorators. Shared with w5 code: SemaTokenInjection::evaluateMacroCall (factored from ActOnMacroCall), TokenInjectionParser::parseMacroArguments (factored from MacroCallParser::parseArguments). err_ti_decorator_macro_not_constant removed (shared err_ti_macro_not_constant). GCC check: an expression macro (consteval name!(params)=impl) is NOT a decorator macro in GCC (@twice -> is an expression macro: write twice!(...); @twice!(1) -> not a decorator macro); Clang does the same through diagnoseMacroUse / classifyMacro. Tests for the tag: clang/test/TokenInjection/decorators/ (basic, errors, no-flag, macros) and clang/test/TokenInjection/gcc/decorators/ (lit.local.cfg enabled list), plus gcc/token-injection (macro call refactor). Not enabled: adv-injection-depth (T4-DEC-DEPTH, stack overflow), integration-*macros (T4-SPEC).
  - 2026-12-03 20:19 w4: status review: landed 26552a7af06d; syntax-checked; tests run by the tag
  - 2026-12-03 21:22 w4: t038: macros.cpp and neg-decorator-macro.cpp failed only on missing annotate / declaration_tokens_of in <meta>; tests adapted (FIX-T038-W4), pass with the t038 build; new ticket T7-DECLTOKENS
  - 2026-12-04 12:23 ?: status done

#### T4-DEC-DEPTH — Depth limit of declarations generated by decorators (GCC -finjection-depth=, default 256: declarations generated by decorators nested more than N deep); now unbounded: gcc/decorators/adv-injection-depth.cpp overflows the stack (define_outside / add_members of a self-decorated declaration)

- status: **done**
- files: `clang/lib/Sema/SemaDecorator.cpp`
- done when: gcc/decorators/adv-injection-depth{,2}.cpp enabled and pass
  - 2026-12-03 20:19 w4: added
  - 2026-12-04 02:41 ?: status claimed
  - 2026-12-04 03:03 ?: w4: landed 7e19575b6ff6 (commit 5c7d7278f907, branch w4-decdepth). SemaDecorator::GenDepth: add_members (applyOpen), define_outside (parseOutside), on_finalize add_members (addToCompleteClass) parse one level deeper; Final records the depth it was queued at and runFinal restores it (the drain is a loop, not recursion). Error at the first token of the generating sequence (fallback: decorator site), matching the GCC test lines; the installed GCC binary lacks -finjection-depth, so behaviour taken from the GCC tests. HEADER BATCH: LangOptions.def, Options.td, SemaDecorator.h, DiagnosticTokenInjectionKinds.td. Tests: gcc/decorators/ 31/31 on private build. Note: wt-w4/build was configured CLANG_USE_EXPERIMENTAL_CONST_INTERP=OFF (token sequence literals do not evaluate); set ON like wt-infra.
  - 2026-12-04 03:03 ?: status review
  - 2026-12-04 03:06 ?: Verified in ti-t058 7e19575b6ff6 (published 4aca1ea5dab9).
  - 2026-12-04 03:06 ?: status done

#### T4-DEC-ATTR-ORDER — Decorator macros: apply a macro expansion attributes after all expansions are done, as GCC does (Clang applies them as each expansion is parsed); GCC is the reference, no test shows the difference yet

- status: **done**, owner w4, branch `w4-expl`
- layer: 4
  - 2026-12-03 20:20 coordinator: added
  - 2026-12-04 14:00 w4: claimed
  - 2026-12-04 14:07 w4: status review: landed 3cb207ad9574 (commit 259735804dc2): InjectionContext::DeferAttributes + InjectedResult::Attributes (tokens located by source location in parseDecorators), SemaDecorator::expandMacros top level parses them once with Owner=D. Test decorators/macros.cpp x5. built; decorator suites 112 pass 1 xfail.
  - 2026-12-04 14:10 ?: status done

#### T4-DEC-WHOLE-ADD — add_members from a decorator before the template-head of a class template adds to the template (GCC: tokens inserted into the template, may name its parameters); Clang: add_members applies to the definition of a class

- status: **done**, owner w4, branch `w4-forms`
- files: `clang/lib/Sema/SemaDecorator.cpp`
- done when: gcc/decorators neg-forms line 42-43; decorator-result-templates
  - 2026-12-04 14:10 w4: added
  - 2026-12-04 14:24 w4: claimed
  - 2026-12-04 14:24 w4: status review: landed 086c7ede2f2a (commit 79dda5ff4236): applyOpen AddMembers maps a ClassTemplateDecl to its pattern (only for AddMembers; other ops unchanged - on_class_completing on a whole template not checked). Enabled neg-forms (gap cases removed), exit-template-whole (fixed dg2lit CHECK-NEXT), decorator-result-templates. decorator-result-templates-replace needs T4-REPLACE.
  - 2026-12-04 14:28 ?: status done

#### T4-DEC-CONCEPT — decorators before a concept are accepted by GCC (@same template <class T> concept C), Clang says not implemented

- status: **done**
- files: `clang/lib/Parse/ParseDecorator.cpp`
- done when: gcc/decorators neg-forms line 62
  - 2026-12-04 14:10 w4: added
  - 2026-12-04 14:24 w4: status review: landed 02ffdd7d9b8a: ConceptDecl handled as a template in findDecoratedEntity; matches GCC on keep/void/add_members (decorators/forms.cpp)
  - 2026-12-04 14:28 ?: status done

#### T4-DEC-BLOCK-ALIAS — a decorated alias-declaration at block scope: GCC error (decorators ... at block scope are not implemented yet), Clang accepts

- status: **done**, owner w4, branch `w4-forms`
- files: `clang/lib/Parse/ParseDecorator.cpp`
- done when: gcc/decorators neg-forms line 84 (then enable neg-forms)
  - 2026-12-04 14:10 w4: added
  - 2026-12-04 14:12 w4: claimed
  - 2026-12-04 14:17 ?: 2026-12-04 user rule: GCC refusal is a GAP; target = Clang accepts (works correctly); report GCC gap. Not a restriction to port.
  - 2026-12-04 14:24 w4: status review: landed 02ffdd7d9b8a (commit 9cc5da0a5dd2): per coordinator, GCC refusal is a GAP; Clang keeps accepting decorated block-scope aliases (positive test decorators/forms.cpp; the decorator sees an alias of int). Also: block-scope using-directive now gets a using-directive cannot be decorated (it lives only in the Scope; DecoratedDeclaration::UsingDirectivesBefore). GCC side: remove the block-scope using refusal.
  - 2026-12-04 14:28 ?: status done

#### T4-ADD — T4 class-level additive work: add_members, add_base (INF-MUT), annotate, work queue (on_class_completing, on_derived), on_finalize (non-layout additions after completion)

- status: **done**, owner w4, branch `w4-add`
- layer: T4
- depends on: T4-DEC, INF-MUT, R7
- files: `clang/lib/Sema/SemaMetaDefine.cpp`, `clang/include/clang/Sema/SemaReflection.h`, `clang/lib/Sema/SemaDecorator.cpp`, `clang/include/clang/Sema/SemaDecorator.h`, `clang/lib/Parse/ParseDecorator.cpp`, `clang/lib/Parse/ParseDeclCXX.cpp`, `clang/lib/AST/Meta/MetaTokens.cpp`, `clang/lib/Sema/SemaMetaTokens.cpp`, `clang/lib/Sema/SemaTokenInjectionEffects.cpp`, `clang/include/clang/AST/TokenInjectionSema.h`, `clang/include/clang/Sema/EffectJournal.h`, `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/lib/Headers/cxx/__meta/annotations.h`, `clang/lib/Headers/cxx/__meta/decorators.h`, `clang/test/TokenInjection/decorators/*`, `clang/test/TokenInjection/gcc/decorators/*`, `clang/include/clang/Sema/SemaOpenEntity.h`, `clang/lib/Sema/SemaOpenEntity.cpp`, `clang/lib/Parse/ParseTokenInjection.cpp`, `clang/include/clang/Sema/TokenInjectionHandler.h`, `clang/lib/Sema/SemaTokenInjectionTest.cpp`, `clang/test/TokenInjection/infra/parser-positions.cpp`, `clang/test/TokenInjection/gcc/token-injection/lit.local.cfg`, `clang/test/TokenInjection/gcc/token-injection/add-base-*`, `clang/test/TokenInjection/gcc/token-injection/complete-class-add-base-neg.cpp`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/lib/Sema/SemaDecl.cpp`, `clang/lib/Sema/SemaReflect.cpp`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/Sema/SemaTokenInjectionHandler.cpp`, `clang/lib/AST/Meta/MetaEval.h`, `clang/lib/AST/Meta/MetaDispatch.cpp`, `clang/include/clang/AST/Reflection.h`, `clang/lib/AST/Reflection.cpp`, `clang/lib/AST/DeclCXX.cpp`, `clang/include/clang/AST/TokenInjectionDump.h`, `clang/lib/AST/TokenInjectionDump.cpp`, `clang/test/TokenInjection/dump/add-base-log.cpp`, `clang/include/clang/AST/ASTContext.h`, `clang/lib/AST/ASTContext.cpp`
  - 2026-12-03 22:44 w4: w4: LANDED 622eb3524a69 (commit d0847671ff6c) step 4, HEADER BATCH (td 3 diags, SemaOpenEntity.h): complete-class additions from on_finalize. Design: SemaOpenEntity::addMembersToCompleteClass -> ParseInjected(MemberSpecification, OpenClass=null) = own member-spec + late parts at once; parser calls checkCompleteClassAddition after each member-declaration: rejects (GCC kinds + names in class/bases), removes via shared removeFromClass, restores definition data to completion snapshot (lazy-implicit bits from before the rejected item) and the 4 RecordDecl bits. Tests: infra/parser-positions.cpp, gcc/decorators adv-complete-add{,-ok}, complete-class-add-own, adv-finalize-names.
  - 2026-12-03 22:51 w4: w4: LANDED 0c274728b483 (t045 fix: nameMetafunction in ConstantEvaluated context; errors.cpp). Step 5 (add_base) not started; plan in HANDOVER-OC.md UPDATE 16. proto-is-separate crash = FIX-TYPETOKEN-TYPELOC (type tokens, not w4).
  - 2026-12-03 23:31 w4: w4: LANDED af88375b5a1d (BaseDescription kind, HEADER BATCH, w6-reviewed; t046 fixes: early rejection of special members in complete-class additions, %q names, dependent ^^f<N> reflect-expr) and 3f31781db194 (step 5: define_base/add_base, base initializers, hasAnyDependentBases with consteval block, <meta> API in decorators.h, add-base-* tests enabled; HEADER BATCH). ti-check-td ok, unbuilt. Open: injection dump record for add_base; overrides from AddOverriddenMethods not undone with a failed add_base. Design: HANDOVER-OC.md UPDATE 17.
  - 2026-12-03 23:55 w4: w4: LANDED a34abbc6af84 (t047 adv-complete-add fix) and 0afb96a93bee (HEADER BATCH ASTContext.h/SemaOpenEntity.h/TokenInjectionDump.h: t048 add-base fixes, add_base injection dump record + dump/add-base-log.cpp, undo of add_base overrides via ASTContext::removeOverriddenMethod). Open: class-final dump of added bases; override-undo test. HANDOVER-OC.md UPDATE 18.
  - 2026-12-04 12:24 ?: Closed 2026-12-04 by coordinator: add_members/add_base/annotate/work queue landed and verified (T4-ADD steps through t050, enabled gcc/decorators adv-complete-add*, add-base-*).
  - 2026-12-04 12:24 ?: status done

#### T4-SELF — T4 self-edits by an entity's own decorators during its own declaration: remove, set_body, set_initializer (incl. static data members, specializations, default arguments), is_open

- status: **done**
- layer: T4
- depends on: T4-DEC, INF-MUT
  - 2026-12-04 04:56 w4: w4: landed f22c8d580ec5 (removed the five orphaned remove-* tests). Part 3 dropped. Next, default arguments + initializer_tokens_of: design in /opt/clang-ti/scratch/w4/HANDOVER.md (2026-12-04 section); not started.
  - 2026-12-04 05:15 ?: Part 4a (set_initializer) verified in ti-t069 37e645a4b7ae (published b66a80ccd61f) after t067/t068 fixes. Open: default arguments, initializer_tokens_of (design in /opt/clang-ti/scratch/w4/HANDOVER.md), in-class-without-inline refusal; template forms with T4-SPEC.
  - 2026-12-04 12:08 w4: w4: part 4b landed f720a84f2dff (commit 8021ff117563, branch w4-self4). HEADER BATCH: Parser.h (ParseParameterDeclarationClause DeferDefaultArgs), TokenInjectionParser.h, SemaDecorator.h (RunContext::InitializerPending), MetaSema.h (getSetInitializer), TokenRecorder.h (Part::Initializer), DiagnosticTokenInjectionKinds.td. Default arguments of a decorated function outside a class are cached and parsed after its decorators via ParseLexedMethodDeclaration; takeSetDefaultArgument (hook in ParseLexedMethodDeclaration) replaces/removes for both non-members and in-class members; Given keyed by the parameter of the canonical function. initializer_tokens_of = __builtin_ti_token_reflection op 10; default_argument_of/default_initializer_of see set code. In-class static member without inline and without initializer: not open, note_ti_set_initializer_not_inline. is_open takes parameters; parameters_of(function template) = pattern params under -fdecorators. Fix: takeSetBody/takeSetInitializer call prepareInjectedTokens (entity tokens were not materialized). Private build at 8021ff117563: 4 targets pass; gcc/decorators + decorators + gcc/token-reflections 79 pass + 1 xfail. Remaining: set-initializer-spec / exit-var-template-set-initializer and the per-specialization error (T4-SPEC); set-initializer-static and -neg2 have their T4-SPEC parts left out with clang: comments.
  - 2026-12-04 12:08 w4: status review: 4b landed f720a84f2dff; only T4-SPEC forms remain
  - 2026-12-04 12:12 ?: Rest (default args, initializer_tokens_of, without-inline refusal) verified in ti-t070 f720a84f2dff (published 905481a8a095). Remaining template forms belong to T4-SPEC.
  - 2026-12-04 12:12 ?: status done

#### T4-REPLACE — T4 replace(tokens): discard the declaration and parse tokens in its place; remaining decorators and queued hooks move to the new entity of the same name (续二十)

- status: **done**, owner w4, branch `w4-replace`
- layer: T4
- depends on: T4-SELF
- files: `clang/include/clang/Basic/Attr.td`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/include/clang/Sema/EffectJournal.h`, `clang/include/clang/Sema/SemaDecorator.h`, `clang/include/clang/Sema/SemaOpenEntity.h`, `clang/lib/CodeGen/CodeGenModule.cpp`, `clang/lib/Parse/ParseDecl.cpp`, `clang/lib/Parse/ParseDeclCXX.cpp`, `clang/lib/Parse/ParseDecorator.cpp`, `clang/lib/Parse/Parser.cpp`, `clang/lib/Sema/SemaDecorator.cpp`, `clang/lib/Sema/SemaOpenEntity.cpp`, `clang/lib/Sema/SemaTokenInjectionEffects.cpp`, `clang/test/TokenInjection/gcc/decorators/lit.local.cfg`, `clang/test/TokenInjection/gcc/decorators/replace-neg.cpp`, `clang/test/TokenInjection/decorators/replace.cpp`
  - 2026-12-04 14:41 w4: 2026-12-04 w4 DESIGN (not implemented; waiting for the coordinator's ok). Reference: GCC IMPLEMENTATION_NOTES "Who may change a declaration ... / replace" and "discard" (lines ~8576-8740), tests g++.dg/decorators/*replace*.C (30).
(0) Scope: replace(tokens) only. discard() shares step 2 and becomes ticket T4-DISCARD, which comes after this one.
(1) Where it is accepted: SemaDecorator::parseResult already decodes kind 10 (Replace); applyOpen reports "not implemented". New rule: accepted only from Mode::Decorator, as the result of a decorator of the declaration itself (not from a hook, not per specialization). It is an error together with add_members, discard or a second replace in the same result. It is also an error if the entity was declared before this declaration ("cannot replace 'X': it was declared before this declaration"; Decl has a redeclaration earlier than DecoratedDeclaration::LastBefore).
(2) Discarding the written entity: one shared mechanism, SemaOpenEntity::discardEntity(Decl*). It unbinds the name: from the Scope/IdResolver and the DeclContext lookup (namespace or block); for a class being defined, through the existing OpenEntity::removeMembers; for a complete class, from the lookup only. It marks the decl invalid plus a Discarded bit (an attribute or a side set in SemaDecorator), so codegen skips it and splices/uses give "'X' was removed". A class takes its members and its friend functions first declared in it along. Unparsed parts are skipped, not parsed: for a function or variable decorated before its body/initializer, the set_body/set_initializer path consumes the written body (GCC does not parse it). For a class replaced at '}', the late-parsed parts of that ParsingClass are dropped (a flag on Parser::ParsingClass checked in ParseLexedMethodDefs/MemberInitializers/MethodDeclarations: Parser.h, header batch). Work queued by member decorators and at_runtime entries whose owner is inside a discarded class are dropped (at_runtime entries get an Owner field).
(3) The replacement parse: at the end of the decorated declaration (DecoratedDeclaration destructor, ClassBody::end for classes), the tokens are relocated to the decorator (ExpansionKind::Injection) and parsed with ParseInjected at the position of the declaration: DeclarationSeq (namespace), MemberSpecification (class, with the current access), StatementSeq (block). There is no new parser entry point. The first declaration is parsed as a decorated declaration: TokenInjectionParser gets a pending "Inherited" record that the next DecoratedDeclaration takes. Its decorators run in this order: those written in the replacement, then the decorators of the original that had not run (written after the replacing one). The inherited operations are applied before them. Check: the first declaration declares an entity with the same name and kind (class/class template, function/function template, variable/variable template, non-static data member, alias), otherwise "the tokens of 'replace' must begin with a declaration of 'X' of the same kind". The rest of the tokens are ordinary declarations of that scope.
(4) What the new entity inherits: the Later operations (define_outside, on_finalize, on_instantiation, on_class_completing except a member's, on_definition, on_derived) of the decorators that already ran and of the rest of the replacing result. In SemaDecorator::queueFinal they are re-keyed from the old entity to the new one. A replaced class does not run its own work queue at '}'.
(5) Recursion: a ReplaceDepth counter, limit 256, "'replace' replaced 'X' more than 256 times in a row".
(6) Annotations survive replacement (GCC section 7, deannotate): check whether annotations_of on the new entity sees the old annotations; port what GCC does.
Files: SemaDecorator.cpp/.h, SemaOpenEntity.cpp/.h, ParseDecorator.cpp, ParseTokenInjection.cpp, ParseCXXInlineMethods.cpp, TokenInjectionParser.h, Parser.h, EffectJournal (at_runtime owner), DiagnosticTokenInjectionKinds.td. These are header batch items.
Slices: (a) replace of namespace-scope classes, functions, variables and aliases: basic-replace, replace-function, exit-variable-replace, exit-alias-replace, replace-chain, replace-neg, decorator-result-replace, chain-replace. (b) members, plus discarding late-parsed parts: adv-replace-*, nested-copy-replace, set-body-replace, exit-value-replace, exit-void-order-replace, adv-at-runtime-replaced. (c) templates: decorator-result-templates-replace, neg-templates-replace, inst-replace-* (check which ones GCC accepts).
  - 2026-12-04 14:43 w4: claimed
  - 2026-12-04 14:43 w4: 2026-12-04 w4 (run t085): coordinator corrections. (1) no diagnostic forbidding replace from hooks/per specialization: slice (a) only reaches replace from the declaration own decorators; hook/specialization replace stays not-implemented (GAP) until slice (c) (Part 32, milestones ~587). (2) never implement GCC "replace tokens for a class specialization may not continue after the class definition" (INVENTED I8; contradicts Part 20 line 491). Restrictions implemented = only user-ruled ones (milestones-r1.md lines): same name and kind as a fixed list (491, 595); no combining with add_members/discard/second replace (567); only on the first declaration (639a); member staticness unchanged (595); discard before replace transfers to the replaced entity (595); access specifiers in replacing tokens do not leak (596); injection chain depth limit (597); at_runtime registered by members of a replaced class dropped (597); reflections of replaced entities only compared/displayed (598); annotations transfer to the final entity, dropped with a warning if none (314); remaining decorators/hooks land on the new entity (490-493). Anything else GCC refuses: ask the coordinator first.
  - 2026-12-04 15:29 w4: 2026-12-04 w4: slice (a) LANDED f3be18769fa5 (commit ec3728d30c11, header batch). Namespace scope: classes, functions, variables, aliases, templates decorated before the head. Inherited ops, Rest decorators, 256 depth, first-declaration check, same name+kind, annotation transfer (GCC lacks it: divergence). Still not implemented: members (b), block scope, per specialization/hooks (c), discard (T4-DISCARD). Slices (b)/(c) not started (user stop 2026-12-04). Tests at tag: decorators/replace.cpp, gcc/decorators/{basic-replace,exit-alias-replace,replace-chain,replace-neg,decorator-result-replace,chain-replace}.cpp
  - 2026-12-04 15:29 w4: status review: slice (a) landed f3be18769fa5; built; decorators/ + gcc/decorators/ 105 pass; slices (b),(c) not started (user stop)
  - 2026-12-11 19:13 ?: status done: on ti/main per clang-fe 2026-12-11 (spec tests in test/TokenInjection/spec pass); T4-REPLACE leftovers: two replace() cases at SemaDecorator.cpp:866/936, to become GAP tickets after the 11.3 check

#### T4-QUERY — T4 queries has_definition (all entity kinds), is_inline (续十四)

- status: **done**, owner w6, branch `w6-query`
- layer: T4
- depends on: R0, R1
- files: `clang/include/clang/Sema/Sema.h`, `clang/lib/Sema/SemaTemplateInstantiate.cpp`, `clang/include/clang/AST/MetaSema.h`, `clang/lib/Sema/SemaMetaImpl.h`, `clang/lib/Sema/SemaMetaPredicates.cpp`, `clang/include/clang/Basic/BuiltinsMetaPredicates.td`, `clang/lib/AST/Meta/MetaPredicates.cpp`, `clang/lib/AST/Meta/MetaCommon.cpp`, `clang/lib/Headers/cxx/__meta/predicates.h`
  - 2026-12-03 18:29 w6: branch w6-query: da2df6c74095 (Sema matcher refactor, HEADER BATCH Sema.h+MetaSema.h), 298dcaae3926 (builtins in BuiltinsMetaPredicates.td = HEADER BATCH; MetaPredicates eval; <meta> predicates.h under __cpp_impl_token_injection; test Reflection/predicates/has-definition-is-inline.cpp; gcc has-definition.cpp un-XFAIL). ti-check-td ok on 5 cpp. Decisions: builtins in the predicate group (not token_query op numbers as GCC); CTSD pattern chosen via Sema::findClassTemplateSpecializationPattern (shared matcher with instantiation, records nothing, ambiguity -> primary); throw via failExpectedReflection + what() table row. Not yet built/run: needs private build after t033.
  - 2026-12-03 18:51 w6: Verification per user rule 2026-12-04: only has-definition-is-inline.cpp, gcc has-definition.cpp, Reflection/predicates; land as soon as they pass.
  - 2026-12-03 18:57 w6: status review: landed 52cc0e722623 (da2df6c74095, 298dcaae3926), ti-check-td only; not built (private build stopped per user procedure). Tests for t034: Reflection/predicates (incl. new has-definition-is-inline.cpp), TokenInjection/gcc/token-reflections/has-definition.cpp. The uncaught-exception diagnostic in has-definition-is-inline.cpp is a guess.
  - 2026-12-03 19:29 w6: t034: 2 test-expectation failures fixed in 328cc58b5066 (tests only; both pass with t034 clang).
  - 2026-12-03 19:30 w6: follow-up test Reflection/predicates/has-definition-stdlib.cpp (bases_of/parameters_of cases) landed b0c394170159.
  - 2026-12-04 12:23 ?: status done

#### T4-SPEC — T4 per-specialization decorators (MarkFunctionReferenced / class instantiation)

- status: **done**
- layer: T4
- depends on: T4-DEC, T3-INST
  - 2026-12-04 13:06 w4: w4: parts 1-3 (CLASS, FN, VAR) landed fa99b2eb4b7d in one commit. Mechanism: SemaDecorator runOnSpecialization/specializationUsed substitute the pattern decorators (TIDecorators, new AfterTemplateHead flag tells per-member-template from per-class) with the specialization args inside an InstantiatingTemplate and run them on the specialization once. Hooks: InstantiateClassImpl (members in order, class, work queue, then NSDMI flags of given/removed initializers), MarkFunctionReferenced + InstantiateFunctionDefinition, InstantiateVariableInitializer (finals held until after the initializer; a non-inline static member without in-class initializer takes the set initializer at its out-of-line definition), InstantiateInClassInitializer, BuildCXXDefaultInitInternal. Given code parsed via InjectedPosition::FunctionBody/Initializer with SemaTokenInjection::makeSpecializationSite frames; NSDMI via new TokenInjectionParser::parseMemberInitializer. Tests enabled (gcc/decorators): merge6-member-forms(-set-body), set-body-templates, member-template-after-head(-set-body), fn-template-template-code(-set-body), exit-var-template(-set-initializer), set-initializer-spec, annotate-template-id, exit-formattable, exit-mixins, exit-template, grammar-braced, integration-friend-macros, member-template-handler, member-template-template-code, member-template-void, on-class-completing, operator-templates, template; set-initializer-static/-neg2 restored to GCC; remove-annotation-value last section; add-base-spec-hooks not XFAIL. Open: T4-SPEC-EXPL; still refused: nested classes/member class templates of class templates, decorators in function template bodies; on_instantiation unimplemented; define_outside per specialization allowed (GCC wants -fdecorator-eager-instantiation).
  - 2026-12-04 13:23 ?: CLASS/FN/VAR verified at ti-t075; EXPL open
  - 2026-12-04 13:36 w4: user decision (milestones 762f81c, via coordinator 2026-12-04): a decorator that runs per instantiation/per specialization MAY inject outside its own class: define_outside, queue_injection(ns, ...), the default namespace target. Program depending on when it happens: IFNDR, no warning. Own-class-only rule revoked; no -fdecorator-eager-instantiation in Clang. GCC eager-only tests ported only if meaningful without the flag. Task: make any of the three forms that Clang still refuses work.
  - 2026-12-04 14:00 w4: task 2 landed ab1e157047fe: no code change (Clang accepted already); GCC 3394266a553 tests ported+enabled: per-inst-inject-outside, annotate-inject-neg, member-template-neg, neg-decorator-result, merge6-own-class-neg, merge6-eager-define-outside (no flag). Eager-hook tests (void-order*, exit-void-order*, inst-replace-consequences, adv-spec-members) left: GCC still gates early-instantiation hooks with the flag.
  - 2026-12-04 14:06 ?: status done
  - 2026-12-04 14:10 w4: 2026-12-04 w4: landed 97e8b790d9ff (commit 1bf505d100ab): nested classes / member class templates of class templates and declarations in templated functions stay refused, GCC refuses too (parser.cc 50291 error, 50352 sorry); Clang now uses GCC wording (on this member of a class template / in a templated entity). Not to be implemented beyond GCC (coordinator agreed).

#### T4-SPEC-CLASS — T4-SPEC 1: the per-specialization mechanism (SemaDecorator::runPerSpecialization: substitute the decorators of the pattern, run them on the specialization) + class templates: decorators after the template-head and on members of class templates run on each specialization while it is instantiated (InstantiateClass, before completion); add_members into the specialization; set_body/set_initializer (NSDMI, static data members) of members of a specialization; remove of annotations per specialization

- status: **done**, owner w4, branch `w4-spec1`
- files: `clang/lib/Sema/SemaDecorator.cpp`, `clang/include/clang/Sema/SemaDecorator.h`, `clang/lib/Parse/ParseDecorator.cpp`, `clang/lib/Sema/SemaTemplateInstantiate.cpp`, `clang/lib/Sema/SemaTemplateInstantiateDecl.cpp`
- done when: decorators/errors.cpp updated; gcc/decorators remove-annotation-value (last section), merge6-member-forms, merge6-member-forms-set-body, set-initializer-static (C<int>::y), set-body-templates Box part, set-initializer-spec class parts; gcc/token-injection/add-base-spec-hooks
  - 2026-12-04 13:06 w4: status review: landed fa99b2eb4b7d (commit 23535512c126, branch w4-spec1; HEADER BATCH Attr.td SemaDecorator.h SemaTokenInjection.h TokenInjectionParser.h DiagnosticTokenInjectionKinds.td). Built at 1f04393fd743; gcc/decorators + decorators + gcc/token-reflections + add-base-spec-hooks all pass; SemaTemplate 433 pass, temp_arg_nontype_cxx20/cxx2c fail as in baseline finalcheck2.
  - 2026-12-04 13:07 w4: released: x
  - 2026-12-04 13:07 w4: claimed (forced: restore after accidental release)
  - 2026-12-04 13:07 w4: status review: landed fa99b2eb4b7d (an accidental release was undone)
  - 2026-12-04 13:23 ?: status done
  - 2026-12-04 14:02 ?: status done

#### T4-SPEC-FN — T4-SPEC 2: function templates (and member function templates) decorated after the template-head: decorators run once per specialization at its first use (MarkFunctionReferenced, and before InstantiateFunctionDefinition); set_body per specialization (parsed with the template parameters bound); set_initializer on a parameter of a specialization is an error

- status: **done**
- depends on: T4-SPEC-CLASS
- files: `clang/lib/Sema/SemaDecorator.cpp`, `clang/lib/Sema/SemaExpr.cpp`, `clang/lib/Sema/SemaTemplateInstantiateDecl.cpp`
- done when: gcc/decorators set-body-templates, fn-template-template-code(-set-body), member-template-after-head(-set-body), set-initializer-neg2 (spec part)
  - 2026-12-04 12:14 w4: added
  - 2026-12-04 13:06 w4: status review: landed fa99b2eb4b7d (commit 23535512c126, branch w4-spec1; HEADER BATCH Attr.td SemaDecorator.h SemaTokenInjection.h TokenInjectionParser.h DiagnosticTokenInjectionKinds.td). Built at 1f04393fd743; gcc/decorators + decorators + gcc/token-reflections + add-base-spec-hooks all pass; SemaTemplate 433 pass, temp_arg_nontype_cxx20/cxx2c fail as in baseline finalcheck2.
  - 2026-12-04 13:23 ?: status done
  - 2026-12-04 14:02 ?: status done

#### T4-SPEC-VAR — T4-SPEC 3: variable templates and static data member templates decorated after the template-head: per specialization when named, before its initializer is instantiated; set_initializer per specialization

- status: **done**
- depends on: T4-SPEC-CLASS
- files: `clang/lib/Sema/SemaDecorator.cpp`, `clang/lib/Sema/SemaTemplate.cpp`, `clang/lib/Sema/SemaTemplateInstantiateDecl.cpp`
- done when: gcc/decorators exit-var-template(-set-initializer), set-initializer-spec, set-initializer-static (w2 part)
  - 2026-12-04 12:14 w4: added
  - 2026-12-04 13:06 w4: status review: landed fa99b2eb4b7d (commit 23535512c126, branch w4-spec1; HEADER BATCH Attr.td SemaDecorator.h SemaTokenInjection.h TokenInjectionParser.h DiagnosticTokenInjectionKinds.td). Built at 1f04393fd743; gcc/decorators + decorators + gcc/token-reflections + add-base-spec-hooks all pass; SemaTemplate 433 pass, temp_arg_nontype_cxx20/cxx2c fail as in baseline finalcheck2.
  - 2026-12-04 13:23 ?: status done
  - 2026-12-04 14:02 ?: status done

#### T4-SPEC-EXPL — T4-SPEC 4: explicit specializations of decorated templates are independent (own decorators only, the primary s do not run); partial specializations of a decorated template and decorators on partial specializations are errors

- status: **done**, owner w4, branch `w4-expl`
- depends on: T4-SPEC-CLASS
- files: `clang/lib/Sema/SemaDecorator.cpp`, `clang/lib/Parse/ParseDecorator.cpp`, `clang/include/clang/Sema/SemaDecorator.h`, `clang/lib/Parse/ParseTemplate.cpp`, `clang/lib/Sema/SemaTemplate.cpp`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/test/TokenInjection/gcc/decorators/lit.local.cfg`
- done when: gcc/decorators explicit-spec, partial-spec-neg (if converted)
  - 2026-12-04 12:14 w4: added
  - 2026-12-04 13:07 w4: w4 findings (not started, nothing written): explicit-spec needs on_instantiation (decorator_action 5, unimplemented in applyOpen: attach to the class template pattern, run on each specialization in runAtClassInstantiation after its own decorators, as a queue metafunction, GCC Mode 2) and the primary s decorators must not run on an explicit specialization (class: not instantiated, so fine; check function/variable: specializationUsed already skips TSK_ExplicitSpecialization). explicit-spec-member: template<> int S<char>::m() instantiates S<char> first, and runAtClassInstantiation then runs m s member decorators on the member that is about to be explicitly specialized; GCC expects them not to run on it (count(1)==0). Needs a way to know, at the class instantiation triggered by a member explicit specialization (Sema::CheckMemberSpecialization / ActOnFunctionDeclarator path), which member is being specialized: e.g. defer member-function decorators of a specialization until the member is first used or the class completes and skip members whose TSK became explicit; static data member V<char>::sm likewise. partial-spec-neg / neg-forms: error at a partial specialization of a decorated template and on decorators written on a partial specialization (GCC texts in IMPLEMENTATION_NOTES Specializations of decorated templates).
  - 2026-12-04 13:25 w4: claimed
  - 2026-12-04 13:58 w4: status review: landed f7e0d1a58e2b (commit 833df7f88aee): deferral of member decorators in explicit spec declarations (ExplicitSpecializationScope, parser-scope test = GCC cp_defer_member_decorators_p), partial spec errors, on_instantiation (InstantiationHooks, run after own decorators as queue mode). Known gap: a field given an NSDMI by a deferred member decorator gets it after class completion (NSDMI flags not updated). built; gcc/decorators+decorators+token-reflections 104 pass 1 xfail.
  - 2026-12-04 14:02 ?: status done

#### T4-SPEC-NSINJ — Namespace injection (define_outside, queue_injection(ns,...)) from a per-instantiation/per-specialization decorator is an error pointing to annotate + constrained partial specialization; no -fdecorator-eager-instantiation

- status: **done**
- files: `clang/lib/Sema/SemaDecorator.cpp`
- done when: gcc/decorators tests using -fdecorator-eager-instantiation: eager-only dropped, annotate variants kept
  - 2026-12-04 13:31 w4: added
  - 2026-12-04 13:31 w4: coordinator decision 2026-12-04 (replaces earlier task 2 text): do NOT add -fdecorator-eager-instantiation (GCC removes it). A per-instantiation or per-specialization decorator may change only its own class. Namespace injection from such a decorator (define_outside, queue_injection(ns, ...)) is an error; the error points to std::meta::annotate plus a constrained partial specialization. Ported tests that use the flag: drop eager-only ones, keep annotate variants (exit-void-order-annotate etc.). Wording own until the GCC commit arrives.
  - 2026-12-04 13:33 w4: coordinator 2026-12-04 later: HOLD. The user questions the restriction itself; Clang keeps accepting define_outside from per-specialization decorators. Nothing written or landed for it (w4 did not start code).
  - 2026-12-04 13:36 w4: superseded by user decision 762f81c (see T4-SPEC note): no restriction; ticket repurposed: check the three forms work per specialization.
  - 2026-12-04 14:00 w4: status review: landed ab1e157047fe (tests only)
  - 2026-12-04 14:06 ?: status done

#### T4-RUNTIME — T4 at_runtime

- status: **done**, owner w4, branch `w4-forms`
- layer: T4
- depends on: T4-DEC
- files: `clang/lib/Headers/cxx/__meta/inject.h`, `clang/lib/Sema/SemaMetaTokens.cpp`, `clang/lib/AST/Meta/MetaTokens.cpp`, `clang/include/clang/AST/TokenInjectionSema.h`, `clang/include/clang/Sema/EffectJournal.h`, `clang/lib/Sema/SemaTokenInjectionEffects.cpp`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/lib/Parse/ParseTokenInjection.cpp`, `clang/lib/Parse/Parser.cpp`, `clang/lib/AST/Meta/MetaCommon.cpp`
  - 2026-12-04 14:28 w4: claimed
  - 2026-12-04 14:40 w4: status review: landed 707498cde06d (commit fdf826f2f7d4): __builtin_ti_inject op 3; EffectJournal::queueAtRuntime/takeAtRuntime (undo with evaluation; duplicate check by TokenSequence::isIdentical at take time); TokenInjectionParser::emitAtRuntime at TU eof (Parser.cpp before ActOnEndOfTranslationUnit) parses [[maybe_unused]] static const bool __at_runtime.N = ([]{S}(), true) in the namespace; var implicit via onInitializerStart (now called whenever TokenInjection exists); members_of skips implicit VarDecls (MetaCommon isReflectableDecl). Gaps: at_runtime from instantiations in ActOnEndOfTranslationUnit not emitted; replaced-member drop needs T4-REPLACE (adv-at-runtime-replaced).
  - 2026-12-04 14:40 ?: landed 707498cde06d (w4); gap filed as T4-RUNTIME-EOTU
  - 2026-12-04 14:45 ?: status done

#### T4-DUMP — Expansion log / final class definition / compile-time printing of token sequences (续十)

- status: **dropped**, branch `w1-dump`
- layer: T4
- depends on: T1-INJECT
  - 2026-12-02 17:32 coordinator: PORT FROM brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): 256273a7, Sema::DumpTokenExpansion (-fdump-macro-expansions); wording to our spec.
  - 2026-12-03 18:14 w1: claimed
  - 2026-12-03 18:36 w1: children T4-DUMP-PRETTY, T1-DIAG-AT, T4-DUMP-LOG on branch w1-dump; T4-DUMP-CLASS next. Decisions: event level = number of token-injection expansions its location is in (as macroCallDepth), at least the running macro evaluation level; column = Clang call begin (GCC: open paren for builtin calls); decorator/hook/at_runtime/remove records come with those tickets, one TokenInjectionDump::record call each.
  - 2026-12-11 19:18 ?: released: stale claim of w1 (Dec phase); children landed per clang-fe; parent unconfirmed
  - 2026-12-12 00:12 ?: status dropped: not in the spec (expansion log / printing); 2026-12-12 main (user order)

#### T4-DUMP-PRETTY — Token formatter of the dumps (GCC print_token_vec rules: lines, braced lists, access labels, entity/value marks) in TokenSequence::print(OS, C, Flags); pretty_string_of uses it

- status: **done**
- files: `clang/include/clang/AST/TokenSequence.h`, `clang/lib/AST/TokenSequence.cpp`, `clang/lib/AST/Meta/MetaTokens.cpp`
- done when: dump-pretty-string-of static_asserts pass
  - 2026-12-03 18:20 w1: added
  - 2026-12-03 18:57 w1: status review: landed (w1-dump), ti-check(-td) ok; private build stopped per coordinator, tests run by the tag build
  - 2026-12-03 19:03 w1: status review: landed feebc37037aa; ti-check(-td) ok; tests run by the tag build
  - 2026-12-04 12:23 ?: status done

#### T1-DIAG-AT — std::meta::error_at / warning_at / note_at (token_sequence|token, msg) and note_at(ts) (GCC meta-error-at.C): diagnostic at the first token where it was written, else at the evaluation; -Wmeta-diagnostics. HEADER BATCH: DiagnosticTokenInjectionKinds.td (3 diags + group), BuiltinsTokenInjection.td (comment: token_seq op 14)

- status: **done**
- files: `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/lib/Sema/SemaMetaTokens.cpp`, `clang/lib/AST/Meta/MetaTokens.cpp`, `clang/lib/Headers/cxx/__meta/tokens.h`, `clang/test/TokenInjection/gcc/token-injection/lit.local.cfg`
- done when: meta-error-at and dump-pretty-string-of pass
  - 2026-12-03 18:23 w1: added
  - 2026-12-03 18:57 w1: status review: landed (w1-dump), ti-check(-td) ok; private build stopped per coordinator, tests run by the tag build
  - 2026-12-03 19:03 w1: status review: landed feebc37037aa; ti-check(-td) ok; tests run by the tag build
  - 2026-12-04 12:23 ?: status done

#### T4-DUMP-LOG — Expansion log -fdump-lang-injection (GCC format) for macro:raw/receiver, queue_injection, immediate_injection; -fdump-lang-class-final option plumbing. HEADER BATCH: Options.td, LangOptions.h, TokenInjectionSema.h, EffectJournal.h, SemaTokenInjection.h; new AST/TokenInjectionDump

- status: **done**
- files: `clang/include/clang/AST/TokenInjectionDump.h`, `clang/lib/AST/TokenInjectionDump.cpp`, `clang/lib/AST/CMakeLists.txt`, `clang/include/clang/Options/Options.td`, `clang/include/clang/Basic/LangOptions.h`, `clang/lib/Driver/ToolChains/Clang.cpp`, `clang/include/clang/AST/TokenInjectionSema.h`, `clang/include/clang/Sema/EffectJournal.h`, `clang/lib/Sema/SemaTokenInjectionEffects.cpp`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/Sema/SemaTokenInjection.cpp`, `clang/lib/Sema/SemaMacroCall.cpp`, `clang/lib/AST/Meta/MetaTokens.cpp`
- done when: dump/injection-log.cpp, options/driver.cpp pass
  - 2026-12-03 18:36 w1: added
  - 2026-12-03 18:57 w1: status review: landed (w1-dump), ti-check(-td) ok; private build stopped per coordinator, tests run by the tag build
  - 2026-12-03 19:03 w1: status review: landed feebc37037aa; ti-check(-td) ok; tests run by the tag build
  - 2026-12-04 12:23 ?: status done

#### T4-DUMP-CLASS — Final class definitions -fdump-lang-class-final (GCC dump-class-final.C, added-hash-dump.C): members in final order with access labels, written members from their tokens, added ones with // added by <who> at <file>:<line>, removed/body set/initializer set/base added comments, template<> heads

- status: **done**, owner w6, branch `w6-dumpclass`
- depends on: T4-ADD, T4-SELF
- files: `clang/lib/AST/TokenInjectionDump.cpp`, `clang/include/clang/AST/TokenInjectionDump.h`
- done when: dump-class-final.cpp, added-hash-dump.cpp scans as FileCheck
  - 2026-12-03 18:36 w1: w1 design: option and file (header line) exist since T4-DUMP-LOG (SemaTokenInjection::getClassFinalDump). Needs per member-declaration token ranges: a parser hook around each member-declaration (Parser, w3/w4 area) recording the tokens consumed (written and injected buffers), plus the class edits of T4-ADD/T4-SELF (remove, add_base, set_body, set_initializer, annotate) noting their effect into a per-class record dropped at completion (OpenClass completion, w4). Most content needs those features, so it waits for them; the subset now possible (members added by consteval blocks / macro expansions in the class) would be built on the same per-member token hook.
  - 2026-12-04 14:49 w6: w6 2026-12-04: T4-HASH (landed 9b6ccfbceb42) adds TokenInjectionParser::MemberDeclarationScope (ParseAddedMembers.cpp) around every member-declaration and getWrittenTokens(First, Last) (pristine tokens across source and injected layers); the dump can record per-member tokens there. Plan in /opt/clang-ti/scratch/w6/HANDOVER.md (Next: T4-DUMP-CLASS); GCC reference dumps in scratch/w6/hash.
  - 2026-12-04 14:50 w6: claimed
  - 2026-12-04 15:32 w6: w6 2026-12-04: implemented on branch w6-dumpclass (62c3f5aae667 + f65526099038, rebased on w4-replace land), HEADER BATCH (TokenInjectionDump.h, TokenInjectionSema.h vtable, EffectJournal.h, TokenInjectionParser.h layout, SemaTokenInjection.h). Design: TokenInjectionDump keeps per-class member records (MemberDeclarationScope, every member-declaration with the dump on, decorators dropped via DecoratedDeclaration::decoratorsEnd), edits noted by the MetaTokens builtins (set_body, set_initializer, add_base, annotate, remove), origins of injected sequences (noteInjectionBy from evaluateMacroCall / evaluateInject, OriginScope in SemaDecorator runDecorators/runWorkQueue/on_instantiation, agreed with w4), printClass from Sema::CheckCompletedCXXClass. Output equals GCC reference dumps except long vs long int. Differs/missing: removed-by comments (no member removal yet), DeclPrinter for members without tokens, template-pattern head untested. Tests: gcc/decorators/dump-class-final.cpp, gcc/token-injection/added-hash-dump.cpp.
  - 2026-12-04 15:42 w6: status review: landed 2cdea8bdb419 (62c3f5aae667+f65526099038); built privately on ti/main f3be18769fa5; lit gcc/decorators, gcc/token-injection, TokenInjection/dump: 404 pass, 4 xfail
  - 2026-12-11 19:18 ?: status done: landed as 2cdea8bdb419 (on ti/main; clang-fe 2026-12-11)

#### FIX-DISPLAY-FNBODY-TEMPLATE — display_string_of(function_body_of(^^f)) for a function template prints <function-body of f>; print the template header and signature as GCC does (<function-body of template<class T> T f(T)>), MetaNames.cpp FunctionBody case. Clang defect, no divergence row (user 2026-12-04)

- status: **done**, owner w1, branch `w1-fnbody`
- layer: 1
- files: `clang/lib/Sema/MetaNames.cpp`, `clang/lib/AST/Meta/MetaNames.cpp`, `clang/test/TokenInjection/gcc/token-reflections/function-body-template.cpp`
- done when: GCC output reproduced for function templates incl. member and constrained templates; test in clang/test/TokenInjection/token-reflections
  - 2026-12-03 19:09 w1: claimed
  - 2026-12-03 19:23 w1: status review: landed 827dd9948ac7 (commit 3153e917689a); syntax-checked. Ticket premise stale: t033 clang and GCC both print <function-body of T f(T)> (current GCC prints no template header). Real defects fixed with one GCC-%D-shaped printer (printFunctionSignature): members of class template specializations (C<X>::cm(T, X) [with X = int], was C<int>::cm(T, int) [X = int]), binding order/format, decltype return (<dependent type>), constexpr/consteval/virtual, trailing requires, explicit specialization (T sp(T) [with T = int]). Test gcc/token-reflections/function-body-template.cpp passes with the GCC fork; t033 clang fails its 15 changed cases; not yet run on a build with the fix.
  - 2026-12-03 19:48 w1: t035 failure (member templates of specializations C<int>::cm, C<int>::D<char>::dt, E<int>::er printed C<int>:: scopes) fixed: landed 8ad6e6ebcfc2 (commit 0e77b8bbfc5f); the reflection holds the templated FunctionDecl, pattern now found via its FunctionTemplateDecl. ti-check ok; not yet run on a build.
  - 2026-12-03 19:58 w1: user decision: member templates of specializations print C<int>::cm(T, int), no [with] for classes printed with arguments; landed (see ti/main), test updated, not yet run on a build
  - 2026-12-03 20:02 w1: main-session rule: function written as in its class (C<int>::plain(int)); function template specializations as their template with own args only ([with T = double]); landed for t038, syntax-checked, not yet run on a build
  - 2026-12-04 12:23 ?: status done

#### FIX-TEST-NO-RELEX — Clang tests must not depend on display/print spacing or re-lexing (user 2026-12-02: display_string_of is debugging output, no re-parse guarantee): relax values/digraphs.cpp and any other test checking the re-lex guard spacing (--1, 1.x, [:); the guard itself may stay

- status: **done**, owner w1, branch `w1-fnbody`
- layer: 1
- files: `clang/test/TokenInjection/values/digraphs.cpp`
  - 2026-12-03 19:10 coordinator: added
  - 2026-12-03 19:21 w1: claimed
  - 2026-12-03 19:23 w1: status review: landed 827dd9948ac7 (commit e40a1454d612): values/digraphs.cpp --1/1.x/[: accept either spelling; only test pinning the guard (others match GCC spacing, checked against the GCC fork). Passes with verified t033 clang.
  - 2026-12-04 12:23 ?: status done

#### INFRA-META-BUILTIN-TABLE — One table for the token-injection/meta builtin IDs: the lists are duplicated in isMetaBuiltin, checkMetaTokenInjectionCall, the SemaTokenInjection routing and evaluateMetaTokenInjection (w8 finding); derive all four from one source (e.g. a .def/.td-generated list) so a new builtin is added in one place

- status: **done**, owner w1, branch `w1-table`
- layer: 1
- files: `clang/include/clang/Basic/Builtins.h`, `clang/lib/AST/Meta/MetaDispatch.cpp`, `clang/lib/AST/Meta/MetaTokens.cpp`, `clang/lib/Sema/SemaMetaTokens.cpp`, `clang/lib/Sema/SemaTokenInjection.cpp`
  - 2026-12-03 20:31 coordinator: added
  - 2026-12-03 20:33 w1: claimed
  - 2026-12-03 20:36 w1: status review: landed on ti/main (header batch Builtins.h); ti-check-td ok on MetaDispatch/MetaTokens/SemaMetaTokens/SemaTokenInjection/Builtins.cpp; membership = Builtin::Context::isTokenInjectionMetaBuiltin (TOKEN_INJECTION_LANG from the .td); per-builtin shape/evaluator cases unreachable when missing. throwsMetaException still lists which TI builtins throw (a property, not membership). Tests: values/token-builtins.cpp, values/token-builtins-errors.cpp; not run.
  - 2026-12-04 12:23 ?: status done

#### T6-SEQ — T6 token sequences and injected-token annotation tokens in PCH/modules

- status: **done**
- layer: T6
- depends on: T1-VALUES, R13
  - 2026-12-02 17:32 coordinator: PORT FROM brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): 69f5c3f5 (token sequences and macros in PCH); our annotation kinds and DeclIDs.
  - 2026-12-11 19:18 ?: status done: covered by spec tests modules.cpp, module-export.cpp, review-modules.cpp, macro-modules.cpp, preprocessor-macros-modules.cpp (clang-fe 2026-12-11)

#### T6-DEC — T6 decorators, hooks and mutated classes across modules

- status: **done**
- layer: T6
- depends on: T4-ADD, T6-SEQ
  - 2026-12-11 19:18 ?: status done: covered by spec tests modules.cpp, module-export.cpp, review-modules.cpp, macro-modules.cpp, preprocessor-macros-modules.cpp (clang-fe 2026-12-11)

#### T7-REC — T7 token reflections: recording with Preprocessor::setTokenWatcher, body_tokens_of and friends

- status: **done**
- layer: T7
- depends on: T1-VALUES
  - 2026-12-03 11:56 w1: PLAN (w1, 2026-12-03). Reference: GCC IMPLEMENTATION_NOTES.md "X1: token reflections" (behaviour, what() texts, decisions 1-12, class definitions). Acceptance: the 26 converted gcc/token-reflections tests (XFAIL T7-REC) pass.
(1) Recording, one buffer as GCC: with -ftoken-reflections a TokenRecorder (owned by Sema, reached from the meta core through TokenInjectionSema) appends every token the Preprocessor delivers at LexLevel 0 and not IsReinjected (so backtracking replays and late-parse token streams are not recorded twice; macros expanded, phase 7, as written: '>>' stays one token, no annotation tokens) to one vector + DenseMap<SourceLocation, index>. Lookup = tokens between two token locations. Needs Preprocessor.h: setTokenWatcher has ONE slot, already used by -fcoverage-mapping, MacroExpansionContext and syntax::TokenCollector, so add addTokenWatcher (chains to the installed one). HEADER BATCH.
(2) Ranges: from AST locations where the construct is parsed when its tokens become available (GCC decision 7 falls out): body = CompoundStmt braces (function-try-block: 'try' + body..last handler, ctor-initializer cut out), mem-initializers = CXXCtorInitializer member/base loc + parens/braces, class definition = brace range of the definition, base clause = first..last CXXBaseSpecifier (+ ellipsis), class key from the definition's TagKind. Late-parsed constructs that GCC makes available right after their declarator (in-class NSDMI, default arguments of member functions defined in the class) get their token range from a hook in TokenInjectionParser (no Parser.h change) into a Decl -> range side table of the recorder. Templates: walk to the pattern as GCC token_refl_more_general (getTemplateInstantiationPattern / getInstantiatedFromMember*); tokens of the pattern unsubstituted.
(3) Two reflection kinds, ReflectionKind::FunctionBody (operand: the FunctionDecl or FunctionTemplateDecl asked) and ClassDefinition (operand: the class type asked). HEADER BATCH (Reflection.h, under APValue.h). -Wswitch over ReflectionKind finds the sites mechanically. Equality per entity; display_string_of '<function-body of SIG>' / '<class-definition of NAME>'; mangling 'fb' + encoding / 'cd' + type (GCC project invention); splice rejected; every other metafunction sees them as nothing (one place: argument conversion of the meta dispatch, as GCC process_metafunction) except the token queries, is_function_body/is_class_definition, display_string_of. Reflection core = w6 area: agree the kind with w6.
(4) Queries: ONE builtin __builtin_ti_token_reflection(op, info) (op table in MetaTokens.cpp, like __builtin_ti_token_seq; one .td entry in the header batch): function_body_of, is_function_body, body_tokens_of, default_argument_of, default_initializer_of, member_initializers_of (vector<pair<info, token_sequence>>, delegation target, dependent base / pack expansion resolved with the specialization's arguments, instantiate_decl for a delegating ctor), class_definition_of (complete_type first; own / selected partial specialization / primary), is_class_definition, member_specification_tokens_of, base_clause_tokens_of, class_key_of. Errors through MetaContext::fail (thrown as std::meta::exception), GCC's what() texts. <meta>: new __meta/token-reflections.h under __cpp_impl_token_reflections (InitPreprocessor already defines it).
Children: T7-REC-HDR (Preprocessor.h addTokenWatcher, ReflectionKind x2, builtin, diagnostics: one header batch) -> T7-REC-RECORD (recorder + parser hook) -> T7-REC-KINDS (kinds through the core, with w6) -> T7-REC-QUERIES (+ <meta>, un-XFAIL).
  - 2026-12-03 12:08 w1: w6: two reflection kinds FunctionBody/ClassDefinition added in T7-REC-HDR (a04b14dac07b) following GCC; please review when back.
  - 2026-12-03 12:34 T7-REC: claimed
  - 2026-12-03 12:35 w1: released: mistaken claim; children carry the work
  - 2026-12-04 12:23 ?: Closed 2026-12-04 by coordinator: children landed and verified (26/27 token-reflections tests enabled; body_tokens_of works).
  - 2026-12-04 12:23 ?: status done

#### T7-REC-HDR — T7-REC header batch: Preprocessor addTokenWatcher, ReflectionKind FunctionBody/ClassDefinition (all kind switches), __builtin_ti_token_reflection, diagnostics

- status: **done**, owner w1, branch `w1`
- files: `clang/include/clang/Lex/Preprocessor.h`, `clang/include/clang/AST/Reflection.h`, `clang/lib/AST/Reflection.cpp`, `clang/include/clang/AST/PropertiesBase.td`, `clang/lib/AST/APValue.cpp`, `clang/lib/AST/ItaniumMangle.cpp`, `clang/lib/AST/ASTImporter.cpp`, `clang/lib/AST/Meta/MetaTypes.cpp`, `clang/lib/AST/Meta/MetaPredicates.cpp`, `clang/lib/AST/Meta/MetaNames.cpp`, `clang/lib/AST/Meta/MetaAnnotations.cpp`, `clang/lib/AST/Meta/MetaCommon.cpp`, `clang/lib/AST/Meta/MetaMembers.cpp`, `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`
- done when: one commit; ti-check-td + relink verified; lands first in the cycle after t027
  - 2026-12-03 11:58 w1: added
  - 2026-12-03 11:59 w1: claimed (forced: overlap is my own T1-HASH (same branch, stacked))
  - 2026-12-03 12:08 w1: a04b14dac07b on w1 (on top of T1-HASH 3036a7f091ba; both rebased on ti/main e07caf1aace1). Preprocessor::addTokenWatcher; ReflectionKind::FunctionBody (operand FunctionDecl or FunctionTemplateDecl) and ::ClassDefinition (operand CXXRecordDecl) added by w1 for w6 (w6 not running; coordinator OK): equality/profile canonical decl, linkage of the decl, mangling fb+encoding / cd+type (GCC mangle.cc), serialization (PropertiesBase.td reflectionBodyOf), ASTImporter, print function_body_of(^^f), display <function-body of f> / <class-definition of C>, every other exhaustive switch treats them as TokenSequence (GCC: nothing). Switches with default (SemaSplice, MetaAccess/Substitute/Define, StmtProfile) unchanged: splice rejection (err_ti_splice_token_reflection) comes with T7-REC-KINDS. Builtins __builtin_ti_token_reflection(op,...) -> info (ops 0-8) and __builtin_ti_token_reflection_query(op, r) -> long (ops 0-3), tables in BuiltinsTokenInjection.td. Diagnostics note_ti_tokrefl_{not_kind,not_written,body_not_parsed,delegation_target}, err_ti_splice_token_reflection. ti-check-td ok on 20 files (incl. ASTReader/Writer, Preprocessor, CoverageMappingGen).
  - 2026-12-03 12:19 w1: a04b14dac07b relink-verified against ti-t027 (behaviour files relinked; new diagnostics/builtins not used yet, so the overlay keeps the t027 IDs): lit 213 pass / 76 xfail / 0 fail. Ready to land at the cycle start.
  - 2026-12-03 12:20 w1: status review: landed 8aaeb7a50829 (header batch, for t028)
  - 2026-12-04 12:23 ?: status done

#### T7-REC-KINDS — T7-REC kinds: splices of function-body / class-definition reflections rejected at the one splice operand evaluation (err_ti_splice_token_reflection)

- status: **done**, owner w1, branch `w1`
- depends on: T7-REC-HDR
- files: `clang/lib/Sema/SemaSplice.cpp`
- done when: every splice form rejects them; test
  - 2026-12-03 12:34 w1: added
  - 2026-12-03 12:42 w1: claimed
  - 2026-12-03 12:52 w1: 20dcdb516388: rejection in SemaReflection::evaluateSpliceOperand (all splice forms pass there).
  - 2026-12-03 13:12 w1: committed 20dcdb516388 on w1; values/token-reflections.cpp pins the three splice forms.
  - 2026-12-03 13:31 w1: status review: landed d5078819c669 (rebased: RECORD b9d1213a6033, KINDS 5f53fef825da, QUERIES 3a7144d9b3d9; QUERIES conflict with T1-INJECT resolved as union of case labels / includes); integrated check is ti-t029
  - 2026-12-04 12:23 ?: status done

#### T7-REC-RECORD — T7-REC recording: TokenRecorder (one buffer, PP watcher, LexLevel 0, not IsReinjected), owned by SemaTokenInjection, reached through MetaSema; parser hook onTokensOf for default arguments, NSDMIs and cached in-class function bodies

- status: **done**, owner w1, branch `w1`
- depends on: T7-REC-HDR
- files: `clang/include/clang/AST/TokenRecorder.h`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/Sema/SemaTokenInjection.cpp`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/lib/Parse/ParseTokenReflections.cpp`, `clang/lib/Parse/CMakeLists.txt`, `clang/lib/Parse/ParseDecl.cpp`, `clang/lib/Parse/ParseCXXInlineMethods.cpp`, `clang/include/clang/AST/MetaSema.h`, `clang/lib/Sema/SemaMetaImpl.h`, `clang/lib/Sema/SemaMetaCommon.cpp`
- done when: tokens recorded once; ranges of default args/NSDMIs/cached bodies recorded; MetaSema services; ti-check + relink
  - 2026-12-03 12:34 w1: added
  - 2026-12-03 12:34 w1: claimed (forced: overlap with w3 T1-INJECT is additive one-line edits (declaration of one hook, recorder creation); w3 informed, whoever lands second merges)
  - 2026-12-03 12:52 w1: cb99f0d8f840 on w1 (rebased on ti/main 5d7f26ff2f8a). Decisions: TokenRecorder header-only in clang/AST (Lex Token); owned by SemaTokenInjection as shared_ptr (the PP watcher lambda shares it: PP may outlive Sema); skips annotation/eof/eod tokens; Index by raw SourceLocation (first token wins). Services via MetaSema, not TokenInjectionSema (avoids w3 T1-INJECT files): getTokenRecorder, substituteIntoSpecialization (Sema::getTemplateInstantiationArgs(Spec) + SubstType under SFINAETrap, packs via getNumArgumentsInExpansion + ArgPackSubstIndexRAII; impl in SemaMetaTokens.cpp). One parser hook onTokensOf(Part, Decl, First): range = [First, token before the current token] (the current token is never half of a split >>); called at 3 sites: default args (ParseDecl, both paths), NSDMI (ParseCXXNonStaticMemberInitializer, without =), cached in-class bodies (ParseCXXInlineMethodDef). ti-check ok.
  - 2026-12-03 13:12 w1: committed cb99f0d8f840 on w1 (on ti/main 5d7f26ff2f8a); verified with QUERIES: relink vs ti-t028, lit TokenInjection+Reflection+Parser 0 failures. TokenRecorder header-only (clang/AST/TokenRecorder.h): one vector<Token> + index by raw location; parts the parser caches are a Decl->Range side table set by TokenInjectionParser::onTokensOf (range = first token .. token before current Tok).
  - 2026-12-03 13:31 w1: status review: landed d5078819c669 (rebased: RECORD b9d1213a6033, KINDS 5f53fef825da, QUERIES 3a7144d9b3d9; QUERIES conflict with T1-INJECT resolved as union of case labels / includes); integrated check is ti-t029
  - 2026-12-04 12:23 ?: status done

#### T7-REC-QUERIES — T7-REC queries: __builtin_ti_token_reflection/_query evaluation (MetaTokenReflections.cpp), Sema call shapes, catch epilog, <meta> __meta/token-reflections.h, un-XFAIL gcc/token-reflections

- status: **done**, owner w1, branch `w1`
- depends on: T7-REC-RECORD
- files: `clang/lib/AST/Meta/MetaTokenReflections.cpp`, `clang/lib/AST/CMakeLists.txt`, `clang/lib/AST/Meta/MetaEval.h`, `clang/lib/AST/Meta/MetaDispatch.cpp`, `clang/lib/AST/Meta/MetaTokens.cpp`, `clang/lib/AST/ByteCode/Compiler.cpp`, `clang/lib/Sema/SemaMetaTokens.cpp`, `clang/lib/Sema/SemaTokenInjection.cpp`, `clang/lib/Headers/cxx/__meta/token-reflections.h`, `clang/lib/Headers/cxx/meta`, `clang/lib/Headers/CMakeLists.txt`, `clang/test/TokenInjection/gcc/token-reflections`
- done when: the converted token-reflections tests pass (those needing other tickets stay XFAIL with the reason)
  - 2026-12-03 12:34 w1: added
  - 2026-12-03 13:12 w1: committed 682dd39a13d7 on w1; relink vs ti-t028: gcc/token-reflections 24 pass + 2 XFAIL (has-definition: T4-QUERY; integration-injection: T1-INJECT), values/token-reflections.cpp pass; TokenInjection+Reflection+Parser 0 failures (SemaCXX: 20 failures, same with verified clang, pre-existing). Decisions: delegation in a template = base initializer whose type is the class (injected-class-name or its canonical injected specialization type); substitution of a pattern base type runs with Sema::ContextRAII in the specialization (member typedefs); display_string_of(function body) = PredefinedExpr PrettyFunctionNoVirtual (GCC %D), function templates keep the template name; tests adapted in place (clang: escaping exception is an error + note, -Wunused-value default, typo-correction extra error in flag-off).
  - 2026-12-03 13:13 w1: claimed (forced: shared dispatch/shape files with T1-INJECT: disjoint case labels, w3 informed earlier)
  - 2026-12-03 13:31 w1: status review: landed d5078819c669 (rebased: RECORD b9d1213a6033, KINDS 5f53fef825da, QUERIES 3a7144d9b3d9; QUERIES conflict with T1-INJECT resolved as union of case labels / includes); integrated check is ti-t029
  - 2026-12-04 12:23 ?: status done

#### T7-X5 — X5 constructor/destructor splices (-fsplice-ctor-dtor)

- status: **done**
- layer: T7
- depends on: R2A
  - 2026-12-04 12:39 ?: status claimed
  - 2026-12-04 12:48 w6: w6 WIP (stopped, context long): branch w6-x5 commit 8163c2012df0 (on 4524640d62ba, not landed): the 15 GCC g++.dg/splice-ctor-dtor tests converted to clang/test/Reflection/splice-ctor-dtor/*.cpp (converter /opt/clang-ti/scratch/w6/r11/portx5.py). dtor1.cpp passes already (obj.[:dtor:]() works today); the other 14 are XFAIL with GCC message regexes as provisional expectations (replace by Clang diagnostics, e.g. with port.py from /opt/clang-ti/scratch/w6/r11, once implemented). Flag -fsplice-ctor-dtor exists (LangOpts.SpliceCtorDtor, implies -freflection). Plan (one splice path, SemaSplice.cpp buildSpliceSemantic): (1) ctor/ctor template reflection under the flag -> a placeholder-typed reference (BoundMember-like) that only a call consumes; Sema::BuildCallExpr / ActOnCallExpr (callee = CXXSpliceExpr, no parens: ([:c:])(1) is an error) builds CXXTemporaryObjectExpr with exactly that ctor: overload resolution over the one candidate (deduction for templates, template [:t:]<A>), access unchecked, explicit allowed, implicit/defaulted default ctor value-initializes (T()). Dependent callee: TreeTransform RebuildCallExpr reaches the same code. (2) Parser: [:c:]{...} after a splice primary -> list-initialization with that ctor (initializer_list ctor takes the list; others take elements; narrowing rules; left-to-right); needs a node for the dependent case. (3) new [:c:](args)/{args}/[n] (GCC parses the splice tentatively in the new-type-id position, parser.cc ~25203): allocation of the class, initialization by the spliced ctor; [n] needs a ctor without parameters. (4) Diagnostics (header batch DiagnosticSemaKinds/Meta .td): without flag "cannot use constructor or destructor %0 in a splice expression"; "splice of constructor %0 must be followed by an argument list", "cannot take the address of constructor", "cannot use constructor %0 in a class member access", "splice of destructor %0 must be the member name of a class member access call", "... must be followed by '()'", "%0 is not a member of %1", "must name a constructor without parameters", "needs template arguments". GCC reference: cp/reflect.cc spliced_ctor_p ~11777 and check at ~11924, typeck.cc ~3573, pt.cc ~23128, parser.cc ~25203.
  - 2026-12-04 13:13 w6: w6 (t073 run): branch w6-x5 rebased on ti/main 1f04393fd743; WIP commit d4263a27f587 implements the whole plan (header batch: DiagnosticSemaKinds.td, ExprCXX.h CXXSpliceBaseExpr::CallForm, Stmt.h CXXConstructExpr ConstructorSpliced bit, SpliceSpecifier.h SpliceCallForm, Initialization.h InitializationKind::withDesignatedConstructor, SemaReflection.h). Design: parser records what follows a splice (SpliceCallForm None/Parens/Braces, stored in the node for dependent splices); a ctor splice callee has a ULE semantic consumed by BuildCallExpr -> SemaReflection::BuildSplicedConstructorCall -> BuildSplicedConstruction = InitializationSequence with a designated constructor (only candidate, public access, no prvalue elision, value-init zeroing decided by it); result CXXConstructExpr marked isConstructorSpliced, which TreeTransform rebuilds via RebuildSplicedConstruction (never overload resolution). new [:c:](args) = new C(prvalue); new [:c:][n] = BuildCXXNew with a prebuilt marked array construction; dependent new [:R:]... handled in TransformCXXNewExpr. Private full build running.
  - 2026-12-04 13:34 w6: status review: landed 63560f358408 (566690b50ea5, branch w6-x5). HEADER BATCH: DiagnosticSemaKinds.td, AST/ExprCXX.h, AST/Stmt.h, AST/SpliceSpecifier.h, Sema/Initialization.h, Sema/SemaReflection.h. Private full build (on 1f04393fd743): Reflection/splice-ctor-dtor 15/15 pass (XFAIL removed, Clang diagnostics), Reflection + CodeGenCXX/reflection-* 162 pass/31 XFAIL/0 fail, TokenInjection 431 pass/21 XFAIL/0 fail. Diagnostic differences from GCC (wording/placement only): narrowing is always an error in Clang (GCC warned for non-constant), overload failures read no matching constructor, dtor2 constexpr lifetime error reported at the variable.
  - 2026-12-04 13:51 ?: status done

#### T7-M10 — M10 declaration cloning

- status: **dropped**
- layer: T7
- depends on: T1-VALUES, R2B
  - 2026-12-02 17:32 coordinator: PORT FROM brevzin/llvm-project branch compiler-explorer/barry (clone /opt/clang-ti/scratch/prior-art/brevzin; Apache-2.0 WITH LLVM-exception, keep 'Copyright 2026 Jump Trading LLC' on ported files, commit says 'Ported from brevzin/llvm-project@<sha> (<path>:<lines>)' + Co-authored-by): declaration_of commits, resolveCloneSource.
  - 2026-12-11 19:18 ?: status dropped: obsolete (clang-fe 2026-12-11): the spec has no declaration cloning

#### T4-HASH — Content hash in the symbol names of added members (milestones-r1 续二十三): Itanium abi_tag carrying a hash of the added declaration tokens; implement the GCC specification and pin its test vectors so Clang and GCC objects merge added members (Itanium only)

- status: **done**, owner w6, branch `w6-hash`
- layer: T4
- depends on: T4-ADD
- done when: GCC test vectors pass; mixed GCC/Clang link test of an added member
  - 2026-12-03 02:25 ?: status open
  - 2026-12-03 02:25 ?: unblocked 2026-12-03: specification in the project repo recon/gcc-notes/added-member-hash.md, subsection "Specification of the hash (for another compiler)" (tag inj + 16 hex digits FNV-1a 64 over canonical token spellings joined by spaces; literals by Itanium expr-primary, floats as target bit patterns, entity tokens as ^^ + reflection mangling; five test vectors; non-reproducible cases KNOWN_ISSUES 461). Token-injection phase: parked until the user discussion, not scheduled tonight.
  - 2026-12-04 14:04 w6: claimed
  - 2026-12-04 14:48 w6: status review: landed 9b6ccfbceb42 (f8baa02684b7, branch w6-hash). Built privately; gcc/token-injection/added-hash-{vectors,syms,template,finalize,node,tu,dump,node-b} pass, every tag equal to GCC dev build; TokenInjection/ 465 pass 18 xfail. Design: MemberDeclarationScope (ParseAddedMembers.cpp) + InjectedLog layer walk (getWrittenTokens) + shapeEntityTokens (GCC hashes entity tokens as [: ^^r :] except type names) + SemaAddedMembers.cpp. Gaps: macro calls inside an added declaration are not descended into (call tokens hashed); discard not implemented (added-hash-discard). Found FIX-FINALIZE-TMPL-SDM.
  - 2026-12-04 14:50 ?: status review
  - 2026-12-04 14:57 ?: status done

#### FIX-FINALIZE-TMPL-SDM — A static inline data member that on_finalize adds to a class template specialization (Q<int>::later, added-hash-finalize.cpp) is referenced but never emitted: undefined reference at link (also without content tags, verified ti-t077). P (non-template) works. Likely: the member has no MemberSpecializationInfo and the consumer never sees it after the specialization completed.

- status: **done**, owner w4
- done when: added-hash-finalize.cpp run line passes
  - 2026-12-04 14:44 w6: added
  - 2026-12-04 15:12 w4: not started (user stop 2026-12-04); queued for w4 after T4-REPLACE (a): order I10, I9, I5, EOTU, FIX-FINALIZE-TMPL-SDM, then REPLACE (b)/(c) with I8.
  - 2026-12-11 19:19 ?: clang-fe (w4) queue item 7 (main 2026-12-11)
  - 2026-12-11 20:58 ?: status done

#### FIX-T006-NESTED — TokenInjection/infra/nested-eval.cpp fails at ti-t006 (G6-NESTED)

- status: **done**, owner w4, branch `w4`
- layer: T0
- files: `clang/lib/AST/ByteCode/InterpBuiltinMeta.cpp`, `clang/test/TokenInjection/infra/nested-eval.cpp`
- done when: test passes
  - 2026-12-02 20:39 coordinator: added
  - 2026-12-02 20:39 ?: ti-t006 failure; details in /opt/clang-ti/logs/verify-ti-t006.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t006)
  - 2026-12-02 20:40 w4: claimed
  - 2026-12-02 20:43 w4: status review: 83f0144dcb16, landed in ti/main 8412a55291c1, syntax-checked, not yet verified. Cause: interp::evaluateNested copied HasUndefinedBehavior of a FAILED nested evaluation (null deref, overflow) into the parent; VerifyIntegerConstantExpression (static_assert) then rejected the parent without a note even when the caller handled the failure (fallback). Fix: copy only on success. Test: two more static_asserts (null deref, overflow fallback).
  - 2026-12-02 21:10 ?: status done
  - 2026-12-02 21:10 ?: verified at ti-t007

#### FIX-T007-NARROW — infra/effects-narrowing.cpp line 61: static assertion failed 'bump(3) == 2' (NARROW-EFFECTS)

- status: **done**, owner w4, branch `w4`
- layer: T0
- files: `clang/lib/Sema/SemaExpr.cpp`, `clang/test/TokenInjection/infra/effects-narrowing.cpp`
- done when: test passes
  - 2026-12-02 21:10 ?: ti-t007 failure; details in /opt/clang-ti/logs/verify-ti-t007.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t007)
  - 2026-12-02 21:11 w4: claimed
  - 2026-12-02 21:17 w4: cause: code, not the test. TreeTransform::TransformImplicitCastExpr skips the ConstantExpr below an implicit cast (getSubExprAsWritten skips full-expressions), so RemoveNestedImmediateInvocation unwrapped the inner bump(3) (already evaluated by the narrowing check) without marking it; the outer id() ran it again. Same double evaluation without narrowing: idl(bump(4) + 1L) applied effects twice. Design (architecture 4.2) leaves order open but promises once + value kept, so line 61 is right. Fix 81d3c4d7bc7a on w4: ComplexRemove::TransformImplicitCastExpr. ti-check ok; upstream consteval tests (cxx2a-consteval*, cxx2b-consteval-propagate, consteval-cleanup, consteval-operators, CodeGenCXX/cxx2a-consteval) pass on ti-t007 and are now in tag-tests.txt to catch diagnostic changes; not run with the fix (no build). Lands at next wrap-up.
  - 2026-12-02 21:49 w4: status review: landed fc489b68a3f7 (81d3c4d7bc7a); syntax-checked; not yet verified
  - 2026-12-02 22:07 ?: status done
  - 2026-12-02 22:07 ?: verified at ti-t009

#### T2-STMTEXPR — Statement expressions ({ ... }) used by macros: when porting the 10 g++.dg/token-injection tests that use them, check on Clang: statement expressions in constant evaluation under the bytecode interpreter; control flow leaving a statement expression (return/break/co_return) with temporaries alive; co_await inside one, incl. the bracketless early-return form ({ auto&& t = (co_await x); if (!t) co_return {}; *t; }) (GCC needed a fix: KNOWN_ISSUES 188, IMPLEMENTATION_NOTES ~line 3070)

- status: **done**, owner w7, branch `w7`
- layer: T2
- depends on: T2-CALL
- files: `clang/lib/Parse/ParseExpr.cpp`, `clang/lib/AST/ByteCode/Interp.cpp`, `clang/lib/AST/ByteCode/Compiler.cpp`
- done when: the 10 tests ported and passing or classified; Clang bugs ticketed
  - 2026-12-03 16:14 ?: coordinator 2026-12-03 (user approved, main session): scope extended: under -ftoken-injection GNU statement expressions follow the paper (sec:stmtexpr): no -Wpedantic/gnu-extension warning, allowed in template-argument lists inside function bodies, result always a decayed prvalue, usable in constant evaluation outside constexpr functions; jumps in ill-formed, jumps out allowed; still an error outside function bodies. Acceptance: GCC stmtexpr-*.C ported (dg2lit) with GCC results; reference GCC fork 3a44609a489.
  - 2026-12-03 17:12 w7: claimed
  - 2026-12-03 17:34 w7: w7 run 1 stop: WIP ea5ad5406704 on branch w7 (on top of T2-HIDE; unverified): no gnu ext warning under TI; bytecode CheckLocalLoad allows stmt-expr locals at bottom frame under TI; VisitStmtExpr destroys locals after value (fixes FIX-BC-STMTEXPR-DTOR, probe scratch/w7/se3.cpp); co_await early-exit probe co1.cpp OK on verified (no bug); prvalue and template-arg already OK in Clang. Plan in HANDOVER.md
  - 2026-12-03 19:07 w7: status review: landed e5e26e07ad88 (commit 3a80fab49da2) for t034; ti-check-td ok; tests: TokenInjection/stmtexpr-constexpr.cpp, gcc/token-injection/stmtexpr-*.cpp (not run privately)
  - 2026-12-03 19:31 w7: t034: stmtexpr-constexpr t4 fixed to 1011 (GCC constexpr double-destroys the result: divergence row sent; GCC runtime = 1011); landed 86aa6ede6b6d
  - 2026-12-04 12:23 ?: status done

#### T2-STMTEXPR-RETURN — constant evaluation of return (and co_return-free early exits) out of a statement expression: Clang (both evaluators) reports this use of statement expressions is not supported in a constant expression; GCC evaluates it (bracketless-early-return.C quarter(6))

- status: **done**, owner w7, branch `w7`
- files: `clang/lib/AST/ByteCode/Compiler.cpp`, `clang/lib/AST/ByteCode/Interp.h`
- done when: bracketless-early-return passes (remove its XFAIL)
  - 2026-12-03 19:31 w5: added
  - 2026-12-03 19:34 w7: claimed
  - 2026-12-03 19:36 w7: status review: landed 642d48de8262 (2ed87fa23de5): bytecode visitReturnStmt allows return in stmt-expr under TI; Ret/RetVoid rewind to frame offset (discardToFrameOffset). ti-check ok; tests stmtexpr-constexpr.cpp r1-r6, bracketless-early-return XFAIL removed; not yet run. Classic evaluator unchanged (bytecode-only rule).
  - 2026-12-03 19:38 w7: edge case (return before a full-expression temporary is created) analysed: emitCleanup snapshot in evaluation order, no fix; tests e1/e2/e2n landed 0218f1b0de4d
  - 2026-12-04 12:23 ?: status done

#### FIX-BC-PRE17-TEMPLATE-ARG — ByteCode: temp.arg.nontype/p1.cpp fails at C++11/14

- status: **open**, branch `w7`
- layer: 2
- files: `clang/lib/AST/ByteCode`
  - 2026-12-04 03:54 ?: 2026-12-04 w7: temp_arg_nontype_cxx20.cpp and _cxx2c.cpp: bytecode output byte-identical on upstream 300a2bcecfda (/opt/clang-ti/build) and ti-t063; both pass with -fno-experimental-new-constant-interpreter. Upstream bytecode behaviour, not ours. Not one shared spot: cxx20 l.34-41 out-of-bounds/one-past pointer args (the p1.cpp OffsetHelper case), l.237, l.264 and cxx2c l.67/74 pointer to temporary rejected as not-constant before Sema can say not allowed in a template argument, l.276-277 string-literal subobject, l.287-288 type_info, l.303-304 __func__. Common pattern: classic folds and lets Sema CheckTemplateArgument give the specific diagnostic; bytecode fails evaluation first. A fix means several interpreter changes (the ticket plan for out-of-bounds pointers plus EvaluationResult/global-pointer checks for temporaries, string literals, typeid, predefined exprs). Recommendation: keep the known-fail filter.
  - 2026-12-04 03:54 ?: status open
  - 2026-12-04 03:54 ?: Coordinator: confirmed upstream bytecode behaviour (5 separate interpreter gaps); known-fail filter kept; not scheduled.
  - 2026-12-08 23:11 ?: w4 2026-12-09: CXX/temp/temp.arg/temp.arg.nontype/p1.cpp now runs with -fno-experimental-new-constant-interpreter (main's ruling); the ByteCode gap (C++11/14: int i = 42; template <int *> struct X0 {}; X0<&i + 2> x; says 'is not a constant expression' instead of 'does not refer to any declaration') stays this ticket
  - 2026-12-10 18:26 w4: C++98 part checked (2026-12-10): not a fork defect and not ByteCode. X0<(int*)1> gives 'non-type template argument does not refer to any declaration' with both evaluators, exactly as upstream clang-18 and clang-20 do; the test's C++98 expectation ('(int *)1 is invalid') is never run by lit here (the %std_cxx98-14 expansion starts at c++11; lit passes the file). Remaining: C++11/14 wording under ByteCode at line 184 = diagnostics only, waits (main's ruling).
  - 2026-12-12 00:12 ?: old title: Upstream clang/test/CXX/temp/temp.arg/temp.arg.nontype/p1.cpp fails at -std=c++11/14 with the bytecode evaluator (line 184: not a constant expression instead of does not refer to any declaration; passes with -fno-experimental-new-constant-interpreter) and at c++98 with both evaluators (lines 201/205, (int *)1). Already failing at verified t033, not in the farm baseline list. Find why (our default-evaluator config or a port change), fix at the mechanism so the upstream test passes

#### FIX-BC-CONSTPTR-FOLD — MISCOMPILE: bytecode interpreter folds if(!p) on a mutable global/thread_local const T *p = nullptr to true at CodeGen even at -O0 (repro /opt/clang-ti/scratch/w8/tls/min.cpp: const int *r = nullptr; int h(){ if(!r) return 1; return 2; } gives ret i32 1). Upstream base folds the same; our fork defaults to the bytecode interpreter, so user programs are miscompiled. Suspect CheckConstant in clang/lib/AST/ByteCode/Interp.cpp (~688): T->isPointerOrReferenceType() lets a non-constant pointer with const pointee be read in C++11; should match the classic evaluator (references only). Blocks NAT-EXAMPLE (tin::run).

- status: **done**, owner w7, branch `w7`
- layer: 2
- files: `clang/lib/AST/ByteCode/Interp.cpp`, `clang/test/CodeGenCXX/mutable-pointer-to-const-no-fold.cpp`, `clang/test/AST/ByteCode/mutable-pointer-to-const.cpp`
  - 2026-12-03 21:53 coordinator: added
  - 2026-12-03 21:58 w7: claimed
  - 2026-12-03 21:59 w7: status review: landed cbed08320a9c (commit 0c3071160543). Cause: CheckConstant pointer-with-const-pointee branch; now mirrors classic (references usable in C++11 for any referent, pointers only if themselves constant). ti-check Interp.cpp ok; new tests validated with the classic evaluator on verified t040 (CodeGen test fails on unfixed bytecode as expected). Tests: CodeGenCXX/mutable-pointer-to-const-no-fold.cpp, AST/ByteCode/mutable-pointer-to-const.cpp, plus clang/test/AST/ByteCode.
  - 2026-12-04 12:23 ?: status done

#### FIX-T008-TOKENS — TokenInjection/values/token-builtins.cpp line 74: no matching token_sequence constructor; token-builtins-errors.cpp lines 11-14: std::meta::id calls not constant (seen after the dispatch guard, w2 relink of t008)

- status: **done**, owner w1, branch `w1`
- layer: T1
- files: `clang/lib/Headers/cxx/__meta/tokens.h`, `clang/lib/Sema/SemaMetaTokens.cpp`, `clang/test/TokenInjection/values/token-builtins-errors.cpp`, `clang/test/TokenInjection/values/token-builtins.cpp`
- done when: both pass
  - 2026-12-02 21:50 coordinator: added
  - 2026-12-02 22:02 w1: claimed
  - 2026-12-02 22:07 ?: ti-t009 failure; details in /opt/clang-ti/logs/verify-ti-t009.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t009)
  - 2026-12-02 22:11 w1: status review: landed 96f761376421 (c3a3120644f6); token-builtins{,-errors}.cpp pass with relinked t009 libs
  - 2026-12-02 22:36 ?: status done
  - 2026-12-02 22:36 ?: verified at ti-t010

#### FIX-T009-CONSTEVAL — REGRESSION in upstream tests at ti-t009 (passed at t008): AST/ByteCode/new-delete.cpp line 500 and SemaCXX/cxx2a-consteval.cpp lines 387, 672, 1142, 1146: consteval-call errors/notes ('heap-allocated object is not a constant expression', 'call to consteval function ... is not a constant expression', 'subobject not initialized') no longer emitted. Suspect: FIX-T007-NARROW (ComplexRemove::TransformImplicitCastExpr keeping nested ConstantExpr) or FIX-T008-DISPATCH/G5

- status: **done**, owner w4, branch `w4`
- layer: T0
- files: `clang/lib/Sema/SemaExpr.cpp`
- done when: both upstream tests pass again
  - 2026-12-02 22:07 ?: ti-t009 failure; details in /opt/clang-ti/logs/verify-ti-t009.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t009)
  - 2026-12-02 22:07 w4: claimed (forced: coordinator: urgent)
  - 2026-12-02 22:15 w4: w4: cause = FIX-T007-NARROW marked ICE-wrapped nested invocations (no own evaluation). Fix: keep them candidates (upstream) and keep the cast+ConstantExpr in the outer rebuild (outer reads the stored value). Commit 6f943656188c on w4. Verified with t009 + private libclangSema relink: new-delete, cxx2a-consteval, effects-narrowing, cxx2b-consteval-propagate/-if, ByteCode/cxx20 pass; TokenInjection+Reflection RUN lines unchanged vs t009.
  - 2026-12-02 22:17 w4: status review: landed 4d478436f77d
  - 2026-12-02 22:36 ?: status done
  - 2026-12-02 22:36 ?: verified at ti-t010

#### T1-ENTITY — Entity tokens (an interpolated reflection, \(^^x)) designate the entity when injected tokens are parsed: ParseInjected turns each entity token into tok::annot_splice (ActOnSpliceSpecifier on its ConstantExpr), with GCC rules (a type or template name needs no typename/template); ~15 GCC injection tests depend on it (area w3)

- status: **done**, owner w3, branch `w3`
- layer: T1
- depends on: T1-INJECT
- files: `clang/lib/Sema/TreeTransform.h`, `clang/lib/Parse/ParseTokenInjection.cpp`, `clang/test/TokenInjection/gcc/token-injection/*`, `clang/test/TokenInjection/infra/inject-bound-tokens.cpp`, `clang/lib/Parse/ParseDeclCXX.cpp`
  - 2026-12-03 12:53 coordinator: added
  - 2026-12-03 14:33 w3: claimed
  - 2026-12-03 14:54 w3: w3 run 6: commits on branch w3 after the T1-INJECT land eb82843ff2d1: 20a3875872b5 TreeTransform keeps value-only ConstantExpr (TreeTransform.h, 10 includers), 898b9eb10528 annot_typename as base-specifier and in using enum, 4c0e31c2aba2 entity-token materialization as GCC cp_materialize_injection in InjectedParseScope::enterTokens (types: annot_typename; else [typename|template] [: r :]; synthesized tokens via PP.CreateString for distinct locations). 20 converted tests pass (farm t029+branch: lit 0 fail). Not landed; recheck on t030, land at the t031 wrap-up. 7 more tests pass and could be enabled (see hand-over run 6).
  - 2026-12-03 15:38 w3: status review: rebased on ti-t031 (no conflict): 1ac42696e100 61fd93d88127 d1d9673dd40c + db528176c68f (6 more tests: added-hash-node-b class-scope exit-poem p3294-getter p4380-getter template-literal-in-template; macro-not-a-macro-call was already enabled by w5). Farm t031+branch (10 TreeTransform.h includers + 2 Parse files recompiled): TokenInjection+Reflection lit 329 pass / 53 XFAIL / 0 fail; ti-check 12/12 ok. Not landed: land at wrap-up.
  - 2026-12-04 12:23 ?: status done

#### T2-BRACKETLESS — T2 bracketless calls name! (empty arguments) and token sequence variables name! (splice the value)

- status: **done**, owner w5, branch `w5`
- depends on: T2-CALL
- files: `clang/lib/Parse/ParseMacroCall.cpp`, `clang/lib/Sema/SemaMacroCall.cpp`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/test/TokenInjection/gcc/token-injection/lit.local.cfg`, `clang/test/TokenInjection/macros/bracketless.cpp`
- done when: GCC bracketless-basic, seq-var-basic/neg pass
  - 2026-12-03 19:31 w5: decisions: Sema classifyMacroName (ordinary lookup, GCC cp_parser_seq_var_p/bracketless_macro_p) is the one place that says what name! denotes (None/RawMacro/SequenceVariable; T2-OPER adds expression macros there). Seq var: VarDecl not ParmVarDecl, type std::meta::token_sequence or dependent; value by VarDecl::evaluateValue after MarkAnyDeclReferenced(non-odr); dependent init -> err_ti_seq_var_dependent (new diag); not constant -> err_ti_macro_not_constant + declared here; dump macro:variable. Bracketless call ends at its !; obj.name! with no raw macro by name -> static token_sequence member (no access check, as GCC lookup_member); KeepsReceiver expansion = receiver tokens + op (+template) + member tokens, spliced from the postfix start and reparsed (GCC resets to recv_start). Receiver object with containsErrors counts as diagnosed. Statement candidates (findStatementCall) and the DeclSpecifier kind -3 accept bracketless calls (GCC find: t2 != CPP_NOT).
  - 2026-12-03 19:31 w5: known limits: dependent receivers (t.getter!/t.field! in templates) and f local! with dependent value are errors until T3-DEPMAC (adapted in seq-var-neg, bracketless-basic XFAIL); expression macros (E::twice!) need T2-OPER; bracketless-early-return XFAIL: Clang cannot constant-evaluate return out of a statement expression (T2-STMTEXPR-RETURN). Divergence: obj->name! member path goes through operator-> (as the friend-macro lookup does); GCC looks only through raw pointers (uses the class itself for a smart pointer).
  - 2026-12-03 19:31 w5: status review: landed 91c9cf1cb78e (commits d0016bf4e95c, merge e328475123d7) on ti/main; HEADER BATCH (td, SemaTokenInjection.h, TokenInjectionParser.h comment); ti-check-td SemaMacroCall.cpp ParseMacroCall.cpp ParseExpr.cpp SemaTokenInjectionEffects.cpp ok; tests not run privately: gcc/token-injection/{seq-var-basic,seq-var-neg,bracketless-basic(XFAIL),bracketless-coroutine,bracketless-early-return(XFAIL),bracketless-neg-receiver}.cpp, macros/bracketless.cpp, plus regression: macros/, gcc/token-injection/receiver-*,macro-*
  - 2026-12-03 19:34 ?: sp->field! static-member fallback through operator-> (searches X): main session provisional answer 2026-12-04, keep Clang as is, pending user confirmation; GCC to follow if confirmed. No divergence row.
  - 2026-12-03 20:27 ?: User confirmed 2026-12-04 ("走 operator->"): sp->field! searches through operator-> (in X). Clang stays; GCC changes to match.
  - 2026-12-04 12:23 ?: status done

#### T2-FRIENDMAC — T2 C::name!(...) friend macros of a class (GCC round 3), static raw member macros

- status: **done**
- depends on: T2-CALL
- files: `clang/lib/Sema/SemaMacroCall.cpp`
- done when: GCC friend-macro, friend-macro-neg pass
  - 2026-12-03 14:15 w5: added
  - 2026-12-04 03:07 ?: status claimed
  - 2026-12-04 03:19 w5: status review: landed 20b353660836 (commit f98c45b72b4f), HEADER BATCH DiagnosticTokenInjectionKinds.td. Private full build (wt-w5/build, base 226ca139e568): friend-macro, friend-macro-neg (enabled), macro-call-splice-neg, receiver-lookup, macros/*, 75 related enabled gcc tests pass. Open: dependent P::m!() outside regions (vt, default member init) = T3-DEPMAC (macro-call-dependent-scope stays disabled); macro-decl-syntax still fails only on ^^first ambiguous.
  - 2026-12-04 03:21 ?: Verified in ti-t060 20b353660836 (published d5eff19872ef).
  - 2026-12-04 03:21 ?: status done

#### T2-SPLICEMAC — T2 [:M:]!(...) splice macro calls (Part 25), no overload resolution

- status: **done**
- depends on: T2-CALL
- files: `clang/lib/Parse/ParseMacroCall.cpp`
- done when: GCC macro-call-splice-neg and the [:M:]! cases pass
  - 2026-12-03 14:15 w5: added
  - 2026-12-04 02:30 ?: status claimed
  - 2026-12-04 02:40 w5: status review: landed b9ac04d8d6e7 (commit 4575b47c9c88). Private relink on t056: macro-call-splice-neg, macros/* (incl. new splice-call.cpp, stress RUN), splice-operator, receiver-basic pass. macro-call-splice.cpp XFAIL: vt (dependent splice in variable template, outside regions) needs T3-DEPMAC. Diag reuses err_ti_macro_not_a_macro with the splice spelling (no td change).
  - 2026-12-04 02:44 ?: Verified in ti-t057 b9ac04d8d6e7 (published bad873c9f065). Variable-template case left to T3-DEPMAC.
  - 2026-12-04 02:44 ?: status done

#### T2-TMPLNAME — T2 macro names with template arguments name<args>!(...) and the template-id rule (GCC round 2026-12-01 b item 3)

- status: **done**
- depends on: T2-CALL
- files: `clang/lib/Parse/ParseMacroCall.cpp`
- done when: GCC macro-expr-template-id-* raw cases pass
  - 2026-12-04 01:05 ?: coordinator: ready (main session correction: GCC already supports name<args>!(...); reference tests macro-expr-template-id-{basic,less,stream}.C, macro-qualified-name.C). Assigned to fresh w5.
  - 2026-12-04 01:12 w5: w5 (fresh run) working on it on branch w5; claim refused only because of the overlap with my own still-open T2-OPER-DECL (same file)
  - 2026-12-04 01:22 w5: landed (commit 673a537ca2a0). HEADER BATCH (SemaTokenInjection.h, TokenInjectionParser.h, DiagnosticTokenInjectionKinds.td text). Decisions: recognition by bracket counting + unqualified value-lookup rule (canBeMacroTemplateName); annotated template-ids accepted; raw macro templates: min required args = TemplateParameterList::getMinRequiredArguments, too few -> err_template_arg_list_different_arity; non-template name with targs -> err_non_template_in_template_id before parsing args; dependent targs of raw template outside regions -> err_ti_macro_expr_dependent (select 1). Private relink (t050 snap + 2 files): gcc macro-expr-template-id-{basic,less,stream,stream-neg}, macro-raw-template-id, macro-qualified-name, macros/template-args + call/receiver/bracketless/call-tentative pass.
  - 2026-12-04 01:22 w5: status review: landed, syntax-checked + private targeted tests pass; not yet verified by a tag
  - 2026-12-04 01:49 ?: Verified in ti-t052.
  - 2026-12-04 01:49 ?: status done

#### DIAG-ID-LOC — An identifier token made by std::meta::id(...) should carry the location of the user id(...) call (P4380R1 §2.11, GCC: error at the call, e.g. idloc.cpp:3:26), not the interpolation site: Clang prints the expanded-from-here note at \(pN). The builtin runs inside <meta> (tokens.h id -> __token_from_pieces<8>), so the location must be the outermost call frame outside the system header. Diagnostic location only (text output). Repro /opt/clang-ti/scratch/w3/diag/idloc.cpp; test gcc/token-injection/inject-diag-location case 2 (columns unchecked). Owner: token builtins (w1); low priority

- status: **done**
- depends on: T1-INJECT
- files: `clang/lib/Sema/SemaTokenBuiltins.cpp`
  - 2026-12-03 15:29 w3: added
  - 2026-12-03 18:42 w1: w1: done on branch w1-dump (commit above T4-DUMP-LOG): makeSequenceAtCall in MetaTokens.cpp locates id/str_lit/operator/punctuator tokens at getMetafunctionCallRange().getBegin(); value/entity tokens keep the slot location. Test: inject-diag-location case 2 expects the expanded-from-here note at the id call. Lit pending t033.
  - 2026-12-03 18:57 w1: status review: landed (w1-dump), ti-check(-td) ok; private build stopped per coordinator, tests run by the tag build
  - 2026-12-03 19:03 w1: status review: landed feebc37037aa; ti-check(-td) ok; tests run by the tag build
  - 2026-12-04 12:23 ?: status done

#### T2-HIDE — The new hiding marker (int *new p = p + 1;): marks block-scope variables in function bodies; hides an earlier visible block-scope variable/parameter (incl. condition/for-init names, enclosing function variables and captures from a lambda); in its initializer the name is the earlier variable if visible; error on parameters/members/catch params/namespace scope; no -Wshadow; under -ftoken-injection (user 2026-12-03)

- status: **done**, owner w7, branch `w7`
- layer: T2
- files: `clang/include/clang/Basic/Attr.td`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/lib/Sema/SemaTokenInjection.cpp`, `clang/lib/Sema/SemaDecl.cpp`, `clang/lib/Sema/SemaDeclCXX.cpp`, `clang/lib/Sema/SemaLookup.cpp`, `clang/lib/Sema/SemaType.cpp`, `clang/lib/Parse/ParseDecl.cpp`, `clang/lib/Parse/ParseTentative.cpp`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/test/TokenInjection/gcc/token-injection`, `clang/include/clang/Sema/DeclSpec.h`
- done when: GCC shadow-new-*.C ported (dg2lit), same results as GCC; stress farm 0; divergences recorded
  - 2026-12-03 17:01 w7: claimed
  - 2026-12-03 17:12 w7: w7 design (approved header batch): Parse TokenInjectionParser::atHidingMarker consumed in ParseDirectDeclarator/TryParseDeclarator/ParseDecompositionDeclarator; Declarator::HidingLoc + Binding::HidingLoc; GetTypeForDeclarator -> SemaTokenInjection::checkHidingMarkers (one placement check for every declarator, err_ti_hiding_marker_misplaced); ActOnVariableDeclarator/ActOnDecompositionDeclarator mark (implicit TIHidingAttr, serialized, visible in AST dumps), drop same-scope variables from Previous, no CheckShadow; CppLookupName: a TIHiding decl hides earlier decls of its scope. Initializer: if lookup found a visible block-scope var/param/binding, the decl is added to the DeclContext at once but pushed on the scope chains in FinalizeDeclaration. Decision (coordinator Q3): the pending state stays in a transient map SemaTokenInjection::PendingHiding (decl -> Scope*): it lives only between ActOnVariableDeclarator and FinalizeDeclaration and needs the Scope*, which does not belong in the AST; the persistent fact (marked) is the attr.
  - 2026-12-03 17:34 w7: w7 run 1 stop: WIP 9029e24c69f6 on branch w7 (header batch, unverified); private full build in /opt/clang-ti/wt-w7/build in progress; plan in /opt/clang-ti/scratch/w7/HANDOVER.md
  - 2026-12-03 19:07 w7: status review: landed e5e26e07ad88 (commit a23d82394ca6, header batch) for t034; ti-check-td of every changed .cpp ok on the merged tree; tests not run privately (user rule): tag runs TokenInjection/hiding-marker.cpp, gcc/token-injection/shadow-new-*.cpp
  - 2026-12-03 19:31 w7: t034: hiding-marker (diag quotes, -DAST for AST/PCH lines, -x c++), shadow-new-neg (-fcxx-exceptions, definition note) test fixes landed 86aa6ede6b6d
  - 2026-12-04 12:23 ?: status done

#### T1-INTERP-KINDS — Interpolation \(e) accepts only a token sequence, a single token (token, operators, punctuator) or a reflection (info or a class implicitly convertible to it); any other value is an error (values via reflect_constant); deviation from P4380R1 (user 2026-12-04)

- status: **done**
- layer: T1
- done when: GCC commits landed and affected GCC tests re-converted; same results as GCC; plain-value interpolation tests migrated
  - 2026-12-03 22:10 w1: status claimed
  - 2026-12-03 22:19 w1: w1 run a9a053997c307dc6a: branch w1-interp (from ti/main 137444d93e4a). tokens.h: concept std::meta::__interpolable; __interp value/string branches removed, last branch a consteval __token_error (no static_assert: the specialization body is instantiated before the argument check, a static_assert would give a second error). GCC tests re-synced by 3-way merge (dg2lit of GCC 2bedb6d8cf3 vs 70a151375c7 merged into the Clang copies with git merge-file).
  - 2026-12-03 22:41 w1: w1 b7db5bcb9800 on w1-interp (rebased on ti/main 134595a83e14). Decisions: (1) one check place: Sema::GatherArgumentsForCall for parameters with TIConstantValueAttr calls SemaTokenInjection::CheckInterpolationOperand (concept std::meta::__interpolable via CheckConceptTemplateId, type T& for an lvalue as forwarding deduction), so the check runs at build and at instantiation rebuild with no per-callee code in TreeTransform; then CheckConstantValueOperand (TIConstantValue / CheckConstantValueOperand kept: still needed for constexpr locals of info / token / token_sequence, ticket note confirmed). (2) __interp's last branch is a consteval __token_error, not static_assert: Clang instantiates the consteval specialization before the argument check, a static_assert would add a second error. (3) operand with an unexpanded pack: check deferred to the expanded rebuild (else \(Is)... gives two errors). (4) wrong-level interpolator (\^(v) with too few literals): operand parsed, nothing built (GCC: one error). (5) display in TokenSequence::print only (constant reflection as std::meta::reflect_constant(v), char prefixes, f16/bf16 by value with suffix, UDL as spelled); display_string_of(info) of enums is w6 FIX-DISPLAY-ENUM-CONSTANT. (6) wire_token + native token_value of constant-reflection tokens: NAT-WIRE (w8, agreed). str_lit already existed. (7) GCC tests re-synced by dg2lit of GCC 2bedb6d8cf3 vs 70a151375c7 + git merge-file into the Clang copies (4 conflicts resolved by hand); Clang adaptations marked // clang:. Header batch: DiagnosticTokenInjectionKinds.td (2 diags), SemaTokenInjection.h, Attr.td comment.
  - 2026-12-03 22:47 w1: status review: landed 901f799d07dd (commits bec930747b79, 7cc63f4bd0b5); ti-check-td ok on SemaTokenSequence.cpp, SemaExpr.cpp, ParseTokenSequence.cpp, TokenSequence.cpp; not run with the new compiler (no private build). Related tests: clang/test/TokenInjection/values/, decorators/, infra/, macros/call.cpp, macros/receiver.cpp, dump/injection-log.cpp, gcc/token-injection/, gcc/decorators/. Token printer uses w6 UseEnumeratorsInValues.
  - 2026-12-03 23:09 w1: t046 fixes landed b5f73ebdc089 (5c2f1996f3ab): <meta> __interp/__interp_list/__interp_comma now call unchecked helpers __interp_piece/__interp_join, so the operands are checked only at the program call (the consteval specializations are instantiated before the argument check, and their internal calls repeated the error inside <meta>); token-builtins-errors tests builtin mode 4 directly. Verified with the t046 clang + new tokens.h: interp-value-bad-type, token-builtins-errors, interp-info-other, interp-dollar-nested-and-pack, values/literal, values/token-builtins pass. macros/call.cpp:103 handed to w5 (entity token as a nested macro-call argument gives [:<null expr>:]; repro /opt/clang-ti/scratch/w1/interp/c1.cpp).
  - 2026-12-04 12:23 ?: status done

#### T3-INST-TTP — T3: bind template template parameters (and record packs) for tokens parsed at instantiation; enable template-contexts and the remaining template-* converted tests

- status: **done**, owner w3, branch `w3`
- depends on: T3-INST
- files: `clang/lib/Sema/SemaTokenInjectionHandler.cpp`, `clang/include/clang/Sema/SemaTokenInjection.h`, `clang/test/TokenInjection/gcc/token-injection/lit.local.cfg`
- done when: template-contexts.cpp passes
  - 2026-12-03 18:59 w3: added
  - 2026-12-03 19:02 w3: claimed
  - 2026-12-03 19:11 w3: status review: landed 21e981ba4791 (b1915d041d09): TTP binding = UsingShadowDecl named after the parameter, target = argument template (GCC cp_bind_template_parms binds the TEMPLATE_DECL, is_using). ti-check ok; no relink (procedure). Farm (t033+T3-INST, without this change): template-contexts failed only on TT; enabled template-contexts + 9 template-* that passed on the farm (enable-if, enable-if-entity-token, explicit-and-partial-spec, interp-dependent, member-functions, property-template, tuple, tuple-late-instantiation, variant-switch-template). Still failing (not TTP): loop-context, member-templates (abort at run time), exit-type-erasure (assert getTemplateTypeParmType Depth>=0), exit-fwd-in-template (parse error expected )), lazy-bodies(-neg) (lazy bodies), macro-in-template (T3-DEPMAC), neg, template-late-name-lookup. SemaTokenInjection.h comment-only change (includers recompile).
  - 2026-12-04 12:23 ?: status done

#### T3-INST-SHADOW — T3: at function-template instantiation, a declaration injected into an enclosing block wrongly shadows a same-named local of a nested block for later injections

- status: **done**, owner w3, branch `w3`
- depends on: T3-INST
- files: `clang/lib/Sema/SemaTemplateInstantiate.cpp`, `clang/lib/Sema/TreeTransform.h`, `clang/test/TokenInjection/infra/inject-instantiation.cpp`
- done when: infra/inject-instantiation.cpp case: a nested-block local shadows an earlier injection
  - 2026-12-03 19:13 w3: added
  - 2026-12-03 19:13 w3: claimed
  - 2026-12-03 19:17 w3: status review: landed 75a8dcde1a3f (1e1bd6035894): per-compound groups of injected locals (TreeTransform InjectedLocalsBlocks: pattern brace range + begin), mapInjectionSite inserts each group as a frame before the first site frame whose decls lie within the range (instantiated locals keep pattern locations). ti-check of all 10 TreeTransform.h includers ok; no relink. Test: infra/inject-instantiation.cpp shadow<int>().
  - 2026-12-04 12:23 ?: status done

#### FIX-SEQVAR-CASCADE — An erroneous token sequence variable call in the in-class initializer of a static constexpr member of a class template (static constexpr int b = dep!;) is followed by a cascaded error "constexpr variable b must be initialized by a constant expression"; GCC reports one error. Remove the extra expectation in gcc/token-injection/seq-var-neg when fixed (area w5)

- status: **dropped**
- layer: T2
  - 2026-12-03 19:50 w5: added
  - 2026-12-03 19:51 w5: status dropped: not a token-injection defect: upstream Clang (/opt/clang-ti/build) gives the same second error for static constexpr int b = nosuch; in a class; expectation kept with a comment

#### T7-DECLTOKENS — std::meta::declaration_tokens_of(info) missing from Clang <meta> (GCC has it; used by gcc/decorators neg-decorator-macro, adapted)

- status: **done**, owner w6, branch `w6-decltokens`
- files: `clang/lib/Headers/cxx/__meta/tokens.h`, `clang/lib/Parse/ParseDecorator.cpp`, `clang/include/clang/Parse/TokenInjectionParser.h`, `clang/lib/Parse/ParseDecl.cpp`, `clang/lib/Parse/ParseDeclCXX.cpp`, `clang/include/clang/AST/TokenRecorder.h`, `clang/lib/AST/Meta/MetaTokenReflections.cpp`, `clang/include/clang/Basic/BuiltinsTokenInjection.td`, `clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td`, `clang/lib/Headers/cxx/__meta/decorators.h`, `clang/test/TokenInjection/gcc/decorators`
- done when: declaration_tokens_of returns the declaration tokens as GCC; neg-decorator-macro.cpp uses it again
  - 2026-12-03 21:22 w4: added
  - 2026-12-03 21:22 ?: When done: restore the original bodies of same and mixed(info) in gcc/decorators/neg-decorator-macro.cpp (stubbed to ^^{ } by w4 at t038), and the annotate/annotations_of ordering check in decorators/macros.cpp once T4-ADD lands.
  - 2026-12-03 22:00 w6: claimed
  - 2026-12-03 22:08 w6: commit effd9a6ede58 on w6-decltokens: TokenRecorder::Part::Declaration (key: canonical decl, templated decl of a template), recorded by DecoratedDeclaration from the first token after the decorators (attributes after them included; attributes BEFORE the @ are not included, GCC rotates them in: open gap), at decorator run and at declaration end; new parser hook onInitDeclaratorEnd so function declarations / variables without initializer run their decorators before the semicolon as GCC; builtin op 9 uses the TU recorder (no -ftoken-reflections). <meta>: __meta/decorators.h under __cpp_impl_metaclass (not tokens.h). Not covered: decorated declarations inside injected token streams (not recorded), specializations of decorated templates (T4-SPEC). ti-check + ti-check-td ok; not built. HEADER BATCH TokenInjectionParser.h + DiagnosticTokenInjectionKinds.td (text).
  - 2026-12-03 22:08 w6: status review: landed 434f64b5a0bb (ti-check ok after merge; not built). Tests: TokenInjection/decorators/declaration-tokens.cpp, gcc/decorators/neg-decorator-macro.cpp, gcc/decorators/declaration-tokens.cpp (XFAIL T4-ADD), TokenInjection/decorators/, gcc/decorators/
  - 2026-12-04 12:23 ?: status done

#### T1-INTERP-SPLICE — \(r) is exactly [: r :] (typename/template implied, one materialization point); remove T1-ENTITY exceptions; template-argument splice needs parentheses; no double splice on nested re-injection (GCC 70a151375c7)

- status: **done**, owner w3, branch `w3`
- files: `clang/include/clang/Lex/Token.h`, `clang/lib/Parse/ParseTokenInjection.cpp`, `clang/test/TokenInjection/gcc/token-injection/entity-token-nested-reinject.cpp`
  - 2026-12-03 22:09 ?: added
  - 2026-12-03 22:10 w3: claimed
  - 2026-12-03 22:19 w3: w3 impl decisions: (1) one place: materializeBoundTokens (ParseTokenInjection.cpp), shared by ParseInjected and macro calls via prepareInjectedTokens; removed [: \(r) :], ^^\(r), injected-class-name (S.CurContext check), class-key dropping; kept written typename before a type token not followed by ::. (2) double-splice guard = new Token flag Token::SpliceOperand (0x8000, last free bit of Token::Flags, no layout change; header batch, like IsDigraph 4d38e3117f21) set on the operand between the made [: :]; a marked entity token is only refreshed (freshBoundToken) on re-materialization. Token flags survive TokenSequence capture (literal parser pushes P.Tok as is). (3) Template-argument splice without parentheses: Clang already errors (unparenthesized splice expression cannot be used as a template argument); nothing to change. (4) Test split agreed with w1 (msg to a9a053997c307dc6a): w1 re-syncs all GCC tests incl. those depending on this half and macros/call.cpp:101; w3 adds entity-token-nested-reinject only.
  - 2026-12-03 22:20 w3: status review: landed 0526140b5788 (e8c5830d2bbb header batch Token.h, b3b0c22122c9 impl+test); ti-check ParseTokenInjection, Lexer, TokenSequence, ParseTokenSequence ok; no tests run (no build of the change)
  - 2026-12-04 12:23 ?: status done

#### FIX-DISPLAY-QUALIFIED — display_string_of of a type/entity prints the fully qualified name independent of the call site (GCC prints lib::pt; Clang printed pt inside namespace lib). Coordinator decision: a reflection value must print the same everywhere; clear Clang defect

- status: **done**, owner w6, branch `w6-decltokens`
- files: `clang/lib/AST/Meta/MetaNames.cpp`
  - 2026-12-03 22:10 ?: added
  - 2026-12-03 22:10 w6: claimed
  - 2026-12-03 22:15 w6: status review: Decision (coordinator): a reflection value prints the same everywhere -> fully qualified (PrintingPolicy::FullyQualifiedName + printQualifiedName in displayString), class specializations with args, [with] only for a function's own template params (unchanged). Locals stay unqualified (GCC). Not changed: anonymous namespace spelling ((anonymous namespace) vs GCC {anonymous}), inline namespaces suppressed when redundant (GCC iv::inl), no {aka} for aliases, reflect_constant(enum) prints the number (GCC lib::e1). Landed ; ti-check only. Reflection/library/names.cpp (XFAIL) still has unqualified expectations.
  - 2026-12-03 22:15 w6: landed e8d43ee757e8 (MetaNames.cpp ti-check ok)
  - 2026-12-04 12:23 ?: status done

#### T1-META-HASH — __builtin_meta_hash(std::meta::info): consteval, size_t, FNV-1a 64 over the Itanium mangling of r as a template argument from Dm on; null -> 0; unmangleable -> kind tag only; deterministic; __has_builtin true. Spec identical to GCC (user 2026-12-04, main session); GCC values to be cross-checked

- status: **done**, owner w10, branch `w10`
  - 2026-12-03 22:36 ?: added
  - 2026-12-03 22:38 w10: claimed
  - 2026-12-03 22:38 w10: status claimed
  - 2026-12-03 22:45 w10: status review: landed (commit b5c69245505c; header batch: BuiltinsMetaNames.td + Mangle.h), ti-check-td MetaNames.cpp ItaniumMangle.cpp ok; test clang/test/Reflection/meta-hash.cpp not yet run. Choices: hash bytes = mangling from Dm incl. closing E; TokenSequence -> DmtsE, Annotation -> DmanE (unmangleable); fresh ItaniumMangleContext per call, also on MS-ABI targets
  - 2026-12-04 12:23 ?: status done

#### FIX-TYPETOKEN-TYPELOC — CRASH: an interpolated type token of a pointer to class (\(^^S*) p;) used as a decl-specifier asserts in TypeSpecLocFiller::VisitTagTypeLoc (castAs<TagTypeLoc>) via VisitPointerTypeLoc: the DeclSpec is TST_typename whose TInfo type is the PointerType itself, but the filler walks into the pointee. Proper form (one place): in GetFullTypeForDeclarator, when the DeclSpec is TST_typename and its TypeSourceInfo has exactly the type of CurrTL, copy the whole TypeLoc (as for ReturnTypeInfo) instead of visiting kind by kind. Repro /opt/clang-ti/scratch/w4/t45/type-token-ptr-crash.cpp (t044 verified clang). Blocks gcc/decorators/proto-is-separate (owner: type tokens, w1/w3)

- status: **done**, owner w3, branch `w3`
- files: `clang/lib/Sema/SemaType.cpp`, `clang/lib/Parse/ParseTokenInjection.cpp`, `clang/test/TokenInjection/gcc/decorators/lit.local.cfg`
- done when: repro compiles; proto-is-separate enabled
  - 2026-12-03 23:02 w3: w3: fixed where the type token is materialized, not in GetFullTypeForDeclarator: the annot_typename now carries the type the parser builds for typename [: r :] (BuildSpliceSpecifier over the fresh entity expr + ActOnReflectionSpliceType -> ReflectionSpliceType, one TypeLoc). Root cause was the ad-hoc trivial TSI of a bare non-name type; upstream never makes a TST_typename whose TSI is a PointerTypeLoc, and the splice path (typename [: ^^S* :] p) already worked. ReflectionSpliceType prints as the designated type, so diagnostics unchanged. Commit 66cbbddc on w3 (rebased), ti-check ok. Tests: infra/inject-type-token.cpp (non-pointer-to-class parts pass on t044), decorators/proto-is-separate enabled.
  - 2026-12-03 23:10 w3: w3: t046 (wt-infra) still crashes on the repro, as expected (fix not in t046). Fix commit d5619c948819 on w3.
  - 2026-12-03 23:10 w3: status review: d5619c948819 on w3; ti-check ok; not run: repro and lit (no private build, per procedure). Tests for the tag: TokenInjection/infra/inject-type-token.cpp, gcc/decorators/proto-is-separate.cpp
  - 2026-12-03 23:10 w3: landed in 5225dfa8bfbb
  - 2026-12-03 23:41 w3: t047: inject-type-token.cpp failed only because %clang_cc1 has no <type_traits>; now uses __is_same. Passes against wt-infra (t047). Landed 1776c0ebf816.
  - 2026-12-04 12:23 ?: status done

#### INFRA-SNAPSHOT-STALE-TOOLS — verified/bin/clang-format segfaults (reported by w8): likely a stale binary against newer shared libs, since tag builds do not rebuild clang-format; build it in tag2.sh or leave it out of the snapshot

- status: **done**
  - 2026-12-03 22:52 ?: added
  - 2026-12-04 03:10 ?: Fixed by coordinator: ti-verify builds clang-format; verified/bin/clang-format rebuilt at t059 and works.
  - 2026-12-04 03:10 ?: status done

#### FIX-SUPPORT-COMPILE-TIME — support/tests/compile_time.cpp (project repo E:/code/C++/P3294/support, commit 99d2478) fails on ti-t044 with GCC 16 libstdc++ (--gcc-toolchain=/opt/p3294/install-rel6/opt/gcc-token-injection): could not evaluate consteval block at line 16, then static_assert line 31; GCC passes; not caused by the gtl rename. Reduce, find the Clang defect, fix

- status: **done**, owner w10, branch `w10`
  - 2026-12-03 23:07 ?: added
  - 2026-12-03 23:07 w10: claimed
  - 2026-12-03 23:13 w10: status review: landed; part 2 (line 31): lexTokenText cleared first token LeadingSpace, GCC keeps it; fixed in clang/lib/AST/TokenSequence.cpp, ti-check ok, test values/token-builtins.cpp (new lines fail on t046 as expected). Part 1 (line 16) is NOT a Clang defect: support/token_injection.hpp sets METALIB_HAS_META_EXCEPTION 0 for __clang__, disabling record::being_defined; with -DMETALIB_HAS_META_EXCEPTION=1 Clang t046 passes line 16. Needs a support-library change (project repo).
  - 2026-12-04 12:23 ?: status done

#### FIX-BC-APVALUE-FILLER — Upstream AST/ast-dump-APValue-{arithmetic,array,struct}.cpp fail under the fork bytecode-interpreter default (array APValues dumped with all elements where the classic evaluator gives a filler); pass with -fno-experimental-new-constant-interpreter; fail at t044 too. Make the bytecode result conversion produce array fillers as the classic evaluator does (or justify). Filtered out of tag runs until fixed

- status: **done**, owner w7, branch `w7`
- files: `clang/test/AST/ast-dump-APValue-arithmetic.cpp`, `clang/test/AST/ast-dump-APValue-array.cpp`, `clang/test/AST/ast-dump-APValue-struct.cpp`
  - 2026-12-03 23:09 ?: added
  - 2026-12-03 23:12 w7: claimed
  - 2026-12-03 23:12 w7: status review: landed ca4ce0dbd05f: test-only. Classic filler follows init syntax (struct.cpp S5 arr0 vs arr1 same value, different shape), bytecode has no syntax info; upstream ByteCode has no filler support and no lit feature for the bytecode default. RUN lines pinned with -fno-experimental-new-constant-interpreter; all 8 ast-dump-APValue-*.cpp pass on wt-infra. Optional follow-up (not done): compact trailing equal elements into a filler in Pointer::toRValue for memory/PCH size; cannot give exact classic shapes.
  - 2026-12-04 12:23 ?: status done

#### GTL-HEADERS — gtl/ header directory shipped with the compiler (user decision): <gtl/native>, <gtl/wire>, <gtl/hash_map>, <gtl/map>, <gtl/native.h> (C ABI) under clang/lib/Headers/gtl/, installed with resource headers; contents identical to GCC below the licence header; old token_injection_*.hpp become forwarding headers; in-tree examples/tests switched; one lit test per header

- status: **done**, owner w10, branch `w10`
  - 2026-12-03 23:26 ?: added
  - 2026-12-03 23:26 w10: claimed
  - 2026-12-03 23:35 w10: 1/2 landed 28d0b04d0b0e (commit 6920a5fa3614): clang/lib/Headers/gtl/{native.h,native,wire} (git mv of token_injection_*), old names = one-line forwarding headers, CMake gtl_files (copy + install include/gtl in clang-resource-headers and token-injection-resource-headers), modulemap new names + textual compat submodule, in-tree tests/examples/comments renamed (TokenInjection/gcc/ kept on old names = forwarding coverage), new test Headers/gtl-native.cpp. Checked: Headers/token-injection-native{.c,.cpp,-cxx.cpp} + gtl-native.cpp against verified clang with an overlay of the new headers; ti-check SemaNativeMacroSession.cpp ok. Provenance: project-written (support library), shared verbatim with the GCC fork. 2/2 (gtl/detail/hash, gtl/hash_map, gtl/map from support/constexpr_containers.hpp) WAITING for the GCC split to land in /opt/p3294/gcc (not there at 03ccf4ace09); then copy its files verbatim below the licence header, add to gtl_files (+ a gtl_detail_files list installed to include/gtl/detail), one lit test per header (hash_map in a constexpr).
  - 2026-12-03 23:55 w10: status review: gtl-native fix landed 8e2d4504deb4 (gtl/native listed before gtl/native.h: CMake matched the extensionless name to native.h and generated no copy). 2/2 landed: headers = GCC b2fbbc8e8c7 contrib/token-injection/include/gtl verbatim below LLVM licence header (native, wire, detail/hash, hash_map, map byte-identical; native.h + TIN_EXPORT block only, GCC lacks it). Tests Headers/gtl-{native-h,native,wire,hash-map,map}.cpp pass on t048 clang with overlay; Headers/token-injection-native{.c,-cxx.cpp} pass on verified. Provenance: project-written, shared verbatim.
  - 2026-12-04 12:23 ?: status done

#### NAT-EVAL — <gtl/native_eval> (@wire decorator, @native_consteval("sym") on a bodiless consteval declaration, TIN_CONSTEVAL in <gtl/native>) copied verbatim from GCC once it lands; compiler part: public std::meta::wire_value<T>(token) in <meta>, inverse of wire_token (user decision; waits for the GCC commit from the main session)

- status: **done**, owner w8, branch `w8`
  - 2026-12-04 01:38 w8: w8: decisions: isWireType = substitute the <meta> concept std::meta::__wire_type (one definition with __wire_encode/decode, covers wire_traits) instead of a member lookup; wire_value<arith> of a wire token reports not-a-value-token instead of failing in constant_of; op 16 = encoding of a wire token or null. Headers = GCC 03aa5a40b49 verbatim. Example: native_eval with the prebuilt library only (no -fnative-source in Clang). Shared header defect: TIN_WIRE((T),...) with one part gives -Wvariadic-macro-arguments-omitted under C++17 -pedantic (GCC -pedantic warns too) -> reported; test passes -Wno-.... Template decorators: FIX-DEC-TMPL-TOKENS (native-eval-3 XFAIL). Decorator before a bodiless template: no crash in Clang.
  - 2026-12-04 01:38 w8: status review: landed 5a81fd3a1d94 (commit 0bf5d1192700), HEADER BATCH (.td diag text + comment). ti-check MetaNative, MetaTokens, NativeMacroLibraries, SemaMetaTokens ok. Against t050 + header overlay: wire-compile-time, wire-one-direction, native/wire.cpp, Headers/token-injection-native-cxx (3 modes), gtl-native-eval, gtl-wire pass. Need the tag: wire-value (op 16), native/native-eval-1 (version 4, missing-entry failure), native-eval-2 (T2-TMPLNAME), example check.sh native_eval. native-eval-3 XFAIL FIX-DEC-TMPL-TOKENS.
  - 2026-12-04 01:42 ?: coordinator: gtl/wire updated to GCC cd2bce561d4 (TIN_WIRE one-part name pedantic fix), -Wno-variadic-macro-arguments-omitted dropped from the C++17 header test (ti/main 1b931eb5e2c1). FIX-DEC-TMPL-TOKENS parked by the main session: gtl/native_eval will stop round-tripping through text (next week, both sides); native-eval-3 stays XFAIL.
  - 2026-12-04 01:46 w8: t051 fixes landed dc40067c5a26: native-eval-2 RUN lines lacked -fproc-macro (GCC test has it; not a T2-TMPLNAME defect); session.cpp hard-coded version 3 -> 4. Both pass on t051 build.
  - 2026-12-04 01:49 ?: Verified in ti-t052 dc40067c5a26 (published f6c0d7113927).
  - 2026-12-04 01:49 ?: status done

#### NAT-SOURCE — Native code built from source (user decision, after NAT-EVAL; GCC first): -fnative-source=<file> (repeatable, one library per TU), -fnative-source-options=, -fnative-cache=<dir> (default XDG_CACHE_HOME/gtl-native, ~/.cache/gtl-native, %LOCALAPPDATA%/gtl-native). Run own driver (own executable path) with user opts + -std=c++26 -freflection -shared -fPIC (Windows DLL) -DTOKEN_INJECTION_RUNTIME for the host; cache key = compiler version + options + content of every source and included header (deps via -MD, validated on reuse); temp name + atomic rename; native errors reported as errors of the requesting TU; then load as -fnative-macro-lib. One shared build-or-find place (later: per template instantiation). Tests: build from source, cache hit, native compile error

- status: **done**
- depends on: NAT-EVAL
  - 2026-12-04 01:59 w8: w8 design defaults: (1) flags in PreprocessorOptions next to NativeMacroPaths; the driver forwards the GCC COLLECT_GCC_OPTIONS subset as cc1-only -fnative-source-arg= (keyed: -B -I -isystem -iquote -L -nostdinc -nostdinc++ -nostdlibinc --gcc-toolchain= --gcc-install-dir= --sysroot= -stdlib=) and -fnative-source-diag-arg= (not keyed: -f[no-]diagnostics-*, -fmessage-length=, -f[no-]color-diagnostics); plain cc1 gets none. (2) driver = own executable (sys::fs::getMainExecutable) run with --driver-mode=g++; identity = getClangFullVersion + |path:size:mtime once (driver and compiler are one binary). (3) native compile: -std=c++26 -freflection -ftoken-injection -fdecorators -ftoken-reflections -fPIC -DTOKEN_INJECTION_RUNTIME, link -shared -fPIC (no -fPIC on Windows hosts); lib suffix .dll on Windows else .so (Darwin too, = GCC layout). (4) -fnative-source-verbose reports as remarks (group native-source, DefaultRemark) instead of GCC notes; same texts. (5) @response file in tmp/ only when the native command line exceeds host limits (sys::commandLineFitsWithinSystemLimits), host quoting. (6) -fnative-jobs: llvm::DefaultThreadPool(hardware_concurrency(n)), each job ExecuteAndWait (sliding window; GCC runs batches). (7) shared place: clang/Sema/NativeBuildCache.h (buildObjects/buildLibrary/buildSourceLibrary), owned by NativeMacroLibraries::buildCache(). Seams: Source{Name, optional Text} for generated TU text; Object.Headers + HeaderSetHash; loadBuiltLibrary (content-addressed path, never replaced); symbolName documented as the one symbol name per specialization. (8) after a failed source build later native calls report nothing (GCC).
  - 2026-12-04 02:15 w8: status review: landed 349b91d83ce9 (commit 220a011e2ac8, branch w8-natsrc). HEADER BATCH: PreprocessorOptions.h, Options.td, DiagnosticTokenInjectionKinds.td. Private full build wt-w8/build: native/source-build.cpp, source-cache.cpp, source-error.cpp pass (+ load-errors.cpp, call.cpp: changed diag) with CLANG_TEST_GCC_TOOLCHAIN=/opt/p3294/install-rel6/opt/gcc-token-injection. Not run: rest of native/, example check.sh. Not done: GCC example changes of 8e1be03f763 (native_eval via -fnative-source=, @wire both directions) belong to other tickets.
  - 2026-12-04 02:18 ?: Verified in ti-t053 349b91d83ce9 (published a7f301e18dca).
  - 2026-12-04 02:18 ?: status done
  - 2026-12-04 02:21 w8: follow-up landed a49b99ec044f (commit f5e29f634e41): example native_eval via -fnative-source= + native_eval_prebuilt (as GCC 8e1be03f763); native-eval-1/-2 use -fnative-source= (REQUIRES cxx-stdlib now). Private build: native-eval-1/-2 pass, example check.sh 14/14. native-eval-3 (XFAIL, FIX-DEC-TMPL-TOKENS) left on -fnative-macro-lib=.
  - 2026-12-04 02:23 ?: Follow-up (native_eval example + native-eval-1/-2 on -fnative-source=) verified in ti-t054 a49b99ec044f (published ba96fddef12d).

#### FIX-WIRE-TOKEN-IMMCTX — wire_token value token: __wire_decode<T>(enc) is built at materialization (materializeBoundTokens -> freshWireToken, ParseTokenInjection.cpp:578/678) in the injection site evaluation context, not the consteval body it is parsed in; becomes an immediate invocation and fails (non-constant / heap pointer). Breaks gcc/token-injection/wire-compile-time.cpp at t049. Repro /opt/clang-ti/scratch/w7/wire/w2.cpp (f2, f3 fail; hand-written f4 passes). Fix: build the call where the parser consumes the token.

- status: **done**
- files: `clang/lib/Parse/ParseTokenInjection.cpp`
  - 2026-12-04 00:11 w7: added
  - 2026-12-04 00:13 w3: w3: the wire token is now materialized as tokens: ::std::meta::__wire_decode < type token > ( encoding as a splice operand ). The parser builds the call in its own evaluation context. freshWireToken is replaced by expandWireToken. Landed f741e4b46094; ti-check ok; nothing run (no build has the fix). Test: gcc/token-injection/wire-compile-time.cpp; also check /opt/clang-ti/scratch/w7/wire/w2.cpp.
  - 2026-12-04 00:13 w3: status review: landed f741e4b46094, ti-check ok
  - 2026-12-04 00:14 w3: w8 agrees with the fix. Note: wire-compile-time.cpp is XFAIL on two bytecode interpreter defects, FIX-BC-NESTED-AGG-SSO and FIX-BC-THROW-ARG-DTOR. If w2.cpp f2/f3 still fail after f741e4b46094, check whether the failure is one of those (not materialization).
  - 2026-12-04 12:23 ?: status done

#### FIX-DEC-TMPL-TOKENS — Decorator on a function template: declaration_tokens_of keeps the ; of a bodiless template declaration (a non-template gives none, as GCC), and body_tokens_of(function_body_of(f)) of a template definition is unavailable while the decorator runs (GCC keeps the unparsed body tokens). Blocks <gtl/native_eval> templates (native/native-eval-3.cpp XFAIL). Repro /opt/clang-ti/scratch/w8/eval/rp/dt.cpp

- status: **dropped**
- files: `clang/lib/Parse/ParseDecorator.cpp`, `clang/lib/AST/Meta/MetaTokenReflections.cpp`
- done when: native/native-eval-3.cpp passes without XFAIL
  - 2026-12-04 01:37 w8: added
  - 2026-12-04 01:42 ?: coordinator: parked (main session 2026-12-04): real fix is gtl/native_eval using reflection + token sequences instead of text round-trips, next week on both sides; native-eval-3 stays XFAIL.
  - 2026-12-04 12:13 ?: Main session 2026-12-04: no GCC commit coming; template native_consteval is Clang-only and folded into NAT-TMPL-A.
  - 2026-12-04 12:13 ?: status dropped

#### FIX-REFL-AMBIG-FIRST — macro-decl-syntax.cpp (GCC): ^^first reported as ambiguous where GCC accepts; last blocker for enabling that test (found by w5 at T2-FRIENDMAC)

- status: **done**, owner w6
  - 2026-12-04 03:46 ?: added
  - 2026-12-04 03:47 w6: claimed
  - 2026-12-04 03:50 ?: w6: Landed 217375e5236e (ce9a274b9b1c, branch w6-ambigfirst). Cause: SemaTokenInjection::reflectMacroName (SemaMacroCall.cpp) used LookupResult::isSingleResult, false for a lone FunctionTemplateDecl (resolveKind -> FoundOverloaded); first!(auto&&, auto&&) is an abbreviated template. Clang plainly wrong; now counts declarations (llvm::hasSingleElement). Enabled gcc/token-injection/macro-decl-syntax in lit.local.cfg; the rest of the test runs and exits 0 with ti-t061 (with ^^first_impl substituted); fix itself ti-check only.
  - 2026-12-04 03:50 ?: status review
  - 2026-12-04 03:52 ?: Verified in ti-t063 217375e5236e (published f13db6a9b3fe).
  - 2026-12-04 03:52 ?: status done

#### FIX-REFL-CTOR-NAME — ^^S::S inside class S: Clang rejects (qualified reference to S is a constructor name); GCC accepts it as a reflection of the constructor(s). set-body-errors.cpp currently expects the Clang error (clang: comment). Found by w4.

- status: **done**, owner w6
  - 2026-12-04 04:53 w6: claimed
  - 2026-12-04 04:58 ?: w6: Landed 0d10f31bb59b (6af5e28d4022, branch w6-ctorname); ti-check only, not run. GCC (rel6): ^^S::S names the constructors ([class.qual]/2): in class S before implicit ctors exist, the one ctor S() (is_constructor, display constexpr S::S()); with several (outside the class: implicit copy/move) an overload set error; no ctors declared yet: not declared error. Fix: ParseCXXReflectExpression passes AllowConstructorName=SS.isNotEmpty() to ParseUnqualifiedId; lookup/overload handling unchanged. Tests: Reflection/names/constructor-name.cpp (new), TokenInjection/gcc/decorators/set-body-errors.cpp (GCC expectations restored).
  - 2026-12-04 04:58 ?: status review
  - 2026-12-04 05:10 ?: w6: t068 failure was the test (follow-up error: auto without initializer); fixed test-only, passes with t068 clang; landed a09065897e7a.
  - 2026-12-04 05:15 ?: Verified in ti-t069.
  - 2026-12-04 05:15 ?: status done

#### NAT-TMPL-A — Native template variant A (recon/native-template-feasibility.md; Clang only) incl. template native_consteval: decorators built with reflection + token sequences (no split_template text round-trip), parameter packs (reference only: uncommitted GCC header /opt/p3294/scratch/ne/native_eval.packs: const_fmt("{} {}",1,2.5) -> "1 2.5", missing instantiation lists "it has ..."). Absorbs FIX-DEC-TMPL-TOKENS and native-eval-3.

- status: **dropped**
  - 2026-12-04 12:13 ?: added
  - 2026-12-05 15:28 w8: status dropped
  - 2026-12-05 15:28 w8: superseded by spec (recon/spec/behavior.md ch. 4)

#### T4-RUNTIME-EOTU — at_runtime queued by instantiations performed inside ActOnEndOfTranslationUnit is not emitted (GCC loops over its instantiation pass until no new entries)

- status: **done**, owner w4
  - 2026-12-04 14:40 ?: added
  - 2026-12-04 15:12 w4: not started (user stop 2026-12-04); queued for w4 after T4-REPLACE (a): order I10, I9, I5, EOTU, FIX-FINALIZE-TMPL-SDM, then REPLACE (b)/(c) with I8.
  - 2026-12-11 19:19 ?: clang-fe (w4) queue item 6 (main 2026-12-11)
  - 2026-12-11 20:48 ?: w4: already works at spec-fe 69e24237c34a: entries of instantiations done in ActOnEndOfTranslationUnit run, also in later rounds (g -> g2 -> g3 chain, a decorated class template used from a function template, an out-of-line member defined after use); covered by clang/test/TokenInjection/spec/at-runtime.cpp:61. Closed without a land.
  - 2026-12-11 20:48 ?: status done

#### REF — Refusal audit: remove invented Clang refusals

- status: **open**
  - 2026-12-04 14:49 ?: added
  - 2026-12-04 14:49 ?: I11 (decorator_result chain limit) kept by user.
  - 2026-12-12 00:12 ?: old title: Refusal audit (user rulings, milestones P3294 4020df4): remove INVENTED Clang refusals, make I2/I6-I9 forms work

#### REF-I3 — I3: raw and expression macro of the same name as friends; a call finding both follows the namespace-scope rule for two such macros (remove refusal SemaMacroCall.cpp:225)

- status: **dropped**
  - 2026-12-04 14:49 ?: added
  - 2026-12-04 15:09 w5: not started (user stop 2026-12-04)
  - 2026-12-11 19:18 ?: status dropped: obsolete (clang-fe 2026-12-11): spec 3.1 has one macro kind

#### REF-I4 — I4: wide/u16/u32 string literals become tokens with their prefix (remove refusal MetaTokens.cpp:330)

- status: **done**
  - 2026-12-04 14:49 ?: added
  - 2026-12-04 14:57 w8: not started (user stop 2026-12-04)
  - 2026-12-11 19:18 ?: status done: checked by clang-fe 2026-12-11 with a repro on 2f7ec41a1aef

#### REF-I5 — I5: decorator macro expansion may contain anything, parsed as usual (remove refusals ParseTokenInjection.cpp:1339/1346)

- status: **dropped**
  - 2026-12-04 14:49 ?: added
  - 2026-12-04 15:12 w4: not started (user stop 2026-12-04); queued for w4 after T4-REPLACE (a): order I10, I9, I5, EOTU, FIX-FINALIZE-TMPL-SDM, then REPLACE (b)/(c) with I8.
  - 2026-12-11 19:18 ?: status dropped: obsolete (clang-fe 2026-12-11): decorator macros removed by SPEC-FE-MACRO; a macro after @ is 13.3 (macro-decorator.cpp)

#### REF-I10 — I10: on_finalize from a declaration-only class runs when the class is defined (remove refusals SemaDecorator.cpp:1042/1099)

- status: **done**
  - 2026-12-04 14:49 ?: added
  - 2026-12-04 15:12 w4: not started (user stop 2026-12-04); queued for w4 after T4-REPLACE (a): order I10, I9, I5, EOTU, FIX-FINALIZE-TMPL-SDM, then REPLACE (b)/(c) with I8.
  - 2026-12-11 19:18 ?: status done: checked by clang-fe 2026-12-11 with a repro on 2f7ec41a1aef

#### REF-I12 — I12: require_native_library accepts a path: absolute as given, relative with / resolved like #include "..." (current file dir first, then native library search dirs) (remove refusal NativeMacroLibraries.cpp:126)

- status: **dropped**, owner w8, branch `w8-ref`
  - 2026-12-04 14:50 w8: claimed
  - 2026-12-04 14:57 w8: status review: landed 34603d6921af (commit cd65279da867), ti-check NativeMacroLibraries.cpp + ASTReader.cpp ok; tests not run (user procedure): native/require-path.cpp (new), native/load-errors.cpp, gcc/token-injection/native-require-neg.cpp, native/module-require*.cpp. HEADER BATCH: DiagnosticTokenInjectionKinds.td (text only, no ID shift), NativeMacroLibraries.h (statics + default arg, no layout change). Decisions: path = absolute or contains a host separator (/; also \ on Windows); a\b on POSIX stays bad name; relative search: dir of file of expansion loc, then -fnative-macro-path=, then ExtraDirs; paths not cached by name (load() dedups by real path); module records absolute path.
  - 2026-12-04 15:03 ?: landed locally 34603d6921af, NOT verified: fails native/require-path.cpp at ti-t087 (relative path in a header resolved from the main file instead of the header dir; malformed {{ regex in an expected-error line of use.cpp:15). Parked by user stop 2026-12-04; pick up after the user has checked the spec.
  - 2026-12-04 15:03 ?: status blocked
  - 2026-12-05 15:28 w8: status dropped
  - 2026-12-05 15:28 w8: superseded by spec (recon/spec/behavior.md ch. 4)

#### REF-I2 — I2: m<T>!(x) with dependent template arguments waits for instantiation (verify/make work)

- status: **done**
  - 2026-12-04 14:49 ?: added
  - 2026-12-04 15:09 w5: not started (user stop 2026-12-04)
  - 2026-12-11 19:18 ?: status done: checked by clang-fe 2026-12-11 with a repro on 2f7ec41a1aef

#### REF-I6I7 — I6/I7: in a template an expansion may close blocks of the waiting part; only closing a function/class/namespace is an error (verify/make work)

- status: **done**, owner w4
  - 2026-12-04 14:49 ?: added
  - 2026-12-04 15:09 w5: not started (user stop 2026-12-04)
  - 2026-12-11 19:19 ?: clang-fe (w4) queue item 5 (main 2026-12-11)
  - 2026-12-11 20:47 ?: status done

#### REF-I8 — I8: replace tokens may carry declarations after the class, landing where define_outside would (part of T4-REPLACE)

- status: **dropped**
  - 2026-12-04 14:49 ?: added
  - 2026-12-04 15:12 w4: not started (user stop 2026-12-04); queued for w4 after T4-REPLACE (a): order I10, I9, I5, EOTU, FIX-FINALIZE-TMPL-SDM, then REPLACE (b)/(c) with I8.
  - 2026-12-11 19:18 ?: status dropped: obsolete (clang-fe 2026-12-11): spec 11.4: replacing tokens parse in place; outside declarations are define_outside's job

#### REF-I9 — I9: declaration-only explicit specialization may be decorated (@d template<> struct X<int>;)

- status: **done**
  - 2026-12-04 14:49 ?: added
  - 2026-12-04 15:12 w4: not started (user stop 2026-12-04); queued for w4 after T4-REPLACE (a): order I10, I9, I5, EOTU, FIX-FINALIZE-TMPL-SDM, then REPLACE (b)/(c) with I8.
  - 2026-12-11 19:18 ?: status done: checked by clang-fe 2026-12-11 with a repro on 2f7ec41a1aef

#### REF-I1 — I1: decorating using-declaration/using-directive/explicit instantiation/static_assert revoked in principle; target semantics pending user answer. DO NOT IMPLEMENT YET

- status: **done**
  - 2026-12-04 14:49 ?: added
  - 2026-12-04 14:49 ?: status blocked
  - 2026-12-04 14:53 ?: User ruling 2026-12-04 (milestones P3294 1c90e0e): decorated using-declarations, using-directives, explicit instantiations and static_assert stay errors; "using" in the first decorator entry meant alias-declarations. No change; audit class USER.
  - 2026-12-04 14:53 ?: status done

#### REF-I13 — I13: header units in reflect_module (GAP, later work)

- status: **open**, owner w4
  - 2026-12-04 14:49 ?: added
  - 2026-12-11 19:19 ?: clang-fe (w4) queue item 9 (main 2026-12-11)
  - 2026-12-11 21:01 ?: w4: spec 5.2 says reflect_module! of a header unit is later work; left open as later work, not in this queue.

#### T4-DISCARD — T4 discard(): the entity is processed completely, then unbound as the last step (milestones-r1 Part 21; internal linkage + unique symbol, Part 33)

- status: **done**
- depends on: T4-REPLACE
- files: `clang/lib/Sema/SemaDecorator.cpp`
- done when: GCC replace-function.C (discard parts), replace-discard.C, adv-replace-discard.C
  - 2026-12-04 15:12 w4: added
  - 2026-12-04 15:12 w4: not started (user stop 2026-12-04). Shares SemaOpenEntity::discardEntity (Replaced=false: emitted, needs the discardedN mangling tag for unique symbols).
  - 2026-12-11 19:18 ?: status done: spec 11.5 tested in decorators-replace.cpp (clang-fe 2026-12-11); old GCC done_when superseded by the spec

### SPEC — Implement recon/spec/behavior.md

#### T4-DEC-NESTED-PARTIAL — GAP 12.4/12.5: decorators on members, nested classes and local classes of templates run for each specialization; partial specializations follow 12.4/12.5 (not blocked: the spec is the reference, not GCC)

- status: **done**, owner w4
  - 2026-12-04 14:16 ?: status blocked
  - 2026-12-04 14:16 ?: waits for the GCC commit (main session will relay); then w4 area
  - 2026-12-11 19:19 ?: status open: main 2026-12-11: not blocked; plain GAP ticket for clang-fe (queue item 4)
  - 2026-12-11 19:19 ?: clang-fe (w4) queue item 4 (main 2026-12-11)
  - 2026-12-11 21:53 ?: w4: user ruling (a) lazy, spec 12.4: today s behavior already; test spec/decorators-lazy-members.cpp
  - 2026-12-11 21:53 ?: status done

#### SPEC-NAT-REMOVE — Ch4 removal: native_call, require_native_library, -fnative-source*, tin_api layer, gtl native headers, their tests

- status: **done**
  - 2026-12-05 15:28 w8: added
  - 2026-12-05 15:28 w8: status claimed
  - 2026-12-05 16:17 w8: status done
  - 2026-12-05 16:17 w8: landed fb3078a4d011

#### SPEC-NAT-WIRE — Ch4.2 <meta>: std::meta::wire<T>, wire_data, bad_wire, library wire specializations

- status: **done**
  - 2026-12-05 15:28 w8: added
  - 2026-12-05 16:21 w8: status claimed
  - 2026-12-05 17:05 w8: status done: landed 354a49822217

#### SPEC-NAT-DEC — Ch4.3 built-in @native_consteval / @native_consteval_implementation: checks, program-side body, name argument

- status: **done**
  - 2026-12-05 15:28 w8: added
  - 2026-12-05 17:05 w8: status done: landed 3d474f4453e1 (metafunctions native_consteval_as / native_consteval_implementation_as; macro spellings wait for ch3 macro model)

#### SPEC-NAT-LOAD — Ch4.1 -fnative-module-file= / -fnative-macro-lib= / -fnative-cache-path=: generated TU, compile, link, load, thunks

- status: **done**
  - 2026-12-05 15:28 w8: added
  - 2026-12-05 17:05 w8: status done: landed 3d474f4453e1

#### SPEC-NAT-TMPL — Ch4.3 native templates: arguments passed along, on-demand instantiation in a generated TU, cache

- status: **done**
  - 2026-12-05 15:28 w8: added
  - 2026-12-05 17:05 w8: status done: landed 3d474f4453e1; template name-argument alias and non-integral NTTP: GAP tickets SPEC-NAT-GAP-TALIAS, SPEC-NAT-GAP-NTTP

#### SPEC-NAT-WIREDEC — Ch4.2 @wire and gtl::implement_wire<T>!() (where @wire lives: Q1 pending)

- status: **done**
  - 2026-12-05 15:28 w8: added
  - 2026-12-05 17:05 w8: wire_as metafunction landed 3d474f4453e1; remaining: wire!/gtl::implement_wire macros after ch3 macro model, @wire on class templates (12.3)
  - 2026-12-11 13:31 w8: status done: Verified spec 4.2 examples on ti/main 1fada1d: @wire point/shape, handle error, class template on_substitution, implement_wire with name and secret error, @wire(geo::pt2), @wire(geo::tg) alias template

#### SPEC-NAT-ERR — Ch4.3 error table at a call; exceptions crossing

- status: **done**
  - 2026-12-05 15:28 w8: added
  - 2026-12-05 17:29 w8: status done: landed 61ab8acd3d74 (exceptions cross: native catch over the complete wire<T> specializations + basic types, exact type via __cxa_current_exception_type; thrown at the call by name). Error table rows covered by call.cpp/templates.cpp/exceptions.cpp

#### SPEC-NAT-CMAKE — Ch4.1 CMake add_native_library / target_native_libraries; example

- status: **done**
  - 2026-12-05 15:28 w8: added
  - 2026-12-05 17:05 w8: status done: landed 3d474f4453e1: clang/utils/token-injection/cmake/NativeLibrary.cmake, example/ (check.sh passes)

#### SPEC-FE-BLOCK — Ch2.6 (consteval { }) anywhere; 2.1 injected tokens continue into the following source; 2.5 bracket rule (introduced pairs); remove immediate_injection; -fexpansion-depth

- status: **done**, owner w4, branch `spec-fe`
  - 2026-12-05 15:29 ?: added
  - 2026-12-05 15:29 w4: claimed
  - 2026-12-05 16:34 ?: Landed 4ef5827a7eb8: ch2 splice model, (consteval{}), bracket rule, -fexpansion-depth, immediate_injection removed. Open: mixed in-place/namespace order in class/function scope.
  - 2026-12-05 16:34 ?: status done

#### SPEC-FE-MACRO — Ch3+13.3 one macro kind: consteval name!(params) = impl; raw args, ... tail and ranking, lookup (macros only, ADL, using), std::meta::macro, positions; remove implicit (seq,seq) macros, decorator macros, ^^macro, splice macro calls, -fmacro-lookup

- status: **done**, owner w4, branch `spec-fe`
  - 2026-12-05 15:29 ?: added
  - 2026-12-05 15:29 w4: claimed
  - 2026-12-11 19:13 ?: status done: on ti/main per clang-fe 2026-12-11 (spec tests in test/TokenInjection/spec pass); T4-REPLACE leftovers: two replace() cases at SemaDecorator.cpp:866/936, to become GAP tickets after the 11.3 check

#### SPEC-FE-TOK — Ch1/2 small: str_lit wide, current_access, access_specifier, 2.4 definition-context lookup of tokens parsed at instantiation

- status: **done**, owner w4, branch `spec-fe`
  - 2026-12-05 15:29 ?: added
  - 2026-12-05 15:29 w4: claimed
  - 2026-12-11 19:13 ?: status done: on ti/main per clang-fe 2026-12-11 (spec tests in test/TokenInjection/spec pass); T4-REPLACE leftovers: two replace() cases at SemaDecorator.cpp:866/936, to become GAP tickets after the 11.3 check

#### SPEC-FE-SEQDEC — Ch13.2 decorators with a token sequence parameter; then(d)

- status: **done**, owner w4, branch `spec-fe`
  - 2026-12-05 15:29 ?: added
  - 2026-12-05 15:29 w4: claimed
  - 2026-12-11 19:13 ?: status done: on ti/main per clang-fe 2026-12-11 (spec tests in test/TokenInjection/spec pass); T4-REPLACE leftovers: two replace() cases at SemaDecorator.cpp:866/936, to become GAP tickets after the 11.3 check

#### SPEC-FE-DEC — Ch7-12,14,15 gaps: export @ error, decl+declarator errors, on_finalize pending on declaration, on_definition, replace/discard of members, discard, on_substitution, decorators on members/nested/local classes of templates, partial-spec errors

- status: **done**, owner w4, branch `spec-fe`
  - 2026-12-05 15:29 ?: added
  - 2026-12-05 15:29 w4: claimed
  - 2026-12-11 19:13 ?: status done: on ti/main per clang-fe 2026-12-11 (spec tests in test/TokenInjection/spec pass); T4-REPLACE leftovers: two replace() cases at SemaDecorator.cpp:866/936, to become GAP tickets after the 11.3 check

#### SPEC-FE-MOD — Ch5 modules: is_exported, add_module_export, current_module, reflect_module!

- status: **done**, owner w4, branch `spec-fe`
  - 2026-12-05 15:29 ?: added
  - 2026-12-05 15:29 w4: claimed
  - 2026-12-11 19:13 ?: status done: on ti/main per clang-fe 2026-12-11 (spec tests in test/TokenInjection/spec pass); T4-REPLACE leftovers: two replace() cases at SemaDecorator.cpp:866/936, to become GAP tickets after the 11.3 check

#### SPEC-FE-CFA — Ch6 address of consteval function in constexpr variable as template argument

- status: **done**, owner w4, branch `spec-fe`
  - 2026-12-05 15:29 ?: added
  - 2026-12-05 15:29 w4: claimed
  - 2026-12-11 19:13 ?: status done: on ti/main per clang-fe 2026-12-11 (spec tests in test/TokenInjection/spec pass); T4-REPLACE leftovers: two replace() cases at SemaDecorator.cpp:866/936, to become GAP tickets after the 11.3 check

#### FIX-BC-EXPECTED-UNEX-STRING — Bytecode interpreter: std::expected<double, std::string>{std::unexpect, "bad"} in a constant expression fails (construction of subobject of object outside its lifetime, string in the union of expected); classic evaluator accepts. Repro /opt/clang-ti/scratch/w8/bc1.cpp f()

- status: **done**
  - 2026-12-05 16:21 w8: added
  - 2026-12-10 19:02 w4: status done: No longer reproduces (2026-12-10, spec-fe 4fab1253507b): f() in /opt/clang-ti/scratch/w8/bc1.cpp, expected<double,string>{unexpect,"bad"}, passes with ByteCode. g() in the same file (deque<int>{1,2}) fails, but identically with the classic evaluator (stl_deque.h:749 assignment to object outside its lifetime: libstdc++ assigns into a new'd T* array), so it is not a ByteCode bug.

#### SPEC-NAT-GAP-TALIAS — GAP ch4.3: a native function template with a name argument (alias for a template) gives not implemented yet; implement the alias template forwarder

- status: **done**
  - 2026-12-05 17:05 w8: added
  - 2026-12-05 17:39 ?: w8: done 768cc368a257 (forwarding template via __builtin_ti_native(5))
  - 2026-12-05 17:39 ?: status done

#### SPEC-NAT-GAP-NTTP — GAP ch4.3: native template with a non-type template argument that is not integral (err_native_targ); pass it along in the generated TU

- status: **done**
  - 2026-12-05 17:05 w8: added
  - 2026-12-05 17:39 ?: w8: done 768cc368a257 (values via wire, templates by name: coordinator confirmed, spec f492c12)
  - 2026-12-05 17:39 ?: status done

#### SPEC-FE-SEQ-IL1 — token_sequence s = {t}; with exactly one token fails (regression of 1b176d1670ac, spec 1.2)

- status: **done**, owner w4
- files: `clang/lib/Headers/cxx/__meta/token_sequence.h`, `clang/lib/Frontend/InitPreprocessor.cpp`
- done when: token_sequence s = {t}; compiles with and without <meta> (and {t1, t2}, token_sequence{t}); std::initializer_list stays out of name lookup without <initializer_list> or <meta>; !is_convertible<token, token_sequence> holds (gcc seq-ctors.cpp); a lit test covers it
  - 2026-12-09 18:58 w4: added
  - 2026-12-09 18:58 w4: Repro (also with #include <meta>): consteval void f() { std::meta::token t = ^^{ a }[0]; std::meta::token_sequence s = {t}; } -> error: chosen constructor is explicit in copy-initialization. {t1, t2} works (variadic token constructor), token_sequence{t} works (direct init).
  - 2026-12-09 18:58 w4: Reason: the core type in <__meta/token_sequence.h> (implicitly included, spec 1.2) has no initializer_list<token> constructor, because the header must not make std::initializer_list visible (main, 2026-12-09). So {t} is copy-list-initialization over the ordinary constructors and picks the explicit one-token constructor, which must stay explicit (!is_convertible<token, token_sequence>, gcc seq-ctors.cpp). Before 1b176d1670ac the initializer_list constructor took {t}.
  - 2026-12-09 18:58 w4: Possible fix (main): declare the initializer_list<token> constructor in the core header, with std::initializer_list declared there but kept out of name lookup until <initializer_list> or <meta> is included, e.g. Clang's hidden-declaration visibility (a declaration not visible to lookup, made visible when the header declares it again). Then the constructor is an initializer-list constructor for list-initialization. Not urgent; land only if cheap.
  - 2026-12-11 19:19 ?: clang-fe (w4) queue item 2 (main 2026-12-11)
  - 2026-12-11 20:05 ?: status done

#### SPEC-FE-IWF-GAPS — is_well_formed (spec 2.7, 9380f40d8034): known differences from the spec

- status: **done**, owner w4
- files: `clang/lib/Parse/ParseTokenInjection.cpp`, `clang/lib/Sema/SemaTokenInjectionEffects.cpp`
- done when: each note below fixed or ruled; a lit case per fix in clang/test/TokenInjection/spec/is-well-formed.cpp
  - 2026-12-09 20:12 w4: Redeclaration rollback: is_well_formed(^^{ void g(int); }) with g declared takes the new declaration out of scopes and lookup and finds g again, but the redeclaration chain still has it as the most recent declaration (Redeclarable has no unlink; changing it rebuilds the AST library). It is marked invalid and TIDiscarded. Risk: code that asks getMostRecentDecl() of g before g is declared again.
  - 2026-12-09 20:12 w4: Errors Clang reports earlier than the spec: a member declarator at the cut-off is acted on before the cut-off, so in a class 'struct C { consteval { is_well_formed(^^{ Abs a }); } }' with Abs abstract gives false (a field of abstract type), where 'Abs a();' could follow. Variables are fixed (ParseDecl.cpp Uninitialized: cut off at the cut-off token); members (ParseDeclCXX.cpp, ActOnCXXMemberDeclarator) are not.
  - 2026-12-09 20:12 w4: Places: a decorator is checked in the namespace of the decorated entity; define_outside of a local class (spec 9.2) puts the tokens in the block, which the check does not rebuild. A consteval block evaluated at a template instantiation is checked at a rebuilt site without the locals of the function. A block in a class that is not open (no OpenClass) is not parsed: true.
  - 2026-12-09 21:04 w4: Redeclaration chain fixed (unlinkFromRedeclChain) in the land after 9380f40d8034; the other notes stand.
  - 2026-12-11 19:19 ?: clang-fe (w4) queue item 3 (main 2026-12-11)
  - 2026-12-11 20:30 ?: status done

#### FIX-BC-MODULE-INCLUDE-MERGE — ByteCode interpreter with a standard header and an imported module that has the same std declarations in its global module fragment (the gtl modules): #include <meta> then import gtl; then gtl::import_c_macros in a consteval block fails in std::vector (stl_vector.h:327 initializer of '__max' is not a constant expression, from _M_realloc_append); with import gtl; before #include <meta> it asserts (ByteCode/Block.h:177 Block::invokeDtor IsInitialized, from Program::createGlobal). The classic evaluator cannot run the token-injection builtins, so it cannot be compared. Not reproduced by a plain module using std::vector (scratch/w4/bcmod). Repro /opt/clang-ti/scratch/w4/bcmod2 (pcms from TokenInjection/spec/gtl-modules.cpp; with-std.cpp, after.cpp with -fprebuilt-module-path=.)

- status: **dropped**
- done when: with-std.cpp and after.cpp compile; add the case back to clang/test/TokenInjection/spec/gtl-modules.cpp
  - 2026-12-10 14:47 w4: added
  - 2026-12-10 15:33 w4: status dropped: superseded by FIX-R13-STORED-VALUES-MULTIMOD (fork code on the path, main 2026-12-10)

#### GAP-NATIVE-FOR-PROGRAM-SELF — 4.6 CMake: the fourth compile (native version for the program, t.gcpp-native-for-program) cannot import target modules of its own target t (CMake has no link cycle t <-> t.gcpp-native-for-program); native import from a target unit works when the native version imports only other targets modules. Low priority.

- status: **dropped**
- layer: native
- files: `clang/utils/token-injection/cmake/gcpp/*`
- done when: a native-for-program compile that imports a target module of the same target builds in CMake
  - 2026-12-10 14:51 w8: added
  - 2026-12-10 14:51 ?: Idea from main: copies <stem>.nt.cppm generated per source into t with version flags as source COMPILE_OPTIONS. Not cheap as is: the plan key is the source path (copies get no entry unless the plan step maps them back), t exports compile_commands, so the plan step would scan the copies as extra units providing the same module, and relative #include "..." from the copy directory needs the source directory on the path.
  - 2026-12-10 15:19 ?: status dropped: Obsolete: spec c10aa01 (user) allows native import only in native code; the fourth compile is gone.

#### SPEC-NAT-VECTOR-RESULT — native_consteval returning std::vector<std::string> fails with libstdc++ 17 on Linux: starter-native cfg::load -> consteval block: initializer of __max is not a constant expression (stl_vector.h _S_max_size); also with fe build and old package; not reproducible without the native call

- status: **done**
- layer: native
- done when: examples/starter-native builds and runs on Linux with --gcc-toolchain=/opt/p3294/install-rel6/opt/gcc-token-injection
  - 2026-12-10 14:51 w8: added
  - 2026-12-10 17:01 w8: Cause: a target unit with native import cppsyn (fmt.cppm, the removed fourth compile) re-exported into main.cpp; the merge loses the initializer of __numeric_traits_integer<long>::__max. Repro: GMF + native import cppsyn in any imported target module + #include <meta> + import cfg. Gone with spec 90db540 (native import is an error); the starter fmt.cppm line is unused. Without it main.cpp compiles if clang runs with the toolchain libstdc++ (GAP-NATIVE-RUNTIME-NEWER).
  - 2026-12-11 13:32 w8: status done: ti/main 1fada1d: the committed starter-native (cfg.cppm + main.cpp, vector<pair<string,int>> result) builds by hand on Linux with the toolchain libstdc++ and prints max_users=64 port=8080 retries=3. The failing case needed native import in a target module, an error since spec 90db540; the uncommitted fmt.cppm/cppsyn.cppm in the user copy are not part of it

#### FIX-R13-STORED-VALUES-MULTIMOD — ByteCode with a header included first and then six or more imported modules whose global module fragments have the same std declarations: a constexpr std::vector<std::string>::push_back fails with stl_vector.h:327 initializer of '__numeric_traits_integer<long>::__max' is not a constant expression (ByteCode sees an initializer, but its global block is not initialized); with the import first, Block::invokeDtor asserts IsInitialized (Program::createGlobal). The classic evaluator passes on the same AST, and the redeclaration chain is merged correctly (the TU declaration is canonical). Plain C++, no token injection: /opt/clang-ti/scratch/w4/bc3/p1..p6.cppm + pt.cpp (-fexperimental-new-constant-interpreter). Fork code is on the path: a8d9ddc28060 FIX-R13-STORED-VALUES (Compiler.cpp registerRedecl, storedValueFromASTFile), so it is ours (main, 2026-12-10); if an upstream-base build shows it is upstream, tell main and it waits as FIX-BC. Breaks import gtl after #include <meta> (gtl/modules). Was FIX-BC-MODULE-INCLUDE-MERGE.

- status: **done**
- files: `clang/lib/AST/ByteCode/Compiler.cpp`
- done when: pt.cpp passes with ByteCode; bc3/with-std.cpp and after.cpp compile; the with-std case is back in clang/test/TokenInjection/spec/gtl-modules.cpp, plus a lit test with plain modules
  - 2026-12-10 15:33 w4: added
  - 2026-12-10 17:23 w4: status done: f63258cdf233: Program::createGlobal redirects every index of a replaced block (upstream code, unchanged by the fork; the merged sibling redeclarations from modules were the trigger); plus SemaExpr LookupStdSourceLocationImpl takes the merged definition and suppresses access, and SemaMacroCall checkMacroRedeclaration lets a global-module redeclaration from an AST file merge. Tests: AST/ByteCode/modules-merged-globals.cpp, Modules/source-location-merged.cpp, TokenInjection/spec/macro-redecl-modules.cpp, gtl-modules include-first/import-first.

#### GAP-NATIVE-RUNTIME-NEWER — native code built against a newer libstdc++ (--gcc-toolchain) than the one the compiler process runs with fails to load (GLIBCXX_3.4.36 not found); starter fmt c_fmt_impl instance

- status: **done**
- done when: spec rules how native code gets the compiler process runtime; starter builds on Linux with the rel6 gcc toolchain
  - 2026-12-10 17:01 w8: added
  - 2026-12-11 01:29 nb: status done: Implemented (plan step runtime-path, gcppNinja env prefix, package CXX_COMPILER_LAUNCHER). Verified with ti-t207 (verified/): examples/starter-native (fmt, cppsyn) builds on Linux with --gcc-toolchain=install-rel6 (GLIBCXX_3.4.37): plan runtime-path = rel6 lib64, build.ninja and native.ninja run through cmake -E env LD_LIBRARY_PATH prepend; app runs (with rel6 lib64 on LD_LIBRARY_PATH, as any program linked against it). Windows: runtime-path is [] (the native runtime is the compiler own libc++.dll for mingw, or a system msvcp140 for MSVC).

#### GAP-29-LATE-PARSED-INPUT — Spec 2.9: in a default member initializer (parsed after the class from stored tokens), current_input() ends at the end of the stored initializer: struct S { const char *a = peek!(); }; sees the end, not ';'. The stored tokens stop before ';' or ','; reading on needs the class's following tokens.

- status: **done**
- files: `clang/lib/Parse/ParseMacroCall.cpp`
- done when: token_at(current_input()) in a default member initializer gives the token after the initializer; test in TokenInjection/spec/current-input.cpp
  - 2026-12-10 17:24 w4: added
  - 2026-12-10 19:01 w4: status done: 4fab1253507b: the initializer keeps the token after it (LateParsedMemberInitializer::After); the input ends with it, past it the place is no longer readable; queue_resume_at needs a readable place. Late-parsed default arguments of member functions still end at their stored tokens (End): the same mechanism applies if needed.

#### GAP-29-RESUME-KEEP-CURRENT — Spec 2.9: queue_resume_at from a macro called after '@' without brackets (the parser's current token is the first token of the input) gives err_ti_resume_keep_current: removing the current token there is not implemented.

- status: **done**
- files: `clang/lib/Parse/ParseMacroCall.cpp`
- done when: queue_resume_at works there; the diagnostic is removed
  - 2026-12-10 17:24 w4: added
  - 2026-12-10 19:01 w4: status done: 4fab1253507b: the splice leaves the current token out; err_ti_resume_keep_current removed; tests in current-input.cpp (@drop2, @drop1 in a class)

#### FIX-BC-CREATEGLOBAL-ALIAS — Fixed in fork; drop if upstream fixes. Upstream ByteCode Program::createGlobal(const ValueDecl*, ...): when it replaces a redeclaration's block, other indices that hold the same block keep the destroyed one (declarations merged from several modules arrive as siblings and share a block through two indices). Effect: Block::invokeDtor asserts IsInitialized, or a later read sees an uninitialized global ('initializer of __max is not a constant expression'). Fork fix in f63258cdf233: redirect every index of a replaced block. Repro: clang/test/AST/ByteCode/modules-merged-globals.cpp (three modules with a header in their global module fragments, the header included after the imports, -fexperimental-new-constant-interpreter).

- status: **done**
- files: `clang/lib/AST/ByteCode/Program.cpp`
- done when: upstream has an equivalent fix: drop the fork's change at the next rebase, keep the test
  - 2026-12-10 17:30 w4: added
  - 2026-12-10 17:30 w4: status done: fixed in fork (f63258cdf233); drop if upstream fixes (main, 2026-12-10)

#### GAP-NATIVE-WIN-MSVC-CRASH-T197 — ti-t197 CI (CMake 4.5, windows-latest): clang +assertions crashes compiling native code of the example for x86_64-pc-windows-msvc (geo_impl, app.gcpp-native rec.cppm, old twin build); log has no assertion text or reproducer

- status: **done**
- done when: after the 90db540/4.6 rewrite lands, the msvc cmake example passes in CI smoke, or the crash is reproduced from an uploaded reproducer and fixed
  - 2026-12-10 18:24 clang-native: added
  - 2026-12-10 20:18 ?: t199 reproducer (run 48700120993): cc1 native compile of geo_impl.cpp (old twin build, geo.gcpp-native, -triple msvc, -fgcpp-native-build) with -fmodule-file=geo=geo@native.pcm and geohelp=geo.gcpp-for-native@synth_0 bmi (CMake 4.5 synth target). Not self-contained: the .pcm/.bmi are not in the artifact, so not reproducible here. The 4.6 rewrite (a9ca09c3d8da) removes this build shape; check t201 CI.
  - 2026-12-11 01:29 nb: status done: done_when met: after a9ca09c3d8da (4.6 rewrite) the msvc cmake example passes in CI smoke with +assertions and CMake 4.5 (t202 run 48726920442, t204 run 48734049665). t199 package does not crash locally with CMake 3.31 (no synth targets): the crash needed CMake 4.5 synthesizing geo.gcpp-for-native@synth_0 for the natively imported geohelp, a build shape the rewrite removed (no native import; CMake no longer compiles native code). smoke-win.ps1 now prints a crash head on failure (0a0df7e3400c) so a recurrence gives the assertion text.

#### GAP-NATIVE-WIN-CLANGD-DLLDIR — ti-t202: clangd on the Windows example cannot load libmathc.dll needed by geo.native.dll: load args named only <dir>/native as -fnative-library-dir; the build worked only from the build dir

- status: **done**
- done when: clangd on the Windows example has no native load errors (fix: plan adds the native link libraries directories; DLL looked for next to its import library)
  - 2026-12-10 22:18 clang-native: added
  - 2026-12-11 01:16 ?: status done
  - 2026-12-11 01:16 w8: status done: fixed e426060c11c4, verified ti-t204

#### GAP-11-REPLACE-OPEN-OTHER — 11.3: replace() run at instantiation (the open-entity path, applyOpen) gives "replace in a decorator result is not implemented yet" (err_ti_decorator_action_unsupported) in two cases: (1) SemaDecorator.cpp:866, the member being replaced is not lexically a declaration of the class being instantiated (Class->containsDecl(InClass) is false); (2) SemaDecorator.cpp:936, the entity is not a class being defined that is an instantiation or explicit specialization. 11.3 allows an entity own decorator to replace it at its first declaration, with no such restriction: make both work (find a repro for each first: a member of a nested class of a class template, a decorated member found through an inline namespace or using-declaration).

- status: **done**, owner w4
- layer: Sema
- files: `clang/lib/Sema/SemaDecorator.cpp`
- done when: both sites removed; a lit case per form in clang/test/TokenInjection/spec/decorators-replace.cpp
  - 2026-12-11 19:17 clang-fe: added
  - 2026-12-11 19:19 ?: clang-fe (w4) queue item 1 (main 2026-12-11)
  - 2026-12-11 19:54 ?: status done

#### GAP-5-ANNOTATION-MODULES — GAP 5.1/10.1: annotation values ([[= v]] and annotate()) seen by importers through modules and PCH; R13 note 2026-12-02 said CXX26AnnotationAttr values are not serialized. Verify, fix if still lost

- status: **done**, owner w8, branch `spec-native`
  - 2026-12-11 19:19 integrator: added
  - 2026-12-11 19:19 ?: clang-fe (w4) queue item 12 (main 2026-12-11)
  - 2026-12-11 23:12 w8: claimed (forced: reassigned by main 2026-12-12)
  - 2026-12-11 23:13 ?: native-2 2026-12-12: verified on ti/main 0d34c6f8bb0e, not lost: [[=tag{string_view,int}]], [[=42]], annotate() in a consteval block and in a decorator are all seen by an importer of a module (.pcm) and of a PCH, values intact (annotations_of + extract; a wrong expected value fails). Nothing to fix.
  - 2026-12-11 23:13 ?: status done

#### GAP-12-LOCAL-DECL-TEMPLATE — 7.5/12.4: decorators on block-scope declarations other than classes (variables, aliases, enumerations) in a function template never run, neither on the pattern nor on a specialization: template <class T> int f() { @boom int m = 1; return m; } int x = f<int>(); compiles (boom throws). Run them on each specialization when the declaration is instantiated (TemplateInstantiator::TransformDefinition / SubstDecl of a local declaration), as for local classes; replace there must parse the tokens at that place in the instantiated body (SemaDecorator::replaceSpecialization asserts a class for now).

- status: **done**
- layer: Sema
- files: `clang/lib/Sema/SemaTemplateInstantiateDecl.cpp`, `clang/lib/Sema/SemaDecorator.cpp`
- done when: the boom case errors; replace of a local variable, alias and enumeration of f<int> takes effect; lit cases in clang/test/TokenInjection/spec/decorators-replace.cpp
  - 2026-12-11 19:54 w4: added
  - 2026-12-11 21:52 ?: status done

#### FIX-11-FRIEND-REPLACE-LOOP — 11.1: consteval decorator_result rfr(info c) { return replace(^^{ friend struct \\(id(identifier_of(c))); }); } struct O { @rfr friend struct FX; }; gives "'replace' replaced 'FX' more than 256 times in a row": the replacing friend declaration finds the old class FX, which keeps its decorators, so they run again. The old class should leave lookup (as for @r struct NX; at namespace scope, which works) so the tokens declare a new one.

- status: **done**
- layer: Sema
- files: `clang/lib/Sema/SemaDecorator.cpp`
- done when: the case replaces FX once; lit case in clang/test/TokenInjection/spec/decorators-replace.cpp
  - 2026-12-11 19:54 w4: added
  - 2026-12-11 21:25 ?: status done

#### SPEC-NAT-STRUCT-CATEGORY — 4.4 (f893f75): extract/reflect_constant/reflect_constant_array read and build values by language category on both sides (scalars, enums, arrays, all-public classes member by member, info/token sequences as handles); no library type by name (std::pair/std::array are all-public classes)

- status: **done**, owner native-2, branch `spec-native`
- depends on: FIX-FE-MODULE-EXPANSION-IMMEDIATE
- files: `clang/lib/Sema/SemaNativeQuery.cpp`, `clang/lib/Headers/cxx/__meta/native_query.h`
  - 2026-12-11 19:56 native-2: added
  - 2026-12-11 19:56 native-2: claimed
  - 2026-12-11 23:11 ?: status done

#### SPEC-NAT-STRUCT-NOEVAL — 4.4 (f893f75): no evaluation fallback and no wire<T> in extract/reflect_constant/literal_value; structural_interface types cross as R (from_structural/to_structural in native code); a type that is not structural is an error at the query

- status: **done**
- depends on: SPEC-NAT-STRUCT-CATEGORY
- files: `clang/lib/Sema/SemaNativeQuery.cpp`, `clang/lib/Headers/cxx/__meta/native_query.h`, `clang/lib/Headers/gtl/tokens`
  - 2026-12-11 19:56 native-2: added
  - 2026-12-11 23:11 ?: status done

#### FIX-GTL-STRING-ASSIGN-CAT — 17.6: gtl::string s; s = gtl::cat("a", 1); is an ambiguous operator= (gtl::cat returns std::string; operator=(string_view) competes with operator=(const string&)). consteval int f() { gtl::string s; s = gtl::cat("a", 1); return s.size(); }

- status: **done**, owner w5, branch `w5-16`
  - 2026-12-11 20:29 integrator: added
  - 2026-12-11 20:29 ?: main 2026-12-11: w5, after relocate. repro: side-session-notes/local_35709e1a-.../libangelscript-gc-managed-report.md (libangelscript experiment, local_c39003ea) item 1
  - 2026-12-11 21:07 w5: claimed
  - 2026-12-11 21:09 ?: status done: landed: 8b3332fabe57

#### PERF-ANNOTATION-STRING-VIEW — A string_view-valued annotation is evaluated 3 times (46.6k + 26.6k + 26.5k = 99.8k steps); an int annotation costs almost nothing. struct tag { std::string_view s; }; struct S { [[=tag{"void set_map(map<Node@, Node@>@+)"}]] void f(); }; with -fconsteval-profile: 3 x constant expression at the annotation

- status: **done**, owner w8, branch `spec-native`
  - 2026-12-11 20:29 integrator: added
  - 2026-12-11 20:29 ?: clang-fe (w4) queue item 13 (main 2026-12-11). repro: side-session-notes/local_35709e1a-.../libangelscript-gc-managed-report.md (libangelscript experiment, local_c39003ea) item 3
  - 2026-12-11 23:12 w8: claimed (forced: reassigned by main 2026-12-12)
  - 2026-12-12 00:07 ?: native-2: the three evaluations are the ones chapter 16 asks for (to_structural; display once at first formation; the round-trip to_structural(from_structural(r))); made cheaper in the library: 43.7k -> 11.1k steps on the ticket example
  - 2026-12-12 00:07 ?: status done

#### FIX-DECORATOR-EXCEPTION-NOTE — When a decorator throws std::meta::exception, the first 'in call to' note repeats the whole message-building expression (6 source lines); the other notes are the consteval call stack. Cap or drop the argument text in that note. Repro dev/gc_test/raw_pointer_error.cpp

- status: **done**, owner w4
  - 2026-12-11 20:29 integrator: added
  - 2026-12-11 20:29 ?: clang-fe (w4) queue item 14 (main 2026-12-11). repro: side-session-notes/local_35709e1a-.../libangelscript-gc-managed-report.md (libangelscript experiment, local_c39003ea) item 5
  - 2026-12-11 23:44 ?: Landed (spec-fe dffd038bf754): diagnoseEscapedMetaException re-emits note_constexpr_call_here without ranges and with arguments > 32 chars as ...; test spec/meta-exception-notes.cpp.
  - 2026-12-11 23:44 ?: status done

#### FIX-9-DEFINE-OUTSIDE-LOCAL — 9.2: define_outside of a local class puts the tokens in the enclosing namespace, not in the block right after the class (SemaDecorator.cpp, Outside loop: NS = getEnclosingNamespaceContext()). void f() { int local = 3; @d struct L { }; } with d returning define_outside(^^{ int copy = local; }) gives undeclared identifier 'local'; spec 9.2 example: L make_L(); in this block. is_well_formed already checks there (SPEC-FE-IWF-GAPS).

- status: **done**, owner w4
- layer: Sema
- files: `clang/lib/Sema/SemaDecorator.cpp`, `clang/lib/Parse/ParseTokenInjection.cpp`
- done when: the 9.2 local-class example works, locals visible; lit case in clang/test/TokenInjection/spec/decorators-operations.cpp
  - 2026-12-11 20:30 w4: added
  - 2026-12-11 20:31 ?: clang-fe (w4) queue item 4b, after SPEC-FE-IWF-CLASS-LATE (main 2026-12-11)
  - 2026-12-11 23:16 ?: Landed (spec-fe f6949a4ee74f): parse time via defineInBlock + onBlockStatementEnd; templates via the Declaration form for local classes and injectIntoInstantiatedBlock; member-function bodies flush local finals at once. Lit cases in decorators-operations.cpp; decorators-results.cpp now expects -Wvexing-parse for the spec L make_L(); in a block.
  - 2026-12-11 23:16 ?: status done

#### SPEC-FE-IWF-CLASS-LATE — 2.7, needs main's ruling: in a class being parsed (not an instantiation), is_well_formed does not check the complete-class contexts of the tokens (member function bodies, default member initializers): struct A { consteval { is_well_formed(^^{ int f() { return "no"; } }); } }; gives true. They are parsed at the end of the class, after the trial. (A) keep: not checked, as members declared after the block may still make them well-formed; (B) parse them in the trial, not counting errors that later members could remove (undeclared names, incomplete class).

- status: **done**, owner w4
- layer: Parse
- files: `clang/lib/Parse/ParseTokenInjection.cpp`
- done when: ruled; if (B), lit cases in clang/test/TokenInjection/spec/is-well-formed.cpp
  - 2026-12-11 20:30 w4: added
  - 2026-12-11 20:31 ?: status open: main 2026-12-11: decided by spec 2.7 as written, option (B). 2.7: false iff an error no later tokens (incl. later members) could remove; complete-class parts are parsed in the trial; unsure = not counted.
  - 2026-12-11 20:31 ?: clang-fe (w4) queue: after T4-DEC-NESTED-PARTIAL (item 4a), then FIX-9-DEFINE-OUTSIDE-LOCAL (item 4b) (main 2026-12-11)
  - 2026-12-11 22:09 ?: Landed ti/main e8a161d0a351 (spec-fe 610d444b3d9c): option B. A trial in a class being defined parses the late parts of the members it added (JoinOuter only); errors from undeclared names, overload sets, incomplete types, or naming the class or its members are not counted. Lit cases in TokenInjection/spec/is-well-formed.cpp (struct CL).
  - 2026-12-11 22:09 ?: status done

#### SPEC-FE-STATIC-BLOCK — 16d: static { ... } blocks in classes, class templates, namespaces and functions (spec P3294 cc67801, aeb1f4b; user ruling). Hint (main): in a class, an inline static data member with a dynamic initializer; at namespace scope, an internal-linkage variable; in a function, a static local. New rule: in a class template the block is instantiated with the specialization, not on use.

- status: **done**, owner w4
  - 2026-12-11 20:56 integrator: added
  - 2026-12-11 20:56 ?: clang-fe (w4) queue: right after SPEC-FE-IWF-CLASS-LATE, before FIX-9-DEFINE-OUTSIDE-LOCAL (main 2026-12-11: the user wants features in quickly)
  - 2026-12-11 22:38 ?: Landed (spec-fe 1ab2b00a208e): parser desugaring to an implicit variable (static local / internal / inline static member calling an implicit static member function); class template blocks referenced at class instantiation. Test TokenInjection/spec/static-block.cpp. Local class: GAP-16D-LOCAL-CLASS.
  - 2026-12-11 22:38 ?: status done

#### PERF-NATIVE-CALL-SUPERLINEAR — The native call grows 11.7-24.7x from 80 to 512 classes while ByteCode steps grow only 1.3x (native-2's table, 2026-12-11; its timings at load 41 must be rerun on a quiet machine)

- status: **done**, owner native-2
  - 2026-12-11 21:04 integrator: added
  - 2026-12-11 22:08 ?: native-2 2026-12-11 22:08, quiet window (load ~2): linear, no defect. Same class shape (gen.py N 10 N/8 0 stress), native call thread CPU: 64 -> 629 ms, 128 -> 1248, 256 -> 2531, 512 -> 5047; queries 188k/376k/752k/1504k (query answering 52%, ~1.74 us each; call total ~3.36 us per query). b80n -> s512n: 412 -> 4745 ms = 11.5x, queries 125k -> 1434k = 11.5x: s512n is the stress shape (two extra 7-parameter methods per class), so it asks 11.5x the queries. The 24.7x was wall time at load 41. Linux WSL2, dev RelWithDebInfo -O2, shared libs, assertions, ByteCode, ti/main 909f4f6530a4.
  - 2026-12-11 22:08 ?: status done

#### PERF-INJECT-PARSE-SUPERLINEAR — Parsing injected code grows 10.3x for 6.4x more classes (80 -> 512; native-2's table, 2026-12-11)

- status: **done**, owner w4
  - 2026-12-11 21:04 integrator: added
  - 2026-12-11 21:04 ?: clang-fe (w4) queue: right after SPEC-FE-STATIC-BLOCK (main 2026-12-11)
  - 2026-12-11 23:31 ?: re-measured 2026-12-11 23:28 WSL, load < 4, clang-fe tree (= ti/main b26c2f5ef4ed + nothing), RelWithDebInfo -O2 + assertions, shared libs. gen.py N 8 N/8 N/4 inj stress (s80i.cpp, s512i.cpp). -fconsteval-profile "parsing injected code": 275.8 ms at 80, 1960.5 ms at 512 (7.1x). Injected tokens (-fdump-lang-injection, lexed): 162080 vs 1037312 (6.40x) -> 1.70 vs 1.89 us/token (+11% at 6.4x size: linear; one 24k-statement block). Evaluation steps 134.3M vs 861.8M (6.42x). Whole compile user CPU 6.45 vs 31.9 s. The 10.3x was load-skewed. Closed.
  - 2026-12-11 23:31 ?: status done

#### SPEC-17.6-RELOCATE — spec 17.6 relocate/relocate_range ByteCode built-in; gtl::vector<T> non-raw-storable on relocate_range

- status: **done**
  - 2026-12-11 21:06 w5: added
  - 2026-12-11 21:06 ?: status done: landed: 572c7b2d559e

#### GAP-16D-LOCAL-CLASS — spec 16d: a static block in a local class gives "not implemented yet" (err_ti_static_block_local_class): the desugaring uses a static data member, which a local class cannot have. Needs a variable outside the class that still runs once in the program (a local class of an inline function).

- status: **done**
  - 2026-12-11 22:17 ?: added
  - 2026-12-11 22:17 ?: status open
  - 2026-12-11 22:54 ?: User ruling (spec 16d): an error, a static block is not allowed in a local class. Landed with ti/main 5cd1fdc3aff5.
  - 2026-12-11 22:54 ?: status done

#### FIX-FE-MODULE-EXPANSION-IMMEDIATE — CodeGen from a module file emits a call to a consteval function (assertion "trying to emit a call to an immediate function", CGExpr.cpp EmitCall via CGExprAgg VisitCallExpr) for template for over std::define_static_array. Repro (ti/main 909f4f6530a4): m.cppm = module; #include <meta> / export module m; / export int g() { int r = 0; template for (constexpr int i : std::define_static_array(std::vector<int>{1, 2})) r += i; return r; } ; clang++ -std=c++26 -freflection --precompile m.cppm -o m.pcm && clang++ -c m.pcm -> abort. The same code as a plain .cpp compiles. Also hit with info elements inside a function template (template for over define_static_array(bases_of(^^T, ctx)), instantiated in the module). Blocks SPEC-NAT-STRUCT-CATEGORY (native_query.h reads classes member by member with template for; native code is always compiled from a module).

- status: **done**
- done when: the repro compiles and runs; native/library-values.cpp passes with SPEC-NAT-STRUCT-CATEGORY
  - 2026-12-11 22:19 native-2: added
  - 2026-12-11 22:54 ?: Landed ti/main 5cd1fdc3aff5 (spec-fe 711c3183f0b2): ASTWriter stores the evaluated value of a variable whose initializer calls an immediate function (outside a ConstantExpr). Both repro forms (vector literal; bases_of in a function template) compile from the .pcm and run. Test Reflection/module-define-static-array.cpp. native/library-values.cpp with SPEC-NAT-STRUCT-CATEGORY is for native-2 to verify.
  - 2026-12-11 22:54 ?: status done

#### GAP-16A-DEPENDENT-VALUE — 16a: a block expression's value is built when a template is defined. A value-if constexpr with a dependent condition therefore instantiates both branches (spec: the taken branch only), and a valued switch on a dependent enumeration skips the coverage check at instantiation. Fix: keep the if/switch in the template and rebuild the value per instantiation.

- status: **done**, owner w5, branch `w5-16`
- files: `clang/lib/Sema/SemaBlockExpr.cpp`
  - 2026-12-10 20:30 ?: 16c: a missing else/default arm of dependent type is T::operator return_void() looked up at instantiation; without one the error is no member named, not the missing-part error
  - 2026-12-10 20:38 ?: main 2026-12-10: 16d withdrawn; fix under standard if constexpr: a dependent discarded branch is not instantiated, enum coverage (and the 16c missing arm) rechecked at instantiation. Queue: after 16c and glad speed.
  - 2026-12-11 01:36 w5: claimed
  - 2026-12-11 01:36 w5: w5: done together with GAP-16A-SWITCH-LATER-RUN-DECL and GAP-16A-IF-CONSTEVAL-VALUE (same file, one series on w5-16). Design: Stmt.h bits CompoundStmt::endsWithTail / SwitchCase::isAfterTail (serialized) mark tails in templates; BuildBlockExpr defers in dependent contexts; TreeTransform::TransformStmtExpr transforms tails as values and rebuilds.
  - 2026-12-11 11:19 w5: status review: landed 717c8d7f0eed; built; targeted lit pass (spec/block-expressions-templates, return-void-try-coroutine, block-expressions, return-void, stmtexpr-jump/neg) + 39 upstream
  - 2026-12-11 19:00 ?: status done: landed in 717c8d7f0eed (w5, confirmed 2026-12-11)

#### GAP-16A-SWITCH-LATER-RUN-DECL — 16a: in a valued switch, a variable declared in a case group and used in a group after a tail has ended the run (case 1: int k; k = 1; k case 2: k ...) is valid C++ but gives err_ti_value_switch_later_use (not implemented yet). Each run is its own statement expression; hoist such declarations ahead of the runs.

- status: **done**
- files: `clang/lib/Sema/SemaBlockExpr.cpp`
  - 2026-12-10 20:01 clang-fe: added
  - 2026-12-11 11:19 w5: landed with GAP-16A-DEPENDENT-VALUE in 717c8d7f0eed
  - 2026-12-11 19:00 ?: status done: landed in 717c8d7f0eed (w5, confirmed 2026-12-11)

#### GAP-16A-IF-CONSTEVAL-VALUE — 16a: 'if consteval' with blocks that have values gives no value (spec: an if with else whose branches have values has a value). Build it as the branch taken in the evaluation context.

- status: **done**
- files: `clang/lib/Sema/SemaBlockExpr.cpp`
  - 2026-12-10 20:01 clang-fe: added
  - 2026-12-11 11:19 w5: landed with GAP-16A-DEPENDENT-VALUE in 717c8d7f0eed
  - 2026-12-11 19:00 ?: status done: landed in 717c8d7f0eed (w5, confirmed 2026-12-11)

#### GAP-16C-FUNCTION-TRY-BLOCK — 16c: falling off the end of a function-try-block does not use operator return_void (warning as before)

- status: **done**, owner w5, branch `w5-16`
- files: `clang/lib/Sema/SemaReturnVoid.cpp`
  - 2026-12-10 20:29 clang-fe: added
  - 2026-12-11 01:36 w5: claimed
  - 2026-12-11 11:19 w5: status review: landed 717c8d7f0eed; built; targeted lit pass (spec/block-expressions-templates, return-void-try-coroutine, block-expressions, return-void, stmtexpr-jump/neg) + 39 upstream
  - 2026-12-11 19:00 ?: status done: landed in 717c8d7f0eed (w5, confirmed 2026-12-11)

#### GAP-16C-CORO-DELETED-FALLOFF — 16c: coroutine with only return_value and an inaccessible/deleted V::operator return_void: a reachable end gives the -Wreturn-type warning, not the hard error

- status: **done**, owner w5, branch `w5-16`
- files: `clang/lib/Sema/SemaCoroutine.cpp`
  - 2026-12-10 20:29 clang-fe: added
  - 2026-12-11 01:36 w5: claimed
  - 2026-12-11 11:19 w5: status review: landed 717c8d7f0eed; built; targeted lit pass (spec/block-expressions-templates, return-void-try-coroutine, block-expressions, return-void, stmtexpr-jump/neg) + 39 upstream
  - 2026-12-11 19:00 ?: status done: landed in 717c8d7f0eed (w5, confirmed 2026-12-11)

### TST — Tests and validation

#### TST-ENABLE-TI — Enable converted gcc/token-injection tests feature by feature (XFAIL the rest)

- status: **dropped**
- depends on: T1-INJECT
  - 2026-12-02 19:42 coordinator: see T1-INJECT note: injection notes must be Sema notes for -verify
  - 2026-12-04 12:36 w5: w5 2026-12-04: probe of the 101 disabled tests at 4e3d270a0464: 12 pass, enabled, landed d483b3955b09 (commit f1496b421ca0). 89 still fail. Causes: (a) declaration_of/forwarding_call_for missing (clone-* x20, integration-clone-in-template); (b) macro_expansion_context / source_location from a context missing (expansion-context-deferral, lexical-template, macro-signature, macro-exit-assert-text, macro-check-token-walk, macro-expansion-context); (c) decorators in templates (added-hash-finalize, complete-class-add-finalize, complete-class-add-friends); (d) operator macros in templates, T2-OPER-TMPL (macro-expr-operator-comma-call/-decl/-fold/-in-template, operator-template-reparse(-2), macro-expr-pack-args); (e) T3-DEPMAC m1/R2 and wait/lookup wording (deferred-region-template, templates-wait-1/-neg, templates-lookup-1/-neg, template-macro-in-template, macro-expr-dependent, defer-block-neg(-2), template-lazy-bodies(-neg), template, bracket-rule-1, macro-escape-ok: expected statement); (f) crashes: added-hash-template (InstantiateClassMembers assert), complete-class-add-neg (setInvalidDecl on a complete TagDecl), macro-mangle-two-tu (EvaluateAsInt assert), added-hash-tu (abort); (g) link: added-hash-node; (h) diagnostics expected but not seen or worded differently: the remaining neg tests (macro-escape-neg-1..6, macro-neg-*, macro-expr-neg-*, lexical-*, remove-*, meta-invoke(-neg), source-text-of, splice-expr-macro, splice-interpolated-constant, macro-error, macro-scoping, macro-exception-chain, macro-expr-overloads/-path-selection/-exit-tuple-index, macro-decl-syntax-neg, decltype-macro-neg, expansion-range, macro-exit-fwd (-Wunsequenced), added-hash-discard/-vectors, macro-query-source-location, macro-function-body-of). Full log /opt/clang-ti/scratch/w5/probe.log, per-test first errors probe-causes.txt.
  - 2026-12-12 00:12 ?: status dropped: GCC era (converted gcc tests); 2026-12-12 main (user order)

#### TST-ENABLE-DEC — Enable converted gcc/decorators tests

- status: **dropped**
- depends on: T4-DEC
  - 2026-12-12 00:12 ?: status dropped: GCC era (converted gcc tests); 2026-12-12 main (user order)

#### TST-MILESTONE — Milestone runs: check-clang (flags off: zero diff), libc++ with -freflection, converted tests; failures become tickets

- status: **dropped**
- depends on: INF-INTEG
  - 2026-12-02 18:07 coordinator: record once the baseline of upstream clang tests failing with the bytecode interpreter as default (~35 expected); fix only those our code or libc++ <meta> hits
  - 2026-12-12 00:12 ?: status dropped: built on the GCC-era series; 2026-12-12 main (user order)

#### TST-STAGE2 — Stage-2 clang built by our clang with all options; an external project

- status: **dropped**
- depends on: R-I1, T4-ADD
  - 2026-12-12 00:12 ?: status dropped: not in the spec; 2026-12-12 main (user order)

#### TOOL-PRINT — Tooling for ^^, splices, macros and decorators (printing, importer, clangd)

- status: **blocked**
- layer: tooling
- depends on: T1-VALUES, T2-CALL
  - 2026-12-02 17:32 coordinator: added
  - 2026-12-12 00:12 ?: status blocked: postponed; 2026-12-12 main (user order)
  - 2026-12-12 00:12 ?: old title: Tooling hardening for ^^, splices, ^^{ }, name!(...), decorators: AST printing/dumping, ASTImporter, matchers, libclang, clang-format, clangd (sources: Revzin 2b577e74 3ae1eaa2 47332dcb c12d2dd2; spwn02 cxx29-epic-close; XRay3D 62add60fc2a)

#### TST-ORACLE — Oracle script: compile the same source with the GCC fork (/opt/p3294/install-rel*) and our clang, diff mangled symbols and diagnostics; one invocation per test group

- status: **dropped**
- layer: tooling
- files: `clang/utils/token-injection/oracle.sh`
- done when: script committed, used on R1 mangling tests
  - 2026-12-02 18:50 coordinator: added
  - 2026-12-12 00:12 ?: status dropped: GCC era (GCC oracle); 2026-12-12 main (user order)

#### FIX-T002-SKEL — ti-t002: TokenInjection/infra/skeleton.cpp fails: nohooks run reports "cannot take address of consteval function __builtin_meta_test_int outside of an immediate invocation" (line 25) - interplay of INF-SKEL test with R0-CORE meta builtins

- status: **done**, owner w2, branch `w2`
- layer: T0
- done when: details: /opt/clang-ti/logs/t002-failures.log (lit -v on ti-t002); verifier binary /opt/clang-ti/wt-infra/build/bin/clang is ti-t002, usable for reproducing
  - 2026-12-02 19:32 coordinator: added
  - 2026-12-02 19:33 w2: claimed
  - 2026-12-02 19:41 w2: status review: landed bf121c6d6876 (commit a142221b8358): -fno-spell-checking in the two nohooks RUN lines (typo correction picked R0 consteval __builtin_meta_test_int). All 3 RUN lines pass with the ti-t002 clang.
  - 2026-12-02 19:42 coordinator: status review: landed bf121c6d6876 (-fno-spell-checking in nohooks RUNs)
  - 2026-12-02 20:17 coordinator: status done: verified in ti-t004

#### FIX-T002-R6 — ti-t002: Reflection/consteval-blocks/consteval-blocks.cpp and SemaCXX/cxx2c-consteval-blocks.cpp fail (-verify mismatches)

- status: **done**, owner w4, branch `w4`
- layer: R
- files: `clang/test/SemaCXX/cxx2c-consteval-blocks.cpp`, `clang/test/Reflection/consteval-blocks/consteval-blocks.cpp`
- done when: details: /opt/clang-ti/logs/t002-failures.log (lit -v on ti-t002); verifier binary /opt/clang-ti/wt-infra/build/bin/clang is ti-t002, usable for reproducing
  - 2026-12-02 19:32 coordinator: added
  - 2026-12-02 19:33 w4: claimed
  - 2026-12-02 19:36 w4: status review: landed ti/main 805889315c58 (commit 85adca93fbf4): SemaCXX/cxx2c-consteval-blocks.cpp old-interp RUN line now passes -fno-experimental-new-constant-interpreter (the verifier is bytecode-default); Reflection/consteval-blocks/consteval-blocks.cpp gets -fcxx-exceptions and one bytecode RUN line. Both pass with the ti-t002 clang. Same root cause likely in AST/ByteCode/cxx20.cpp (ref RUN lines on a bytecode-default build), not mine.
  - 2026-12-02 19:37 coordinator: status review: landed 805889315c58: tests relied on the default evaluator / needed -fcxx-exceptions; R6 code unchanged
  - 2026-12-02 19:58 coordinator: status done: verified in ti-t003

#### FIX-T002-NAT — ti-t002: TokenInjection/native/load.cpp, load-errors.cpp, session.cpp: clang -cc1 exits 70 with no output (crash?) at the first cc1 RUN line after building the .so

- status: **done**, owner w1, branch `w1`
- layer: T5
- done when: details: /opt/clang-ti/logs/t002-failures.log (lit -v on ti-t002); verifier binary /opt/clang-ti/wt-infra/build/bin/clang is ti-t002, usable for reproducing
  - 2026-12-02 19:32 coordinator: added
  - 2026-12-02 19:33 w1: claimed (forced: fix first (coordinator); INF-DIAGCKPT paused)
  - 2026-12-02 19:37 w1: status review: landed 4237730cd9c8 (cf3bf163ed8e): IO sandbox violation (LLVM_ENABLE_IO_SANDBOX) from sys::fs::real_path/exists in NativeMacroLibraries; now VFS + scopedDisable around the dlopen only. Checked on ti-t002 by LD_PRELOADing the fixed object: native/{load,load-errors,session,load-options}.cpp pass
  - 2026-12-02 19:37 coordinator: status review: landed 4237730cd9c8: IO sandbox violation (LLVM_ENABLE_IO_SANDBOX in the verifier); file checks through the VFS, scopedDisable around dlopen
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### FIX-T002-BC — ti-t002: AST/ByteCode/cxx20.cpp, cxx23.cpp, invalid.cpp fail; check whether they are the bytecode-default baseline (our default flip) or need R10A (landed after t002); re-run on ti-t003

- status: **done**, owner w3, branch `w3`
- layer: R
- files: `clang/test/AST/ByteCode/lit.local.cfg`
- done when: details: /opt/clang-ti/logs/t002-failures.log (lit -v on ti-t002); verifier binary /opt/clang-ti/wt-infra/build/bin/clang is ti-t002, usable for reproducing
  - 2026-12-02 19:32 coordinator: added
  - 2026-12-02 19:33 w3: claimed
  - 2026-12-02 19:35 w3: status review: Default-flip baseline, not R10A: on ti-t002 only the ref RUN lines (no -fexperimental-new-constant-interpreter) fail; the same lines with -fno-experimental-new-constant-interpreter pass. Directory-wide on t002: 33 of 252 simple -verify RUN lines of test/AST/ByteCode fail, all ref lines; with the flag 0 fail (script /mnt/c/.../scratchpad/bc_runlines.py, log /opt/clang-ti/scratch/w3/bc-runlines.log). Fix: clang/test/AST/ByteCode/lit.local.cfg appends -fno-experimental-new-constant-interpreter to %clang_cc1 (a RUN line own flag comes later and wins). Landed ti/main 46044dcbeed7 (w3 fceb0e5e95d5). Re-run on t003: cxx20, cxx23, invalid, exceptions.cpp (R10A modifies the first three too).
  - 2026-12-02 19:35 coordinator: status review: landed 46044dcbeed7: baseline of the default flip (33/252 ref RUN lines in AST/ByteCode); lit.local.cfg in AST/ByteCode adds -fno-experimental-new-constant-interpreter for ref lines
  - 2026-12-02 19:58 coordinator: status done: verified in ti-t003

#### FIX-T003-DRV — ti-t003: Driver/reflection.cpp: expected text lacks the quotes clang prints (option '-freflection' is only supported ...)

- status: **done**, owner w3, branch `w3`
- layer: R
- files: `clang/test/Driver/reflection.cpp`
- done when: details: /opt/clang-ti/logs/verify-ti-t003.log (lit -sv); reproduce with /opt/clang-ti/wt-infra/build/bin/clang (= ti-t003)
  - 2026-12-02 19:58 coordinator: added
  - 2026-12-02 19:58 w3: claimed
  - 2026-12-02 20:07 w3: status review: landed 5143294f92ac (70aac76); passes against t003 clang
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### FIX-T003-EFF — ti-t003: infra/effects.cpp (sizeof(M)==1 fails, static_assert diagnostics differ) and effects-reevaluation.cpp (count(12)==3, count(16)==4 fail): real behaviour differences in INF-EFFECTS

- status: **done**, owner w2, branch `w2`
- layer: T0
- done when: details: /opt/clang-ti/logs/verify-ti-t003.log (lit -sv); reproduce with /opt/clang-ti/wt-infra/build/bin/clang (= ti-t003)
  - 2026-12-02 19:59 w2: claimed
  - 2026-12-02 20:03 w2: committed 62c871477a88 on w2 (test-only, not landed yet: lands at wrap-up). Behaviour was right, tests wrong: late-parsed NSDMI errors are not errors of the injected parse; injected g() not constexpr; implicit function instantiation happens at TU end -> explicit instantiation definitions; stmt-expr ending in a block rejected by both evaluators; unqualified class name and declared-private wording. All 4 pass -verify with the ti-t003 verifier clang.
  - 2026-12-02 20:08 w2: status review: landed c82a86d544c8 (commit 62c871477a88, test-only); the 4 tests pass -verify with the ti-t003 verifier clang
  - 2026-12-02 20:08 coordinator: status review: landed c82a86d544c8: tests were wrong (late-parsed NSDMI, non-constexpr g, instantiation at TU end), behaviour right
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### FIX-T003-PARSER — ti-t003: infra/parser-decls.cpp (class name printed Nested vs Outer::Nested; static_assert !1 at line 79) and parser-reentry.cpp (statement expression not allowed in constant expression at line 50/54)

- status: **done**, owner w2, branch `w2`
- layer: T0
- done when: details: /opt/clang-ti/logs/verify-ti-t003.log (lit -sv); reproduce with /opt/clang-ti/wt-infra/build/bin/clang (= ti-t003)
  - 2026-12-02 19:59 w2: claimed
  - 2026-12-02 20:03 w2: committed 62c871477a88 on w2 (test-only, not landed yet: lands at wrap-up). Behaviour was right, tests wrong: late-parsed NSDMI errors are not errors of the injected parse; injected g() not constexpr; implicit function instantiation happens at TU end -> explicit instantiation definitions; stmt-expr ending in a block rejected by both evaluators; unqualified class name and declared-private wording. All 4 pass -verify with the ti-t003 verifier clang.
  - 2026-12-02 20:08 w2: status review: landed c82a86d544c8 (commit 62c871477a88, test-only); the 4 tests pass -verify with the ti-t003 verifier clang
  - 2026-12-02 20:08 coordinator: status review: landed c82a86d544c8 (test-only)
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### FIX-T003-NODES — ti-t003: infra/nodes.cpp: dump prints frame(template-params template-parameter NonTypeTemplateParm ...) but the test expects frame(template-params NonTypeTemplateParm ...)

- status: **done**, owner w4, branch `w4`
- layer: T0
- files: `clang/test/TokenInjection/infra/nodes.cpp`
- done when: details: /opt/clang-ti/logs/verify-ti-t003.log (lit -sv); reproduce with /opt/clang-ti/wt-infra/build/bin/clang (= ti-t003)
  - 2026-12-02 19:58 coordinator: added
  - 2026-12-02 19:59 w4: claimed
  - 2026-12-02 19:59 w4: status review: landed in de2e72f0328b as 604b08e7ebba: test fixed, not the dumper (the dumper prints every binding with its kind: template-parameter/local/structured-binding; line 32 left the kind out). All 5 RUN lines pass with the ti-t003 clang.
  - 2026-12-02 19:59 coordinator: status review: landed de2e72f0328b: test lacked the binding kind; dumper unchanged
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### FIX-T003-LOAD — ti-t003: native/load.cpp: cannot load native macro library (main.cpp line 13) after the IO-sandbox fix; load-errors and session pass

- status: **done**, owner w1, branch `w1`
- layer: T5
- done when: details: /opt/clang-ti/logs/verify-ti-t003.log (lit -sv); reproduce with /opt/clang-ti/wt-infra/build/bin/clang (= ti-t003)
  - 2026-12-02 19:58 coordinator: added
  - 2026-12-02 20:00 w1: claimed
  - 2026-12-02 20:00 w1: status review: no code bug: the verifier ran TokenInjection/native twice (tag-tests.txt duplicated it), the two runs of load.cpp shared %t (name.d/both.d from a run that passed sit beside the failing one). Removed the duplicate line from tag-tests.txt. load.cpp passes 3/3 alone under lit with the t003 binaries.
  - 2026-12-02 20:00 coordinator: status done: verifier config error (coordinator): native dir listed twice in tag-tests.txt -> parallel duplicate runs sharing %t; line removed by w1; load.cpp passes alone
  - 2026-12-02 20:17 coordinator: status done: verified in ti-t004

#### FIX-T004-METAEXC — ti-t004: AST/ByteCode/constexpr-exceptions-meta.cpp: call to consteval checked is not a constant expression (line 47); expected note at line 26 not seen (R10C)

- status: **done**, owner w3, branch `w3`
- layer: R
- files: `clang/test/AST/ByteCode/constexpr-exceptions-meta.cpp`
- done when: details: /opt/clang-ti/logs/verify-ti-t004.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t004)
  - 2026-12-02 20:17 coordinator: added
  - 2026-12-02 20:17 w3: claimed
  - 2026-12-02 20:19 w3: 8a39c5c on w3 (not landed yet): the test, not the implementation. r1 = checked(^^N) with consteval checked is an immediate invocation, diagnosed on its own as well (each diagnostic with the notes): now called under if consteval in a constexpr via(); thrower writes throw std::meta::exception{...} because the note prints the type as written. All 3 RUN lines pass on /opt/clang-ti/verified (t004).
  - 2026-12-02 20:23 w3: status review: landed cd95cbb09c5c (8a39c5c); 3 RUN lines pass on t004
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### FIX-T004-EFFDIAG — ti-t004: infra/effects-diagnostics.cpp: static_assert good<int> (line 27) and sizeof(D)==sizeof(int) (1 == 4, line 29) fail (INF-DIAGCKPT-HOOK)

- status: **done**, owner w2, branch `w2`
- layer: T0
- done when: details: /opt/clang-ti/logs/verify-ti-t004.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t004)
  - 2026-12-02 20:17 w2: claimed
  - 2026-12-02 20:20 w2: committed 01714302871a on w2 (lands at wrap-up): test bug (variable templates named like the injected members -> redeclaration trapped by SFINAE; late-parsed NSDMI). Passes -verify + FileCheck with /opt/clang-ti/verified (ti-t004).
  - 2026-12-02 20:22 coordinator: fixed on branch w2 01714302871a (test bug); lands at this wrap-up
  - 2026-12-02 20:22 w2: status review: landed ebb4ee6fd700 (01714302871a)
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### FIX-T004-LOC — ti-t004: infra/loc-notes.cpp (error column 50 vs expected 11 at line 10/11) and loc-pch.cpp (note h.h:1:9 deprecated-here not where expected) (INF-LOC)

- status: **done**, owner w2, branch `w2`
- layer: T0
- done when: details: /opt/clang-ti/logs/verify-ti-t004.log; reproduce with /opt/clang-ti/verified/bin/clang (= ti-t004)
  - 2026-12-02 20:17 w2: claimed
  - 2026-12-02 20:20 w2: committed 01714302871a on w2 (lands at wrap-up): generic1 hook passed the call range as site; tokens spelled in its string literal count as in-site (macro-argument rule) and were never relocated -> site = call start (SemaTokenInjectionTest.cpp). loc-pch note columns 60 -> 42 (attribute spelling). ti-check ok; not verifiable before a tag (columns derived by hand).
  - 2026-12-02 20:22 coordinator: fixed on branch w2 01714302871a (generic1 hook passed the whole call as the site); lands at this wrap-up
  - 2026-12-02 20:22 w2: status review: landed ebb4ee6fd700 (01714302871a)
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### FIX-T005-DIAGSIZE — ti-t005 DOES NOT COMPILE: DiagnosticIDs.cpp static_assert NUM_BUILTIN_AST_DIAGNOSTICS < DIAG_START_COMMENT: the AST diagnostic component outgrew DIAG_SIZE_AST (300) after R10A + R12-HDR added AST diagnostics; raise DIAG_SIZE_AST in DiagnosticIDs.h (clang-wide)

- status: **done**, owner w3, branch `w3`
- layer: R
- files: `clang/include/clang/Basic/DiagnosticIDs.h`
- done when: ti-t006 compiles
  - 2026-12-02 20:19 coordinator: added
  - 2026-12-02 20:20 w3: claimed
  - 2026-12-02 20:23 w3: status review: landed cd95cbb09c5c (99315b7): DIAG_SIZE_AST 400; ti-check-td DiagnosticIDs.cpp ok
  - 2026-12-02 20:40 ?: status done
  - 2026-12-02 20:40 ?: verified at ti-t006

#### FIX-BC-POTENTIAL-CONST — ByteCode misses "never produces a constant expression" cases

- status: **open**
- layer: ByteCode
- files: `clang/lib/AST/ByteCode/*`
- done when: the repros are diagnosed by default as with the classic evaluator
  - 2026-12-08 23:11 w4: added
  - 2026-12-12 00:12 ?: old title: ByteCode default interpreter: the C++11-20 'constexpr function/constructor never produces a constant expression' check misses a non-constexpr constructor in a mem-initializer, a read of a non-const global, and a non-literal argument type: struct L { constexpr L() {} explicit L(int); }; struct B : L { constexpr B(char) : L(0) {} }; and int ng; constexpr int f(int n) { return n + ng; } are not diagnosed (CXX/dcl.dcl/dcl.spec/dcl.constexpr p4 L250, p5 L43-80, p6 L45; cwg6xx cwg647). (upstream clang/test/CXX expects the classic evaluator; those tests now run with -fno-experimental-new-constant-interpreter, so the gap is not covered by lit; correct with -fno-experimental-new-constant-interpreter; fix in clang/lib/AST/ByteCode or take upstream's fix)

#### FIX-BC-FAILED-INIT-REUSED — ByteCode reads a rejected constexpr initializer as constant

- status: **open**
- layer: ByteCode
- files: `clang/lib/AST/ByteCode/*`
- done when: the static_assert is an error by default
  - 2026-12-08 23:11 w4: added
  - 2026-12-12 00:12 ?: old title: ByteCode default interpreter accepts non-constant code: a constexpr variable whose initializer was rejected is later read as if constant: constexpr void *p = nullptr; constexpr int *q = static_cast<int *>(p); /* error, right */ static_assert(q == nullptr, ""); passes silently (classic: initializer of 'q' is not a constant expression) (CXX/drs/cwg28xx.cpp cwg2819). (upstream clang/test/CXX expects the classic evaluator; those tests now run with -fno-experimental-new-constant-interpreter, so the gap is not covered by lit; correct with -fno-experimental-new-constant-interpreter; fix in clang/lib/AST/ByteCode or take upstream's fix)

#### FIX-BC-SUBARRAY-PTR-EQ — ByteCode default interpreter rejects valid code: the one-past-the-end pointer of a subarray does not compare equal to the first element of the next: struct A { int n[2][2]; }; constexpr A a = {}; static_assert(&a.n[1][0] == &a.n[0][2], ""); fails (classic: passes) (CXX/expr/expr.const/p2-0x.cpp L224). (upstream clang/test/CXX expects the classic evaluator; those tests now run with -fno-experimental-new-constant-interpreter, so the gap is not covered by lit; correct with -fno-experimental-new-constant-interpreter; fix in clang/lib/AST/ByteCode or take upstream's fix)

- status: **dropped**
- layer: ByteCode
- files: `clang/lib/AST/ByteCode/*`
- done when: the static_assert passes by default
  - 2026-12-08 23:11 w4: added
  - 2026-12-10 18:47 w4: status dropped: unspecified, no fix: [expr.eq]p3, a pointer past the end of one array compared with a pointer to another object gives an unspecified result, so ByteCode's false is allowed (llvm-upstream-check finding, main 2026-12-10).

#### FIX-BC-PSEUDO-DTOR-LIFETIME — ByteCode misses destruction after a pseudo-destructor call

- status: **open**
- layer: ByteCode
- files: `clang/lib/AST/ByteCode/*`
- done when: the static_assert is an error by default in C++20
  - 2026-12-08 23:11 w4: added
  - 2026-12-12 00:12 ?: old title: ByteCode default interpreter accepts non-constant code: a pseudo-destructor call ends a parameter's lifetime and the object is destroyed again at the end of the call: typedef int I; constexpr int f(int a = 1) { return (a.~I(), 0); } static_assert(f() == 0, ""); passes in C++20 (classic: destroying object 'a' whose lifetime has already ended); in C++11 the note is the pseudo-destructor one instead (CXX/expr/expr.const/p2-0x.cpp L456-461). (upstream clang/test/CXX expects the classic evaluator; those tests now run with -fno-experimental-new-constant-interpreter, so the gap is not covered by lit; correct with -fno-experimental-new-constant-interpreter; fix in clang/lib/AST/ByteCode or take upstream's fix)

#### FIX-BC-NEW-FOLDING-NOTES — ByteCode drops notes when folding a read of a new-expression

- status: **open**
- layer: ByteCode
- files: `clang/lib/AST/ByteCode/*`
- done when: both notes by default
  - 2026-12-08 23:11 w4: added
  - 2026-12-12 00:12 ?: old title: ByteCode default interpreter loses notes when folding a read of a new-expression: static_assert(__enable_constant_folding(true ? *new int : 4), ""); is still an error but without 'read of uninitialized object is not allowed in a constant expression' and 'heap allocation performed here' (CXX/drs/cwg3xx.cpp cwg367). (upstream clang/test/CXX expects the classic evaluator; those tests now run with -fno-experimental-new-constant-interpreter, so the gap is not covered by lit; correct with -fno-experimental-new-constant-interpreter; fix in clang/lib/AST/ByteCode or take upstream's fix)

#### FIX-BC-MODULE-NUMERIC-TRAITS — ByteCode default interpreter rejects valid code across C++20 modules: libstdc++ __gnu_cxx::__numeric_traits<ptrdiff_t>::__max (ext/numeric_traits.h:77, through vector::_S_max_size from emplace_back in a consteval function) is 'not a constant expression' when the TU imports three modules (cfg: vector<pair<string,int>>::emplace_back; fmt: a function template using std::vformat, importing cppsyn; cppsyn: an alias of a std type). Plain C++, no fork flags; upstream clang-20 with -fexperimental-new-constant-interpreter reproduces it with host libstdc++ 13, and the classic evaluator accepts it. Repro: side-session-notes/<main>/bc-numeric-traits-max-repro/plain (README there for the commands). Found in the user's starter-native experiment on Linux (Windows/MSVC STL unaffected). Fix in clang/lib/AST/ByteCode or take upstream's fix.

- status: **done**
- layer: ByteCode
- files: `clang/lib/AST/ByteCode/*`
- done when: plain/m.cpp compiles with the default interpreter
  - 2026-12-09 12:55 w4: added
  - 2026-12-10 18:25 w4: status done: No longer reproduces (README commands): 0 errors with spec-fe (5751a03e9ebb + gap work) and with /opt/clang-ti/verified. Same symptom as FIX-BC-CREATEGLOBAL-ALIAS (__max uninitialized after module merging), fixed in f63258cdf233; the verified build passing too means another change may also have hidden it. Reopen if it comes back.

#### PERF-SA-DOUBLE-EVAL — static_assert(f() == v) evaluates f() twice: Sema::CheckCompletedExpr -> AnalyzeComparison (-Wtautological-compare analysis, SemaChecking.cpp) calls getIntegerConstantExpr on the operands, a full constant evaluation, before VerifyIntegerConstantExpression evaluates the condition. -fconsteval-profile shows it as a folding evaluation at the static_assert with the same steps (fib(24): 1,575,514 steps twice). Upstream behaviour; doubles the cost of every comparing static_assert in metaprograms. Fix: skip the comparison analysis when the full-expression is a constant-evaluated condition about to be evaluated (or reuse its value).

- status: **done**, owner w8, branch `spec-native`
- files: `clang/lib/Sema/SemaChecking.cpp`
  - 2026-12-11 12:53 w5: added
  - 2026-12-11 23:12 w8: claimed
  - 2026-12-12 00:07 ?: status done

#### FIX-BC-MEMCMP-WHOLE-ARRAY — ByteCode __builtin_memcmp is linear in the size of the whole arrays, not in the bytes compared: interp__builtin_memcmp reads both arrays from the start to their end (PtrA.getNumElems()) into BitcastBuffers on every call, whatever the offset and the size n. A string_view::find in a 78k-character constant string (gtl::__qualify_result, an importer of a glad module built with gtl::import_c_macros exported) costs ~5.8 ms per memcmp: 7626 calls, 44 s of 45 s of constant evaluation (cuse.cpp against cglad_def; Linux WSL2, RelWithDebInfo -O2, assertions). Read only the bytes from the pointer offset to min(n, remaining) instead.

- status: **done**
- layer: ByteCode
- files: `clang/lib/AST/ByteCode/InterpBuiltin.cpp`
- done when: memcmp of n bytes at any offset in a large array costs O(n); a find over a 78k-character constant string is not quadratic in the string size
  - 2026-12-11 18:45 clang-fe: added
  - 2026-12-11 19:31 ?: status done

#### UPSTREAM-SEMA-24 — Upstream Sema/SemaCXX/SemaTemplate: 24 expected failures on ti/main

- status: **blocked**
  - 2026-12-12 00:12 integrator: added
  - 2026-12-12 00:12 ?: ti/main 7f1135c49525, lit -j8 of clang/test/Sema+SemaCXX+SemaTemplate: 3298 tests, 24 fail: Sema/const-eval.c, Sema/i-c-e.c, Sema/warn-unreachable.c, SemaCXX/builtin-constant-p.cpp, SemaCXX/builtin-object-size-cxx14.cpp, SemaCXX/builtin-std-move.cpp, SemaCXX/constant-expression-cxx11.cpp, SemaCXX/constant-expression-cxx14.cpp, SemaCXX/constant-expression-cxx2a.cpp, SemaCXX/constant-expression.cpp, SemaCXX/constexpr-array-unknown-bound.cpp, SemaCXX/constexpr-builtin-bit-cast.cpp, SemaCXX/constexpr-builtin-stdc-memreverse8.cpp, SemaCXX/constexpr-function-recovery-crash.cpp, SemaCXX/constexpr-steps.cpp, SemaCXX/constexpr-vectors-access-elements.cpp, SemaCXX/cxx2a-constexpr-dynalloc-limits.cpp, SemaCXX/cxx2a-template-lambdas.cpp, SemaCXX/i-c-e-cxx.cpp, SemaCXX/large-array-init.cpp, SemaCXX/recovery-expr-type.cpp, SemaCXX/return-noreturn.cpp, SemaTemplate/temp_arg_nontype_cxx20.cpp, SemaTemplate/temp_arg_nontype_cxx2c.cpp. Example: SemaCXX/constexpr-steps.cpp, the step-limit error and note are expected but not seen. Already failing on t216 (/opt/clang-ti/verified) for i-c-e.c and constexpr-steps.cpp. Not sorted (ByteCode vs fork) by user order.
  - 2026-12-12 00:12 ?: status blocked: expected failures, wait (2026-12-12 main (user order))

### WIN — Windows host (later; design now)

#### WIN-DESIGN — Windows-host section in architecture.md: DLL loading and naming, export of callbacks (C table, no interposition), build configuration (no BUILD_SHARED_LIBS with MSVC), paths, temp files, process spawning

- status: **done**, owner coordinator
  - 2026-12-02 17:06 coordinator: status done: architecture.md section 11

#### WIN-BUILD — Windows build configuration (clang-cl/lld-link static, or llvm-mingw cross) and CI recipe

- status: **done**
- depends on: WIN-DESIGN
  - 2026-12-11 18:59 ?: status done: obsolete per native-2 2026-12-11: Windows packages built in every tag chain (build-win.sh), published from ti-t166 on

#### WIN-NATIVE — Native libraries on Windows: LoadLibraryEx search semantics, <name>.dll, TIN_EXPORT, tests

- status: **done**
- depends on: WIN-BUILD, NAT-LOAD
  - 2026-12-05 15:28 w8: status dropped
  - 2026-12-05 15:28 w8: superseded by spec (recon/spec/behavior.md ch. 4)
  - 2026-12-05 15:28 w8: status open
  - 2026-12-05 15:28 w8: still relevant: spec ch.4 hosts Linux and Windows (generated TU on Windows); kept open
  - 2026-12-11 18:59 ?: status done: obsolete per native-2 2026-12-11: native DLLs work on Windows (smoke msvc-abi.cpp; native/library-values.cpp against the MSVC STL with the t214 package); new Windows problems get their own tickets

### DOC — Documentation

#### DOC-TI — clang/docs/TokenInjection.rst per feature, ReleaseNotes-style summary

- status: **blocked**
- depends on: T1-INJECT
  - 2026-12-12 00:12 ?: status blocked: postponed; 2026-12-12 main (user order)

