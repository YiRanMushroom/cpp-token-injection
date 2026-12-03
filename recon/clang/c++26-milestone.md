# C++26 milestone on trunk: work breakdown for parallel agents

Status: plan, nothing implemented. Read on 2026-12-02.
Markers: **[V]** checked in source or with `gh`; **[U]** estimate or unverified.

Trees read:
- trunk: `/opt/p3294/scratch/clang-plan/trunk` at `42480155ef8`. `/opt/clang-ti/llvm-project` is at `300a2bcecf`, but
  its worktree was still being checked out. `git diff --name-only 42480155ef8 300a2bcecf -- clang libcxx` shows no
  reflection file between the two commits, so the line numbers below hold at both [V]. `clang/lib/Headers` was read with
  `git show 300a2bcecf:...`.
- fork: `/opt/clang-ti/clang-p2996`, branch `p2996`, commit `562409c7942` (2026-11-02). Merge base with trunk:
  `b1774222c761` [V].

---

## 1. Summary

- **Trunk has very little reflection** (about 1.7K lines merged) [V]:
  - `ReflectionKind {Null, Type}` (`AST/Reflection.h:22`);
  - `APValue::ReflectionData {Kind, const void*}` (`APValue.h:355-363`);
  - `interp::Reflect` (`ByteCode/Reflect.h:20-48`);
  - one builtin, `__builtin_meta_is_type` (`BuiltinsMeta.td:17`), evaluated in `ExprConstant.cpp:11470-11487` and
    `InterpBuiltin.cpp:4813, 6979`;
  - `^^` of builtin types only (`ParseReflect.cpp:44`);
  - Itanium mangling of null and type reflections (`ItaniumMangle.cpp:1286-1343`);
  - `<meta>` as a Clang resource header with `info` and `is_type`;
  - about 12 test files.
- **Trunk already has the Sema service channel.** `SemaProxy` (`AST/SemaProxy.h:29`; implemented by
  `sema::EvalProxy` in `Sema/SemaProxy.h:27`) was added by katzdm's #205557 (2026-10-22). Both evaluators reach it:
  `EvalInfo` (`ExprConstant.cpp:884`) and `interp::State::getSemaProxy()` (`ByteCode/State.h:93`). It is created at 9
  manifestly-constant-evaluated call sites in Sema [V].
  - This is the upstream counterpart of the fork's `MetaActions`. The plan's H5 should be built as an extension of
    `SemaProxy`, not as an `ASTContext` pointer.
- **The fork** adds +39.5K/−0.7K lines in `clang` and `libcxx` [V]:
  - lib/AST 10.6K, of which `ExprConstantMeta.cpp` is 7,542 lines (127 compiler metafunctions, table at `:827-975`);
  - lib/Sema 5.0K, of which `SemaReflect.cpp` is 2,105 lines;
  - include 3.9K; lib/Parse 1.0K; Serialization 0.5K;
  - libc++ `<meta>` 3,349 lines; 61 libc++ tests (10,944 lines); 17 `clang/test/Reflection` tests (2,742 lines).
  - About 1.15K lines of `ExprConstantMeta.cpp` are extensions outside C++26 that we skip: P3385 attributes, entity
    proxies, P4033 `define_enum`, `reflect_invoke`, P3867.
- **Upstream open PRs** [V, `gh`, 2026-12-02]:
  - #232074 (Sirraide): types and aliases, +937/−62, unreviewed.
  - #236991 (Sirraide): `ReflectionValue`, +213/−201. **Contested**: katzdm and cor3ntin object to a
    `TypeSourceInfo*` in `APValue`.
  - #237637: header location, approved 11-17.
  - #242722 (katzdm): ADL, +47.
  - #188665: consteval blocks, +704, idle since 04-15.
  - #166287: annotations, +395, changes requested, idle since 07-16.
  - #208877: iterating `template for` via string injection, +338, idle since 10-09.
- **Representation decision (§7).** Build on merged trunk, plus cherry-picks of #232074, #242722 and #237637. Do
  **not** take #236991. Instead, R1 defines a typed `ReflectionValue` for all kinds that keeps #236991's API names but
  stores a `QualType` for types, as its reviewers ask.
- **Shape of the work.**
  - A small serial foundation (wave 0) of 2 agents, 2–3.5 days:
    - R1 representation plus `^^`;
    - R0 builtin infrastructure: dispatch in both evaluators, an evaluator-independent metafunction core, a `MetaSema`
      interface on `SemaProxy`, per-group `.td` / source / header / test files created empty.
  - After that, **up to 4 lanes in parallel** (4 Clang trees, plan §9.7), 23 items in total.
- **Avoiding conflicts.**
  - One new file per metafunction group, in the core (`lib/AST/Meta/Meta<Group>.cpp`), in Sema
    (`lib/Sema/SemaMeta<Group>.cpp`), in TableGen (`BuiltinsMeta<Group>.td`) and in `<meta>` (`cxx/__meta/<group>.h`).
  - Metafunction groups never edit `ExprConstant.cpp`, `InterpBuiltin.cpp`, `Sema.h` or the node `.td` lists.
  - The shared core means each metafunction's logic is written **once**, not twice.
- **Size.**
  - About **31–44 agent-days**, including R10 at 5–8 (assessed separately). Plan §2.2: 26–41.
  - Calendar: about **10–13 days with 4 lanes**; T1 can start after about 6–7 days.

---

## 2. Inventory

### 2.1 Trunk (at `42480155ef8`) [V]

| Piece | Where | State |
|---|---|---|
| Option | `Options.td:4197` `-freflection`; `LangOptions.def:542` `Reflection`; `Driver/reflection-requires-cxx26.cpp` | C++26 only |
| Kinds | `AST/Reflection.h:22` `enum class ReflectionKind { Null, Type }`; `isTypeAliasAsReflectionName` (`:58`) | TODO comment: templates, namespaces, `DeclRefExpr` |
| Value | `APValue.h:181` kind `Reflection`; `:355-363` `ReflectionData {ReflectionKind OperandKind; const void *Operand}`; accessors `:786-793` | opaque `void*`. Profile casts it to `TypeSourceInfo*` (`APValue.cpp:575-578`), while serialization reads it as a `QualType` (`PropertiesBase.td:624-637`): the bug #236991 describes |
| Bytecode | `ByteCode/Reflect.h:20-48` (`Kind` plus `Operand`; `compare` via `APValue::Profile`); `Opcodes.td:34` `Reflect` primitive type, `:383` `ReflectValue`; `Compiler.cpp:4657` | |
| Expression | `ExprCXX.h:5562` `CXXReflectExpr` (one operand kind); `StmtNodes.td:191`; serialization `EXPR_REFLECT` (`ASTBitCodes.h:1971`) | |
| Parsing | `ParseReflect.cpp` (52 lines): `^^type-id`, **builtin types only** (`:44`); `ParseTentative` `AsReflectionOperand` | |
| Sema | `SemaExpr.cpp:18932-18939` `ActOnCXXReflectExpr` / `BuildCXXReflectExpr`; `SemaTemplate.cpp:8166` `BuildExpressionFromReflection` (`info` as template argument) | |
| Builtins | `Builtins.h:51` `REFLECTION_LANG = 0x8000`, `:482` `isReflectionMetafunctionBuiltin`; `Builtins.td:6262` includes `BuiltinsMeta.td`; `BuiltinsMeta.td:10-17` class `CXXMetaBuiltin` (spelling `__builtin_meta_<name>`, `Consteval`), one def `MetaIsType` | |
| Classic evaluation | `ExprConstant.cpp:11419-11463` `ReflectionEvaluator`; `:11470` `EvaluateReflectionMetafunctionBuiltin` (switch); called **only** from `IntExprEvaluator::VisitBuiltinCallExpr` (`:17258-17264`), so only bool or integer results work today | |
| Bytecode evaluation | `InterpBuiltin.cpp:4813` `interp__builtin_meta_is_type`; `case` at `:6979` | |
| Mangling | `ItaniumMangle.cpp:1286-1343`: the full `<reflection>` grammar in a comment (itanium-cxx-abi#208), with `nu` and `ty`/`ta` implemented; `MicrosoftMangle.cpp:2172` errors | |
| Sema service | `AST/SemaProxy.h:29-36` (`instantiateFunctionDefinition` only); `Sema/SemaProxy.h:27` `EvalProxy`; `lib/Sema/SemaProxy.cpp:22` | #205557, 2026-10-22 |
| `<meta>` | `clang/lib/Headers/meta` (37 lines: `info`, `is_type`; requires `__CLANG_CXX_REFLECTION__`) | #237637 moves it to `clang/lib/Headers/cxx/meta` |
| Expansion statements | `SemaExpand.cpp` (649 lines); `DeclNodes.td:105` `CXXExpansionStmt`; `StmtNodes.td:64-66`. The iterating form is diagnosed (`SemaExpand.cpp:207` `err_iterating_expansion_stmt_unsupported`) | #208877 completes it |
| Consteval-only rules | none (neither the type nor the value model). CodeGen of `info`: `CodeGenCXX/reflection-emit-meta-info-itanium.cpp` expects "cannot compile this scalar expression yet" | |
| Tests | `AST/ast-dump-APValue-reflection.cpp`, `CodeGenCXX/reflection-{emit-meta-info-itanium,emit-meta-info-ms,mangle-itanium}.cpp`, `Driver/reflection-requires-cxx26.cpp`, `Headers/meta.cpp`, `PCH/reflection.cpp` (+ `reflection_include.h`), `Parser/parsing-reflection{,-with-blocks}.cpp`, `Sema/reflection-meta-info.{pass,fail}.cpp`, `SemaCXX/builtin-metafunctions.cpp`. **Every `-freflection` test runs both evaluators** (two RUN lines with `-fexperimental-new-constant-interpreter`) | |
| libc++ | P2996, P3394, P3491, P3096, P3560, P3068, P3378 all open in `Cxx26Papers.csv`; P1789 complete (22) | |

Merged history: #164692 (`^^`), #190356 (`info`), #211653 (`is_type`), #237106 and #247576 (bytecode NFC) [V,
`git log`].

