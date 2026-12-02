# Porting token injection to Clang: investigation and plan

Status: proposal for the owner to decide on. Revision 3 (2026-12-02): adds the comparison with the GCC work (§0.1, §0.2) and §6; it builds on **upstream LLVM trunk**, with
clang-p2996 as the reference implementation, and the first milestone is C++26. Nothing is implemented, and nothing
was built for this document. Sources are cited inline. **[V]** means checked against a primary source (paper,
repository, source code). **[U]** means unverified or an estimate.

Trees read for this document (sparse, shallow, under `/opt/p3294/scratch/clang-plan/`, 270 MB in total):

| Tree | Commit | Date |
|---|---|---|
| `trunk` (llvm/llvm-project main) | `42480155ef8` | 2026-12-02 |
| `p2996` (bloomberg/clang-p2996, branch `p2996`) | `562409c7942` | 2026-11-03 |

## 0. Summary

### 0.1 How hard is the port, compared with the GCC work

**The unit G** is the GCC token-injection work as it stands at `token-injection` `7351b3ab6e7`, measured with
`git log` / `git diff --diff-algorithm=histogram` from the base `871ec62eab3`:

| Measure | Value |
|---|---|
| Commits | 269 (99 on the first-parent line) |
| Commit timestamps | 2026-11-30 19:43 → 2026-12-02 12:24, i.e. **41 hours** of 4–6 parallel agents (the brief's "about three days" includes design and recon before the first commit) |
| Net code | `gcc/cp` **+21.4K / −1.0K lines** (`parser.cc` +15.0K, `reflect.cc` +1.9K, `constexpr.cc` +1.0K, `pt.cc` +0.85K, `decl.cc` +0.5K); `<meta>` +1.2K; `contrib/token-injection` +2.9K; `c-family` +0.16K |
| Written and deleted again | +32.9K / −11.3K summed over all non-merge commits in `gcc/cp` and `<meta>`: about a third of what was written was later removed or rewritten, which is the measurable cost of redesigns |
| Tests | 459 dg test files (`g++.dg/token-injection` plus `decorators`) and 17 module tests, about 2,450 PASS lines |
| Known issues | 369 numbered entries |
| Notes | 9.7K lines (`IMPLEMENTATION_NOTES.md` plus `KNOWN_ISSUES.md`) |

**Overall estimate: about 3–4.5 G in total.**

| Part | Estimate | Main assumptions |
|---|---|---|
| **C++26 on trunk** (reflection and companions, constexpr exceptions, P4101) | **1.8–2.7 G** | trunk stays about where it is today; we port from clang-p2996 as a working reference, about 20–40K lines (§1.1); we write builtins for both evaluators; constexpr exceptions (no reference in Clang; GCC has one) is about a third of a G |
| **Token injection on top** (T0–T7) | **0.75–1.25 G** | the design is fixed; per feature 0.2x–3x of the GCC effort (table below), weighted by the GCC code size of each feature; plus 0.2–0.35 G of Clang-only infrastructure (effects sink, evaluation arena, Sema→Parser callback, tentative-parser rules, PCH for clangd) |
| **Setup, spikes, validation** | 0.3–0.5 G | phase 0 and the final compatibility run |

- **In calendar time:** with the same 4–6 parallel agents as on GCC (1 G ≈ 2–3 calendar days), that is about 9–14
  calendar days. With 3–4 agents (the realistic number of Clang trees, §9.7), it is about 3–5 weeks.
- **In agent-days** (one agent working for one day at the GCC pace; G ≈ 15 agent-days): about 44–68 agent-days.

**What would make it much worse:**

| Risk | Extra |
|---|---|
| Upstream changes the reflection representation (open PRs #232074, #236991), or lands its own pieces in a different shape, before ours are done, forcing rework of R1–R3 | +0.3–0.8 G |
| Constexpr exceptions need deeper evaluator changes (unwinding with destructors in both evaluators) | +0.3–0.6 G |
| The Sema→Parser callback (spike S2) does not work, so instantiation-time injection has to be re-architected (for example, keeping parsed patterns instead of tokens) | +0.5–1 G |
| The deferred-completion audit (spike S3) finds hundreds of sites, unless the fallback (D5) is accepted | +0.3–0.5 G |
| The bytecode interpreter is not faster, or cannot run our builtins well, so both evaluators need full support plus performance work | +0.3 G |
| The design keeps changing during the port at the GCC rate: about a third of written code replaced, each change done twice | +30–50% on T |
| Tooling (clangd) becomes a release requirement | +0.2–0.4 G |

### 0.2 Feature by feature

Legend:
- **GCC columns**: lines added / deleted by the feature's commits (`gcc/cp` + `<meta>` + `contrib`); new test files;
  KNOWN_ISSUES entries in the feature's sections; redesigns recorded in `milestones-r1.md`; the time window from
  commit timestamps.
- **Clang effort**:
  - for token-injection rows, a multiple of *that feature's* GCC effort;
  - for C++26 rows (no GCC counterpart: GCC already had reflection), a fraction of G.
- **Conf.**: H high, M medium, L low.

**Token injection**

| Feature | GCC: lines +/−, tests, issues, redesigns, window | Clang vs GCC | The concrete reason | Clang effort | Conf. |
|---|---|---|---|---|---|
| Token sequence values, literals, interpolation (M1, M2) | +2.4K/−0.45K; 77 tests; 25 issues; 2 redesigns (P3294R2 → P4380R1 retarget; M1 type → library class); about 2 h | easier | value and entity tokens become existing annotation tokens (`annot_primary_expr`, `annot_typename`), replacing `CPP_PREPARSED_EXPR` and the `decltype` trick (issue 27); `ConsumeAndStoreUntil` balances brackets (issue 4); no GC rooting (issues 1, 25, 41) | 0.5–0.8x | H |
| Queue and injection (M3, `immediate_injection`) | +0.57K; 46 tests; 20 issues; 0 redesigns | same | `EnterTokenStream` plus an `eof` sentinel is the replay mechanism Clang uses for inline method bodies; but namespace re-entry has no `push_nested_namespace` (one `Scope` per enclosing namespace must be rebuilt) | 0.8–1.2x | M |
| Raw-token macros (M4, M5) | +0.87K; 46 tests; 15 issues | easier | the rules are fixed; hooks are the four `Parse*` entry points | 0.6–1.0x | M |
| Receiver form (M7, member first, sequence variables) | +0.69K/−0.09K; 14 tests; 16 issues; 1 redesign (member first → `!` matches macros only) | easier | the final rule only; Clang's `ParsePostfixExpressionSuffix` has one place for `.`/`->` | 0.4–0.7x | M |
| Expression and operator macros, macro rounds (M8, splicing, deferral, levels, namespace macros, packs, mangling, performance) | +4.8K/−0.7K; 53 tests; about 85 issues; 4–5 redesigns ("complete unit" → splicing, `lift` → `\^(...)`, member macros → namespace macros with friends, `stringize` → `display_string_of`, operator macros in templates "option 3") | easier | none of the redesigns recur. The parse cache (issues 95, 108) becomes an annotation token holding the expansion, which backtracking keeps. Clang's tentative parser needs new rules for `name ! (` (P5) | 0.5–0.8x | M |
| Templates (M6) and dependent macro calls | +0.73K/−0.2K; 26 tests; 10 issues (plus about 20 template-related issues in the macro rounds) | **harder** | GCC makes a fresh `cp_parser` at instantiation. Clang has one `Parser`: a Sema→Parser callback (precedent `Sema::LateTemplateParser`, MS-oriented, little exercised on Linux) must save and restore scattered parser and Sema state. Clang's stricter two-phase lookup shows more diagnostics in deferred regions | 1.0–1.6x | M |
| Constructor splices (X5) | +0.43K; 15 tests; 12 issues | same | `BuildCXXNew` / `BuildCXXConstructExpr` take the spliced `CXXConstructorDecl` | 0.8–1.2x | M |
| Declaration cloning (M10) | +1.0K; 16 tests; 13 issues | same | emitting declaration heads as tokens; types as `annot_typename` tokens instead of printed text | 0.8–1.2x | M |
| Token reflections (X1) | +1.5K/−0.6K; 24 tests; 22 issues | same | no whole-TU token buffer in Clang; `Preprocessor::setTokenWatcher` records tokens instead of GCC's pristine copy; the recording sites differ one by one | 0.8–1.3x | M |
| Native interface (X4, structured, `invoke`, wire types) | +6.3K/−0.26K (of which 2.9K `contrib`); 13 dg tests plus CTests; 38 issues | **much easier** | the C header, C++ layer, wire types and Windows packaging are compiler-independent and carry over; only `native_session` (calls into reflection) is re-done, with `llvm::sys::DynamicLibrary` | 0.2–0.4x | H |
| Decorators (`class(metafn)` → `@` with prototypes → structured results → open entity) | +7.1K/**−4.3K**; 102 tests; 67 issues; **3 redesigns** plus void decorators removed; about 20 h (12-01 14:43 → 12-02 11:05) | **much easier** | only the final model is built; Clang has one "first use" hook (`Sema::MarkFunctionReferenced`) where GCC needed four (`call.cc`, `class.cc`, `pt.cc`) | 0.3–0.5x | M |
| `annotate`, `deannotate`, `at_runtime` | +0.8K; 16 tests; 9 issues | easier | annotations are `Attr*` objects with identity (`Decl::dropAttr`), not shared `TREE_LIST`s copied by unsharing (GCC's `annotation_owners`). But effects must be buffered (P6) | 0.6–1.0x | M |
| `add_base` | +0.73K; 10 tests; 8 issues | easier | `CXXBaseSpecifier` are values; `setBases` can be called again; GCC's binfo-identity surgery (`cp_append_base`) is not needed | 0.6–1.0x | H |
| `remove`, `is_open` (plus remove-2 in progress: +0.35K, 15 tests) | +0.79K; 7 tests; 11 issues | **harder** | `DeclContext::removeDecl` exists, but Clang computes `DefinitionData` (triviality, special members, aggregate, polymorphism) incrementally in `CXXRecordDecl::addedMember`, with no subtraction: a new `recomputeDefinitionData()` is needed, plus invalidating `Sema::SpecialMemberCache` and lazily declared implicit members | 1.3–2.0x | M |
| `set_body`, `set_initializer` | +1.55K/−0.55K; 13 tests; 8 issues | easier | in-class bodies and NSDMIs are already `CachedTokens` (`LexedMethod::Toks`, `LateParsedMemberInitializer`), so swapping them is direct | 0.4–0.7x | H |
| Deferred class completion (in progress in `gcc-e`: +0.72K, 14 tests so far) | about 1.5K expected; not finished | **harder** | `Sema::RequireCompleteTypeImpl` is the right hook (it already instantiates specializations on first need), but many places read `isCompleteDefinition()` / `Type::isIncompleteType()` directly, and Clang parses member bodies inside the `ParsingClass` right after `}` | 1.5–3.0x | L |
| Modules/PCH (+ modules-2 in progress: +0.18K) | +0.32K; 2 tests; 4 issues | same, more needed | ASTWriter/Reader boilerplate per node; required for clangd too (its preamble is a PCH); additions to imported classes need update records | 1.0–1.6x | M |
| Clang-only infrastructure | — | new | `EvalEffects` sink applied on success (P6), evaluation arena for token sequences (P8), Sema→Parser callback (P3), tentative-parser rules (P5), builtins in both evaluators | +0.2–0.35 G | M |

**C++26 on trunk** (no GCC counterpart)

| Item | Trunk today | Fork | Clang effort (fraction of G) | The concrete reason | Conf. |
|---|---|---|---|---|---|
| R1 reflection values for all entities, `^^` on all operands, `info` as template argument | `ReflectionKind {Null, Type}` | complete | 0.2–0.35 | extend upstream's `ReflectionData` / `interp::Reflect` (both evaluators), mangling, profile; the representation is changing in open PRs | M |
| R2 splices in every context, dependent splices | none | complete | 0.25–0.4 | many parse sites (`ParseDecl`, `ParseDeclCXX`, `ParseExprCXX`, `ParseTentative`) plus `TreeTransform`; port from the fork's parser changes (about 1K lines in `lib/Parse`) | M |
| R3 about 200 metafunctions plus 60 traits, access contexts | `is_type` | `ExprConstantMeta.cpp`, 7.5K lines | 0.4–0.6 | logic ports; reshaped as `__builtin_meta_*`; written twice (classic and bytecode) | M |
| R4 `<meta>` | resource header with 2 names | 3,349 lines | 0.07–0.13 | port to builtins | H |
| R5 `define_aggregate`, `define_static_*`, `reflect_constant*` | none | yes | 0.07–0.13 | Sema-side class synthesis (the fork's `DefineAggregate`) | M |
| R6 consteval blocks (P3289) | open PR #188665 (+704) | yes | 0.03–0.07 | take the upstream PR | H |
| R7 annotations (P3394) | open PR #166287 (+395) | yes | 0.07 | take the upstream PR plus `annotations_of` | M |
| R8 P3096 parameters, P3293 base splices | none | P3096 yes | 0.07 | port | M |
| R9 expansion statements, iterating form (P1306) | Clang 23 partial; #208877 open | partial | 0.07–0.13 | finish upstream's PR | M |
| R10 constexpr exceptions (P3068, P3378, P3560 `std::meta::exception`) | none | none | 0.35–0.55 | new in both evaluators: throw, catch and unwinding with destructors; libc++ constexpr exception types; our library catches in 17 files | L |
| R11 P4101 consteval-only values | none | type model | 0.07–0.13 | value walk over `APValue` and `interp::Pointer`, immediate-object marks, null `info` in CodeGen; cheaper now than retrofitting | M |
| R12 `constexpr_print_str` family | [U] | [U] | 0.03 | one builtin | M |
| R13 modules/PCH for R | — | partial | 0.07–0.13 | one record per new node | M |
| P1061 binding packs, P2662 pack indexing, P2169 `_`, P2741, P2573, P2893, P2747 | in trunk (Clang 17–21) | — | 0 | not used by our code anyway, except `_` (2 tests) | H |
| P2686 constexpr structured bindings, P3074, P2900 | No | — | 0 | not used by our code or tests | H |
| **Total C++26** | | | **1.8–2.7 G** | | |

### 0.3 Key findings

1. **Upstream trunk is far from complete reflection, as the owner thought.** Quantified, at `42480155ef8` [V]:

   | | In trunk |
   |---|---|
   | Reflection kinds | `ReflectionKind { Null, Type }` (`clang/AST/Reflection.h`, with "TODO(Reflection): Add support for Template, Namespace and DeclRefExpr") |
   | Metafunctions | one: `__builtin_meta_is_type` (`BuiltinsMeta.td`), in both evaluators (`ExprConstant.cpp:11475`, `ByteCode/InterpBuiltin.cpp:6979`) |
   | `^^` parsing | 52 lines (`ParseReflect.cpp`) |
   | Splices | none (no `[:` token) |
   | Consteval blocks | none |
   | Annotations | none |
   | `define_aggregate` | none |
   | `<meta>` | only a Clang resource header with `info` and `is_type`; none in libc++ |
   | Merged reflection code | about 1,700 lines in 5 PRs; open PRs add about 2,500 more (types and aliases, value representation, consteval blocks, annotations) |

   `cxx_status.html` says "No" for P2996R13, P3394, P3293, P3491, P3096, P3068 and P4101. Expansion statements
   (P1306) are "Clang 23 (Partial)": the iterating form gives a diagnostic. The libc++ status table has P2996,
   P3394, P3491, P3068 and P3378 not started.

   By size, the clang-p2996 fork's reflection is about **20K+ added lines in the 167 files the GitHub API gives
   stats for, out of 297 files changed** (`compare/b1774222c761...p2996`). The 130 files without stats include
   `TreeTransform.h`, libc++ `<meta>` (3,349 lines) and most tests. Trunk has a few hundred lines of it.

2. **Base: upstream trunk, with clang-p2996 as the reference to read and port from, one paper at a time** (the
   owner's direction).

   Honest comparison: building on the fork directly would save roughly **15–25 agent-days** of reflection work (§1.3).
   For trunk:
   - current LLVM (Clang 24) instead of LLVM 21;
   - upstream's design (`__builtin_meta_*` builtins, `Reflect` in both evaluators), which is where upstream reflection
     will end up;
   - the bytecode interpreter, the only realistic route to faster constant evaluation;
   - fresh targets (WebAssembly, Android, iOS);
   - no dependency on a best-effort fork.

   Porting code from the fork is allowed: it is Apache-2.0 WITH LLVM-exception, the same license as LLVM ("Copyright
   2025 Bloomberg Finance L.P." headers, `LICENSE.TXT`, `P2996.md` §License) [V]. Keep the notices and credit the
   authors in commit messages.

3. **The first milestone is C++26, and it is the bulk of the work.** Before any token injection, our tree needs:
   - P2996 complete;
   - P3394 annotations, P3289 consteval blocks, P3491 `define_static_*`, `define_aggregate`, P3096 parameters,
     access contexts and P3293 base splices;
   - libc++ `<meta>`;
   - the iterating form of `template for`;
   - **constexpr exceptions** (P3068 + P3378 + P3560 `std::meta::exception`), which neither trunk nor the fork has;
   - P4101 consteval-only values;
   - a small `constexpr_print_str`-style diagnostic facility.

   P1061 (structured binding packs), pack indexing, the placeholder `_`, `= delete("…")`, variadic friends and
   constexpr placement new are already in trunk.

   Estimate: **1.8–2.7 G** (27–41 agent-days) for the C++26 milestone (§2), against **0.75–1.25 G** (11–19 agent-days)
   for token injection on top (§0.1, §8).

4. **Consteval-only values.**
   - P4101R1 was adopted at Brno (June 2026) as a DR against C++26 [V]. P3603 was never adopted.
   - GCC at our base implements P4101 (`127bd0f4082`) [V]. The fork uses the old type model; trunk has neither
     (P4101 "No").
   - **On trunk we implement the adopted rule (P4101) from the start.** That is cheaper than porting the fork's type
     model and changing it later (§3).
   - Our fork does not depend on either model: every token-sequence and decorator API is `consteval`. **The GCC fork
     needs no change.**

5. **Layering** (§4). The work is split into separable layers:
   - **R**: C++26 reflection, tracking trunk, replaceable by upstream's own work as it lands.
   - **T0**: a narrow hook layer, about 10 named entry points, the analogue of GCC's few hundred lines in
     `constexpr.cc`.
   - **T1–T7**: token-injection features: token sequences and injection, macros, templates, decorators and
     open-entity edits, token reflections, native interface, modules. Each in its own source files and its own
     commit series, each rebasable onto trunk independently.

6. **Architecture**: Clang maps well, with three hard spots (§5):
   - no whole-TU token buffer (X1 needs `Preprocessor::setTokenWatcher`);
   - class properties computed incrementally (`DefinitionData`), so `remove` and `add_base` need a recompute;
   - Parser and Sema are separate, so injection at instantiation needs a Sema→Parser callback, modeled on
     `Sema::LateTemplateParser`.

   Deferred completion hooks into `Sema::RequireCompleteTypeImpl`. Decorators are not available in Objective-C and Objective-C++ modes (owner decision); in C++, `@` lexes as `tok::unknown` today, so there is no conflict.

   On trunk, every new builtin has to be written for **both** constant evaluators, unless the project decides to
   require `-fexperimental-new-constant-interpreter` (decision D3). That adds roughly 30% to evaluator work.

7. **Build and disk** (§9):
   - Development trees: `BUILD_SHARED_LIBS=ON`, lld, ccache, Release + assertions, X86 only, no debug info.
   - Estimates: first build 20–30 min; after editing one Sema `.cpp`, 0.5–1.5 min; after `Sema.h`, 4–8 min; after
     AST core headers, 12–20 min.
   - Disk per extra tree: about 8–9 GB (1.5 GB checkout + 6–7 GB build), plus a shared ccache of 15–20 GB and one
     blob-less object store of about 1.5 GB.
   - The recommended 3-tree setup: about **45–50 GB**.
   - The WSL disk image lives on `C:` (`ext4.vhdx`, 65.8 GB now; `C:` has 210 GB free) and does not shrink by
     itself (§9.6). Lld is not installed yet.
   - Realistic parallelism: 3 Clang trees next to the GCC trees.

8. **Difficulty and risks** (§6): about 30–40% of the GCC effort went into designs that were later replaced (prototypes and `redefine`, the "complete unit" rule, member-first lookup, void decorators); that is not repeated. GC rooting disappears as a class of bugs. Harder in Clang: removal (`DefinitionData`), deferred completion, instantiation-time parsing, two evaluators. New Clang traps: re-evaluation of failing or speculative constant expressions (so all effects go through a sink applied on success), intermediate token sequences never freed (so an evaluation arena), a 32x lower constexpr step limit, Clang's tentative parser, and clangd needing PCH serialization. Should be faster: per-call macro overhead (one location entry per run of tokens, not per token; annotation tokens as the parse cache). Unknown and decisive: the speed of either Clang evaluator on `println!`-style code; spikes S4, S6–S8 measure it first.

9. **Open decisions**: §10.

---

## 1. Which tree

### 1.1 State of the candidates (2026-12-02)

| | upstream llvm-project `main` (LLVM 24) | bloomberg/clang-p2996 `p2996` |
|---|---|---|
| Activity | very active. Reflection lands piecewise behind `-freflection`. A maintainer said it stays behind a flag because C++29 will change it [V, libcxx-commits 2026-07] | 18 commits since 2026-06-01; last 2026-11-03; best effort ("as is", `P2996.md`) [V] |
| LLVM base | trunk | merge base `b1774222c761`, 2025-07-02, LLVM 21.0.0git; no upstream merge since (issue #221) [V] |
| P2996R13 | "No". `ReflectionKind {Null, Type}`, one metafunction, no splices. Merged: #164692 (`^^` of primitive types), #190356 (`APValue::Reflection`), #211653 (`is_type`, `__cpp_impl_reflection`); open: #232074, #236991, #242722 [V] | essentially complete, post-Sofia (exact match with R13 [U]; e.g. `has_parent` is missing from its `<meta>`) |
| Metafunction design | builtins `__builtin_meta_<name>` declared in `BuiltinsMeta.td` (`Consteval` attribute), evaluated in `ExprConstant.cpp` **and** `ByteCode/InterpBuiltin.cpp`; value `APValue::ReflectionData {Kind, opaque Operand}` and `interp::Reflect` (`ByteCode/Reflect.h`) [V] | `CXXMetafunctionExpr` holding a callback, evaluated in `ExprConstantMeta.cpp` (7.5K lines) through the `MetaActions` interface into Sema (`SemaReflect.cpp`); classic evaluator only [V] |
| P3394 annotations | No (open PR #166287) | yes |
| P3289 consteval blocks | not listed (open PR #188665) | yes |
| P3491 `define_static_*`, `define_aggregate` | No | yes |
| P3096 parameter reflection | No | yes |
| P3293 base splices | No | [U] |
| P1306 expansion statements | Clang 23 partial; iterating form open (#208877); libc++ P1789 done (Clang 22) [V] | partial ("expansions over constexpr ranges are not supported") |
| P3068 / P3378 / P3560 constexpr exceptions | No / not started / not listed [V] | no (issue #356) |
| P4101 consteval-only values | No [V] | no: type model [V] |
| libc++ `<meta>` | none | 3,349 lines |
| Modules/PCH with reflection | follows upstream practice | `P2996.md` warns about the unserializable callback; the reader now re-binds callbacks by ID (`ASTStmtReader::VisitCXXMetafunctionExpr`) [V]. Status [U] |

**Upstream reflection in detail** (from `gh api`; PR pages at `https://github.com/llvm/llvm-project/pull/<n>`) [V].

Merged: about 1,700 lines in total.

| PR | Title | Merged | Size |
|---|---|---|---|
| #164692 | `^^` parsing, primitive types | 2026-02-06 | +331 |
| #190356 | `std::meta::info` for primitive types: `APValue::Reflection`, mangling, both evaluators, `ByteCode/Reflect.h`; "based on the fork of @katzdm" | 2026-10-02 | +1084/−35 |
| #211653 | `is_type`, `BuiltinsMeta.td`, feature macros | 2026-10-29 | +288 |
| #237106, #247576 | bytecode cleanups | | |

Open:

| PR | Title | Size | Last activity |
|---|---|---|---|
| #232074 | arbitrary types and aliases | +937/−62 | 2026-11-02 |
| #236991 | type-safe reflection value representation | +213/−201 | 2026-10-30 |
| #237637 | builtin C++ headers search order | +157/−35 | 2026-11-30 |
| #242722 | `std::meta` as associated namespace (by katzdm, who led clang-p2996) | +47/−2 | 2026-12-01 |
| #188665 | consteval blocks | +704/−52 | 2026-04-15 |
| #166287 | P3394 annotations | +395/−18 | 2026-07-16 |

Other facts:
- Closed without merging: #115168 (AST mutation from the constant evaluator) and #173537 ("Sema in constant
  evaluation" groundwork). Whether that groundwork landed some other way is [U].
- Upstream `<meta>` today is a **Clang resource header** (`clang/lib/Headers/meta`: `using info = decltype(^^int);`
  plus `is_type`), not a libc++ header. No libc++ `<meta>` PR was found.
- Tracking issues are one per paper (#148123 to #148128: P2996, P3394, P3293, P3491, P3096, P3560), without
  checklists.
- The biweekly meeting's stated order is parsing, then `meta::info`, then metafunctions, with generative features
  (`define_aggregate`) deferred. Its original Clang 22 target has slipped.
- Upstream is a piece-by-piece re-implementation guided by the fork, by a small group: changkhothuychung, Sirraide,
  tbaederr, katzdm.
- **#232074 and #236991 change the representation**, so expect churn in R1 if we start before they land. Base R1 on
  them: cherry-pick the open PRs into our tree.

The C++26 rows that matter for our design and library, in trunk `cxx_status.html` [V]:

| Paper | Feature | Trunk |
|---|---|---|
| P2741R3 | user-generated `static_assert` messages | Clang 17 |
| P2169R4 | placeholder `_` | Clang 18 |
| P2662R3 | pack indexing | Clang 19 |
| P2573R2 | `= delete("reason")` | Clang 19 |
| P2893R3 | variadic friends | Clang 20 |
| P2747R2 | constexpr placement new | Clang 20 |
| P1061R10 | structured bindings introducing a pack | Clang 21 |
| P2686R5 | constexpr structured bindings | No |
| P3068R6 | constexpr exceptions | No |
| P3074R7 | trivial unions | No |
| P2900 | contracts | No |
| P2996, P3394, P3293, P3491, P3096 | reflection | No |
| P1306R5 | expansion statements | Clang 23 (Partial) |
| P4101R1 | consteval-only values | No |

### 1.2 What the owner already builds

`YiRanMushroom/clang-p2996-builds` packages the fork's `p2996` branch:
- x86_64 Linux, built in an Ubuntu 20.04 container with clang, lld and libc++;
- x86_64 Windows mingw-w64 UCRT, cross-built with llvm-mingw;
- weekly cron plus manual dispatch;
- one release, `p2996-20261103-562409c794` (2026-11-25) [V].

The recipe works on any LLVM tree and can build our trunk-based tree. Once we have reflection, it also serves as a
reference compiler for comparing behaviour.

### 1.3 Trunk with the fork as reference vs building on the fork: honest assessment

| | Trunk (chosen) | Fork |
|---|---|---|
| Reflection work before token injection | 1.8–2.7 G, 27–41 agent-days (§2) | 8–15: P3068/P3560 exceptions (needed in both), P4101 (needed in both, or live with the type model), finishing `template for` |
| LLVM currency | Clang 24 trunk, rebase as we go | LLVM 21 (2025-07); a merge to trunk is itself a large job (about 69K commits; the fork touches `TreeTransform.h`, `SemaTemplate*`, `Parse*`, which upstream changes constantly) |
| Constant-evaluation speed (our 9.1x `println!` problem) | bytecode interpreter available: metafunctions are written for it from the start | classic evaluator only; ByteCode would need all 7.5K lines of `ExprConstantMeta.cpp` ported |
| Convergence with upstream | our R layer follows upstream's design (builtins, `Reflect`) and can be dropped piece by piece as upstream merges its own | diverges further every month |
| Risk | the R layer is a large implementation with its own bugs; possible duplicate effort with upstream contributors | stuck if the fork stalls; no route to upstream for token injection |
| Second-implementation argument for the paper | equally valid | equally valid |

**Assessment.**
- If the only goal were "token injection running in some Clang as soon as possible", the fork wins by about 3–4
  calendar weeks of agent work.
- For a tree that is maintained, gets faster constant evaluation, targets new platforms and can eventually meet
  upstream, trunk is right.
- The extra cost is mostly the R layer. That is mechanical porting with a working reference and two test suites
  (the fork's and ours), the kind of work agents do well.
- **Agree with the owner's direction.**

A cheap hedge (optional, decision D2): run phase-0 spike S1 (token sequences plus `queue_injection`) on the fork, where
reflection already works. That tests the token-injection design on Clang before the R layer is done. Because T0 is a
narrow interface, moving that code later is cheap.

**Licensing.**
- The fork is under the LLVM license: Apache-2.0 WITH LLVM-exception, "following the example of the upstream LLVM
  project" (`P2996.md` §License) [V]. Fork-only files carry "Copyright 2024/2025 Bloomberg Finance L.P." with the
  LLVM SPDX line (`ExprConstantMeta.cpp`, `MetaActions.h`, libc++ `<meta>`; 88 files in the parts cloned) [V].
- Porting their code into our trunk-based tree is permitted. Keep the copyright and SPDX headers on files and
  substantial code taken from them, and say in each commit message which fork commit or file a piece comes from.
- For anything later sent upstream: LLVM has no CLA, and contributions are under the same license. Code written by
  others should be upstreamed with their agreement and credit (`Co-authored-by:`), and the upstream reflection
  contributors already coordinate in the biweekly reflection meeting
  (https://discourse.llvm.org/t/dedicated-meeting-for-c-26-reflection/88927).
- Our repository's GPL-3.0-or-later can include Apache-2.0 code (compatible in that direction). Compiler code we
  write in the Clang tree should stay under the LLVM license, so that it stays upstreamable (decision D8).

---

## 2. Milestone C++26: what our design and library need

### 2.1 What our code actually uses

Counted over `support/`, `cppsyn/`, `metalib/src`, `examples/` (library) and the 450 GCC tests (`g++.dg/token-injection`,
`g++.dg/decorators`, `modules/token-*`) [V, grep]. Counts are numbers of files.

| Feature | Library files | Test files | Needed for |
|---|---:|---:|---|
| `std::meta` core: `members_of`, `bases_of`, `type_of`, `identifier_of`, `substitute`, `extract`, `reflect_constant(_array/_string)`, `data_member_spec`, traits, `source_location_of`, `parameters_of`, … (about 150 distinct `meta::` names in the library) | 38+ | most | everything |
| splices `[: :]` | 6 | 17 | entity tokens become splices; libraries |
| `access_context` | 21 | 88 | P2996R13 access-checked queries |
| consteval blocks `consteval { }` | 8 | 143 | **queue_injection is defined relative to them** |
| annotations `[[=x]]`, `annotations_of` | 15 / 8 | 51 | `annotate`, derive, decorators |
| `define_static_array/string` | 13 | 2 | library |
| `define_aggregate` | 3 | 1 | library, tests |
| `std::meta::exception`, `try`/`catch` in constant evaluation | 17 | 12 (22 with "exception") | metafunction errors, `support/derive.hpp`, metalib `handle.hpp`, mixin example |
| `throw` in consteval code | 12 | — | same |
| `template for` | 8 | 1 | library (metalib, support) |
| `constexpr_print_str` / `constexpr_warning_str` / `constexpr_error_str` (in our `<meta>`; `error_at` etc.) | via `<meta>` | 6 | compile-time diagnostics |
| user `static_assert` messages | 8 | — | already in trunk |
| `if consteval`, deducing `this`, concepts, `std::format`, constexpr `std::string`/`vector` | yes | — | already in trunk |
| P1061 binding packs, pack indexing, constexpr structured bindings, `= delete("…")`, contracts, `#embed`, `inplace_vector` | 0 | 0 | not needed (placeholder `_`: 2 tests, in trunk) |

So: **all of P2996 (with access contexts), P3394, P3289, P3491, `define_aggregate`, the iterating `template for`, and
constexpr exceptions with `std::meta::exception`** are required. P1061 and pack indexing are not used, and are
already in trunk anyway. P3096 parameter reflection is used (`parameters_of`, 23 tests).

### 2.2 The C++26 work items, with status and size

Agent-day estimates assume porting with the fork as a working reference, and writing builtins for both evaluators
(§5.13). Uncertainty ±50%.

| # | Item | Trunk | Fork | Work on trunk | Size (agent-days) |
|---|---|---|---|---|---|
| R1 | Reflection values for all entities: declarations, templates, namespaces, values, objects, base relationships, data member specs, annotations, parameters; `^^` on every operand; equality, hashing, printing; `info` as template argument (mangling `ItaniumMangle`, profile); serialization of `APValue::Reflection` | Null/Type only | yes | extend `ReflectionKind`, `ReflectionData`, `interp::Reflect`; port `Reflection.cpp`, parts of `SemaReflect.cpp` | 3–5 |
| R2 | Splices `[: r :]` in expressions, types (`typename [: :]`), namespaces, templates (`template [: :]<...>`), base specifiers, member access `obj.[: m :]`; dependent splices through `TreeTransform`; tokens `l_splice`/`r_splice`; `annot_splice` | none | yes | port `ParseReflect.cpp` (291 lines) plus the parse hooks (`ParseDecl`/`ParseDeclCXX`/`ParseExprCXX`/`ParseTentative`), `CXXSpliceExpr` and friends, `TreeTransform` | 4–6 |
| R3 | Metafunctions (about 200 in R13 plus 60 type traits) as `__builtin_meta_*`, in `ExprConstant.cpp` and `ByteCode/InterpBuiltin.cpp`; access contexts; the Sema callbacks they need (lookup, `substitute`, access checks; the fork's `MetaActions` shows which) | `is_type` | yes (`ExprConstantMeta.cpp`) | port the logic, re-shape as builtins, write both evaluators | 6–9 |
| R4 | `<meta>` | Clang resource header with `info` and `is_type` | libc++, 3,349 lines | port, adapt to builtins. Where it lives: upstream currently ships it as a Clang resource header (`clang/lib/Headers/meta`); follow that while upstream does, since a libc++ header would tie us to libc++ and a GCC-style library split is not settled upstream [U] | 1–2 |
| R5 | `define_aggregate` (P2996), `define_static_array/string/object` (P3491), `reflect_constant(_array/_string)` | none | yes | port `MetaActions::DefineAggregate` logic to Sema | 1–2 |
| R6 | Consteval blocks (P3289): `ConstevalBlockDecl`, parsing, evaluation, templates, serialization | open PR #188665 | yes | take the upstream PR if it lands; otherwise port | 0.5–1 |
| R7 | Annotations (P3394): `[[=expr]]`, `annotations_of`, `CXX26AnnotationAttr` | open PR #166287 | yes | take the upstream PR or port | 1 |
| R8 | P3096 parameter reflection, P3293 base splices | none | P3096 yes | port | 1 |
| R9 | Expansion statements: iterating form (`template for (auto x : range)` over constexpr ranges) | partial; #208877 open | partial | finish (upstream PR or our own) | 1–2 |
| R10 | Constexpr exceptions: P3068 (throw/catch in constant evaluation, both evaluators), P3378 constexpr `std::exception` types in libc++, P3560 `std::meta::exception` and metafunctions that throw | none | none | new implementation | 5–8 |
| R11 | P4101 consteval-only values (§3) | none | type model | new implementation, simpler than retrofitting | 1–2 |
| R12 | `constexpr_print_str` family (our `<meta>` uses GCC's builtin; the P2758 direction) | [U] | [U] | small builtin plus libc++ wrapper | 0.5 |
| R13 | Modules/PCH for all of the above | — | partial | serialization records per node | 1–2 |
| | **Total** | | | | **about 26–41** |

**Split into sub-milestones** (each one testable on its own with the fork's tests ported to trunk and our lit tests):
- **C26-a, "reflection core"**: R1, R2, R3 (the most used two-thirds of metafunctions), R4. Enough for most of
  `<meta>` and for our token-sequence values. About 14–20 agent-days.
- **C26-b, "generation"**: R5, R6, R7, R8. Enough for `queue_injection` (consteval blocks) and annotations. About
  4–6 agent-days.
- **C26-c, "errors and rules"**: R10, R11, R12, plus the rest of R3. About 7–11 agent-days.
- **C26-d**: R9, R13. About 2–4 agent-days.

Token-injection milestones T1–T3 can start after C26-b. C26-c is needed for the decorator and support-library tests
that catch exceptions.

**Tests for this milestone**:
- the fork's `clang/test/Reflection` (17 files) and its libc++ `test/std/experimental/reflection` tests (they exercise
  the whole `<meta>`; count [U]);
- upstream's own reflection tests as they land;
- GCC's `g++.dg/reflect/` tests (GCC trunk, mature; they convert to lit like ours);
- our library's tests (`support/tests`, metalib 24 tests).

### 2.3 Coordination with upstream

Upstream is implementing the same papers (open PRs above; biweekly meeting). Rules for the R layer:
1. Follow upstream's design (`__builtin_meta_*`, `ReflectionKind`, `interp::Reflect`), not the fork's
   `CXXMetafunctionExpr`/`MetaActions`, so that our pieces can be replaced by upstream's as they land.
2. Rebase often (weekly). When an upstream PR lands for something we have, drop ours and adapt T0.
3. Whether to send R pieces upstream is decision D7. It is good citizenship but costs review time.

---

## 3. Consteval-only types vs consteval-only values

### 3.1 What changed

**Type model** (P2996R13 as adopted at Sofia, 2025):
- A *type* is consteval-only if it is `std::meta::info` or contains one ([basic.types.general]/12).
- Expressions of such type are immediate-escalating and must be in immediate function contexts.
- Variables of such type must be `constexpr`, or must be in an immediate function context.
- Nothing of such type may reach code generation.

**Value model**, P4101R1 "Consteval-only Values for C++26" (Revzin, Dimov, Vandevoorde and Katz):
- Approved at Brno, June 2026: EWG forwarded "all non-null `meta::info` values are consteval-only" as a DR
  (8/11/5/1/0); CWG poll 17, "Accept as a Defect Report and apply P4101R1"; applied to the C++29 draft N5054 [V].
- Sources:
  - https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2026/p4101r1.html
  - Tracker: https://github.com/cplusplus/papers/issues/2672
  - Editors' report N5055
  - [expr.const.const] in https://github.com/cplusplus/draft/blob/main/source/expressions.tex
- P3603 ("Consteval-only Values and Consteval Variables") failed in EWG at Sofia (4/20/5/9/4) and was closed as
  superseded. Explicit `consteval` variables are future work for C++29 [V].

The rules:
- The type definition is removed.
- A **consteval-only value** is a non-null reflection, or a pointer or pointer-to-member to an immediate function or
  immediate object.
- An **immediate object** is an object whose complete object has a consteval-only constituent value, or a reference
  to an immediate object or function. It must be:
  - the object of a constexpr variable,
  - a template parameter object, or
  - transient within one core constant expression.
- Odr-uses of variables holding immediate objects must be in immediate function contexts.
- **Immediate escalation** ([expr.const.imm]) is triggered by:
  - an *immediate constant expression*: a glvalue referring to an immediate object or function, or a prvalue whose
    result object is an immediate object; or
  - an immediate invocation that is not a constant expression.
- Examples:
  - `std::meta::info i;` is valid, and so is a non-consteval `auto f(info x) { return x; }`.
  - `auto d = ^^int;` at namespace scope is ill-formed.
  - `constexpr auto b = ^^int;` and `C<^^int>()` are valid.
  - `std::vector<info>` is ill-formed only by its values.

### 3.2 What it means for a compiler

- **Escalation becomes value-dependent.** Whether an expression escalates depends on the *evaluated result*: a
  non-null `Reflection` `APValue` anywhere in it, or a pointer to an immediate entity. The compiler evaluates
  candidates and walks results instead of reading a type bit.
- **Where values may live.** The result of a constexpr initializer or template argument is walked once. Variables
  holding immediate objects are marked, and their odr-uses checked.
- **Null `info` reaches code generation**, so it needs a runtime representation. GCC uses a zero of an opaque type
  (`d91e9e992cf` "use OPAQUE_TYPE for std::meta::info", `rewrite_null_reflection`).
- **Discarded-value `^^int;` must still be diagnosed.** GCC stopped `convert_to_void` from discarding.
- **`bit_cast` of `info`** follows the "constexpr-unknown representation" rule.

### 3.3 (a) GCC and our fork

- Our base `871ec62eab3` (2026-11-22) contains `127bd0f4082` "c++/reflection: P4101, Consteval-only values
  [PR125820]" (authored 2026-08-04, committed 2026-09-13) and `d91e9e992cf`. **GCC at our base implements the
  value model** [V].
- **Our fork depends on neither model:**
  - `git diff 871ec62eab3 HEAD -- gcc/cp` never calls `consteval_only_p`. The `REFLECTION_TYPE_P` tests it adds
    are dispatch ("is this an `info`").
  - `token_sequence`, `token`, their iterators and `decorator_result` have only `consteval` members. Macros and
    decorators are `consteval` functions.
- Boundary cases, each checked:
  - `decorator_result::with_next` uses `reflect_constant` of a class with `info` members, which makes a template
    parameter object. That is valid in both models.
  - `at_runtime` injects tokens; entity tokens are names, not values.
  - The native interface passes 32-bit handles, and no `info` exists at run time.
  - metalib's run-time mode uses a facade, not `std::meta`.
- **(d) The GCC fork needs no change.** An optional test: a default-constructed `token_sequence` used outside an
  immediate context gets a diagnostic in both models (decision D6: whether an empty sequence should be the null
  reflection; recommended: no change).

### 3.4 (b) Clang

- **Trunk: neither model yet**, and only type reflections exist. P4101 is "No" [V].
- **clang-p2996: type model.** The type bit `ConstevalOnly` is computed in every `Type` constructor, and checked in
  about 10 places:
  - `SemaDecl.cpp:14528` (`err_decl_consteval_only_type`)
  - `SemaExpr.cpp` (`MarkExpressionAsImmediateEscalating`, `CheckForImmediateInvocation`)
  - `SemaInit.cpp:7774`
  - `ExprConstant.cpp:2428` (`note_consteval_only_smuggling`)
  - CodeGen (`err_runtime_consteval_only_type`)
- P4101R1 says Revzin prototyped the value model in a personal fork of clang-p2996 [U, not inspected]. It is worth
  reading as a second reference.

### 3.5 (c) Consequences

- **On trunk: implement P4101 directly** (R11). Do not port the fork's type bit. What to build:
  - a walk over `APValue` (and `interp::Pointer` for ByteCode) for non-null reflections and pointers to immediate
    entities;
  - a bit on `VarDecl` / `EvaluatedStmt` for "holds an immediate object", checked in `Sema::MarkDeclRefReferenced`;
  - escalation in `Sema::CheckForImmediateInvocation` / `MarkExpressionAsImmediateEscalating` by "immediate
    constant expression";
  - a CodeGen representation of null `info` (`CodeGenTypes::ConvertType` for the `MetaInfo` builtin type: pointer
    or integer zero);
  - keeping discarded-value expressions until checked (`Sema::IgnoredValueConversions`).

  Trunk's `info` support is young, so this is easier now than later.
- **For our design: nothing changes.** The rule for both compilers and the paper: **no non-consteval function takes
  or returns `token_sequence`, `token` or `decorator_result`**. Their specification must be valid under P4101 (the
  only model from C++26 on, as a DR).
- **Differences between GCC and our Clang**: none intended. Both implement P4101. Diagnostics wording may differ.

---

## 4. Layering: reflection, hooks, token-injection features

### 4.1 The layers

```
 T5 native interface   T6 modules   T7 token reflections (X1)
 T4 decorators + open-entity edits (remove, add_base, set_body, deferred completion)
 T3 templates (M6, dependent macro calls)
 T2 macros (M4, M5, M7, M8)
 T1 token sequences + injection (M1, M2, M3, immediate_injection)
 ------------------------------------------------------------------  T0: hook layer (named entry points)
 R  C++26 reflection on trunk (P2996, P3394, P3289, P3491, P1306, P3068/P3560, P4101)
 ------------------------------------------------------------------
 upstream Clang trunk
```

- **R knows nothing about T.** It is the code upstream will eventually have, and it may be replaced by upstream's
  code piece by piece.
- **T0** is the only place where T touches core files (`ExprConstant.cpp`, `InterpBuiltin.cpp`, `Parse*.cpp`,
  `Sema*.cpp`, `ASTWriter*.cpp`). Every hook is a one-line call guarded by `getLangOpts().TokenInjection`, into a
  function defined in T's own files.
- **T1–T7** live in their own files. Each depends on T0 and the layers below it, as drawn. Two exceptions:
  - T5 (native) depends only on T1;
  - T7 (token reflections) depends only on T0 and R.

The model is GCC's `constexpr.cc`, where token injection changed only a few hundred lines:
- a token-sequence value kind inside `info`;
- the entry for evaluating metafunction calls;
- getting a reflection from a declaration;
- the injection queue and its hand-over.

### 4.2 The T0 interface (the named entry points)

| # | Entry point | Where in R or Clang | Used by |
|---|---|---|---|
| H1 | `ReflectionKind::TokenSequence`, an extension kind whose `Operand` is a `const TokenSequence *` (ASTContext-allocated). R provides the kind enum, `ReflectionData`, `interp::Reflect`, `Profile`, printing; T1 provides `TokenSequence::profile/print/equals` called from those switches | `Reflection.h`, `APValue.cpp`, `ByteCode/Reflect.h` (one `case` each) | T1, all |
| H2 | **Builtin dispatch.** T's builtins are declared in `BuiltinsTokenInjection.td` (language `TOKEN_INJECTION_LANG`), and their evaluation is `bool evaluateTokenInjectionBuiltin(EvalInfo&/InterpState&, unsigned BuiltinID, ...)`. Called from the `default:` of `VisitBuiltinCallExpr` (`ExprConstant.cpp`) and of `InterpretBuiltin` (`ByteCode/InterpBuiltin.cpp`) | two `case` ranges | T1–T5 |
| H3 | Reflection ↔ declaration: `APValue makeDeclReflection(const Decl*)`, `const Decl *getReflectedDecl(const APValue&)`, also for types and namespaces. R's public helpers, not T's | `Reflection.h` | all |
| H4 | **Evaluation effects.** A per-outermost-evaluation `EvalEffects` sink owned by Sema (queue of injections, `at_runtime` statements, removals, base additions), handed over when the evaluation succeeds and dropped otherwise. R knows only an opaque `EvalEffects*` in `EvalInfo` / `InterpState` | `EvalInfo`, `InterpState`, `Expr::EvaluateAsConstantExpr` | T1, T4 |
| H5 | **Sema services for builtins** (lookup, building calls, `RequireCompleteType`, diagnostics at a location). R already needs a Sema callback interface for its own metafunctions (upstream will have one; the fork's is `MetaActions`); T adds a `TokenInjectionActions` sub-interface next to it | `ASTContext` pointer set by Sema | T1–T5 |
| H6 | **Parser hooks**: statement start, declaration start, member-declaration start, postfix expression, primary expression, after a consteval block, class member-specification end (before `ActOnFinishCXXMemberSpecification`), function definition before body, init-declarator before initializer. Each calls `TokenInjectionParser::onX(...)` (a friend class of `Parser`, defined in T's files) | `ParseStmt.cpp`, `ParseDecl.cpp`, `ParseDeclCXX.cpp`, `ParseExpr.cpp` | T1, T2, T4 |
| H7 | **Sema→Parser callback** for parsing tokens at instantiation and at deferred completion, modeled on `Sema::LateTemplateParser` (`Sema.h:1316`) | `Sema.h`, set in `Parser::Parser` | T3, T4 |
| H8 | **Class lifecycle hooks**: before completion (`ParseCXXMemberSpecification`), in `Sema::InstantiateClass` before `ActOnFinishCXXNonNestedClass`, in `Sema::RequireCompleteTypeImpl` (deferred completion), at end of TU | `Sema*.cpp` | T4 |
| H9 | **Use hooks**: `Sema::MarkFunctionReferenced`, `MarkVariableReferenced`, `DiagnoseUseOfDecl` (removed members) | `SemaExpr.cpp` | T4 |
| H10 | **Serialization**: an extension record kind for token sequences in `ASTWriter::AddAPValue` / reader, and one hook for per-decl extension state | `ASTWriter.cpp`, `ASTReader.cpp` | T6 |
| H11 | **Language options and driver flags**: one block in `LangOptions.def` (`TokenInjection`, `ProcMacro`, `TokenReflections`, `Decorators`, `MacroLookupLexical`) and one in `Options.td` | | all |

All core-file edits for T fit in about 300–600 lines. That matches the GCC fork's footprint in `constexpr.cc`, and it
is the part that conflicts on rebase. Everything else is in new files.

### 4.3 Proposed file layout in `clang/`

```
clang/include/clang/Basic/BuiltinsTokenInjection.td      T0/T1  builtin declarations
clang/include/clang/Basic/DiagnosticTokenInjectionKinds.td all   diagnostics (own .td, own component)
clang/include/clang/AST/TokenSequence.h                   T1     value: tokens, profile, print, equals
clang/include/clang/Sema/SemaTokenInjection.h             T0     a SemaBase subclass (like SemaOpenMP, SemaHLSL)
clang/include/clang/Parse/TokenInjectionParser.h          T0     friend of Parser: hook entry points
clang/lib/AST/TokenSequence.cpp                           T1
clang/lib/AST/ExprConstantTokens.cpp                      T1-T5  builtin evaluation, classic evaluator
clang/lib/AST/ByteCode/InterpBuiltinTokens.cpp            T1-T5  builtin evaluation, bytecode
clang/lib/Parse/ParseTokenSequence.cpp                    T1     ^^{ }, interpolators
clang/lib/Parse/ParseInjection.cpp                        T1     drain, scope re-entry, entity tokens
clang/lib/Parse/ParseMacroCall.cpp                        T2     name!(...), receivers, operator macros
clang/lib/Parse/ParseDecorator.cpp                        T4     @d
clang/lib/Sema/SemaTokenInjection.cpp                     T1     queue, hand-over, notes
clang/lib/Sema/SemaMacro.cpp                              T2/T3  macro calls, dependent calls, TreeTransform parts
clang/lib/Sema/SemaInjectTemplate.cpp                     T3     injection at instantiation
clang/lib/Sema/SemaDecorator.cpp                          T4     decorator runs, work queue, hooks
clang/lib/Sema/SemaOpenEntity.cpp                         T4     add_members, remove, add_base, set_body, set_initializer, deferred completion
clang/lib/Sema/SemaTokenReflection.cpp                    T7     body_tokens_of etc., token watcher
clang/lib/Sema/SemaNativeMacro.cpp                        T5     tin_api, DynamicLibrary
clang/lib/Serialization/ASTTokenInjection.cpp             T6
clang/test/TokenInjection/{values,inject,macros,templates,decorators,open-entity,reflections,native,modules}/
clang/lib/Headers/meta_token_injection/token_sequence.h   T1     (next to wherever <meta> lives, see R4;
clang/lib/Headers/meta_token_injection/decorator.h, ...   T4, T5   included by <meta> under -ftoken-injection)
contrib/token-injection/ (or llvm/utils/...)              T5     C header, C++ layer, CMake (from the GCC tree)
```

- `Sema` gets a `SemaTokenInjection &TokenInjection()` accessor, following upstream's split of `Sema` into
  `SemaBase` parts (`SemaOpenMP`, `SemaCUDA`, `SemaHLSL`, …), so that `Sema.h` gains one line instead of hundreds.
  This also limits rebuilds: changes stay in `SemaTokenInjection.h`, which is not included by all of Sema.
- New `Stmt`/`Expr`/`Decl` node kinds (dependent macro call, injected-statement placeholder) are unavoidable edits to
  `StmtNodes.td`, `DeclNodes.td`, `RecursiveASTVisitor.h`, `TreeTransform.h`, the serializers and `ItaniumMangle`.
  They belong to T0 and should be added in **one early commit**: these headers rebuild all of clang.

### 4.4 Commit series and branches

| Branch / series | Contents | Rebases onto |
|---|---|---|
| `r/p2996-core`, `r/splices`, `r/metafunctions`, `r/meta-header`, `r/consteval-blocks`, `r/annotations`, `r/define-aggregate`, `r/expansion-iterating`, `r/constexpr-exceptions`, `r/p4101` | one series per paper or area, each with its tests | trunk |
| `r/integration` | all R series merged | trunk |
| `t0/hooks` | T0 only: hook calls, node kinds, flags, empty entry points | `r/integration` |
| `t1/values-inject`, `t2/macros`, `t3/templates`, `t4/decorators`, `t4/open-entity`, `t5/native`, `t6/modules`, `t7/token-reflections` | one per feature group, new files plus their lit directory | `t0/hooks` (plus the T layers they need) |
| `ti/integration` | everything, for releases and benchmarks | |

- When upstream lands a reflection piece, the matching `r/*` series is dropped or reduced, and only T0 adapts.
- Each `t*` series builds and tests on its own (its lit directory plus `check-clang-sema` / `check-clang-parser`).

---

## 5. Mechanism by mechanism (token injection on Clang)

Legend: difficulty relative to the same item in GCC. **=** about the same, **+** harder, **−** easier. "Free" means
what Clang gives without work. Where the fork and trunk differ, the trunk design (§4) applies; the fork is named as a
reference.

### 5.1 Token storage and token sequence values (T1: M1, M2)

| GCC | Clang | |
|---|---|---|
| `TOKEN_SEQ` node owning a GC `vec<cp_token>` | `TokenSequence` allocated in `ASTContext` (never freed, as in GCC), holding `Token[]` plus scratch spellings | = |
| value = `REFLECT_EXPR` of kind `REFLECT_TOKENS` | `ReflectionKind::TokenSequence` with the pointer as `Operand` (H1), in both `APValue` and `interp::Reflect` | = |
| `token_sequence` and `token` are library classes with one `info` | same, libc++ `<meta>` | = |
| literal parsed by `cp_parser_token_sequence` | `ParseReflect.cpp` sees `tok::caretcaret` + `tok::l_brace`; `ConsumeAndStoreUntil(tok::r_brace, Toks)`. **Free**: balanced collection into `CachedTokens` | − |
| `\(e)`, `$name`, `${e}` | `\` lexes as `tok::unknown` when not a UCN (`Lexer.cpp`); `$` is an identifier character by default | = |
| value tokens: `CPP_PREPARSED_EXPR` | `tok::annot_primary_expr` holding an `Expr*`. **Free** | − |
| entity tokens rewritten in `cp_materialize_injection` | annotation tokens `annot_typename`, `annot_cxxscope`, `annot_template_id`, `annot_non_type`, and R's splice annotation. **Free** | − |
| synthesized tokens (`id`, `str_lit`, `tokenize`) | `Preprocessor::CreateString` (scratch buffer, gives a location); `tokenize` = raw `Lexer` over a scratch buffer (our lex-only rule) | = |
| string concatenation at parse time | Clang also concatenates in the parser (`ParseStringLiteralExpression`), so the GCC decision carries over | = |

### 5.2 Queue and drain (T1: M3, immediate_injection)

- **Queue.** In the `EvalEffects` sink (H4), handed over by `Expr::EvaluateAsConstantExpr` on success, dropped for
  failed or speculative evaluations (`checkingPotentialConstantExpression`, `EM_IgnoreSideEffects`).
- **Drain.** After the consteval block is evaluated (`Sema::ActOnConstevalBlockDeclaration`, R6), the parser hook
  enters the tokens with `Preprocessor::EnterTokenStream(ArrayRef<Token>, /*DisableMacroExpansion=*/true,
  /*IsReinject=*/true)` plus an `eof` sentinel with a unique data pointer, as `Parser::ParseLexedMethodDef` replays
  cached bodies. It then loops `ParseCXXClassMemberDeclaration` / `ParseStatementOrDeclaration` /
  `ParseExternalDeclaration` until the sentinel.
- **Namespace form** (`queue_injection(ns, seq)`, `define_outside`):
  - Use `Sema::ContextRAII` plus a rebuilt `Scope` chain, one `Scope` per enclosing namespace with `setEntity`, as
    `Sema::EnterDeclaratorContext` does. The fork's `DefineAggregate` builds a `Scope(ClassScope|DeclScope)` by
    hand (`SemaReflect.cpp:606`).
  - **Harder than GCC**: there is no `push_nested_namespace`.
- **Nested parser state.** There is one `Parser` object, so save and restore the state we disturb
  (`ParsingClassStack`, template depth, …), as the late-parse paths do. **+**
- **Notes.** Give injected tokens expansion locations (`SourceManager::createExpansionLoc`, one `FileID` per buffer),
  with a side table `FileID → {site, macro name, kind}`. `DiagnosticRenderer::emitMacroExpansions` prints the chain;
  a small change in `DiagnosticRenderer` prints our wording ("in expansion of macro 'name'", "in token sequence
  injected here", "in code queued by at_runtime here"). **−**

### 5.3 Constant evaluation speed

- Our `println!` benchmark spends 91% of its time in constant evaluation, at 9.1x the hand-written call; native
  code brings it to 1.1x (`bench/README.md`).
- On trunk, reflection is designed for both evaluators (`interp::Reflect`, `InterpBuiltin` cases), so our builtins
  can run in the bytecode interpreter.
- The interpreter is still off by default (`CLANG_USE_EXPERIMENTAL_CONST_INTERP=OFF`) [V]. Its speed on our
  generator code is unmeasured.
- Phase-0 spike S4 measures plain constexpr string processing, like `println!`'s, with trunk clang with and without
  `-fexperimental-new-constant-interpreter`, against GCC.

### 5.4 Macro calls (T2: M4, M5, M7, M8)

| GCC hook | Clang hook (H6) |
|---|---|
| `cp_parser_macro_call_p` lookahead | `NextToken()` / `GetLookAheadToken(n)` after `TryAnnotateCXXScopeToken`: identifier, `tok::exclaim`, then `(` `[` `{` |
| top of `cp_parser_statement` / `_declaration` / `_member_declaration` | top of `ParseStatementOrDeclarationAfterAttributes`, `ParseExternalDeclaration`, `ParseCXXClassMemberDeclaration` |
| expression position | `ParseCastExpression`, identifier case |
| receiver `expr.name!(...)` | `ParsePostfixExpressionSuffix`, `tok::period` / `tok::arrow` |
| template-id `name<...>!(` | after `annot_template_id` (`AnnotateTemplateIdToken`) |
| call and evaluate | `Sema::BuildCallExpr` + `EvaluateAsConstantExpr` |
| dependent receivers, rest-of-block deferral, stable mangling | new dependent node (`CXXDependentMacroCallExpr`, storing the tokens and, for deferral, the rest of the block) transformed in `TreeTransform`; expansion parsed through H7; a case in `ItaniumMangle.cpp` |

**=** for simple forms, **+** for dependent forms.

### 5.5 Decorators `@d` (T4)

- `Lexer.cpp:4479`: `@` is `tok::at` only with `LangOpts.ObjC`, otherwise `tok::unknown` [V]. Lex it as `tok::at`
  under `LangOpts.Decorators` too.
- Decorators (`@name`, `@(expr)`, `@m{...}`) are not available in Objective-C or Objective-C++ modes (owner decision): `tok::at` keeps its ObjC meaning there, and nothing is disambiguated.
- Hooks:

  | GCC | Clang |
  |---|---|
  | `cp_decorated_class_closing` | `ParseCXXMemberSpecification`, after `}`, before `ActOnFinishCXXMemberSpecification` |
  | function: after `start_function`, before the body | `ParseFunctionDefinition`, after `ActOnStartOfFunctionDef` |
  | variable: before the initializer | `ParseDeclarationAfterDeclaratorAndAttributes`, before `ParseInitializer` |
  | per specialization, `instantiate_class_template` | `Sema::InstantiateClass`, before `ActOnFinishCXXNonNestedClass` |
  | `cp_decorated_spec_used` (four places) | `Sema::MarkFunctionReferenced` / `MarkVariableReferenced` (one place) + explicit instantiation |

  **=**.

### 5.6 Injection at instantiation (T3: M6)

- The precedent is `-fdelayed-template-parsing`: Sema calls `LateTemplateParser` (`Sema.h:1316`) from
  `InstantiateFunctionDefinition`, and `Parser::ParseLateTemplatedFuncDef` re-enters scopes and parses stored
  tokens.
- Our H7 callback does the same, plus binding template parameter names to arguments in a `DeclScope` (new code: Clang
  re-enters *parameters*, we need *arguments*).
- Statements injected into a function template instantiation are spliced into the `CompoundStmt` that
  `TreeTransform::TransformCompoundStmt` builds.
- **+**. Riskiest piece; spike S2.

### 5.7 Open-class edits (T4: add_members, remove, add_base, annotate)

| Operation | Clang | Difficulty |
|---|---|---|
| members_of / bases_of on a class being defined | R's `members_of` must accept `isBeingDefined()` classes under `-ftoken-injection` (P4380 §2.4) | = |
| `add_members` | before `ActOnFinishCXXMemberSpecification`, enter tokens and continue the member loop | − |
| `remove` | `DeclContext::removeDecl` exists (`DeclBase.cpp:1747`; it unlinks the decl chain and `StoredDeclsMap`). Also needed: skip removed `LexedMethod`s in the late-parse lists; `IdResolver.RemoveDecl` for the class `Scope`; a `RemovedAttr` checked in `DiagnoseUseOfDecl`. **New**: `CXXRecordDecl::recomputeDefinitionData()`. Clang updates `DefinitionData` incrementally in `addedMember` and has no "subtract", so reset it, call `setBases` again, replay `addedMember` for the remaining decls, and drop lazily declared implicit members | + |
| `add_base` | `CXXRecordDecl::setBases` may be called again (it deallocates the old array, `DeclCXX.cpp:199`). Its flags only accumulate, so after any removal go through `recomputeDefinitionData`. `CXXBaseSpecifier`s are values, so GCC's binfo-identity surgery is not needed | = |
| `annotate` / `remove(annotation)` | `CXX26AnnotationAttr` (R7); removal is `Decl::dropAttr` of that instance; identity is the `Attr*` | − |
| work queue, on_class_completing, on_derived, freeze | Sema data per `CXXRecordDecl`, run at the H8 hook | = |

**What Clang's architecture forbids**: changing a decl after something has cached a derived fact, such as record
layout (`getASTRecordLayout` asserts completeness, `RecordLayoutBuilder.cpp:3392`), vtable layout, or triviality
used by an earlier overload resolution. Our freeze rule matches this exactly:
- additions after completion (non-virtual functions, static members, nested types, aliases, hidden friends) are fine.
  Clang already adds implicit members to complete classes (`DeclareImplicitCopyConstructor`);
- removals and layout changes after completion are errors.

### 5.8 Deferred class completion (T4)

- **Hook.** `Sema::RequireCompleteTypeImpl` (`SemaType.cpp:9383`) already completes LLDB's lazy tags through
  `ExternalASTSource::CompleteType` and instantiates class template specializations on first need. A deferred class
  is a third case: at `}`, run the decorators and the work queue, mark the record pending, and complete it in
  `RequireCompleteTypeImpl`, `isCompleteType` and at end of TU.
- **Harder than GCC:**
  - direct reads of `isCompleteDefinition()` / `Type::isIncompleteType()` that bypass Sema must be audited;
  - a third state is needed besides `isBeingDefined()`: lookup works, and `sizeof` *triggers* completion;
  - Clang parses member bodies right after `ActOnFinishCXXMemberSpecification`, inside the parser's `ParsingClass`.
    Deferring means keeping the cached tokens alive and running the late parse via H7 at completion.
- **++**. Spike S3. Fallback (decision D5): complete at `}` and allow only additions afterwards.

### 5.9 set_body, set_initializer (T4)

- In-class member functions: swap `LexedMethod::Toks` while the class is open.
- Out-of-class definitions: `SkipFunctionBody` and enter the new tokens.
- Templates: `LateParsedTemplate` storage.
- Variables and NSDMIs: replace the tokens before `ParseInitializer` or in `LateParsedMemberInitializer`.

**−** overall.

### 5.10 Modules and PCH (T6)

- `ASTWriter::AddToken` / `readToken` already serialize tokens, including some annotation tokens, for late-parsed
  templates (`ASTWriter.cpp:5260`). Add cases for `annot_primary_expr`, `annot_typename`, `annot_cxxscope`, entity
  tokens, and scratch spellings.
- Token sequences go in `AddAPValue` (H10).
- Mutated classes are written in their final state.
- Additions to a class imported from a module need a declaration-update record (like `AddedCXXImplicitMember`).
  **+** for that item.
- New node kinds are the usual boilerplate.
- Rejecting `module`/`import` in injected tokens is easy: check the injection depth in `Parser::ParseModuleDecl` /
  the import path.

### 5.11 Native interface (T5)

- The C header, C++ layer, wire types and CMake are compiler-independent and move over unchanged.
- Loading: `llvm::sys::DynamicLibrary::getPermanentLibrary` / `getLibrarySymbol`. Clang plugins are not needed.
- `native_session` moves to `SemaNativeMacro.cpp`.
- **=**, about 1 agent-day.

### 5.12 Token reflections (T7: X1), X5, M10

- **X1.** Clang has no whole-TU token buffer. `Preprocessor::setTokenWatcher` (`Preprocessor.h:1340`; used by
  `syntax::TokenCollector`) records every token after macro expansion. Ranges are recorded at the same points as in
  GCC (`ParseParameterDeclarationClause`, NSDMIs, `ParseFunctionStatementBody`, `ParseConstructorInitializer`).
  Memory is about one `Token` (24 bytes) per token, as in GCC. **=**
- **X5** (constructor splices): `BuildCXXNew` / `BuildCXXConstructExpr` with a spliced constructor. **=**
- **M10** (cloning): emit declaration heads as tokens with annotation tokens for types. **=**

### 5.13 Summary

| Area | Difficulty vs GCC |
|---|---|
| values, literals, interpolation | = / − |
| queue and injection | = (namespace re-entry +) |
| macros | = (dependent forms +) |
| templates (M6) | + |
| decorators | = |
| remove | + (DefinitionData recompute) |
| add_base | = |
| deferred completion | ++ |
| set_body / set_initializer | − |
| token reflections | = |
| modules | = / + |
| native | = |
| diagnostics | − |
| both evaluators for every builtin | + (about 30% more evaluator work; decision D3) |

---

## 6. Difficulty, pitfalls and performance risks

Confidence marks: **H** high (checked in source or our records), **M** medium (reasoned from Clang's architecture,
not tried), **L** low (an educated guess; measure first).

### 6.1 What the GCC history says the cost was

**Known issues.** `KNOWN_ISSUES.md` has 369 numbers. 281 of them have a bold title; I classified those by title,
reading the full text where a title was unclear. The rough classes, with what happens to each in the port:

| Class of problem (examples) | About how many | In the Clang port |
|---|---:|---|
| **Where and how macro calls are recognized**: statement vs expression decided by one token (63), receiver forms (62, 65, 67), operator form and tentative parsing (75, 76, 108), `a < b > !(c)` (78), template-id and qualified forms (79, 83, 86, 243), bracketless calls (185), fixed recognition places (178) | 40 | **Same problems, but the decisions are made.** The rules are written down, and the tests pin them. The code has to be re-done against Clang's parser, but nobody has to re-decide what `a < b > !(c)` means. Clang's tentative parser (`ParseTentative.cpp`) is a different trap, see §6.2 P5 |
| **Templates and two-phase lookup**: type-dependent calls looked up only at instantiation (71), packs not visible in injected tokens (72, 111), not SFINAE-friendly (73, 113), deferred regions (183, 184, 222–227), names bound, not hygienic (117), point of instantiation (116), fold steps (250) | 30 | Same semantics, re-implemented through the Sema→Parser callback. Clang is *stricter* about two-phase lookup than GCC (H), so the "deferred region is template code" rule (`typename` optional in a region, `template` not; 224) will show more diagnostics. Some of these issues come back as is |
| **Decorator prototypes, `redefine`, `class(metafn)`, void decorators, structured results with replacement**: 189, 190, 204, 240, 276, 278, 294–322 (most) | 25–30 | **Gone.** The design was replaced by decorators on the open entity (decision of 2026-12-02 "层次 A") |
| **Open-entity edits**: open-class queries (328), no rollback (330), round limit (331), add_base lookups (335), removal corners (343–352), set_body and set_initializer (362–369) | 30 | Same semantics; mechanics are **harder** in Clang for removal (DefinitionData) and deferred completion, **easier** for bases (no binfo identity) and bodies (cached tokens) |
| **Native interface**: 163–176, 202, 203, 262–274, 323–327 | 30 | Mostly **compiler-independent**: the C header, wire types and Windows packaging carry over. The compiler side (`native_session`) is about 1 day |
| **Token fidelity and lexing**: `#pragma` in literals (2, 37, 144), macros named `id` (3, 20), bracket scanners (4), wide strings (9, 11), `tokenize` (13), in-place `$name` rewriting (19), string concatenation (35), value tokens (43), tokens are GCC's (145), lex-only text (201, 215) | 20 | **Mostly the same.** Clang's `Token` keeps flags (`LeadingSpace`, `StartOfLine`) and the literal data pointer, so spelling fidelity is *better* (H). `$name` rewriting is avoidable: Clang annotation tokens replace tokens without mutating a shared buffer |
| **GC rooting** (1, 25, 41, 150) | 4 (and a lot of debugging time: "collection effectively off" during development) | **Gone as a class** (H): Clang never collects; `ASTContext` is a bump allocator. It is replaced by a memory-growth question, §6.3 |
| **Locations and diagnostics**: diagnostics pointing into `<meta>` (7, 24, 260), the caller's name (31), notes on every diagnostic (32), marked locations (212), notes lost in regions (222), diagnostics at a token in a template (273) | 10 | **Easier** (M): Clang's expansion locations and `DiagnosticRenderer` give the chain. Pointing at the user's call instead of `<meta>` is the same work (the evaluator's call stack) |
| **Mangling and modules**: 6, 136, 155, 159, 173, 189, 256–259, 303, 310 | 11 | Same work. Modules are worth more in Clang: **clangd's preamble is a PCH**, so serialization is needed for editor support, not only for modules (§6.2 P10) |
| **Performance**: `token_sequence` slow by design (21), linear search of buffers (33), never memoized (53), library loops (55), lookup cost (91), stores (97), extra tentative parse (108), extra parse per decorated declaration (313), CMI size (258) | 10 | See §6.3. Some are cheaper in Clang (annotation tokens instead of re-parsing), some more dangerous (memory never freed, a lower constexpr step limit) |
| Process (blessed negative tests 59, not tested 119/125/139) | 5 | Same |

**Design rework.** `recon/milestones-r1.md` records about ten designs that were implemented and then replaced:
- `class(metafn)` → `@` decorators with prototypes and `redefine` → decorators on the open entity;
- macro expansion as a "complete unit" → splicing;
- receiver lookup "member first" → `!` matches macros only;
- `lift` → multi-level interpolation `\^(...)`;
- void decorators → every decorator returns `decorator_result`;
- `stringize` → `display_string_of` / `source_text_of`;
- the instantiation-order rule → partial specializations plus `annotate`;
- `deannotate` → `remove`;
- "freeze at `}`" → deferred completion.

By the volume of notes and issues, roughly 30–40% of the GCC effort went into designs that were later replaced, or
into the redesign itself (M). None of that is repeated. That is the main reason the token-injection part (T1–T7) is
estimated at 0.75–1.25 G (§0.1), despite Clang friction.

### 6.2 Per-feature difficulty and pitfalls

#### Difficulty compared with GCC

| Feature | GCC experience | Clang vs GCC | Why | Conf. |
|---|---|---|---|---|
| Token sequence values, literals, interpolation | stable since M2; 25 issues | **easier** | annotation tokens (`annot_primary_expr`, `annot_typename`) replace `CPP_PREPARSED_EXPR` and the `decltype` trick (27); `ConsumeAndStoreUntil` balances brackets; no GC | H |
| Queue and injection (M3) | stable; namespace-form crash under GC (notes M3) | **same** | namespace re-entry is harder (no `push_nested_namespace`); no GC crash class | M |
| Raw-token macros, receivers, operator macros | the most-reworked area; 50+ issues | **same, much less design** | rules fixed; Clang's tentative parser needs its own rules (P5); annotation tokens give the parse cache for free | M |
| Templates (M6), dependent macro calls, deferral | 30 issues, several hard (packs, SFINAE) | **harder** | Sema→Parser callback; Clang's stricter two-phase lookup; `-fdelayed-template-parsing` machinery is MS-oriented and less exercised on Linux | M |
| Decorators on the open entity | redesigned three times | **same or easier** | hooks are fewer (`MarkFunctionReferenced` instead of four places); no prototypes | M |
| `remove` | 11 issues in one day | **harder** | `DefinitionData` is incremental; Sema caches (P7) | H for the mechanism, M for size |
| `add_base` | binfo surgery | **easier** | `CXXBaseSpecifier` are values; `setBases` can be called again (but see P7) | H |
| `set_body`, `set_initializer` | 8 issues | **easier** | bodies and NSDMIs are already `CachedTokens` | H |
| Deferred completion | in progress | **harder** | completeness is read directly in many places; late parse inside `ParsingClass` | M |
| Token reflections (X1) | 22 issues | **same** | `setTokenWatcher` instead of the pristine buffer; recording sites differ | M |
| Modules/PCH | 4 + 11 issues | **same, more important** | ASTWriter boilerplate; clangd needs it | M |
| Native interface | 30 issues, mostly API and packaging | **easier** | carried over | H |
| Constant-evaluation builtins | one evaluator | **harder (+30%)** | two evaluators on trunk (D3) | H |

#### Pitfalls: which come back, which do not, and which are new

**P1. Token copies and locations in expansions** (comes back, but cheaper; M).
- In GCC, the main remaining per-call cost of a receiver macro is `cp_materialize_injection` making a marked
  location for every expanded token: about 36K of about 45K extra instructions per call (IMPLEMENTATION_NOTES
  "Macro call performance").
- In Clang, an expansion `SLocEntry` covers a *run* of consecutive tokens. `TokenLexer` merges tokens that are
  consecutive in their spelling into one entry (`updateConsecutiveMacroArgTokens`, `TokenLexer.cpp:1038`). The
  tokens of one `^^{ ... }` literal are consecutive in the source except at interpolations. So one injection costs
  "number of runs" entries, not "number of tokens": typically 1–5 per call.
- **Design rule**: create expansion locations per run, never per token.

**P2. `SourceLocation` space** (new; M).
- Clang locations are 32-bit (`SourceLocation::UIntTy = uint32_t`), with one bit for macro IDs, so about 2 GB of
  offset space is shared by all files and expansions of a TU. Exhausting it is fatal ("ran out of source
  locations", `err_sloc_space_too_large`) [H].
- An expansion entry consumes as much offset space as its length in characters. With per-run entries, 10^6 injected
  tokens of about 6 characters is about 6 MB: harmless.
- The danger is per-token entries with padding, or re-expanding the same long receiver many times (chains re-expand
  the receiver each stage, `inc!` ×8). A chain of 8 on a 100-token receiver, called 10^5 times, is about
  8 × 100 × 10^5 × 6 B ≈ 480 MB of location space: within the limit, but a quarter of it (L).
- Measure in the spike (S6 below). If it is a problem, injected tokens copied unchanged from an earlier expansion
  can keep their existing expansion locations (Clang allows nested expansions) instead of getting new ones.

**P3. Parsing saved tokens elsewhere, with template parameters bound** (comes back; M).
- The GCC approach (bind names to arguments, parse as non-dependent code) works in Clang through H7. It gives up
  two-phase lookup for injected tokens exactly as in GCC; that is a property of the design, not the compiler.
- Clang adds two traps:
  - the parser state to save and restore is larger and scattered (`ParsingClassStack`, `TemplateParameterDepth`,
    `ParenCount`/`BracketCount`, `ScopeCache`, `TentativelyDeclaredIdentifiers`, …);
  - Clang's `Sema` keeps per-function state (`FunctionScopes`, `ExprEvalContexts`, `CurContext`) that an
    instantiation-time parse must push and pop consistently. `Sema::InstantiatingTemplate` and
    `ContextRAII` help, but there is no single "save everything" helper.

**P4. Mutating a class before completion** (comes back, different shape; H).
- Member lookup: Clang's `StoredDeclsMap` is updated by `addDecl` / `removeDecl` (H). Unqualified lookup inside the
  class goes through `Scope`s and `IdResolver`, which must be updated too.
- Special-member flags: `DefinitionData` bits (`UserDeclaredSpecialMembers`, `DeclaredNonTrivialSpecialMembers`,
  `HasTrivialSpecialMembers`, aggregate, polymorphic, …) are set in `CXXRecordDecl::addedMember` and are not
  recomputable by subtraction. Write `recomputeDefinitionData()` (§5.7).
- Bases and vtables: nothing is laid out before completion, so open-class base changes are safe. After completion
  they are errors (our rule).
- After completion, adding non-layout members (non-virtual functions, static members, nested types, aliases, hidden
  friends) matches what Clang does for implicit members (H). Any cached `LookupResult`/overload results computed
  earlier stay as they were. That is the user-accepted "earlier code keeps its meaning" rule.

**P5. Clang's tentative parser** (new; M).
- Statement-vs-declaration disambiguation (`isCXXDeclarationStatement`, `isCXXSimpleDeclaration`,
  `TryParseDeclarationSpecifier`) runs over raw tokens without Sema actions. It will meet `name ! (` and must
  classify it without evaluating the macro: the GCC issues 63, 76 and 108 in a new form.
- The Clang-native answer: expand once, then **replace the call tokens by an annotation token holding the
  expansion** (`annot_macro_expansion`, like `annot_template_id`). Backtracking keeps annotations, so the macro is
  never evaluated twice. That is GCC's parse cache (KNOWN_ISSUES 95) for free.

**P6. Stateful constant evaluation vs caching and re-evaluation** (comes back, different shape; M–H).
- In GCC, calls taking token sequences are never memoized, and stateful builtins set `state_dependent` so the caller
  is not cached (KNOWN_ISSUES 53, `cxx_eval_queue_injection`).
- Clang's classic evaluator **does not memoize calls at all**, so that problem disappears. Clang's caches are
  elsewhere:
  - `EvaluatedStmt` caches a variable's initializer value (`VarDecl::evaluateValue`). That is correct for constexpr
    variables; stateful builtins are refused there anyway (only consteval blocks, decorators and macros may use
    them).
  - `ConstantExpr` stores the result of an immediate invocation (`ConstantExpr::getAPValueResult`), so a consteval
    call is evaluated once per occurrence. That is right, and per instantiation it is re-built by `TreeTransform`.
  - The bytecode interpreter caches **compiled functions** (`interp::Program`, per `FunctionDecl`), not results.
    Builtins run each time, so state is fine. But a function compiled before `set_body` or `remove` would be stale.
    Our rules forbid both on functions that can already have been evaluated (open functions have no body; removed
    members cannot be used), so a debug assertion suffices.
  - Template instantiation is memoized by design (per-specialization decorators run once).
- **The new trap is re-evaluation, not caching (H).**
  - Clang often evaluates an expression again after a failure, to collect notes for the diagnostic
    (`Expr::isCXX11ConstantExpr` after `EvaluateAsConstantExpr`; `Sema::VerifyIntegerConstantExpression`).
  - It also evaluates speculatively in warnings (`CheckArrayAccess`, `-Wtautological-*`, `EvaluateForOverflow`,
    `isPotentialConstantExpr` of every constexpr function definition).
  - GCC applies `annotate` and `remove` directly during evaluation (`cxx_eval_annotate`). In Clang, a mutation done
    during an evaluation that is then repeated would be applied twice. One done during a speculative evaluation
    would be applied at all.
  - **Design rule: every effect (injection, annotate, remove, add_base, at_runtime) goes into the H4 `EvalEffects`
    sink and is applied only when the outermost evaluation succeeds.** Stateful builtins fail in speculative modes
    (`EvalInfo::checkingPotentialConstantExpression()`, `EM_IgnoreSideEffects`; ByteCode
    `InterpState::checkingPotentialConstantExpression`).
  - This differs from GCC, where "changes take effect at once, visible immediately" (owner decision 2026-12-02).
    Within one evaluation, later reads must see earlier effects. So the sink must also answer queries
    (`annotations_of`, `members_of`, `is_open`) as "applied state + pending effects". **This is a real
    implementation complication (M).** An alternative is to apply at once and *undo* on failure (a journal); that is
    simpler to read but harder to make complete.

**P7. Structural difficulties of Clang's AST** (new; H for the facts, M for the cost).
- Removing a `Decl`: `DeclContext::removeDecl` exists, but only for decls whose lexical context is that context; it
  is O(n) on the decl chain. Redeclarations of namespace-scope functions (remove-2) need every redeclaration
  handled. Our rule limits removal to the first declaration while its own decorator runs, so there is one.
- `setBases` after `setBases`: it deallocates and rebuilds the array, but the flags it sets only accumulate.
- `DefinitionData` is shared between redeclarations of a class (`DefinitionData` pointer on every redecl). Mutating
  it is visible through all of them, which is right.
- Sema caches that must be invalidated on mutation of an open class:
  - `Sema::SpecialMemberCache` (`Sema.h:9600`, keyed by record and kind);
  - lazily declared implicit members (`NeedsImplicitDefaultConstructor` etc.; `DeclareImplicit*` adds them on
    lookup);
  - `CXXRecordDecl::getVisibleConversionFunctions` (`VisibleConversions`, computed lazily);
  - `ASTContext` record layout cache (only after completion, so not affected);
  - `ASTContext::KeyFunctions`.

**P8. Memory and ownership of token buffers** (changes class; M).
- GCC: GC roots, a crash class, and growth bounded by collection.
- Clang: `ASTContext` allocation is never freed. **Intermediate sequences built during constant evaluation** (for
  example `ts += ...` in a loop, or `println!`-style processing building sequences token by token) would all stay
  allocated until the end of the TU. Growth is O(total intermediate size), which for a loop of `+=` is O(n²).
- Design rule:
  - sequences created during an evaluation live in an evaluation-local arena owned by `EvalInfo` / `InterpState`;
  - those that escape (the outermost result, queued injections, constexpr variable values, template arguments) are
    copied once into the `ASTContext`;
  - or `TokenSequence` is reference-counted (`llvm::RefCountedBase`), with `APValue` holding a reference. Clang's
    `APValue` already owns heap data for arrays and structs and frees it, so a ref-counted payload fits.
- GCC's "token sequence stores" (in-place append, KNOWN_ISSUES 97) carry over.

**P9. Modules/PCH of token sequences and mutated declarations** (comes back; M).
- `ASTWriter` writes the final state of a decl.
- Our mutations happen before completion, and a class read back from a PCH or module is complete, so only
  additions after completion need update records (as `AddedCXXImplicitMember`).
- Lazily loaded members (`ExternalASTSource`, `hasExternalLexicalStorage`) of an imported class that we then add to:
  the lookup table merges local additions with external ones; this is how implicit members already work (M).
- Removing members of an imported class is impossible by our rules (complete).
- Token sequences referencing declarations by pointer (entity tokens, `annot_*`) need `DeclID`-based serialization.

**P10. Tooling** (new; M–L).
- clangd, clang-tidy, libTooling, AST matchers: each token location must be a file location or an expansion
  location.
- Injected tokens with expansion locations whose spelling is in the source (literal tokens) or in scratch space
  (synthesized tokens, as for `##`) satisfy `SourceManager` invariants. Tools already cope with scratch spellings.
- But `syntax::TokenBuffer` (clangd: selection, semantic highlighting, rename) reconstructs expansions from
  preprocessor callbacks. Tokens entered with `EnterTokenStream(..., IsReinject=true)` are not reported to the
  token watcher (`Preprocessor.cpp:1098`), so its mapping from expanded to spelled tokens will not know our
  expansions. Expect wrong or missing results inside expansions, and possibly assertions in debug builds of clangd.
- AST matchers and clang-tidy see ordinary AST nodes and should work; fix-its inside expansions are suppressed as
  for macros.
- **clangd needs PCH serialization (P9) to work at all** on files whose headers contain consteval blocks,
  decorators or macro definitions with state.
- Treat tooling as a later phase, with one smoke test (clangd on an example) in validation.

**P11. `@` in C++** (H). `@` lexes as `tok::unknown` outside ObjC modes (`Lexer.cpp:4479`), so it is free for decorators. Objective-C and Objective-C++ are out of scope (owner decision).

**P12. Constexpr limits** (new; H).
- Clang's default `-fconstexpr-steps` is 1,048,576 (`LangOptions.def:395`).
- GCC's `-fconstexpr-ops-limit` defaults to 33,554,432 (`c.opt:1912`), and its operations are finer-grained than
  Clang's steps.
- Generator-heavy code (`println!`, `support/token_injection.hpp`, which costs 1.9 s in GCC) may hit Clang's limit.
  Either raise the default under `-ftoken-injection`, or document `-fconstexpr-steps=`.

**P13. Clang is stricter by default** (new; M). More `-Werror`-able warnings, stricter two-phase lookup, and
different diagnostics for the same errors. Converted tests need per-compiler expectations where the underlying C++
diagnostic, not ours, is checked.

### 6.3 What could be very slow, and what should be fast

Our measurements (GCC, `bench/README.md`, release build, user+sys per item):

| Workload | GCC: feature vs hand-written | Where the time goes |
|---|---|---|
| 3a `sq!` | 1.4–1.5x; +0.03 ms per call | parsing |
| 3b receiver chain of 8 | 5x; about 28 µs per stage | materialization (locations) + parsing |
| 3c `println!` | **9.1x; +5.6 ms per call; 91% constant evaluation** | evaluation of string loops |
| 3c native | 1.1x | |
| 1 accessors (decorators) | 1.3x | code generation |
| 5 token reflections, wrap bodies | 2.3–3.2x | evaluation 25%, re-parse |
| 7 derive hash | 1.0–1.1x | |
| `#include <meta>` | 0.33 s / 97 MB | |
| `support/token_injection.hpp` | 1.9 s / 316 MB | |

| Area | In Clang with the planned model | Confidence |
|---|---|---|
| **Constant evaluation of macro bodies and metafunctions** | **Risky.** The fork evaluates reflection only in the classic `ExprConstant.cpp`. Trunk has reflection in both evaluators (`interp::Reflect`, `InterpBuiltin` cases for `__builtin_meta_*`). The classic evaluator does not memoize and copies `APValue` arrays and structs on lvalue-to-rvalue conversions. String-heavy constexpr code (`std::string`, `std::vector` of tokens) is where it is known to be slow, so `println!`-style macros could be *slower* than GCC's 5.6 ms. The bytecode interpreter is designed for exactly this, but is off by default and its speed on our code is unknown. To make token sequences work in ByteCode: H1 in `interp::Reflect` (a kind plus pointer), our builtins in `InterpBuiltin.cpp` (reading and writing `Pointer`s to `token_sequence` objects), P8's arena in `InterpState`, and constexpr exceptions (R10) in ByteCode too | L (speed), H (what is needed) |
| **Per-call macro overhead** (3a, 3b) | **Should be faster than GCC.** No per-token marked locations (P1); annotation tokens instead of re-parsing operands (P5); replaying `Token` arrays (`EnterTokenStream`) instead of copying `cp_token`s. Expect the 3b overhead (5x) to drop | M |
| **Re-lexing vs replaying** | We replay token arrays, as GCC does. Re-lexing happens only for `tokenize` and lex-only text (scratch-buffer `Lexer`), which is cheap | H |
| **`SourceLocation` space and `SourceManager` cost** | fine with per-run expansion entries (P2); `SLocEntry` memory is about 24–40 bytes per entry | M |
| **`<meta>` and header cost** | Clang parses headers faster than GCC in general, but upstream `<meta>` is tiny today and ours will be about 4.5K lines (fork 3.3K + ours 1.2K). The 1.9 s of `support/token_injection.hpp` is mostly evaluation (consteval blocks at namespace scope), not parsing [U]; on the classic evaluator it could be worse | L |
| **Per-specialization decorators and instantiation** | instantiation cost is comparable; decorator cost is evaluation (row 1) | M |
| **Memory** | intermediate sequences never freed unless P8's rule is followed. With it, comparable to GCC (+30–130% per item vs hand-written in GCC) | M |
| **Modules/CMI size** | GCC issue 258 (CMI size with `-fproc-macro`) will recur in PCH form; clangd preambles grow | L |

### 6.4 What to measure early with a throwaway prototype

These go into phase 0, before committing to the design of T0 and T1.

| Spike | What | Where | Decides |
|---|---|---|---|
| S4 (evaluator speed) | `println!`'s string processing as plain constexpr code (no reflection: `std::string`, `std::vector`, loops over chars), at 100/1,000 calls: GCC vs trunk clang classic vs trunk clang `-fexperimental-new-constant-interpreter` (system clang 18 can give a first number today, but its ByteCode is old) | any clang | D3; whether T builtins go bytecode-first |
| S6 (expansion cost) | a minimal `EnterTokenStream` replay of N-token sequences with per-run expansion locations, 10^4–10^5 times; measure time, `SourceManager` offset use (`SourceManager::getNextLocalOffset`), memory | fork or trunk, a throwaway patch | P1, P2 design |
| S7 (memory) | build a sequence by `+=` in a loop of 10^4 inside a consteval function, 100 times; peak RSS with `ASTContext` allocation vs an evaluation arena | fork (reflection works there) | P8 design |
| S8 (re-evaluation) | count evaluations of a consteval block and of a consteval call in: success, failure with notes, template instantiation, `if constexpr`, default arguments, speculative warning paths | any clang, a counter in a test builtin | P6: sink vs journal |
| S2, S3 | as in §8.1 (Sema→Parser callback; completeness audit) | trunk | T3, T4, D5 |

Not verified in this document: the speed of either Clang evaluator on our workloads; the location-space figures
(derived from the representation, not measured); clangd's behaviour on injected tokens; Clang header-parse speed
for our `<meta>`. Each has a spike above.

---

## 7. What carries over unchanged

### 7.1 Tests

- 450 files (`token-injection` 333, `decorators` 117) plus 17 `modules/token-*`, giving about 2,450 PASS lines. The
  "about 2500" in the brief counts PASS lines, not files.
- Directives over the 450 files: `dg-error` 667, `dg-message` 156, `dg-do run` 165 files, `dg-output` 33,
  `dg-skip-if` 28, `dg-additional-sources` 5.
- Mapping to lit:

  | dg | lit |
  |---|---|
  | compile with options | `// RUN: %clang_cc1 -std=c++26 -freflection -ftoken-injection ... -fsyntax-only -verify %s` |
  | `dg-error "re"` | `// expected-error-re {{...}}` (Tcl regexps → `{{.*}}`) |
  | `dg-error ... N` | `// expected-error@N {{...}}` |
  | `dg-message` (notes) | `// expected-note` (Clang requires every note to be expected) or `-verify-ignore-unexpected=note` |
  | `dg-do run` + `dg-output` | `%clangxx` + `FileCheck` |
  | `dg-skip-if` | `UNSUPPORTED:` / `XFAIL:` |
  | native libraries | RUN lines building a `.so` |
  | modules | `split-file`, `-emit-module-interface`, `-fmodule-file=` |

- Estimate [U]: 60% automatic, 25% small fixes, 15% GCC-specific (dump scans, GCC wording of instantiation chains).
- Our diagnostic texts are ours, so they can be kept identical.
- The converter is phase-0 work.
- The same converter also brings over GCC's `g++.dg/reflect/` tests for the R layer.

### 7.2 Libraries, examples, benchmarks, paper

- `support/`, `cppsyn/`, `metalib/`: portable C++26. They need R10 (`std::meta::exception`) for the catching parts.
- The examples and the native C/C++ layer carry over unchanged.
- `bench/` gets a compiler parameter. A GCC vs Clang comparison is a result in itself.
- The paper gains an "Implementation experience" section.

---

## 8. Plan

### 8.1 Phases

Estimates are in agent-days. Basis:
- The GCC token-injection work (G, §0.1): `gcc/cp` +21.4K/−1.0K net, +32.9K/−11.3K written over all commits, `<meta>` +1.2K, `contrib` +2.9K; 41 hours of commits by 4–6 agents (about 3 days with design), G ≈ 15 agent-days.
- The port has a fixed design and an executable specification.
- The R layer is porting from a working reference.

Uncertainty ±50%; more for 0-spikes, T4 and R10.

| Phase | Content | Depends on | Agent-days | Parallel with |
|---|---|---|---|---|
| **0. Setup and spikes** | blob-less trunk clone plus worktrees; lld; ccache; measure §9 numbers; dg→lit converter (ours and GCC `g++.dg/reflect`); spikes S1 token-sequence value + `queue_injection` (on the fork, optional hedge, D2), S2 Sema→Parser callback at instantiation, S3 completeness audit, S4 evaluator speed, S5 trunk/fork reflection test inventory, S6 expansion and location cost, S7 memory of intermediate sequences, S8 re-evaluation count (§6.4) | — | 3–4 | all spikes in parallel |
| **C26-a reflection core** | R1, R2, most of R3, R4 | 0 | 14–20 | split by area: kinds/values, splices, metafunction groups, `<meta>` |
| **C26-b generation** | R5, R6, R7, R8 | C26-a (R1–R3) | 4–6 | C26-c |
| **C26-c errors and rules** | R10, R11, R12, rest of R3 | C26-a | 7–11 | C26-b, T1 |
| **C26-d** | R9, R13 | C26-a | 2–4 | anything |
| **T0 hooks** | §4.2, node kinds in one commit | C26-a | 1–1.5 | C26-b |
| **T1 values and injection** | M1, M2, M3, immediate_injection, notes | T0, C26-b (consteval blocks) | 2–3 | C26-c |
| **T2 macros** | M4, M5, M7, M8, rounds | T1 | 1.5–2.5 | T3, T5, T7 |
| **T3 templates** | M6, dependent macro calls, deferral, mangling | T1 (T2 for macros) | 1.5–2.5 | T2, T5, T7 |
| **T7 token reflections, X5, M10** | §5.12 | T0 | 1–1.5 | T1–T3 |
| **T5 native** | §5.11 | T1 | 0.5–1 | T2–T4 |
| **T4 open entity** | decorators, work queue, add_members, define_outside, hooks, annotate, remove, add_base, set_body, set_initializer, at_runtime, deferred completion | T1, T3, C26-c; **GCC design final** | 3.5–6 | T5 |
| **T6 modules** | §5.10 | T4, C26-d | 1–1.5 | — |
| **V validation** | `check-clang` and libc++ zero diff with flags off; all converted tests with flags on; stage-2 clang built by our clang with all options; an external project | all | 2–3 | — |

Totals:
- Phase 0: 3–4 agent-days.
- C++26 milestone: **27–41**.
- Token injection: **12–19.5** (≈ 0.8–1.3 G).
- Validation: 2–3.
- **All together: about 44–68 agent-days, i.e. about 3–4.5 G**: 3–5 calendar weeks with 3–4 agents, about 9–14 calendar days with 5 agents.
- **The C++26 milestone is the bulk, at more than half.**

Minimal first token-injection demonstration: end of T1. That is about 20–29 agent-days (about 1.3–1.9 G) from start.

### 8.2 What waits for the GCC design to settle

- **Not affected, can start now**: phase 0, the whole C++26 milestone, T0–T3, T5, T7. M1–M8 and M6 are final in GCC.
  The 12-02 decisions are recorded in `milestones-r1.md`.
- **Wait** until these branches are merged and confirmed:

  | GCC tree / branch | Affects |
  |---|---|
  | `gcc-e` `lazy-complete` | T4 (deferred completion, freeze rules) |
  | `gcc-c` `set-body` (`set_body`, `set_initializer`, `is_open`, `initializer_tokens_of`) | T4 |
  | `gcc-d` `remove-2` (namespace-scope functions, templates, variables, aliases) | T4 |
  | `gcc-int` `modules-2` | T6 |
  | the compatibility-validation procedure (`7f6da5c`) | V |

  Given that the C++26 milestone comes first and takes 2–3 weeks, the GCC design will have settled long before T4
  starts.

### 8.3 Risks

1. **Upstream overlap.** Upstream contributors implement the same papers. Ours may be superseded, which is fine by
   design (§2.3), or conflict on rebase. Mitigation: follow upstream's design, rebase weekly, keep R in per-paper
   series.
2. **R10 constexpr exceptions** is new work in both evaluators, with no reference implementation in Clang (GCC has
   one). Mitigation: a temporary convention (hard errors) if it slips; it blocks only the catching tests.
3. **Sema→Parser callbacks** (T3, T4). Spike S2.
4. **Deferred completion audit** (T4). Spike S3, with the fallback in D5.
5. **Two evaluators double the builtin work.** Decision D3.
6. **Disk and memory** next to the GCC trees (§9).
7. **License mixing**: LLVM license in the compiler, GPL in the repository's libraries (D8).

---

## 9. Build configuration, iteration cost and disk

### 9.1 Machine

- WSL2 Ubuntu 24.04, 24 logical CPUs (i9-13900HX), 47 GB RAM visible.
- The ext4 file system shows 176 GB free inside WSL. The real limit is the host:
  - the virtual disk `ext4.vhdx` is on `C:` (`…\Packages\CanonicalGroupLimited.Ubuntu24.04LTS_…\LocalState`), 65.8 GB
    now, and `C:` has 210 GB free;
  - `E:` (the repository) has 103 GB free, at 90% used [V].
- `/opt/p3294` uses 45 GB today: seven GCC source and build pairs plus installs, `scratch` 7.2 GB, `ccache` 5.1 GB
  (configured maximum 5 GB) [V].
- Tools: cmake 4.5.1, ninja 1.12.1, ccache 4.9.1, clang 18.1.3, gcc 13.3. **lld and mold are missing** [V].

### 9.2 Our GCC fork for comparison (logs and timestamps; no builds started)

- Incremental `make cc1plus`: dominated by `cp/parser.cc` (72,411 lines, one TU). `parser.o` finished about 6 min
  after `pt.o` in `build-b`, and `cc1plus` linked 14 s after `parser.o` in `build`. So about 3–7 min when
  `parser.cc` is touched [U].
- dejagnu, `token-injection` + `decorators`: about 10 min serial (`g++.log` 11:46:30 → 11:56:25) [V].

### 9.3 Variants of linking, with trade-offs

| Variant | CMake | Relink after editing one Sema `.cpp` | Run time | Disk (Release + assertions, X86, clang + runtimes) | Use |
|---|---|---|---|---|---|
| **A. Shared libraries** | `BUILD_SHARED_LIBS=ON` | relinks only `libclangSema.so`: **1–3 s** | each `clang` start resolves symbols across about 150 `.so` files: about +20–60 ms per invocation, lit suites roughly 10–20% slower [U] | **about 5–6 GB** (no duplicated static libraries and executables) | **development trees** |
| B. Two dylibs | `LLVM_LINK_LLVM_DYLIB=ON` `CLANG_LINK_CLANG_DYLIB=ON` | relinks `libclang-cpp.so` (about 100+ MB): 10–30 s with lld | near static | about 6–8 GB | distribution-style builds; an option for release binaries on Linux |
| C. Static | default | relinks `clang` (about 150–250 MB, Release): 10–20 s with lld; minutes with GNU ld | fastest | about 8–10 GB (several statically linked tools) | release binaries and **benchmarks** (fair compile-time numbers) |

Debug info:
- With `-g` (RelWithDebInfo), sizes grow 3–5x. `LLVM_USE_SPLIT_DWARF=ON` keeps DWARF out of the links (`.dwo`
  files), and links stay fast. Add `-Wl,--gdb-index` for debugger start-up.
- Use it only in one dedicated debugging tree, not in every agent tree.

lld:
- Without it, GNU ld links the static clang in minutes and with several GB of memory.
- Install it before anything else (`sudo apt install lld-18`).

### 9.4 Recommended development configuration

```
cmake -G Ninja -S llvm -B ../build-clang-X \
  -DLLVM_ENABLE_PROJECTS=clang \
  -DLLVM_ENABLE_RUNTIMES="libcxx;libcxxabi;libunwind" \
  -DLLVM_TARGETS_TO_BUILD=X86 \
  -DCMAKE_BUILD_TYPE=Release \
  -DLLVM_ENABLE_ASSERTIONS=ON \
  -DBUILD_SHARED_LIBS=ON \
  -DCMAKE_C_COMPILER=clang-18 -DCMAKE_CXX_COMPILER=clang++-18 \
  -DLLVM_USE_LINKER=lld \
  -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache \
  -DLLVM_PARALLEL_COMPILE_JOBS=16 -DLLVM_PARALLEL_LINK_JOBS=4 \
  -DLLVM_OPTIMIZED_TABLEGEN=ON \
  -DCLANG_ENABLE_STATIC_ANALYZER=OFF -DCLANG_ENABLE_ARCMT=OFF \
  -DCLANG_ENABLE_OBJC_REWRITER=OFF \
  -DLLVM_INCLUDE_BENCHMARKS=OFF -DLLVM_INCLUDE_EXAMPLES=OFF -DLLVM_INCLUDE_DOCS=OFF \
  -DLLVM_ENABLE_ZSTD=OFF -DLLVM_ENABLE_LIBXML2=OFF
```

Notes:
- `LLVM_PARALLEL_COMPILE_JOBS=16`: leave headroom for the GCC agents and keep peak memory near 25 GB.
- `LLVM_PARALLEL_LINK_JOBS=4` is plenty with shared libraries.
- For release builds and benchmarks, one tree with variant C (or B) and no assertions. The `clang-p2996-builds`
  recipe already does this for Linux and mingw.
- ccache settings: `CCACHE_BASEDIR=/opt/p3294/clang` (the parent of all worktrees, so paths hash equally),
  `hash_dir=false`, `CCACHE_SLOPPINESS=include_file_ctime,include_file_mtime,time_macros,pch_defines`,
  `CCACHE_COMPRESS=1` (the default in 4.x, zstd), `max_size = 20G`.
- Use a separate cache directory from the GCC one (`CCACHE_DIR=/opt/p3294/ccache-clang`), so the two do not evict
  each other.

### 9.5 Iteration cost [U, estimates for this machine; measured in phase 0]

| Action | Variant A estimate |
|---|---|
| first build (`ninja clang` plus runtimes) | 20–30 min at -j16–24; peak RAM 25–35 GB at -j24 |
| second worktree at the same commit, from ccache | 4–8 min |
| edit one Parse/Sema `.cpp` (our T files are small) | **0.3–1.5 min** (the big core files take 30–90 s to compile) |
| edit `SemaTokenInjection.h` (included only by T files) | under 1 min |
| edit `Sema.h` | 4–8 min |
| edit `Decl.h` / `Type.h` / `APValue.h` / `Reflection.h` / `*.td` node lists | 12–20 min (batch such edits; the T0 commit does them once) |
| our lit directory (450 tests) | under 1 min (vs 10 min dejagnu) |
| `check-clang` (about 45K tests) | 10–20 min |

So Clang's edit-compile-test loop is not slower than our GCC fork's (one 72K-line `parser.cc`). It is often faster,
because our code lives in many small files. The cost is in first builds, header-wide rebuilds, memory and disk.

### 9.6 Disk footprint and how to keep it small

| Item | Size | Notes |
|---|---|---|
| Object store: `git clone --filter=blob:none --sparse` of llvm-project, sparse set `llvm clang cmake third-party libcxx libcxxabi libunwind runtimes` (no lldb, mlir, flang, polly, …) | about 1.5 GB (.git about 1 GB of commits and trees; blobs fetched on demand) | **one** store; `--depth` is optional (blob-less already keeps it small, and history is useful for `git log`/`blame` on the files we touch) |
| each worktree checkout (`git worktree add`, same sparse set) | about 1.3–1.5 GB | shares the object store |
| each development build tree, variant A | about 5–6 GB, plus 1 GB runtimes | delete `tools/` targets we never use |
| ccache for clang | cap at 20 GB (one full build's objects are about 3–5 GB compressed; several commits fit) | separate from GCC's 5 GB cache |
| release/benchmark tree (variant C, no assertions) | about 8–10 GB | only when needed; delete afterwards |
| debugging tree (RelWithDebInfo + split DWARF) | about 20–30 GB | only on demand; delete afterwards |
| reference trees: clang-p2996 and trunk sparse clones | 270 MB (already in `/opt/p3294/scratch/clang-plan`) | read the fork on GitHub or in this clone |

- **Recommended 3-tree setup**: 1.5 + 3 × 1.4 + 3 × 6.5 + 20 ≈ **45 GB**. With 2 trees: about 37 GB.
- Together with today's 45 GB of GCC trees, `/opt/p3294` would be about 90 GB.
- Ways to keep it smaller:
  - **retire GCC trees** that are no longer used: `build-o0`, `build-rel` / `gcc-rel` and old installs (about 5 GB);
  - after merges, the per-branch GCC trees (1.4 + 1.8 GB each);
  - use one build tree per agent, not per branch: switch branches inside a worktree and let ninja rebuild what
    changed;
  - keep ccache capped;
  - delete debug and release trees after use.
- **The WSL virtual disk does not shrink when files are deleted.** `ext4.vhdx` grows on `C:` and keeps its size.
  Either enable sparse mode once (`wsl --manage Ubuntu-24.04 --set-sparse true`, WSL 2.x, with WSL shut down), or
  compact after big deletions (`wsl --shutdown`, then `Optimize-VHD` (Hyper-V module) or `diskpart` "compact vdisk").
  Without that, building and deleting trees steadily eats `C:`. These are the owner's commands to run; nothing here
  changes system settings.
- Do not put build trees under `/mnt/c` or `/mnt/e`: much slower through 9P, and `E:` is already at 90%.

### 9.7 Parallel trees

- Memory decides: a cold build takes about 30 GB at -j24; incremental builds take 2–6 GB.
- Recommended: **3 Clang worktrees** (2 while the GCC agents are still busy this week), plus a lock file under
  `/opt/p3294/scratch` for "one cold or header-wide build at a time".
- 4 trees are possible with -j12 builds and about 55 GB of disk.

---

## 10. Decisions for the owner

| # | Question | Options | Recommendation |
|---|---|---|---|
| D1 | Start, and when | phase 0 now / after this week's GCC merges | Phase 0 and the C++26 milestone now; they do not depend on the GCC design |
| D2 | Hedge: run spike S1 (token sequences + `queue_injection`) on clang-p2996, where reflection already works | yes (about 1 agent-day, validates the T design early) / no | Yes |
| D3 | Constant evaluators | implement every builtin in both (upstream practice, +30% evaluator work) / bytecode only (our tree requires `-fexperimental-new-constant-interpreter` for reflection) / classic only | Both for R (upstream will want both); for T, decide after spike S4. If ByteCode is clearly faster, T could be bytecode-first with a classic fallback later |
| D4 | constexpr exceptions (R10) in the first milestone | yes / temporary convention first | Yes, in C26-c; the convention only if it slips |
| D5 | Deferred completion in Clang | full model / fallback (complete at `}`, additions only) | Decide after spike S3 |
| D6 | Empty `token_sequence` as the null reflection | keep / change | Keep |
| D7 | Send R pieces upstream | yes, where we are first / no, private series that we drop as upstream lands | Not as a goal; talk to the reflection meeting before duplicating open PRs (#166287, #188665, #208877) |
| D8 | License of compiler code | Apache-2.0 WITH LLVM-exception / GPL-3.0-or-later | LLVM license in the Clang tree; libraries stay GPL |
| D9 | (decided) Objective-C and Objective-C++ | — | Decorators not available there; no compatibility work |
| D10 | Parallelism and disk | 2–3 Clang trees, retire old GCC trees, enable sparse VHD | As in §9.6–9.7 |

### Open questions

- Upstream's planned interface for Sema services to metafunctions. H5 should match it, but it is not designed yet
  upstream [U].
- How many of the fork's and GCC's reflection tests convert to trunk mechanically. Spike S5.
- Whether Revzin's value-model Clang fork is public and usable as a P4101 reference.
- Whether `constexpr_print_str` (our compile-time diagnostics) has an upstream-bound equivalent (P2758 status [U]).