### 2.2 Open upstream PRs [V, `gh pr view`, 2026-12-02]

| PR | Title | Author | +/− | Files | Last update | Review state |
|---|---|---|---|---:|---|---|
| #232074 | Support reflecting arbitrary types and aliases | Sirraide | +937/−62 | 25 | 11-02 (ping 10-27; katzdm comments 10-29) | none |
| #236991 | Type-safe representation of reflection values (NFC) | Sirraide | +213/−201 | 27 | 10-30 | **objections** (katzdm, cor3ntin: "having source loc information in APValue is gonna be awkward when we try to do caching") |
| #237637 | Builtin C++ headers search order (`Headers/cxx/meta`) | changkhothuychung | +157/−35 | 15 | 11-30 | **approved** by Sirraide 11-17; MaskRay and AaronBallman involved; CC libc++ maintainers |
| #242722 | `std::meta` as associated namespace of reflect-expressions | katzdm | +47/−2 | 4 | 12-01 | active (cor3ntin) |
| #188665 | Consteval blocks | Sirraide | +704/−52 | 55 | 04-15 | comments; stale (7.5 months of trunk drift) |
| #166287 | P3394 annotations | zebullax | +395/−18 | 15 | 07-16 | **changes requested**; stale |
| #208877 | P1306R5 iterating expansion statements via string injection | Sirraide | +338/−135 | 23 | 10-09 | comments; passed CI 10-05 |

Whether they apply cleanly to today's trunk was not tested (as instructed); #188665 and #166287 are the most likely to
need rebasing [U].

**Overlap by files touched** [V, computed from the `gh` file lists]:

| File | PRs |
|---|---|
| `Sema/TreeTransform.h` | 188665, 208877, 232074, 236991 |
| `Basic/DiagnosticSemaKinds.td` | 166287, 188665, 208877, 232074 |
| `ByteCode/Compiler.cpp`, `Sema/SemaExpr.cpp` | 188665, 232074, 236991 |
| `Parse/Parser.h` | 166287, 188665, 208877 |
| `Sema/Sema.h` | 188665, 208877, 242722 |
| `AST/Reflection.h`, `AST/PropertiesBase.td`, `AST/APValue.cpp`, `AST/ExprCXX.cpp`, `AST/ItaniumMangle.cpp`, `AST/StmtProfile.cpp`, `Sema/SemaTemplate.cpp` | 232074, 236991 |
| `ParseDecl.cpp`, `ParseDeclCXX.cpp`, `SemaTemplateInstantiateDecl.cpp`, `DiagnosticParseKinds.td`, `ReleaseNotes.rst` | 166287, 188665 |
| `ExprConstant.cpp`, `ASTImporter.cpp`, `StmtPrinter.cpp`, `ASTWriter.cpp` | 188665, 236991 |
| `RecursiveASTVisitor.h` | 188665, 232074 |
| `Parser.cpp`, `SemaStmt.cpp` | 188665, 208877 |
| `SemaDeclCXX.cpp` | 188665, 242722 |

- **#232074 and #236991 are siblings off trunk, not stacked** (#232074's commits are 939e60a81d and 1382316cd5, from
  10-14 and 10-16) [V]. They conflict in 10 files, which is the real conflict between them.
- The other overlaps are mostly additive hunks in large files (diagnostics, `Parser.h`, `TreeTransform.h`), resolvable
  by hand [U].
- #237637 overlaps with nothing.
- #208877 matters to us beyond `template for`: it adds a **Sema→Parser callback that parses a string with embedded
  annotation tokens** (`annot_expr`, `annot_value_decl`). That is an upstream precedent for our H7 and T3 (plan §4.2).

### 2.3 Fork (`p2996` at `562409c7942`, diff from merge base `b1774222c761`) [V]

By directory (added/deleted lines, number of files):

| Area | +/− | Files | Main files |
|---|---|---:|---|
| `clang/lib/AST` | 10,600/168 | 33 | `ExprConstantMeta.cpp` 7,542 (new); `APValue.cpp` +560; `ExprConstant.cpp` +452; `ExprCXX.cpp` +339; `ComputeDependence.cpp` +214; `ItaniumMangle.cpp` +216; `StmtCXX.cpp` +139; `StmtPrinter.cpp` +132; `Type.cpp` +132; `ASTContext.cpp` +103; `NestedNameSpecifier.cpp` +100; `StmtProfile.cpp` +80; `SpliceSpecifier.cpp` 60 (new); `MicrosoftMangle.cpp` +60; `Reflection.cpp` 30 (new); `AttributeScratchpad.h` 37 (new) |
| `clang/lib/Sema` | 5,030/255 | 32 | `SemaReflect.cpp` 2,105 (new); `TreeTransform.h` +693; `SemaExpand.cpp` 642 (new, the fork's own); `SemaExpr.cpp` +301; `SemaDeclCXX.cpp` +198; `SemaExprMember.cpp` +168; `SemaTemplateInstantiateDecl.cpp` +141; `SemaOverload.cpp` +114; `ParsedAttr.cpp` +114; `SemaDeclAttr.cpp` +97; `SemaTemplateInstantiate.cpp` +88 |
| `clang/include` | 3,886/183 | 70 | `ExprCXX.h` +719; `Sema.h` +387; `StmtCXX.h` +274; `APValue.h` +205; `PropertiesBase.td` +177; `RecursiveASTVisitor.h` +170; `MetaActions.h` 168 (new); `Reflection.h` 152 (new); `Type.h` +149; `DiagnosticMetafnKinds.td` 138 (new); `DiagnosticSemaKinds.td` +110; `Metafunction.h` 105 (new); `SpliceSpecifier.h` 91 (new) |
| `clang/lib/Parse` | 1,003/64 | 11 | `ParseReflect.cpp` 291 (new); `ParseDeclCXX.cpp` +189; `ParseExprCXX.cpp` +125; `ParseExpr.cpp` +115; `ParseDecl.cpp` +112; `ParseStmt.cpp` +66; `Parser.cpp` +45; `ParseTentative.cpp` +22 |
| `clang/lib/Serialization` | 505/20 | 7 | `ASTReaderStmt.cpp` +214; `ASTWriterStmt.cpp` +178 |
| `clang/utils/TableGen` | 274/22 | 3 | `ClangAttrEmitter.cpp` +266 (annotation and attribute reflection) |
| `clang/lib/Lex`, `CodeGen`, `Driver`, other | about 300 | | `Lexer.cpp` +112 (`^^`, `[:`, `:]`); `CGStmt.cpp` +56 (expansion statements) |
| `libcxx/include/meta` | 3,349 (new) | 1 | 153 `__metafunction(...)` calls; 285 distinct public consteval names |
| `libcxx/test/std/experimental/reflection` | 10,944 | 61 | largest: `member-classification` 1,091; `entity-classification` 662; `to-and-from-values` 579; `substitute.verify` 503; `members-and-subobjects` 481; `define-aggregate` 461 |
| `clang/test/Reflection` | 2,742 | 17 | `p2996-wording-examples` 465; `splice-exprs` 416; `splice-types` 394; `lift-operator` 275; `splice-templates` 263; `info-equality` 197; `consteval-only-types` 158; `splice-namespaces` 137 |
| other tests | | | `SemaCXX/cxx2c-expansion-stmts.cpp` 424; `unittests/AST/{AttributeScratchpad,MetafunctionLookup}Test.cpp` |

Fork design facts that matter for the port [V]:
- `ReflectionKind`, 15 kinds (`Reflection.h:36-123`): Null, Type, Object, Value, Declaration, Template, Namespace,
  EntityProxy, Parameter, BaseSpecifier, DataMemberSpec, Annotation, EnumeratorSpec, Attribute.
  - Operand structs `TagDataMemberSpec` and `EnumeratorSpec` live in the same header.
- A reflection of a value is the `APValue` itself plus a `ReflectionDepth` counter and an `UnderlyingTy`
  (`APValue.h:332-341`). That is a change to *every* `APValue`; we do not port it (§7).
- Metafunctions are `CXXMetafunctionExpr` plus a table of 127 implementations taking an `EvaluateFn` callback and
  `MetaActions&` (`Metafunction.h`, `ExprConstantMeta.cpp:827-975`). The classic evaluator only.
- `MetaActions` has 20 virtuals (`MetaActions.h`):
  - access: `CurrentCtx`, `IsAccessible`, `IsAccessibleBase`;
  - substitution: `CheckTemplateArgumentList`, 4× `Substitute`;
  - members: `EnsureInstantiated`, `EnsureDeclarationOfImplicitMembers`, `EnsureInstantiationOfExceptionSpec`,
    `HasSatisfiedConstraints`;
  - invocation: `DeduceSpecialization`, `SynthesizeDirectMemberAccess`, `SynthesizeCallExpr`;
  - synthesis: `DefineAggregate`, `Annotate`, `DefineEnum`, `SynthesizeAnnotation`.
  - Implemented by `MetaActionsImpl`, `SemaReflect.cpp:183-941`.
- Library-level metafunctions are written in `<meta>` on top of primitives:
  - `members_of` iterates `get_begin_member_decl_of` / `get_next_member_decl_of`;
  - `bases_of`, template arguments, parameters and annotations use `get_ith_*`;
  - type traits are `extract<bool>(substitute(^^is_class_v, {r}))` (`meta:1039-1040`);
  - `substitute` passes `data(), size()` (`meta:1021-1029`);
  - `is_accessible` passes `ctx.scope(), ctx.designating_class()` (`meta:1095-1102`).
- No `std::meta::exception` (P3560): errors are hard diagnostics.
- Standard names our library uses that the fork's `<meta>` lacks (new code needed) [V, `comm`]:
  - `annotations_of_with_type`, `exception`, `has_c_language_linkage`, `has_inaccessible_subobjects`, `has_parent`,
    `is_vararg_function`, `is_virtual_base_of_type`, `subobjects_of`, `type_order`.

**`ExprConstantMeta.cpp` by area** (line ranges at `562409c7942`; function bodies only, to the nearest 10):

| Area | Lines | Fork range | Goes to |
|---|---:|---|---|
| shared helpers (`makeReflection`, `findTypeDecl`, `desugarType`, template argument extraction, `isReflectableDecl`, `findIterableMember`, `parentOf`, `DescriptionOf`, `DiagnoseReflectionKind`) | 950 | 1011–1960 | R0 (`MetaCommon.cpp`) |
| names: `identifier_of` (also `display_string_of`), `has_identifier`, `operator_of`, `source_location_of` | 340 | 2698–3036 | G1 |
| predicates `is_*`/`has_*` on declarations, functions, special members, linkage, storage | 1,600 | 3962–5676 (minus access) | G2 |
| scopes and members: enumerator, member, base and template-argument iteration, `type_of`, `parent_of`, `underlying_entity_of`, `template_of`, `map_decl_to_entity` | 610 | 2318–2698, 3036–3475 | G3 |
| access: `is_public` / `is_protected` / `is_private` helpers, `current_access_context`, `is_accessible`, `is_access_specified` | 350 | 3962–4072, 6868–7108 | G4 |
| types and layout: `offset_of`, `size_of`, `bit_offset_of`, `bit_size_of`, `alignment_of`, `is_complete_type`, `has_complete_definition`, `is_enumerable_type`, `is_structural_type` | 420 | 6188–6456, 4912–5029, 2652 | G5 |
| values: `object_of`, `constant_of`, `substitute` (+ helpers), `extract`, `reflect_result` | 750 | 3250–3962, 5676–5759 | G6 |
| synthesis: `data_member_spec`, `define_aggregate` | 215 | 5759–5888, 6104–6188 | R5 |
| parameters (P3096) | 260 | 6456–6713 | R8 |
| annotations (P3394) | 155 | 6713–6868 | R7 |
| skipped: attributes P3385 (about 460), `reflect_invoke` (355), `enumerator_spec` / `define_enum` P4033 (215), P3867 (80), entity proxies (45) | about 1,150 | | — |

### 2.4 What our code uses (prioritization)

Grep of `meta::<name>` over `support/`, `cppsyn/`, `metalib/src`, `examples/` [V].
- Format: *occurrences / files*. Only names in at least 3 files are listed.
- Names used only in 2 files are the run-time facades (`metalib/.../handle.hpp`, `support/token_injection.hpp`),
  which declare the whole API.
- T-layer names are left out (`token_sequence`, `decorator_result`, `queue_injection`, …).

| Rank | Names (occurrences/files) | Group |
|---|---|---|
| 1 | `info` 570/24; `access_context` 122/19; `exception` 57/13 | R1, G4, R10 |
| 2 | `display_string_of` 39/12; `u8display_string_of` 32/12; `identifier_of` 12/8; `has_identifier` 15/6; `operator_of` 10/3; `u8identifier_of` 6/–; `source_location_of` 4/3 | G1 |
| 3 | `is_type` 37/4; `is_function` 24/3; `is_variable` 21/4; `is_namespace` 12/3; `is_destructor` 11/3; `is_constructor` 11/3; `is_operator_function` 10/3; `is_value`, `is_object`, `is_nonstatic_data_member`, `is_class_member` 10 each; `is_static_member`, `is_enumerator`, `is_data_member_spec` 8 each; `is_base` 14; `is_type_alias` 7/3; `is_class_template`, `is_alias_template` 6/3; `is_user_provided` 3/3; `has_template_arguments` 15/5 | G2 |
| 4 | `dealias` 35/5; `remove_cv` 28/4; `is_union_type` 10/4; `is_class_type` 10/4; `is_complete_type` 8; `is_enum_type`, `is_array_type` 6/3; `member_offset` 12/4; `offset_of` 6/3; `size_of`, `bit_size_of` | G5 |
| 5 | `reflect_constant` 20/7; `substitute` 18/3; `extract` 10/4; `reflect_object` 6/3; `can_substitute` 4/3; `constant_of` | G6 |
| 6 | `type_of` 16/4; `members_of` 13/4; `template_arguments_of` 8/4; `enumerators_of` 8/4; `template_of` 7/4; `parent_of` 6; `has_parent` 6; `nonstatic_data_members_of` 6/3; `bases_of` 3/3 | G3 |
| 7 | `annotations_of` 7/4; `annotations_of_with_type` 6/3; `annotate` 12/4 (T4) | R7 |
| 8 | `reflect_constant_string` 4/3; `data_member_spec` 3/3; `define_aggregate`; `define_static_array/string` (13 library files per plan §2.1) | R5 |
| 9 | `parameters_of` 5/3; `is_function_parameter`, `is_explicit_object_parameter`, `return_type_of`, `variable_of` | R8 |

GCC token-injection tests (365 files with `meta::`): beyond T names, they use `access_context` (50), `exception` (19),
`reflect_constant` (6), `display_string_of` (4), `extract` (3) and `nonstatic_data_members_of` (2). Most tests use
`using namespace std::meta`, so these counts are low [V].

GCC `g++.dg/reflect/` at our base has **666 tests** [V]. Largest prefixes:
- 25 each for `p`, `member`; 24 `crash`; 19 each for `init`, `expr`, `annotations`; 18 each for `type_trait`, `splice`,
  `members_of`;
- 17 `dep`; 14 `extract`; 12 `compare`; 11 `reflect_constant_array`; 10 each for `reflect_constant`, `mangle`, `eh`,
  `define_aggregate`; 9 `parameters_of`.
- They are a third acceptance source per group (§6).

---

## 3. Dependency structure

### 3.1 What everything needs

1. **R1 representation contract.**
   - All kinds in `ReflectionKind` and the operand structs.
   - `ReflectionValue` with typed constructors and accessors.
   - `APValue` and `interp::Reflect` storage; `Profile` / equality; printing.
   - The H3 helpers (`makeDeclReflection`, `getReflectedDecl`, …).
   - This is a header-wide rebuild (12–20 min, plan §9.5), so it is **frozen in R1's first commit** (day 1) and changed
     afterwards only by R1.
2. **`^^` on every operand** (rest of R1). The tests of every group need `^^f`, `^^ns`, `^^tmpl`, `^^S::m`.
3. **R0 builtin infrastructure.**
   - One dispatch point in each evaluator.
   - The evaluator-independent metafunction core.
   - The builtin calling convention (§5.2).
   - `MetaSema` on `SemaProxy` (§5.4).
   - Per-group files created empty, the `<meta>` skeleton, the diagnostics component, the test harness.
4. **Shared helpers** (fork `ExprConstantMeta.cpp:1011-1960`) ported once, in R0.

Everything after that can run in parallel, subject to the lanes (§4.3):
- splices (R2);
- metafunction groups G1–G6;
- consteval blocks (R6);
- expansion statements (R9);
- constexpr exceptions (R10a: independent of reflection);
- P4101 (R11).

### 3.2 Graph

```mermaid
graph TD
  T[trunk + #232074 + #242722 + #237637] --> R1[R1 representation + ^^]
  T --> R0[R0 builtin infrastructure]
  R1 -. header contract day 1 .-> R0
  T --> R6[R6 consteval blocks #188665]
  T --> R9[R9 iterating template for #208877]
  T --> R10a[R10a P3068 throw/catch both evaluators]
  R1 --> R2a[R2a splice core + expression splices]
  R2a --> R2b[R2b type/namespace/template/NNS splices]
  R0 --> G1[G1 names + source locations]
  R0 --> G2[G2 predicates]
  R0 --> G3[G3 members, scopes, templates]
  R0 --> G6[G6 substitute / extract / reflect_constant]
  R1 --> G1 & G2 & G3 & G6
  G2 --> G4[G4 access contexts]
  G3 --> G4
  G6 --> G5[G5 types, traits, layout]
  G6 --> R5[R5 define_aggregate, define_static_*, reflect_constant_array/string]
  G3 --> R8[R8 parameters P3096]
  G3 --> R7[R7 annotations P3394 #166287]
  G6 --> R7
  R1 --> R11[R11 P4101 consteval-only values]
  R10a --> R10b[R10b P3378 constexpr std exception types]
  R10b --> R10c[R10c P3560 std::meta::exception from metafunctions]
  R0 --> R10c
  R0 --> R12[R12 __builtin_constexpr_diag]
  G1 & G2 & G3 & G4 & G5 & G6 & R5 --> R4[R4 meta consolidation + fork libc++ tests]
  R2b --> R4
  R4 --> R13[R13 modules/PCH sweep]
  R6 & R7 & R9 & R11 --> R13
  R13 --> V[I1 integration: library tests, GCC reflect tests, both evaluators]
  R10c --> V
```

Token-injection entry: **T0/T1 need R1, R0, R6, G1, G3 and R2a** (entity tokens are splices).

---

## 4. Work items

Notes for the table:
- Sizes are agent-days (±50%).
- "Lane" is the Clang tree (§4.3).
- Every item: a lit directory `clang/test/Reflection/<area>/`, both evaluators (two RUN lines), and the commit message
  names the fork files ported (plan §1.3 licensing: keep Bloomberg copyright plus SPDX on ported files).

### 4.1 Item table

| Id | Title | Contents | Port source (fork) | Trunk files to create (new) / touch | Depends on | Tests to port or write | Acceptance | Size | Lane |
|---|---|---|---|---|---|---|---|---:|---|
| **R1** | Representation and `^^` | Cherry-pick #232074, #242722. All kinds: Null, Type, Declaration, Template, Namespace, Value, Object, Parameter, BaseSpecifier, DataMemberSpec, Annotation, plus room for extension kinds (H1). `ReflectionValue` typed API (§7). `APValue` / `interp::Reflect` storage; `Profile`, `==`, printing. H3 helpers. `^^` on `::`, namespaces and aliases, templates, concepts, variables, functions, enumerators, fields, structured bindings, parameters. Dependent `^^` (`TreeTransform`). `info` as template argument, Itanium mangling of all kinds. `APValue` serialization of all kinds. **First commit = frozen header contract** | `Reflection.h`, `APValue.h/.cpp` (+560), `SemaReflect.cpp:976-1558`, `ParseReflect.cpp` (`^^` part), `ItaniumMangle.cpp` (+216), `ComputeDependence.cpp` (`^^` part), `StmtProfile.cpp`, `PropertiesBase.td` (+177) | new `AST/Reflection.cpp`, `Sema/SemaReflect.cpp`, `include/clang/Sema/SemaReflection.h` (a `SemaBase` part). Touch `AST/Reflection.h`, `APValue.h/.cpp`, `ExprCXX.h/.cpp` (`CXXReflectExpr`), `ByteCode/Reflect.h`, `Compiler.cpp` (`VisitCXXReflectExpr`), `ExprConstant.cpp` (`ReflectionEvaluator` only), `ItaniumMangle.cpp`, `PropertiesBase.td`, `ParseReflect.cpp`, `TreeTransform.h` (`CXXReflectExpr`), `SemaTemplate.cpp`, `ComputeDependence.cpp`, `StmtProfile.cpp`, `TextNodeDumper.cpp`, `ASTImporter.cpp`, `ASTReaderStmt/WriterStmt.cpp`, `SemaExpr.cpp` (forwarders) | trunk | fork `clang/test/Reflection/info-equality.cpp`, `template-instantiations.cpp` (`^^` parts); trunk tests extended (`Sema/reflection-meta-info.*`, `CodeGenCXX/reflection-mangle-itanium.cpp`, `PCH/reflection.cpp`, `AST/ast-dump-APValue-reflection.cpp`); GCC `reflect/compare*`, `mangle*`, `null*`, `parse*`, `ns*`, `serialize*` | every kind round-trips `^^`, `==`, as a template argument (distinct mangling, PCH round trip) in both evaluators; `check-clang` has no new failures | 3–4 | A |
| **R0** | Builtin infrastructure | Calling convention (§5.2). One hook in `ExprEvaluatorBase::VisitCallExpr` (classic) and one in `InterpretBuiltin` (bytecode), each calling an adapter. Evaluator-independent core `meta::evaluate(ID, MetaContext&, ArrayRef<MetaArg>, APValue&)`; dispatcher calling every group's `evaluateMeta<Group>`. Error funnel `MetaContext::fail(...)` (the R10c hook). `MetaSema` interface on `SemaProxy` with **all** methods declared and stub bodies in per-group files. Shared helpers port (950 lines). Diagnostics component `DiagnosticMetaKinds.td` (port the fork's 138 lines whole). Empty `BuiltinsMeta<Group>.td` includes. `<meta>` skeleton (`cxx/meta` + `cxx/__meta/*.h`), CMake and module map entries. Test harness: lit dirs, RUN convention, the libc++ or `<meta>`-level suite (§6). Moves `is_type` to the new scheme | `Metafunction.h`, `ExprConstantMeta.cpp:1011-1960`, `MetaActions.h`, `SemaReflect.cpp:183-270` (`CurrentCtx`), `DiagnosticMetafnKinds.td`, `DiagnosticMetafn.h` | new `lib/AST/Meta/{MetaEval.h,MetaDispatch.cpp,MetaCommon.cpp,Meta<Group>.cpp×9}`, `ByteCode/InterpBuiltinMeta.cpp`, `include/clang/AST/MetaSema.h`, `lib/Sema/SemaMetaImpl.h`, `lib/Sema/SemaMeta<Group>.cpp×9`, `Basic/BuiltinsMeta<Group>.td×9`, `Basic/DiagnosticMetaKinds.td`, `Headers/cxx/__meta/*.h`. Touch `ExprConstant.cpp` (hook plus adapter, one block), `InterpBuiltin.cpp` (hook), `AST/SemaProxy.h` (+1 virtual), `Sema/SemaProxy.h/.cpp`, `BuiltinsMeta.td`, `DiagnosticIDs.h/.cpp`, `AST/CMakeLists.txt`, `Sema/CMakeLists.txt`, `Headers/CMakeLists.txt`, `cxx/module.modulemap` | trunk, #237637; R1's header contract | rewrite fork `clang/test/Reflection/metafunction.cpp` as a dispatch test; trunk `Headers/meta.cpp`, `SemaCXX/builtin-metafunctions.cpp` keep passing | `is_type` goes through the new path in both evaluators; one sample builtin per argument shape (info, integer, pointer plus size, `T*` dummy, lvalue) round-trips; a stub group can be filled without touching any shared file | 2–2.5 | B |
| **R2a** | Splice core and expression splices | Tokens `[:` `:]`, `annot_splice`, `SpliceSpecifier`, `ParseSpliceSpecifier`, `BuildSpliceSpecifier` (**first commit, shared with R2b**). Expression splices `[:r:]`, `template [:r:]<args>`, member access `obj.[:m:]` (also base subobjects, P3293), dependent splices (`CXXSpliceExpr`, `CXXDependentMemberSpliceExpr`, `TreeTransform`), splice evaluation in both evaluators | `ParseReflect.cpp` (splice part), `ParseExpr.cpp` (+115), `ParseExprCXX.cpp` (+125), `SemaReflect.cpp:1637-1972`, `SemaExprMember.cpp` (+168), `ExprCXX.h/.cpp` (splice nodes), `TreeTransform.h` (expression part), `ASTReader/WriterStmt` (splice nodes), `SpliceSpecifier.h/.cpp`, `Lexer.cpp` | new `Parse/ParseSplice.cpp`, `Sema/SemaSplice.cpp`, `AST/SpliceSpecifier.h/.cpp`. Touch `TokenKinds.def`, `Lexer.cpp`, `StmtNodes.td`, `ExprCXX.h/.cpp`, `ParseExpr*.cpp`, `ParseTentative.cpp`, `SemaExprMember.cpp`, `TreeTransform.h`, `RecursiveASTVisitor.h`, `StmtPrinter/Profile.cpp`, `ComputeDependence.cpp`, `ExprClassification.cpp`, `SemaExceptionSpec.cpp`, `ItaniumMangle.cpp`, serialization, `ExprConstant.cpp` (splice visitor), `Compiler.cpp` | R1 | fork `splice-exprs.cpp`, `splice-expr-errors.cpp`, `splice-templates.cpp` (expression half), `p2996-ex-forward-and-back.cpp`, `p2996-ex-selecting-members-pt1.cpp`; GCC `reflect/splice*`, `splicing-base*`, `dep*` (expression ones) | the fork tests above pass (after the `-std=c++26` and builtin-name adaptation); dependent splices instantiate | 2.5–3.5 | A |
| **R2b** | Type, namespace, template and scope splices | `typename [:r:]` (`ReflectionSpliceType`), `[:r:]::` in nested-name-specifiers, namespace splices (using-directive, alias), template-name splices in types (`template [:r:]<...>` as a type), base-specifier splices, tentative-parse rules | `ParseDecl.cpp` (+112), `ParseDeclCXX.cpp` (splice part), `ParseTentative.cpp`, `SemaReflect.cpp:1283-1313, 1658-1756, 1974-2105`, `SemaType.cpp`, `NestedNameSpecifier.h/.cpp` (+100), `TypeNodes.td`/`TypeProperties.td`, `Type.h/.cpp`, `TreeTransform.h` (type part), `ASTContext.cpp` | touch `TypeNodes.td`, `TypeProperties.td`, `Type.h/.cpp`, `TypeLoc.h`, `ASTContext.h/.cpp`, `NestedNameSpecifier.*`, `ParseDecl*.cpp`, `ParseTentative.cpp`, `SemaType.cpp`, `SemaCXXScopeSpec.cpp`, `TreeTransform.h`, `TypePrinter.cpp`, `ItaniumMangle.cpp`, serialization; new code in `ParseSplice.cpp` / `SemaSplice.cpp` (own sections) | R2a's first commit | fork `splice-types.cpp`, `splice-namespaces.cpp`, `splice-templates.cpp` (type half), `p2996-wording-examples.cpp` (splice parts); GCC `reflect/splice*` (type ones), `ns*` | the fork tests above pass; type splices in templates instantiate and mangle | 2–3 | E (or A after R2a) |
| **G1** | Names and source locations | `identifier_of`, `u8identifier_of`, `has_identifier`, `display_string_of`, `u8display_string_of`, `operator_of`, `symbol_of` / `u8symbol_of`, enum `operators`, `source_location_of` | `ExprConstantMeta.cpp:2698-3036` and helpers; `<meta>` name section | `Meta/MetaNames.cpp`, `BuiltinsMetaNames.td`, `__meta/names.h`, `SemaMetaNames.cpp` (likely empty) | R0, R1 | libc++ `names.pass.cpp`, `source-location.pass.cpp`, `p2996-ex-enum-to-string` (with R9); GCC `reflect/identifier_of*`, `has_identifier*`, `display_string_of*`, `u8*` | listed tests pass in both evaluators; strings are static objects usable at run time (`define_static_string` semantics) | 1.5 | B |
| **G2** | Predicates | About 85 `is_*`/`has_*` on declarations: kinds (`is_type`, `is_alias`, `is_type_alias`, `is_namespace_alias`, `is_variable`, `is_function`, …), templates, special members, `is_user_provided`/`declared`, `is_deleted`/`defaulted`/`explicit`/`noexcept`/`final`/`virtual`/`override`, cv and ref qualifiers, storage duration, linkage (`has_c_language_linkage` new), `is_vararg_function` (new), `is_bit_field`, `has_default_member_initializer`, `is_value`/`is_object` | `ExprConstantMeta.cpp:4072-5676`; `MetaActions::EnsureInstantiationOfExceptionSpec` | `Meta/MetaPredicates.cpp`, `BuiltinsMetaPredicates.td`, `__meta/predicates.h`, `SemaMetaPredicates.cpp` | R0, R1 | libc++ `entity-classification.pass.cpp` (662 lines), `member-classification.pass.cpp` (1,091), `linkage-and-storage-class.pass.cpp`, `is-final.cpp`, `attributed-function-type-queries.pass.cpp`; GCC `reflect/is_*`, `storage_duration*`, `has_template_arguments*` | listed tests pass | 1.5–2 | C |
| **G3** | Members, scopes and templates | Iteration primitives (begin/next member, ith base, ith template argument, begin/next enumerator); `members_of`, `bases_of`, `static_data_members_of`, `nonstatic_data_members_of`, `enumerators_of`, `subobjects_of` (new), `type_of`, `parent_of`, `has_parent` (new), `dealias` of namespace aliases, `template_of`, `template_arguments_of`, `has_template_arguments`. Sema: `EnsureInstantiated`, `EnsureDeclarationOfImplicitMembers`, `HasSatisfiedConstraints`; the members-of-incomplete-or-lazily-ill-formed rules | `ExprConstantMeta.cpp:2318-2698, 3036-3475`; `SemaReflect.cpp:270-420` | `Meta/MetaMembers.cpp`, `BuiltinsMetaMembers.td`, `__meta/members.h`, `SemaMetaMembers.cpp` | R0, R1 | libc++ `members-and-subobjects.pass.cpp`, `related-reflections.pass.cpp`, `anon-union.pass.cpp`, `members-of-lazily-ill-formed-bodies.pass.cpp`, `namespace-reflection-equality-reopened.pass.cpp`, `template-arguments.pass.cpp`; GCC `reflect/members_of*` (18), `bases_of*`, `type_of*`, `template_of*`, `template_arguments_of*`, `member*` | listed tests pass with `access_context::unchecked()` until G4 lands | 2 | B (after G1) |
| **G4** | Access contexts (P2996R13, P3547) | `access_context` (`current()`, `unprivileged()`, `unchecked()`, `via()`), `current_access_context`, `is_accessible`, `is_public` / `protected` / `private`, `has_inaccessible_{nonstatic_data_members,bases,subobjects}`, filtering in `members_of` / `bases_of`. Sema: `CurrentCtx` (from the evaluation's point of use), `IsAccessible`, `IsAccessibleBase` | `ExprConstantMeta.cpp:3962-4072, 6868-7108`; `SemaReflect.cpp:206-270`; `<meta>` P3547 section (`meta:1058`) | `Meta/MetaAccess.cpp`, `BuiltinsMetaAccess.td`, `__meta/access.h`, `SemaMetaAccess.cpp` | G2 (`is_class_member`), G3 | libc++ `member-visibility.pass.cpp` (424); GCC `reflect/access_context*`; a new test set for our needs: access from member functions, friends, consteval blocks, lambdas in templates (88 GCC token-injection tests use `access_context`) | listed tests pass; `current()` is right inside consteval blocks (with R6) | 1–1.5 | C (after G2) |
| **G5** | Types, traits and layout | All type traits (about 60 `is_*_type`, `has_*`, `rank`, `extent`, …) and transformations (`remove_cv`, `add_*`, `decay`, `make_signed`, …) as **two builtins**: `__builtin_meta_type_trait(kind, info...)` → Sema's type-trait evaluation; `__builtin_meta_type_transform(kind, info)` → `BuildUnaryTransformType`. `common_type`, `common_reference`, `invoke_result` via `substitute`. `dealias` (types), `is_complete_type`, `has_complete_definition`, `is_enumerable_type`, `is_structural_type`, `size_of`, `alignment_of`, `offset_of` → `member_offset`, `bit_size_of`, `type_order` (new), `is_virtual_base_of_type` (new) | `ExprConstantMeta.cpp:6188-6456, 4912-5029, 2652`; `<meta>` trait section (not ported literally: the fork uses `substitute` per query) | `Meta/MetaTypes.cpp`, `BuiltinsMetaTypes.td`, `__meta/types.h`, `SemaMetaTypes.cpp` | R0, R1; G6 for the 3 `substitute`-based traits | libc++ `meta-type-traits.pass.cpp`, `layout.pass.cpp`, `is-complete-type-alias-sugar.pass.cpp`, `p2996-ex-getting-class-layout`, `p2996-ex-list-of-types-to-list-of-sizes`; GCC `reflect/type_trait*` (18), `type*`, `dealias*` | listed tests pass; every trait agrees with `<type_traits>` (a generated test) | 1.5–2 | D (after G6) |
| **G6** | Values: `substitute`, `extract`, `reflect_constant` | `can_substitute`, `substitute`, `extract<T>` (dummy `T*` argument, custom type checking), `reflect_constant`, `reflect_object`, `reflect_function`, `constant_of`, `object_of`, `is_value` / `is_object` semantics, template-parameter objects for class-type values. Sema: `CheckTemplateArgumentList`, 4× `Substitute`. Bytecode adapter: `APValue` ⇄ `Pointer` for class values (owned by G6) | `ExprConstantMeta.cpp:3250-3962, 5676-5759`; `SemaReflect.cpp` `Substitute*` / `CheckTemplateArgumentList` | `Meta/MetaSubstitute.cpp`, `BuiltinsMetaSubstitute.td`, `__meta/substitute.h`, `SemaMetaSubstitute.cpp`; own section in `ByteCode/InterpBuiltinMeta.cpp` and in the classic adapter | R0, R1 | libc++ `substitute.verify.cpp` (503), `to-and-from-values.{pass,verify}.cpp`, `reflection-depth.verify.cpp` (adapt: no depth counter), `p2996-ex-make-integer-sequence`; fork `clang/test/Reflection/lift-operator.cpp` (adapt or drop); GCC `reflect/substitute*`, `can_substitute*`, `extract*` (14), `reflect_constant*` (10), `reflect_object*`, `constant_of*`, `object_of*`, `value*` | listed tests pass; `decorator_result::with_next`-like class values with `info` members work as template-parameter objects | 2–2.5 | D |
| **R5** | Generation: P2996 `define_aggregate`, P3491 | `data_member_spec`, `data_member_options`, `is_data_member_spec`, `define_aggregate` (Sema `DefineAggregate`), `define_static_string`/`array`/`object`, `reflect_constant_string`/`array`. Injection-point rules (only from consteval blocks; `ConstantExprKind::ConstevalBlock` from #188665) | `ExprConstantMeta.cpp:5759-5888, 6104-6188`; `SemaReflect.cpp` `DefineAggregate`; `<meta>` `define_static_*` (`meta:2647-2680`) | `Meta/MetaDefine.cpp`, `BuiltinsMetaDefine.td`, `__meta/define.h`, `SemaMetaDefine.cpp` | G6, R6 | libc++ `define-aggregate.{pass,verify}.cpp`, `static-arrays.pass.cpp`, `p2996-ex-{simple-tuple-type,named-tuple,alt-named-tuple,struct-to-struct-of-arrays}`; GCC `reflect/define_aggregate*`, `define_static_array*`, `data_member_spec*`, `reflect_constant_array*` | listed tests pass | 1.5–2 | D (after G5) |
| **R6** | Consteval blocks (P3289) | Rebase #188665 onto our tree (lambda-based `ConstevalBlockDecl`, `ConstantExprKind::ConstevalBlock`); add `<meta>` hooks needed by R5 and G4 (the "evaluation context is a consteval block" query) | upstream #188665 (preferred over the fork's `ConstevalBlock`) | per PR (55 files: `DeclCXX.h/.cpp`, `DeclNodes.td`, `ParseDecl*.cpp`, `SemaDeclCXX.cpp`, serialization, …) | trunk | PR tests (`AST/cxx2c-consteval-blocks-ast-print.cpp`, `Parser/cxx2c-consteval-blocks.cpp`, `SemaCXX/cxx2c-consteval-blocks{,-compat}.cpp`); fork `clang/test/Reflection/cxx2c-consteval-blocks.cpp`, libc++ `p3289-consteval-blocks.verify.cpp` | PR tests pass on our tree; class-scope and namespace-scope blocks; in templates | 0.5–1 | C |
| **R7** | Annotations (P3394) | Rebase #166287 (`[[=expr]]`, `CXX26AnnotationAttr`, instantiation); fork's `annotations_of`, `annotations_of_with_type` (new), `is_annotation`, Annotation reflection kind wiring; Sema `Annotate` / `SynthesizeAnnotation` interface kept for T4 | #166287; `ExprConstantMeta.cpp:6713-6868`; fork `Attr.td` `CXX26Annotation`, `ClangAttrEmitter.cpp` (annotation part only) | `Meta/MetaAnnotations.cpp`, `BuiltinsMetaAnnotations.td`, `__meta/annotations.h`, `SemaMetaAnnotations.cpp`; PR files (`Attr.td`, `ParseDeclCXX.cpp`, `SemaDeclAttr.cpp`, `SemaTemplateInstantiateDecl.cpp`, `ClangAttrEmitter.cpp`) | R1, G3, G6 | PR `SemaCXX/cxx26-annotation.cpp`; fork `clang/test/Reflection/annotations.cpp`, libc++ `p3394-annotations.pass.cpp`, `annotations-regression.verify.cpp`; GCC `reflect/annotations*` (19) | listed tests pass | 1–1.5 | C (after G4) |
| **R8** | Parameters (P3096) | `parameters_of`, `return_type_of`, `variable_of`, `has_default_argument`, `is_explicit_object_parameter`, `has_ellipsis_parameter`, `is_function_parameter`; parameter-name consistency across redeclarations; Parameter kind | `ExprConstantMeta.cpp:6456-6713`, helpers `getParameterName` (`:1153`) | `Meta/MetaParams.cpp`, `BuiltinsMetaParams.td`, `__meta/params.h` | G3 | libc++ `p3096-fn-parameters.pass.cpp`, `param-name-consistency-instantiation.pass.cpp`; GCC `reflect/parameters_of*`, `parm*`, `variable_of*` | listed tests pass | 1 | B (after G3) |
| **R9** | Iterating expansion statements (P1306R5) | Rebase #208877 (string-injection Sema→Parser API, `annot_expr`, `annot_value_decl`); verify over `define_static_array` and `std::array`/`span` results | upstream #208877; the fork's `SemaExpand.cpp` is a different design (do not port) | per PR (23 files: `Lexer.*`, `Preprocessor.*`, `TokenKinds.def`, `ParseStmt.cpp`, `Parser.cpp`, `SemaExpand.cpp`, `Sema.h`) | trunk (tests with R5) | PR tests; trunk `SemaCXX/cxx2c-expansion-stmts.cpp`, `CodeGenCXX/cxx2c-iterating-expansion-stmt.cpp`; GCC `reflect/expansion-stmt*`; our library's 8 `template for` files | iterating form expands over constexpr ranges in both evaluators | 1–1.5 | C (first) |
| **R10a** | Constexpr exceptions core (P3068) | `throw`, `try`/`catch`, unwinding with destructors, `std::uncaught_exceptions`/`current_exception`/`rethrow_exception` in both evaluators | none (new; assessed by the other agent) | `ExprConstant.cpp`, `ByteCode/*` (many) | trunk | GCC `reflect/eh*`, P3068 tests (other agent) | per the other agent's assessment | 3–5 | F (other agent) |
| **R10b** | P3378 constexpr exception types | Constexpr `std::exception`, `bad_alloc`, `logic_error` family: in libc++ (built from our tree), and/or a decision for libstdc++ (§8 Q2) | none | `libcxx/include/__exception/*`, `stdexcept` | R10a | libc++ P3378 tests | per assessment | 1–1.5 | F |
| **R10c** | P3560 `std::meta::exception` | `std::meta::exception` in `__meta/exception.h`; switch `MetaContext::fail` from "hard diagnostic" to "throw `meta::exception(what, from, where)`" in both evaluators; metafunctions' preconditions mapped to throws | none | `Meta/MetaEval.h` (`fail`), `__meta/exception.h`, both adapters | R0, R10a, R10b, groups | GCC `reflect/error*`, our library's 17 catching files (e.g. `support/derive.hpp`, metalib `handle.hpp`) | an uncaught metafunction error is a non-constant expression with a note; a caught one is handled | 1–1.5 | F |
| **R11** | P4101 consteval-only values | Walk over `APValue` and `interp::Pointer` for non-null reflections and pointers to immediate entities; immediate-object mark on `VarDecl`/`EvaluatedStmt`; escalation by "immediate constant expression" (`CheckForImmediateInvocation`, `MarkExpressionAsImmediateEscalating`); odr-use check (`MarkDeclRefReferenced`); null `info` in CodeGen (`ConvertType`); keep discarded `^^x;` (`IgnoredValueConversions`); `bit_cast` rule | none (do not port the fork's type bit, plan §3.5); Revzin's personal fork [U] as a second reference | `SemaExpr.cpp`, `SemaDecl.cpp`, `Decl.h` (bit), `ExprConstant.cpp` (walk hook), `ByteCode/EvaluationResult.cpp`, `CodeGenTypes.cpp`, `CGExprScalar.cpp` | R1 | fork `consteval-only-types.cpp` and libc++ `p3603-consteval-only.pass.cpp` rewritten for P4101; P4101R1 examples (§3.1 of the plan); trunk `reflection-emit-meta-info-*.cpp` updated | all P4101R1 examples behave as specified, in both evaluators | 1.5–2 | A (after R2a) |
| **R12** | `__builtin_constexpr_diag` | GCC-compatible `__builtin_constexpr_diag(kind 16/17/18, tag, msg)` (as used by our libstdc++ `<meta>`: `constexpr_print_str`, `constexpr_warning_str`, `constexpr_error_str`); emitted only on non-speculative evaluation; the error kind fails the evaluation; `<meta>` wrappers | GCC fork `libstdc++-v3/include/std/meta:1866-1882` (behaviour only, no code) | `BuiltinsMetaDiag.td`, `Meta/MetaDiag.cpp`, `__meta/diag.h` | R0 | the 6 GCC tests using them | prints, warns and errors as in GCC | 0.5 | B |
| **R4** | `<meta>` consolidation and the fork's library tests | Synopsis order and P2996R13 completeness check (names missing in the fork, §2.3); libstdc++ and libc++ compatibility of the resource header; `std::meta` module map; port the remaining fork libc++ tests: `p2996-ex-*` (18), `miscellaneous`, `.sh` examples | fork `libcxx/include/meta` (rest) | `Headers/cxx/meta`, `__meta/core.h` | G1–G6, R5, R2b | the remaining fork libc++ tests (§6.2) | all 61 fork libc++ tests are ported or explicitly skipped (with reason) | 1–1.5 | E (after R2b) |
| **R13** | Modules/PCH sweep | Serialization gaps across all new nodes and kinds (splice nodes, `ReflectionSpliceType`, consteval blocks, annotation values, `define_aggregate`d classes, expansion statements); `module-imports`, `example-module` | `ASTReader/WriterStmt.cpp` (fork parts not taken earlier) | `Serialization/*` | everything above except R10 | libc++ `module-imports.sh.cpp`, `example-module.cppm`; GCC `reflect/serialize*`; `clang/test/Reflection/modules/` (PCH and C++20 modules round trip of each kind) | every lit test of the milestone also passes through a PCH round trip (lit substitution) | 1–1.5 | A |
| **I1** | Integration and acceptance | `r/integration` merge; GCC `g++.dg/reflect` conversion run (§6); our library (`support/tests`, metalib 24 tests) with our clang; both evaluators; `check-clang` and `check-cxx` with `-freflection` off unchanged | — | — | all | §6 | §6.4 | 1.5–2 | any |

**Totals** (agent-days):
- R1 3–4, R0 2–2.5, R2 4.5–6.5;
- G1–G6 9.5–12;
- R5 1.5–2, R6 0.5–1, R7 1–1.5, R8 1, R9 1–1.5;
- R10 5–8 (other agent);
- R11 1.5–2, R12 0.5, R4 1–1.5, R13 1–1.5, I1 1.5–2.
- **Total: 34.5–48**, or about **31–44** if R10 lands at the low end of its own assessment.
- This is somewhat above plan §2.2 (26–41), because R2 is split and I1 is explicit; the metafunction groups come out
  lower than plan R3 (6–9) thanks to the shared core [U].

### 4.2 Metafunction order inside each group

Port in usage order (§2.4), so that partial groups already unblock the library:
- **G1**: `display_string_of`, `u8display_string_of`, `identifier_of`, `has_identifier`, `operator_of`, `u8identifier_of`,
  `source_location_of`, `symbol_of`.
- **G2**: `is_type`, `is_function`, `is_variable`, `is_base`, `is_namespace`, `is_destructor`, `is_constructor`,
  `is_operator_function`, `is_value`, `is_object`, `is_nonstatic_data_member`, `is_class_member`, `is_static_member`,
  `is_enumerator`, `is_data_member_spec`, `is_type_alias`, `is_class_template`, `is_alias_template`, then the rest.
- **G3**: `type_of`, `members_of`, `template_arguments_of`, `enumerators_of`, `template_of`, `parent_of`, `has_parent`,
  `nonstatic_data_members_of`, `bases_of`, `has_template_arguments`, then the rest.
- **G5**: `dealias`, `remove_cv`, `is_union_type`, `is_class_type`, `is_complete_type`, `offset_of` / `member_offset`,
  `is_enum_type`, `is_array_type`, `size_of`, `bit_size_of`, then the generic trait builtins.
- **G6**: `reflect_constant`, `substitute`, `extract`, `reflect_object`, `can_substitute`, `constant_of`, `object_of`,
  `reflect_function`.

### 4.3 Lanes (trees) and waves

Plan §9.7 recommends 3 trees, or 4 with -j12 builds.
- This plan uses **lanes A–D** (4 trees) and two optional lanes:
  - **E**: a fifth tree once the GCC agents are done; about 8 GB of disk;
  - **F**: R10, which the other agent may run in its own tree.
- One agent per lane at a time. An agent switches branches inside its tree (plan §9.6).
- Header-wide rebuilds (R1's contract, node `.td` lists in R2a/R2b) take the global "one cold or header-wide build at a
  time" lock (plan §9.7).

| Wave | Days [U] | Lane A | Lane B | Lane C | Lane D | Lane E (optional) | Lane F (R10 agent) |
|---|---|---|---|---|---|---|---|
| **0** | 0–3 | **R1** (contract on day 1) | **R0** (from day 1 on R1's contract) | **R6**, then **R9** | — (or G6 from day 1.5 on R1's contract plus R0's convention draft) | — | **R10a** |
| **1** | 3–7 | **R2a** | **G1**, then **G3** | **G2**, then **G4** | **G6**, then **G5** | **R2b** (from R2a's first commit) | R10a, then **R10b** |
| **2** | 7–10 | **R11**, then **R13** | **R8**, then **R12** | **R7** | **R5** | **R4** | **R10c** |
| **3** | 10–12 | **I1** (one agent; others fix what I1 finds in their areas) | | | | | |

- Wave 0: 3–4 agents. Wave 1: 4–5 agents. Wave 2: 4–5 agents. Wave 3: 1–3 agents.
- **Without lane E**: R2b runs in lane A after R2a; R11 moves to lane C after R7; R4 moves to lane B after R12. The
  calendar grows by about 2 days.
- **T0/T1 start point**: end of wave 1 in lane B (R1, R0, R6, G1, G3 and R2a all merged), about day 7. T1 can then take
  over lane B while R8 and R12 move to whichever lane finishes first.

---

## 5. Conflict-avoidance rules

### 5.1 Ownership of shared files

| File | Owner (only this item edits it) | Others |
|---|---|---|
| `AST/Reflection.h`, `APValue.h`, `ByteCode/Reflect.h` | R1 | ask R1 (a contract change triggers a header-wide rebuild in every tree) |
| `StmtNodes.td`, `TypeNodes.td`, `DeclNodes.td`, `TokenKinds.def` | R2a (splice nodes and tokens), R2b (type node), R6 and R9 (via their PRs) | groups: never |
| `ExprConstant.cpp` | R1 (`ReflectionEvaluator`), R0 (one hook plus the adapter block), R2a (splice visitor), R10a/R10c, R11 (walk hook), G6 (adapter shapes for class values: inside R0's adapter block, own section) | G1–G5, R5, R7, R8: never |
| `ByteCode/InterpBuiltin.cpp` | R0 (one hook) | everyone else uses `InterpBuiltinMeta.cpp` |
| `ByteCode/InterpBuiltinMeta.cpp` | R0 | G6 adds class-value conversions in its marked section |
| `Sema.h` | nobody in R (R1 adds forwarders only if an upstream entry point must stay) | new Sema API goes into `Sema/SemaReflection.h` (a `SemaBase` part, `S.Reflection()`), one section per item |
| `AST/SemaProxy.h` | R0 (+1 virtual: `getMetaSema()`) | — |
| `AST/MetaSema.h` | R0 declares **all** methods for all groups (from `MetaActions` plus traits, transforms and diagnostics at a location); a group that needs a new method appends it in its own section | |
| `TreeTransform.h` | R1 (`CXXReflectExpr`), R2a (expression splices), R2b (types and NNS), R6, R9 (PRs) | add new `Transform*` methods in a block per item, not interleaved |
| `DiagnosticSemaKinds.td`, `DiagnosticParseKinds.td` | R1 and R2 only (one contiguous `// C++26 reflection` block each); R6, R7 and R9 via their PRs | groups use `DiagnosticMetaKinds.td`, one section per group |
| `CMakeLists.txt` (AST, Sema, Headers), `cxx/module.modulemap` | R0 lists every planned file at once | — |

### 5.2 Builtin calling convention (fixed by R0)

Builtins are `__builtin_meta_<std name>` where one std function maps to one builtin. Internal primitives are
`__builtin_meta_<verb>_<noun>` (e.g. `__builtin_meta_next_member_of`).

| Shape | Convention |
|---|---|
| `info`, `bool`, integers, enums | direct |
| string results | `const char*` / `const char8_t*` to a static NUL-terminated string object (the same object `define_static_string` would give); `<meta>` wraps it in a `string_view` |
| string and array arguments | `(const T*, size_t)`; the adapters read the elements through a `MetaArgReader` (classic: lvalue-to-rvalue per element; bytecode: `Pointer::atIndex(i).deref<T>()`) |
| class arguments (`access_context`, `data_member_options`) | decomposed by `<meta>` into scalar or `info` arguments |
| `vector<info>` results | **changed by G3 (2026-12-02):** a native gather, `size_t __builtin_meta_members_gather(info *dst, size_t cap, info r, unsigned query, info scope, info designating)`: called once with `dst = nullptr` for the count, then into `vector::data()` (ported from brevzin ab125a55). Covers members_of, bases_of, static/nonstatic_data_members_of, subobjects_of, enumerators_of, template_arguments_of. Reasons: a `begin`/`next` cursor would round-trip a member `Decl` through our typed `ReflectionValue`, which breaks for class/template redeclarations; one native walk instead of one interpreted call per element. Needs `MetaContext::writeElement`, bytecode adapter only. Access filtering only when `scope` is non-null (`unchecked()` passes null) through the G3→G4 hook `meta::isAccessibleIn` (MetaEval.h; stub fails as not implemented until G4) |
| `source_location` result | a pointer to a `__impl` object, as `__builtin_source_location` does |
| type-generic (`extract<T>`, `reflect_constant<T>`, `reflect_object`) | `CustomTypeChecking`. `extract` takes a dummy `static_cast<T*>(nullptr)` first argument that carries `T`; `reflect_object` takes an lvalue |
| errors | only through `MetaContext::fail(diag, args…)`, which R10c turns into throwing `std::meta::exception` |

T0's H2 reuses this machinery: token-injection builtins become one more group (`BuiltinsTokenInjection.td`,
`MetaTokens.cpp` in T's own files), registered in the dispatcher. This replaces plan §4.2 H2's "default: case".

### 5.3 Per-group file set (created empty by R0)

For each group `X` in {Names, Predicates, Members, Access, Types, Substitute, Define, Params, Annotations, Diag}:
- `clang/include/clang/Basic/BuiltinsMetaX.td`, included from `BuiltinsMeta.td`;
- `clang/lib/AST/Meta/MetaX.cpp`, which defines `bool evaluateMetaX(unsigned ID, MetaContext&, ArrayRef<MetaArg>, APValue &Result, bool &Handled)`;
- `clang/lib/Sema/SemaMetaX.cpp`, holding the `MetaSemaImpl` method bodies for that group;
- `clang/lib/Headers/cxx/__meta/X.h`, included from `cxx/meta`;
- `clang/test/Reflection/X/`.

Further rules:
- `MetaCommon.cpp` and `MetaEval.h` are append-only. Each group appends helpers in its own marked section.
- A helper that exists in another group's file is moved to `MetaCommon.cpp` by whoever needs it second.

### 5.4 The Sema service (H5)

- `SemaProxy` gains `virtual MetaSema *getMetaSema()`. `EvalProxy` returns its `MetaSemaImpl`.
- `MetaSema` (AST side, abstract) holds the fork's `MetaActions` methods, minus the `reflect_invoke` and `define_enum`
  ones, plus:
  - `evaluateTypeTrait(TypeTrait, ArrayRef<QualType>)` and `transformType(UnaryTransformType::UTTKind, QualType)`
    (G5);
  - `currentAccessScope()` (the point of evaluation, needed by G4 and R6);
  - `diagnoseAt(SourceLocation, …)`.
- Metafunctions that need Sema and run without a `SemaProxy` fail with the note "requires semantic analysis". Today
  every manifestly-constant-evaluated path constructs an `EvalProxy` (9 sites) [V].
- Whether R0 must add more sites is checked by its dispatch test (e.g. default arguments, NTTP defaults) [U].
- T adds `TokenInjectionActions` next to `MetaSema` (plan H5).

### 5.5 Branches

- One branch per item: `r/<id>-<name>`, based on `r/base`, which is trunk plus the three cherry-picks plus R1 plus R0.
  Wave-1 items rebase onto `r/base` once R1 and R0 merge.
- `r/integration` merges every finished item daily. Conflicts there are resolved by the item that arrived second.
- Upstream rebase: weekly, by the lane that is between items (plan §2.3).

---

## 6. Test strategy

### 6.1 Compiler-level tests (`clang/test/Reflection/<area>/`)

- No standard library. Tests use `^^`, splices and either the builtins directly or tiny local wrappers. This is the
  style of trunk's `SemaCXX/builtin-metafunctions.cpp` and `Headers/meta.cpp`.
- **Every test runs both evaluators** (two RUN lines, the trunk convention [V]).
- Fork tests:
  - `-std=c++23 -freflection` becomes `-std=c++26`; trunk requires C++26 [V].
  - Fork-only flags (`-fparameter-reflection`, `-fannotation-attributes`, `-fexpansion-statements`) are dropped.
    `-freflection` enables all of C++26.
- The fork's 17 tests are distributed as in the item table. `p3385-unsupported-attributes` and
  `p3867-define-encoded-static-string` are skipped (out of scope). `lift-operator` is adapted or dropped by G6.
- PCH round trip: R13 adds a lit substitution that runs every reflection test through `-emit-pch` / `-include-pch`.

### 6.2 Library-level tests (`<meta>` with a real standard library)

The fork's 61 libc++ tests stay as files under `libcxx/test/std/experimental/reflection/`, with the fork's names, and
run through libc++'s lit with our clang and libc++ built from our tree. The runtimes are in the sparse checkout.
- A lit parameter adds `-fexperimental-new-constant-interpreter` for the second evaluator.
- Owners: each group ports its files (item table).
- Skipped:
  - `entity-proxies`, `p3385-*` (3), `p4033-*` (3), `reflect-invoke.*` (2), `define-encoded-static-string.*` (2);
  - reason: outside C++26 and unused by us.
- Rewritten under P4101: `p3603-consteval-only`.
- That leaves **50 tests to port**.
- Our `<meta>` must also compile against libstdc++ (the header includes only public std headers). A smoke target
  compiles all 50 with the system libstdc++ (§8 Q2).

### 6.3 GCC `g++.dg/reflect` (666 tests)

- Converted with the phase-0 dg→lit converter into `clang/test/Reflection/gcc/` (or an out-of-tree lit suite if their
  license header makes in-tree inclusion awkward [U]).
- Policy:
  - `dg-do run` and `dg-do compile` tests without `dg-error` must pass.
  - Tests with `dg-error` are checked for "fails to compile", without message matching. GCC wording differs.
  - Tests of GCC-only behaviour are listed in a skip file with reasons.
- Each group owns its prefix (item table). I1 runs the whole set and reports the pass rate per prefix.

### 6.4 Acceptance of the milestone (I1)

1. All `clang/test/Reflection/**` tests pass in both evaluators and through PCH.
2. The 50 ported fork libc++ tests pass with libc++, and compile with libstdc++.
3. At least 90% of the convertible GCC `g++.dg/reflect` tests pass [U threshold]. The rest are listed, with a reason
   for each.
4. Our library builds with our clang: `support/tests` and metalib's 24 tests, in their non-token-injection parts.
5. `check-clang` and `check-cxx` show no change with `-freflection` off (zero diff, plan V).

---

## 7. Representation decision

**Decision.**
- R1 builds on **merged trunk**, plus cherry-picks of **#232074** (types and aliases), **#242722** (ADL) and **#237637**
  (header location).
- It does **not** cherry-pick #236991.
- R1 defines its own typed `ReflectionValue` covering all kinds:
  - It keeps #236991's names: `ReflectionValue`, `getKind()`, `castAsType()`, `CreateUnsafe(kind, void*)` for the
    bytecode serialization path.
  - Internally it is `{ReflectionKind, const void*}`, with one typed constructor and one asserting accessor per kind.
  - **Types are stored as a `QualType`** (opaque pointer), not a `TypeSourceInfo*`. `CXXReflectExpr` keeps the
    `TypeSourceInfo` for source locations.
  - Values and objects are stored as an `ASTContext`-uniqued node `{QualType, APValue}`. No `ReflectionDepth` field on
    `APValue`.

Reasons:
1. **#236991 is contested on exactly this point** [V]. katzdm (who led the fork) and cor3ntin both object to
   `TypeSourceInfo*` in `APValue`, partly because of caching. Sirraide has not yet agreed. Taking it now means taking a
   design that will probably change. Our design follows the reviewers' direction, so it moves toward the likely
   outcome.
2. **#236991 covers only Null and Type.** Its `PointerUnion<const TypeSourceInfo*, const NamespaceDecl*>` does not scale
   to about 11 operand kinds:
   - `QualType` is not a `PointerUnion` member (its low bits are qualifiers);
   - a union of about 10 pointer types needs 4 tag bits, while 8-byte-aligned AST nodes offer 3;
   - with the kind stored separately, the union's tag is redundant.
   - R1 must rewrite those lines anyway [V for the PR text, U for the bit budget of every operand type].
3. **#232074 is functional and independent of #236991** [V: separate commits off trunk]. It gives the hard part of
   type reflection: alias templates normalized by rebuilding the specialization; VLAs rejected; a fixed null-`info` NTTP
   crash. Taking it saves about a day.
4. **Merging back**:
   - if upstream lands #236991 as is, our version differs in storage and naming only, a mechanical change limited to
     R1's files;
   - if upstream lands #232074 changed, R1's cherry-pick is dropped and re-adapted in the next weekly rebase.
5. The fork's value representation (depth counter on every `APValue`) is not taken. It changes a hot core type for the
   rare reflection-of-a-reflection case. A uniqued `{type, value}` node keeps `APValue` unchanged and makes equality a
   pointer comparison [U: whether the fork's choice was for speed is not documented].

Hand-over to upstream (decision D7 of the plan): R1's design is a useful comment on #236991. Posting it is the owner's
call.

---

## 8. Open questions for the user

1. **How many trees, now?** Plan §9.7 says 3 (2 while the GCC agents are busy), 4 with -j12. This breakdown assumes 4
   (lanes A–D) plus optional E. With 3 trees, the calendar goes from about 10–12 to about 13–15 days.
2. **Which standard library serves `<meta>`-level tests and constexpr `std::exception` (P3378)?** Options:
   - (a) libc++ built from our tree. Upstream status: P3378 not done, so R10b implements it in libc++.
   - (b) the system libstdc++ (GCC 13 or 14 on Ubuntu 24.04): no constexpr exceptions [U].
   - (c) the GCC fork's libstdc++ (GCC 16 trunk; P3068/P3378 in libstdc++ [U, not checked]), which is also what our
     token-injection tests use today.
   - Recommendation: (a) for the fork's tests, plus a libstdc++ smoke compile; (c) for running our library's tests
     until R10b lands.
3. **Fork extensions outside C++26**: P3385 attribute reflection, entity proxies, P4033 `define_enum`, `reflect_invoke`,
   P3867. The proposal skips them all (about 1.15K lines of `ExprConstantMeta.cpp` and 13 libc++ tests). Agree?
4. **Builtin shape vs upstream.** Upstream so far has one builtin per std function (`__builtin_meta_is_type`). We add
   internal primitives (member iteration, generic type-trait and transform builtins) where one-per-function would cost
   speed or about 60 near-identical builtins. When upstream lands its own versions, ours are renamed. Accept the
   divergence?
5. **GCC `g++.dg/reflect` tests in-tree or out of tree**, and the pass-rate threshold for acceptance (proposed: 90% of
   the convertible tests, every exception listed).
6. **Rebasing #188665, #166287 and #208877.** They are upstream authors' unmerged work. Cherry-picking them into our
   tree is fine under the license. Should we tell the authors (D7), or just credit them in commit messages
   (`Co-authored-by:`)?

---

## Appendix: commands used

- trunk:
  - `git grep -n reflect…`;
  - `git show 300a2bcecf:clang/lib/Headers/meta`;
  - `git log -- clang/include/clang/AST/SemaProxy.h` → d7a7bd16672 (#205557).
- PRs:
  - `gh pr view <n> -R llvm/llvm-project --json …,files,commits`;
  - `gh api repos/llvm/llvm-project/pulls/<n>/reviews` and `…/issues/<n>/comments`.
- fork: `git diff --numstat b1774222c761 HEAD -- clang libcxx`; function lengths of `ExprConstantMeta.cpp` from an
  awk scan (scratch: `/opt/clang-ti/scratch/c26-breakdown/ecm-funcs.txt`).
- library usage:
  - `grep -rhoE 'meta::[a-z_][a-z_0-9]*' support cppsyn metalib/src examples | sort | uniq -c`, plus file counts per
    name;
  - GCC tests: the same over `g++.dg/{token-injection,decorators,modules/token-*}`.

---

## Addendum (coordinator, end of phase 0)

- **Tickets.** Every item above is a ticket in the tree (`recon/clang/tickets.md`, source of truth
  `/opt/clang-ti/tickets/tree.json`): R0 and R1 were split by their workers (R0-CORE, R0-HELPERS; R1-CONTRACT,
  R1-PARSE, R1-TEMPLARG, R1-SER, R1-TMPLKW); R10 is split into stages R10A–R10D following
  `spikes/constexpr-exceptions.md`; R-DRIVER (forward `-freflection` from the driver) was added.
- **Done** (merged into `r/integration`): R1-CONTRACT (with the cherry-picks of #232074 and #242722), R1-PARSE.
  In progress: R0-CORE (with #237637), R1-TEMPLARG.
- **R10 size**: the constexpr-exceptions spike estimates 8–12 agent-days for both evaluators (above the 5–8 used
  here); stage A (throw + "uncaught exception" diagnostic) is the temporary convention; stage C adopts upstream's
  ByteCode PR #189410.
- **Evaluators**: trunk's bytecode interpreter accepts our `std::string`/`std::vector` generator code (clang-20's did
  not) and needs about 0.41x the instructions of the classic evaluator per `println!`-style call
  (`spikes/s4-evaluator-speed.md`, addendum). The "both evaluators, one core" rule of §5.2 stands.
