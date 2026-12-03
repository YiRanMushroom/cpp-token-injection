# Spike S3: deferred class completion and class mutation in Clang

Phase 0, reading and design. The class-mutation part comes with a test patch that has not been built yet.
Trees read:
- trunk `/opt/clang-ti/llvm-project` at `300a2bcecfda`;
- the reading copy `/opt/p3294/scratch/clang-plan/trunk` at `42480155`. Its `SemaType.cpp`, `SemaDecl.cpp` and `DeclCXX.cpp` are byte-identical to trunk, and the key line numbers below were re-checked on trunk;
- the GCC fork, branch `lazy-complete` (tip `9b86635c8f8`, read through git objects only).

Facts checked in source are marked **[V]**, estimates **[U]**. `file:line` is at trunk `300a2bcecfda` unless noted.

## 0. Summary

### Deferred completion

**Recommendation: design (i).** A deferred class is in a third state, "pending": it has definition data, but `isCompleteDefinition()` and `isBeingDefined()` are both false, and a new pending bit is set.
- All "needs a complete type" paths in Sema funnel into one function, `Sema::RequireCompleteTypeImpl` (`SemaType.cpp:9936`). One hook there covers the 148 `RequireCompleteType` calls, the 52 `isCompleteType` calls, `RequireCompleteDeclContext` and `RequireCompleteExprType`. **[V]**
- The direct completeness tests that bypass Sema number about 1,000 grep hits across Sema/AST/ByteCode/CodeGen/Serialization. Under (i) they see a pending class exactly as they see a class that is being defined, or one that is forward-declared and completed later in the TU. Clang already handles both states. **[V]**
- I read all the hits for `isCompleteDefinition()` and `isBeingDefined()` in Sema, AST, ByteCode and CodeGen (about 140 non-HLSL lines), and samples of the rest:
  - **6 sites need a pending-aware change (b);**
  - **1 would break (c):** `Type::isIncompleteType`'s `InjectedClassName` case (`Type.cpp:2703`), which reports a pending class as complete;
  - **2 policy sites:** lazy implicit-member declaration, and `__is_complete_type`;
  - the rest are harmless (a). About 15 of them merely skip a warning while the class is pending.
- Design (ii) (complete at `}`, freeze at first layout) inverts the failure mode. Every bypass site would read definition data that can still change, and about 780 property readers and 214 `getASTRecordLayout` callers have no single funnel. Rejected.
- **Cost of (i): about 700–900 lines** in Sema, Parser and AST, comparable to GCC's 746 lines in `gcc/cp`. **[U]** About 40% of it is the parser re-entry (H7), shared with spike S2.

### Class mutation

`CXXRecordDecl::recomputeDefinitionData()` resets definition data and replays it: reset every bit in `CXXRecordDeclDefinitionBits.def`, call `setBases` again, then `addedMember` over the remaining decls in declaration order.
- The replay is sound before completion: the original parse ran in the same order. Four Sema-side extras are needed:
  - pure virtual functions;
  - the MS `abstract` specifier;
  - the inherit-constructors flag on base specifiers;
  - overriders computed again after `add_base`.
- Nothing is lazily cached while a class is open, provided implicit special members are never declared before completion. That is already true for a class being defined, and must be enforced for pending classes.
- The actual invalidation list is short: `FieldCollector`, `UnusedPrivateFields`, the late-parse lists, the class `Scope`/`IdResolver`, `VisibleConversions`, the ODR hash and `FieldDecl::CachedFieldIndex`.
- **The patch is built and tested** on branch `spike/class-mutation` (worktree `/opt/clang-ti/wt-mut/llvm-project`, final commit `8134ee660a7e` on trunk `300a2bcecfda`):
  - 4 lit files, 34 cases, all pass;
  - with the recompute switched off, 15 assertions fail; with the overrider step switched off, 5 fail;
  - no regressions in SemaCXX, CXX/class, CXX/special and SemaTemplate (1,932 tests). Details in §7.0.

> **Update (2026-12-02, owner decisions on the GCC side):** deferred class completion is dropped. Classes complete at `}`. `remove` applies only to the entity itself, by its own decorator, during its own declaration. Class-level work is additive (`add_members`, `add_base`, `annotate`). §1–§5 stay as an audit note. §8 says which parts of the design and the patch survive.

## 1. Semantics to reproduce (from the GCC `lazy-complete` branch)

**Gate.** `-ftoken-injection` in GCC, not plain `-freflection`. The Clang port should use the same token-injection flag.

**Triggers.** GCC has four hooks; each skips a class while members are being injected into it:
- `complete_type` (the `else if CLASSTYPE_PENDING_COMPLETION` branch next to template instantiation). It triggers on:
  - object definitions, `sizeof`, `alignof`, `new`;
  - function *definitions* with a by-value parameter or return;
  - `p->a`, conversions, base clauses, data members of another class;
  - type traits;
  - `size_of`, `is_complete_type` and `members_of`.
- `lookup_member`: qualified `C::x`, using-declarations, `^^C::x`.
- `push_nested_class`: out-of-class member definitions.
- `function_body_of` / `body_tokens_of` of a waiting body.

ADL also completes the class: `adl_class` calls `complete_type`. **[V]** (`name-lookup.cc` on the branch.)

**Not triggers:** pointers, references, function *declarations* with by-value types, unqualified use of the name.

**At `}`:** members are declared and nothing else is done; bodies, default arguments, noexcept-specifications and NSDMIs wait.

**At completion:**
1. re-enter the scope;
2. run `on_class_completing` / `on_derived`;
3. `finish_struct`: layout, implicit members, checks;
4. late-parse bodies, then `on_finalize`.

Consequence: bodies see declarations made between `}` and the first use (GCC KI 354).

**Exceptions** (complete at `}` as before):
- unnamed classes, closures, anonymous aggregates;
- templates and everything inside them, all specializations;
- local classes;
- system-header classes;
- decorated classes;
- any class followed by a declarator (`struct S{} s;`): deferral requires `;` right after `}`.

**Nested classes** defer only while the enclosing class does. A data member of the nested type completes the nested class at once, but its bodies wait for the outer class.

**End of TU:** classes are completed in `}` order, before `at_runtime` code, modules, PCH and debug info. Pending classes are never streamed (KI 357).

**After completion:** allowed are member functions, static data members, nested types, aliases and friends. Rejected, with a note "required to be complete here":
- non-static data members, virtual functions, constructors, destructors, assignment operators;
- using-declarations;
- the first conversion function.

KI 361: completion in an unevaluated or SFINAE context is permanent.

## 2. How "needs a complete type" routes in Clang

**[V]** The entry points all end in `RequireCompleteTypeImpl` (`SemaType.cpp:9936`):
- `RequireCompleteType` (with a diagnostic) and `RequireCompleteSizedType`;
- `isCompleteType` (no diagnostic; `Sema.h:15891`);
- `RequireCompleteExprType` (`SemaType.cpp:9715`);
- `RequireLiteralType` (through `isCompleteType`);
- `RequireCompleteDeclContext` (`SemaCXXScopeSpec.cpp:173`). It returns early for `isBeingDefined()`, which is why lookup inside a class body works.

`RequireCompleteTypeImpl` itself:
1. MS member-pointer inheritance model (it calls `isCompleteType` on the class, so in the MS ABI forming `int S::*` completes `S`).
2. `T->isIncompleteType(&Def)`, which for records is `!RD->isCompleteDefinition()` (`Type.cpp:2701`).
3. If the type is complete: a reachability check for modules.
4. If incomplete: `ExternalASTSource::CompleteType(Tag)`, but only when `Tag->hasExternalLexicalStorage()` (LLDB, lazy PCH). It re-checks after.
5. Instantiate class template specializations (`TSK_Undeclared`) and member classes of templates. It re-checks after.
6. Diagnose, with the note `note_type_being_defined` or `note_forward_declaration`.

**The third case fits between steps 4 and 5:**

```cpp
if (auto *RD = dyn_cast_or_null<CXXRecordDecl>(Tag); RD && RD->isPendingCompletion()) {
  CompletePendingClass(Loc, RD);             // Sema + parser callback
  if (!T->isIncompleteType())
    return RequireCompleteTypeImpl(Loc, T, Kind, Diagnoser);
}
```

**Reusing `ExternalASTSource::CompleteType` instead is not worth it.**
- It requires `hasExternalLexicalStorage()`, which makes every lookup into the class consult the external source (`FindExternalVisibleDeclsByName`) and interferes with PCH/modules multiplexing.
- The AST-side hook in `getASTRecordLayout` (`RecordLayoutBuilder.cpp:3460`) fires only when there is no definition at all, which is never the case for a pending class.

**Callers of `isCompleteType` that complete as a side effect** (52 call sites; all listed and read by function name). They trigger completion of a pending class exactly as they trigger template instantiation:
- casts;
- initialization and overload resolution (derived-to-base, conversion functions, list-init);
- `IsDerivedFrom` (`SemaDeclCXX.cpp:3124`);
- ADL (`SemaLookup.cpp:3127`, matches GCC);
- `&obj` (operator& lookup);
- `delete`;
- type-trait convertibility.

One oddity: `ActOnFunctionDeclarator` (`SemaDecl.cpp:11282`) calls `isCompleteType` on every parameter of a `noinline` function, before an HLSL-only test. So `[[gnu::noinline]] void f(S);` would complete `S`. Gate it with `LangOpts.HLSL` (a one-line upstreamable fix).

## 3. Direct completeness tests: counts and classification

### 3.1 Counts (grep, trunk `300a2bcecfda`, `.cpp` files)

| predicate | Sema | AST (incl. ByteCode) | of which ByteCode | CodeGen | Serialization | Parse |
|---|---:|---:|---:|---:|---:|---:|
| `isCompleteDefinition()` | 93 | 41 | 3 | 12 | 10 | 0 |
| `isIncompleteType(` | 63 | 43 | 12 | 21 | 0 | 0 |
| `hasDefinition()` | 63 | 38 | 0 | 31 | 0 | 0 |
| `isBeingDefined()` | 34 | 11 | 0 | 0 | 0 | 0 |
| `getDefinition()` (all decl kinds) | 126 | 87 | 2 | 41 | 10 | 2 |
| `getASTRecordLayout(` | 6 | 115 | 14 | 93 | 0 | 0 |
| funnel: `RequireCompleteType(` / `isCompleteType(` | 148 / 52 | – | – | – | – | – |

The 93 Sema `isCompleteDefinition()` hits include 48 in `HLSLBuiltinTypeDeclBuilder.cpp` and `HLSLExternalSemaSource.cpp`, which are irrelevant here. `hasDefinition()` and `getDefinition()` also count ObjC, VarDecl, FunctionDecl and concept uses: roughly 40% of the Sema and AST `hasDefinition()` hits are ObjC.

### 3.2 Why (i) makes most sites harmless

A pending class has `DefinitionData`, so `hasDefinition()` and `getDefinition()` are non-null. It is neither complete nor being defined. Every site therefore sees one of two existing states:
- **"being defined"**: class members are visible, bits are intermediate. Sites that test `hasDefinition()` or walk bases and fields behave as they do inside a class body.
- **"forward-declared, completed later in the TU"**: sites that test `isCompleteDefinition()` or `isIncompleteType()` bail out conservatively. They either produce no constant, skip a warning, or diagnose only after `RequireCompleteType` failed, which no longer happens because the funnel completes the class.

CodeGen already supports a record that is incomplete when first seen and complete later in the same TU:
- `CodeGenTypes::ConvertRecordDeclType` leaves an opaque struct (`CodeGenTypes.cpp:810`);
- `HandleTagDeclDefinition` → `UpdateCompletedType` fills it in;
- debug info uses forward declarations followed by `completeType`.

Under (i), `ActOnTagFinishDefinition` (and with it `HandleTagDeclDefinition`) runs at real completion, so CodeGen never sees a "complete but unfrozen" class. **[V]**

### 3.3 Classification under design (i)

| library / predicate | read | (a) harmless | (b) needs pending-aware change | (c) would break |
|---|---|---|---|---|
| Sema `isCompleteDefinition` (45 non-HLSL) | all | 41 (26 neutral, 15 "skip a warning or note", e.g. `SemaCast.cpp:615,1077,1119`, `SemaChecking.cpp:11474`, `SemaDeclAttr.cpp:225`, `SemaLambda.cpp:2092`) | 4: `DeclSpec::hasTagDefinition` (`DeclSpec.cpp:435`, its 10 parser users); `isAttributeTargetADefinition` (`SemaDecl.cpp:2832`); `CheckAlignOfExpr` member case (`SemaExpr.cpp:4636`, call `isCompleteType` first); `LookupDirect` conversion templates (`SemaLookup.cpp:1161`, treat pending like complete) | 0 (1 if system-header classes were deferred: the assert at `SemaInit.cpp:8757` for `std::initializer_list`) |
| Sema `isBeingDefined` (32 non-HLSL; 9 overlap with the row above) | all | 30 (the funnel or a re-entry covers them: `IsDerivedFrom`, `AddMemberOperatorCandidates`, `isAbstractType` (returns false while pending, the same as for a forward declaration), `exceptionSpecNotKnownYet`, …) | 2: **`CanDeclareSpecialMemberFunction`** (`SemaLookup.cpp:1014`) must return false for pending classes, or lookup declares implicit members from intermediate bits; the destructor "not selected" marking (`SemaDecl.cpp:9818`), handled by the general rule that injection into a pending class sets `isBeingDefined` again | 0 |
| Sema `isIncompleteType` (63) | 15 contexts, all lines | rest | 1: `UTT_IsCompleteType` (`SemaTypeTraits.cpp:1071`) should complete first, as GCC's `is_complete_type` does | 0 |
| Sema `hasDefinition` (63) | 12 contexts, all lines | all read: pending behaves like being-defined; trait uses follow `RequireCompleteType` | 0 | 0 |
| AST `isCompleteDefinition` (38 outside ByteCode) | all lines, 10 contexts | ASTImporter (13), dumpers/printers (6), `Decl.cpp` getters and asserts, `ExprConstant.cpp:3357` (not a constant), `InferAlloc.cpp:56`, `CXXInheritance.cpp:132`, `DeclCXX.cpp:1214`; `RecordLayoutBuilder.cpp:3472` asserts, but is reached only after the funnel | 0 | 0 |
| AST `isBeingDefined` (11) | all | 10 (`DeclBase.cpp:2196`, `DeclCXX.cpp:809` and others; correct with the re-entry rule) | 0 | **1: `Type::isIncompleteType`, `InjectedClassName` (`Type.cpp:2703-2710`)**. It returns "complete" for any class not being defined, so a pending class reached through its injected-class-name type (e.g. by-value return type `S` of a member declared in the class) would skip the funnel, and layout would later assert. Change the test to `isBeingDefined() \|\| isPendingCompletion()` |
| ByteCode (3 + 12) | all | all fail gracefully (`Program.cpp:203` returns null, `Compiler.cpp:4693` dummy) | 0 | 0 |
| CodeGen (12 + 21 + 31) | all `isCompleteDefinition`, 6 contexts | all: the incomplete-then-complete path. Corner case: RTTI for `S*` emitted while `S` is pending gets the Itanium "incomplete class" flag and internal linkage (`ItaniumCXXABI.cpp:3793`), the same as for a class completed later in the TU in ordinary C++ | 0 | 0 |
| Serialization (10) | lines | pending classes are completed before the AST writer runs (end-of-TU rule) | 0 | 0 |

**Totals.** About 140 lines read fully plus samples:
- (b) **7**: 4 + 2 + 1;
- (c) **1**;
- policy sites **2**: the `noinline`/HLSL oddity, and whether ADL and `members_of` complete (see §7, Q1).

The audit cost that §0 of the plan feared ("hundreds of sites") is real only for design (ii).

## 4. The three designs

**(i) Third state "pending"** (recommended).
- `isCompleteDefinition()` stays false until real completion. The class acts like "being defined" from the inside and like "forward-declared" from the outside.
- One funnel hook, 7+1 site fixes, and the parser deferral.
- Failure mode: some site that should have triggered completion doesn't. You get a conservative answer or a missed warning, and the class completes at the next real use or at end of TU.

**(ii) Call `completeDefinition()` at `}`; defer implicit members, `CheckCompletedCXXClass` and bodies; set a frozen bit at first layout or size need.**
- The funnel would have to fire in the *complete* branch of `RequireCompleteTypeImpl` (cheap).
- But every site that reads a complete class without Sema would read unfrozen data:
  - 214 `getASTRecordLayout` callers (AST 115, CodeGen 93, Sema 6);
  - about 1,000 `getTypeSize`/`getTypeInfo`-style calls;
  - about 780 readers of definition-data properties (`hasTrivial*`, `isAggregate`, `isPolymorphic`, `isEmpty`, `isPOD`, `isLiteral`, …; Sema 351, AST 293, CodeGen 139 by grep).
- Freezing from `getASTRecordLayout` needs an AST→Sema→Parser callback that can run decorators and parse bodies from inside constant evaluation or CodeGen.
- A complete class also lets `CanDeclareSpecialMemberFunction` pass, so implicit members, `SpecialMemberCache` entries and `VisibleConversions` would be computed before mutations and become stale.
- Failure mode: silently wrong answers. Rejected.

**(iii) D5 fallback: complete at `}`, only additions afterwards.**
- About 150 lines **[U]**. Clang already adds implicit members to complete classes, with `ASTMutationListener::AddedCXXImplicitMember`.
- No audit. Loses the 续二 semantics (no edits from namespace-scope consteval blocks after `}`).

## 5. Recommended deferred-completion design for Clang

### 5.1 What is deferred, and when the parser decides

Late parsing at `}`, as it is now (`ParseDeclCXX.cpp`):
- `ActOnFinishCXXMemberSpecification` (line 3780) runs `ActOnFields` → `completeDefinition` → `CheckCompletedCXXClass` → `AddImplicitlyDeclaredMembersToClass`.
- Then, only for the outermost class: `ParseLexedPragmas`, `ParseLexedAttributes`, `ParseLexedMethodDeclarations` (default arguments, noexcept), `ActOnFinishCXXMemberDecls`, `ParseLexedMemberInitializers`, `ParseLexedMethodDefs` (3804), `ActOnFinishCXXNonNestedClass`.
- Then `ActOnTagFinishDefinition` (3813).
- `ParsingDef.Pop()` deallocates the `ParsingClass` with its cached tokens. **[V]**

A class is deferrable when all of the following hold:
- token injection is on;
- it is named, not a template or a member of one, not local, not in a system header, not a closure;
- it is not decorated;
- it is the outermost class, or nested in a deferred class;
- `Tok` is `;` right after `}`.

At `}` for a deferrable class:
1. Process the trailing attributes now (`ProcessDeclAttributeList`). Layout attributes are stored on the decl, so this is safe.
2. Call the new `ActOnPendingClassDefinition(TagDecl)`: `setBeingDefined(false)`, set the pending bit, move the class's `FieldCollector` segment into per-class Sema state, `FieldCollector->FinishClass()`.
3. Detach the `ParsingClass` from `ClassStack` without deallocating it, and store it in `Parser::PendingClasses[RD]`.
4. Exit the class scope.

`#pragma pack` is already an attribute on the record, applied at `ActOnTag`.

### 5.2 Completion in two halves

**(A) Sema half.** Done by `Sema::CompletePendingClass(Loc, RD)`, from the funnel or at end of TU. Steps:
1. Push a new non-SFINAE `CodeSynthesisContext` kind, `ClassCompletion`. It gives the "required to be complete here" note for free through `PrintInstantiationStack`, and keeps errors hard (GCC KI 361).
2. `SavePendingParsedClassStateRAII` (`Sema.h:14731`, already used when instantiating a class template in the middle of another class).
3. `ContextRAII` to the class's parent; `setBeingDefined(true)`.
4. Run the H8 work queue (`on_class_completing`, `on_derived`).
5. `ActOnFinishCXXMemberSpecification`, taking the fields from the saved list.

Nested pending classes are completed (A) first, in `}` order.

**(B) Parser half.** Done through the H7 parser callback: the stored `ParsingClass` tail, i.e. the lexed pragmas, attributes, method declarations, member initializers and method definitions; then `ActOnFinishCXXNonNestedClass` and `ActOnTagFinishDefinition`.

Scope isolation: save the current scope, set `CurScope = TUScope`, re-enter namespaces and the class with `MultiParseScope`. The late-template-parse re-entry (`ParseLateTemplatedFuncDef`, `ParseTemplate.cpp:1453`) is the precedent, but it pushes onto whatever scope is current, which is wrong in the middle of a function body. Save and restore parser state as in plan P3.

**(B) runs right after (A) unless the preprocessor is backtracking** (`PP.isBacktrackEnabled()`).
- Annotating `S::x` during tentative parsing reaches `RequireCompleteDeclContext`. This is common: statement/declaration disambiguation.
- Tokens entered during backtracking are recorded in the backtrack cache and would be replayed.
- In that case (B) is queued and run at the next point where the parser is not backtracking: statement or declaration boundaries, `ParseTopLevelDecl`, end of TU.

**Body-need sites force a queued (B)**, or diagnose if still backtracking. All of these already have a "not yet parsed" path to hook:
- constexpr calls (`MarkFunctionReferenced`), `DeduceReturnType`;
- NSDMI use (`BuildCXXDefaultInitExpr`), default argument use;
- `ResolveExceptionSpec` (`EST_Unparsed`).

**End of TU:** loop over pending classes in `}` order at the start of `ActOnEndOfTranslationUnit` (`Sema.cpp:1299`), before pending instantiations, vtables, PCH and modules, until no new ones appear.

**Injection into a pending class** (a namespace-scope consteval block): set `isBeingDefined(true)` and push the class `Scope` for the duration. Every "inside the body" site then behaves as at `}`, e.g. destructor selection and `CanDeclareSpecialMemberFunction`.

### 5.3 Hook sites (complete list for (i))

| # | site | change |
|---|---|---|
| 1 | `Sema::RequireCompleteTypeImpl` (`SemaType.cpp:9936`) | third case, §2 |
| 2 | `Type::isIncompleteType`, `InjectedClassName` (`Type.cpp:2703`) | treat pending as incomplete (the (c) site) |
| 3 | `CanDeclareSpecialMemberFunction` (`SemaLookup.cpp:1014`) | false for pending; also keeps `LookupSpecialMember`'s assert valid |
| 4 | `DeclSpec::hasTagDefinition` (`DeclSpec.cpp:435`) | `\|\| isPendingCompletion()` |
| 5 | `isAttributeTargetADefinition` (`SemaDecl.cpp:2832`) | same |
| 6 | `CheckAlignOfExpr` member case (`SemaExpr.cpp:4636`) | `isCompleteType` before the fast path |
| 7 | `LookupDirect` conversion templates (`SemaLookup.cpp:1161`) | treat pending like complete |
| 8 | `UTT_IsCompleteType` (`SemaTypeTraits.cpp:1071`) | complete first |
| 9 | `ActOnFunctionDeclarator` noinline/HLSL (`SemaDecl.cpp:11282`) | gate with `LangOpts.HLSL` |
| 10 | Parser `}` in `ParseCXXMemberSpecification` (3780–3815) | defer, stash `ParsingClass` |
| 11 | `ActOnFinishCXXMemberSpecification` (`SemaDeclCXX.cpp:11384`) | fields from saved list for pending classes |
| 12 | body-need sites: `MarkFunctionReferenced`, `DeduceReturnType`, `BuildCXXDefaultInitExpr`, `CheckCXXDefaultArgExpr`, `ResolveExceptionSpec` | force queued (B) |
| 13 | `ActOnEndOfTranslationUnit` (`Sema.cpp:1299`) | complete all pending |
| 14 | reflection layer: `members_of`/`bases_of` on pending (no `ForceDeclarationOfImplicitMembers`); `size_of`, `is_complete_type` → funnel | in R/T0 code |
| 15 | post-completion additions: allowed kinds and diagnostics (`finish_member_declaration` equivalent: `ActOnCXXMemberDeclarator` / injection entry) | new |

### 5.4 Estimated size **[U]**

| part | lines |
|---|---:|
| AST: pending bit, accessors, `Type.cpp` fix | 30 |
| Sema funnel + `CompletePendingClass` + `ClassCompletion` context + end-of-TU loop | 200 |
| (b) site fixes 3–9 | 40 |
| Sema `}` path, saved fields, re-entry for injection | 80 |
| post-completion addition checks and notes | 100 |
| Parser: defer at `}`, `PendingClasses`, (B) callback with scope isolation, backtracking queue | 250 |
| body-need hooks | 60 |
| **total** | **≈ 760** (range 700–900) |
| tests: port the 15 GCC `lazy-complete-*.C` + adjusted ones | 400–600 test lines |

About 250 lines of the parser part are shared with S2 (H7: a Sema→Parser callback with state save).

## 6. Removing a member and adding a base before completion

### 6.1 What `DefinitionData` depends on **[V]** (`DeclCXX.h:293-374`, `CXXRecordDeclDefinitionBits.def`)

All 57 `FIELD` bits plus `Conversions`, `VisibleConversions`, `FirstFriend`, `Bases`/`VBases`, `ODRHash`.

**Set by `setBases`** (`DeclCXX.cpp:185-480`):
- Aggregate, PlainOldData, Empty, Polymorphic;
- IsStandardLayout, IsCXX11StandardLayout, HasBasesWithFields, HasBasesWithNonStaticDataMembers;
- StructuralIfLiteral;
- HasTrivialSpecialMembers(ForCall), DefaultedDefault/DestructorIsConstexpr;
- ImplicitCopyConstructorCanHaveConstParamFor(V/NonV)Base, ImplicitCopyAssignmentHasConstParam;
- HasIrrelevantDestructor, IsAnyDestructorNoReturn;
- HasMutableFields, HasUninitializedReferenceMember, HasUninitializedFields, HasNonLiteralTypeFieldsOrBases;
- IsPFPType, IsHLSLIntangible;
- `addedClassSubobject` → NeedOverloadResolutionFor*;
- the RecordDecl bits HasObjectMember, HasVolatileMember, ArgPassingRestrictions, HasUninitializedExplicitInitFields.

**Set by `addedMember`** (`DeclCXX.cpp:750-1531`):
- the same set, plus UserDeclaredConstructor, UserDeclaredSpecialMembers, DeclaredSpecialMembers;
- HasConstexprDefault/NonCopyMoveConstructor, HasDefaultedDefaultConstructor, UserProvidedDefaultConstructor;
- HasDeclaredCopy{Constructor,Assignment}WithConstParam;
- Has{Private,Protected,Public}Fields, HasVariantMembers, HasOnlyCMembers, HasInClassInitializer;
- DefaultedXIsDeleted (unions, references, const);
- HasInherited{Constructor,DefaultConstructor,Assignment};
- `Conversions`.

**Set by Sema outside `addedMember`** (all grep hits read):
- **before completion:**
  - `setIsPureVirtual` → `markedVirtualFunctionPure` (`Decl.cpp:3374`): Abstract;
  - `markAbstract` for MS `abstract` (`SemaDecl.cpp:19397`);
  - `setIsParsingBaseSpecifiers` (transient, cleared by `setBases`);
  - `CXXBaseSpecifier::setInheritConstructors` (`SemaDeclCXX.cpp:14148`, stored in the bases array);
  - `setInitMethod` (ObjC, not relevant);
- **at completion only:** `ActOnFields` (`SemaDecl.cpp:20249`: RecordDecl bits, destructor selection `addedSelectedDestructor`, `addedEligibleSpecialMemberFunction`), `CheckCompletedCXXClass` (`finishedDefaultedOrDeletedMember`, `setTrivialForCallFlags`, `setHasTrivialSpecialMemberForCall`, ArgPassingRestrictions, ParamDestroyedInCallee), `completeDefinition` (Abstract from final overriders, IsPFPType);
- **when implicit members are declared:** `setImplicit{Copy,Move}{Constructor,Assignment}IsDeleted`, `setImplicitDestructorIsDeleted` (`SemaDeclCXX.cpp:15871,16245,16682,16821`, `SemaDecl.cpp:20629`);
- **lazily:** ODRHash (`getODRHash`), VisibleConversions (`getVisibleConversionFunctions`).

### 6.2 `recomputeDefinitionData()` and why the replay is sound

Algorithm (implemented in the patch):
1. Copy the bases.
2. Recompute each base's inherit-constructors flag from the remaining `using B::B` declarations.
3. Reset every `FIELD` bit from a freshly constructed `DefinitionData` (macro over the `.def`, so new upstream bits are covered automatically). Preserve `IsHLSLBuiltinRecord`.
4. Clear the ODR hash, `Conversions`, `VisibleConversions`, VBases and `FirstFriend`. Reset the four RecordDecl bits.
5. `setBases(saved)`.
6. For each decl in `decls()`:
   - `addedMember(D)`;
   - re-push friends;
   - `markedVirtualFunctionPure` for pure virtuals;
   - reset `CachedFieldIndex` for fields.
7. Re-apply MS `abstract` if it was explicit.

Soundness argument:
- **Same inputs, same order.** During parsing, `setBases` runs before any member (the base clause precedes `{`), and `addedMember` runs once per decl in `addHiddenDecl` order (`DeclBase.cpp:1819`), which is the `decls()` order. The non-monotonic updates are order-dependent but reproduced by replaying in the same order:
  - `HasTrivialSpecialMembers &= DeclaredSpecialMembers | ~SMKind`;
  - `IsFirstField`;
  - union `HasUninitializedFields`;
  - `HasBasesWithFields` → `IsStandardLayout`.
- With `add_base` after members, the replay gives the result "as if the base had been in the base clause", which is the intended semantics. Plain incremental `setBases` gives a wrong `IsStandardLayout` (test add-base 2).
- **Inputs fixed at declaration.** Defaulted/deleted status is known at `addedMember` time for in-class declarations. So are the access specifier, NSDMI presence (`InClassInitStyle`), field type and attributes, `isConstexpr`, virtual-as-written, and overrides (computed in `CheckFunctionDeclaration` before the decl is added).
  - Destructors stay "not selected" until completion (`SemaDecl.cpp:9818`).
  - Defaulted members wait for `finishedDefaultedOrDeletedMember`, which runs only at completion.
- **Inputs from other classes are frozen.** Field types and bases must be complete, so their bits no longer change.
- **No implicit members exist while the class is open.** `CanDeclareSpecialMemberFunction` is false while being defined; site 3 extends this to pending. Eager declarations (`AddImplicitlyDeclaredMembersToClass` for `needsOverloadResolutionFor*`, dynamic classes) happen at completion. So "copy constructor declared eagerly because of a base or member" cannot occur before the class is frozen, and `setImplicit*IsDeleted` cannot have run. The patch asserts this indirectly: implicit decls are skipped as victims, and `LookupSpecialMember` asserts.
- **The `DefinitionData` pointer is kept;** fields are reset in place. All redeclarations share it (`DeclCXX.cpp:146`), so they all see the new state.
- Lambdas are excluded (asserted): their data is set by `setCaptures` and is never mutated.

Pitfalls:
1. **`add_base` changes overriding.**
   - A member `f` declared before a polymorphic base was added does not override the base's `f`, because overrides were computed at declaration.
   - The patch calls `AddOverriddenMethods` for every method again, with a dedupe line added to `SemaDecl.cpp:9441`. Test add-base 1 checks this with constexpr virtual dispatch.
   - Not handled: an `override` specifier written before the base exists errors at declaration (`CheckOverrideControl`). Under "consistency checks after all metafunctions" it should move to completion when token injection is on.
2. **`set_initializer` on an NSDMI** that adds or removes an initializer changes HasInClassInitializer/Aggregate/HasUninitialized* bits. It must call recompute as well.
3. **MS `abstract`:** compute "explicit" before removing (pure virtuals are the only other pre-completion source).
4. **Friends:** `FirstFriend` is a reverse list built in `FriendDecl::Create`. Rebuilding it from `decls()` gives the same order.
5. **Removing a base** is not an operation we offer. It would also need `ASTContext::OverriddenMethods` entries removed, and that map has no erase API.
6. **Stale references to a removed decl.** Expressions formed before removal can still refer to it, e.g. `&S::x` inside the class body before a decorator removes `x`, or an earlier `decltype(x)`.
   - The patch does not diagnose these.
   - The real version needs a `RemovedAttr` checked in `DiagnoseUseOfDecl` (plan §5.7), plus a codegen-time error for ones already folded into constants (`APValue` member pointers).
7. **Removing a nested class with late-parsed members:** its `LateParsedClass` entry stays in the outer `ParsingClass`. Skip it the same way (not in the patch).

### 6.3 Cache invalidation list

| cache | state while open | action on remove / add_base |
|---|---|---|
| `DefinitionData` bits, `Conversions` | incremental | recompute |
| `VisibleConversions` / `ComputedVisibleConversions` | lazy | clear (in recompute) |
| `ODRHash` / `HasODRHash` | lazy | clear (in recompute) |
| `FieldDecl::CachedFieldIndex` (`Decl.h:3371`) | lazy per field | reset all (new `resetCachedFieldIndex`) |
| `FirstFriend` chain | incremental | rebuild |
| `CXXBaseSpecifier::InheritConstructors` | set at `using B::B` | recompute from remaining using-decls |
| `StoredDeclsMap` + decl chain | – | `DeclContext::removeDecl` (`DeclBase.cpp:1756`) |
| class `Scope` decl set + `IdResolver` | holds members while the body is open | `Scope::RemoveDecl` + `IdResolver.RemoveDecl` when `isDeclScope` |
| `Sema::FieldCollector` | holds the class's fields; **`ActOnFields` at `}` uses it** | new `CXXFieldCollector::Remove` (forgetting this corrupts layout) |
| `Sema::UnusedPrivateFields` | – | `remove(ND)` |
| Parser late-parse lists (`LexedMethod`, `LateParsedMethodDeclaration`, `LateParsedMemberInitializer`) | cached tokens | skip removed decls (patch: `Sema::RemovedMembers` set) |
| `Sema::SpecialMemberCache` (`Sema.h:9600`, DenseMap keyed by `(RD, flags)`) | empty: lookup is forbidden while open | assert empty; for safety erase keys with `.first == RD` |
| lazily declared implicit members | none while open (site 3) | none |
| `Sema::DelayedOverridingExceptionSpecChecks`, `DelayedEquivalentExceptionSpecChecks`, `DelayedDllExportMemberFunctions` | may hold the removed method | purge entries (real version) |
| `ASTContext::OverriddenMethods` | entries for methods | add only (dedupe); removing a method that overrides leaves a harmless dead entry |
| `ASTContext` layout, key function, vtable, MS inheritance; ByteCode `Program` records and functions | computed only at or after completion | none (debug assert) |
| earlier `LookupResult`s, overload results, `members_of` results | – | not revisited (the user-accepted rule) |

### 6.4 The patch

Location: `/opt/clang-ti/scratch/class-mutation/`.
- `class-mutation.diff`: `diff -ruN orig new`, apply with `git apply -p1` at the llvm-project root.
- `orig/`, `new/`: the 15 touched files plus the new ones.
- `tools/edits.py`: the generator.

Checked with `git apply --check` on trunk `300a2bcecfda`. Not built.

| file | + lines | content |
|---|---:|---|
| `AST/DeclCXX.h`, `lib/AST/DeclCXX.cpp` | 9 + 73 | `recomputeDefinitionData(bool KeepExplicitAbstract)` |
| `AST/Decl.h` | 3 | `FieldDecl::resetCachedFieldIndex()` |
| `Sema/CXXFieldCollector.h` | 14 | `Remove(FieldDecl*)` |
| `Basic/TokenKinds.def`, `lib/Lex/Pragma.cpp` | 4 + 5 | `#pragma clang __debug class_remove` / `class_add_base` → `annot_pragma_debug_class_mutation`; same mechanism as `__debug dump` |
| `Parse/Parser.h`, `ParsePragma.cpp`, `ParseDeclCXX.cpp`, `Parser.cpp` | 3 + 28 + 3 + 3 | handler: `class_remove NAME` (class name = constructors, `~NAME` = destructor); `class_add_base` reuses `ParseBaseSpecifier`, so `virtual public B` works with all of `CheckBaseSpecifier`'s checks |
| `ParseCXXInlineMethods.cpp` | 8 | skip removed members' bodies, default arguments, NSDMIs |
| `Sema/Sema.h`, new `lib/Sema/SemaClassMutation.cpp`, `CMakeLists.txt` | 14 + 117 + 1 | `ActOnPragmaDebugClassRemove` / `AddBase`, `RemovedMembers` |
| `lib/Sema/SemaDecl.cpp` | 4 | `AddOverriddenMethods` dedupe |
| `DiagnosticSemaKinds.td` | 8 | 3 errors |
| 3 tests in `clang/test/SemaCXX/` | 219 | below |

Why a pragma:
- It is the least invasive driver: it needs no keyword or builtin, it is accepted inside a member specification exactly like `#pragma clang __debug dump` (`ParseDeclCXX.cpp:3497`), and it touches no reflection code.
- The pragma acts on the class being defined. It cannot test the pending state; that needs the deferred-completion branch.

**Test cases (22 as first written; 34 in the final commit, which adds `debug-class-mutation-order.cpp`; see §7.0):**

`debug-class-mutation-remove.cpp`:
1. Remove the only virtual function → not polymorphic, aggregate, trivially copyable, standard layout, `sizeof == sizeof(int)`.
2. Remove the user copy constructor and destructor (`class_remove R2`, `class_remove ~R2`) → trivially copyable and destructible, aggregate, constexpr copy.
3. Remove a data member → `sizeof`, `offsetof`, `!requires { t.removed; }`, constexpr aggregate init.
4. Removed members' cached tokens are never parsed: a body, a default argument and an NSDMI that use undeclared identifiers produce no error.
5. Union with a non-trivially-copyable member removed → trivially copyable, copy constructor not deleted.
6. Remove the only pure virtual function → not abstract, still polymorphic.
7. Remove a static member, an alias, a nested class and a member template → concepts see none of them; aggregate, `sizeof`.
8. Remove the only private field → standard layout and aggregate.

`debug-class-mutation-add-base.cpp`:
1. Polymorphic base after a same-named member → polymorphic, not aggregate, `__is_base_of`, constexpr virtual call returns the derived override.
2. Base with fields after an own field → **not** standard layout (order-dependent bit), `sizeof`, aggregate init `{{1}, 2}`.
3. Empty base → standard layout, `sizeof`, empty-base optimization.
4. Virtual base → not trivially copyable, not aggregate, `sizeof` grows.
5. Base with a deleted copy constructor → implicit copy deleted, default constructor fine.
6. Base with `B(B&)` → implicit `A(A&)`: not constructible from `const A&`.
7. Remove then add a base with a non-trivial destructor → not trivially destructible, `sizeof`.

`debug-class-mutation-errors.cpp`:
- pragma at namespace scope;
- unknown member;
- duplicate base;
- inside a class template;
- unqualified lookup after removal (NSDMI, `decltype`);
- qualified lookup `Err4::k` after completion;
- anonymous member not supported.

### 6.5 Size of the real implementation **[U]**

The real `remove` / `add_base` (T4, beyond the spike): recompute 75 (done) + member removal 60 + `add_base` 30 + parser skips 15 + `FieldCollector` 15 + `RemovedAttr` and `DiagnoseUseOfDecl` 25 + delayed-check purge 20 + pending-class variant (toggle being-defined, push scope) 25 + overrides and `override` check moved to completion 30 ≈ **300 lines**.

## 7. What to test once a build tree exists

### 7.0 Measured results (2026-12-02)

**Tree.** Worktree `/opt/clang-ti/wt-mut/llvm-project`, branch `spike/class-mutation`, based on `upstream-base` = `300a2bcecfda`. Build dir `/opt/clang-ti/wt-mut/build`, configured with `configure-dev.sh` (Release + assertions, shared libraries).

**Commits:**

| hash | content |
|---|---|
| `a97731c8e3be` | the patch of §6.4, unchanged |
| `5d1b2a28fcfd` | fix: anonymous-union members (implicit `IndirectFieldDecl`s) now reach the "cannot remove" diagnostic instead of "no member named"; new test `debug-class-mutation-order.cpp` |
| **`8134ee660a7e`** (final) | tests only: the virtual functions called in constant expressions are now `constexpr` |

**Build.**
- `ninja -j16 clang FileCheck not count`: exit 0, **no compile errors on the first build**. The patch compiled exactly as written (`build.log`).
- Wall time 4,703 s, mostly ccache hits, with four other `-j16` builds on the machine (load 70–90).
- `llvm-config` and `split-file` were also needed for lit.
- No ccache/PCH cross-worktree symptoms appeared (no "modified since the precompiled header was built" in the log), so the `ccache-launch` reconfigure was not needed.

**The spike's tests:** `llvm-lit -sv clang/test/SemaCXX/debug-class-mutation-*.cpp` → **4/4 files pass, 34 cases**:

| file | cases |
|---|---:|
| remove | 8 |
| add-base | 7 |
| errors | 7 |
| order | 12 |

- `debug-class-mutation-order.cpp` is the test the coordinator asked for:
  - 5 cases on standard-layout order: a base with fields added after an own field; a first member of an empty base's type, with a base-clause control; two bases with fields; fields only in the added base; removing the field that broke standard layout.
  - 7 cases on overriders after `add_base`: one member overriding two added bases; no duplicate when a base-clause override exists; a different signature does not override; a pure virtual implemented by an earlier member, and the abstract negative; a destructor becoming virtual; overriding a `final` function diagnosed.
- First run: 2 files failed, both because of a **test bug**: the virtual functions were not `constexpr`. The notes ("declared here") already showed that dispatch reached the derived override (`A1::v`, `O1::v`, `O2::v`) and, for `O3`, the base function.

**Negative control.** Temporary, uncommitted environment switches, reverted and rebuilt afterwards:
- **`S3_SKIP_RECOMPUTE`**: `recomputeDefinitionData` returns at once. 15 static assertions fail:
  - order: S1, S2, S5;
  - add-base: A2 (standard layout);
  - remove:
    - R1: polymorphic, aggregate, trivially copyable, standard layout, and `sizeof` (still 16: the vptr survives);
    - R2: trivially copyable, trivially destructible, aggregate;
    - R6: abstract;
    - R8: standard layout, aggregate.
- **`S3_SKIP_OVERRIDES`**: no `AddOverriddenMethods` after `add_base`. 5 fail: add-base A1 dispatch; order O1 and O2 dispatch, O4 abstract, O6 virtual destructor. (The `final` diagnostic of O7 also disappears.)
- **Cases that pass without the recompute**, so they don't discriminate:
  - R3 (`sizeof` after field removal): the `FieldCollector` removal alone is enough, because layout uses the fields given to `ActOnFields`.
  - R5 (union): the implicit copy constructor is declared eagerly at completion, and its `isTrivial()` resets the triviality bit in `addedEligibleSpecialMemberFunction`.
  - add-base 3–6 and order S3/S4: `setBases` accumulates those flags correctly; only order-dependent facts need the replay.

**Regression check:** `llvm-lit -j16 clang/test/SemaCXX clang/test/CXX/class clang/test/CXX/special clang/test/SemaTemplate` → 1,932 tests: **1,916 passed, 3 expectedly failed, 13 unsupported, 0 failures**, in 58 s (`lit-regress.log`).

**Not run:** CodeGen tests (vtable and vbase layout for R1/A1/A4), the MS triple, `-Wunused-private-field`. Logs are in `/opt/clang-ti/scratch/class-mutation/`.

1. Apply the patch: `git apply -p1 /opt/clang-ti/scratch/class-mutation/class-mutation.diff`.
2. Build `clang` (`-j12`), run `llvm-lit clang/test/SemaCXX/debug-class-mutation-*.cpp`. Expected first-build issues: none known. API spellings were checked against trunk headers: `getQualifier().getAsType()`, `ASTUnresolvedSet::clear`, `LazyOffsetPtr::operator=(T*)`, `FriendDecl` friendship of `CXXRecordDecl`.
3. Also run with `-ast-dump` on add-base 1 (overridden methods), and with `-triple x86_64-windows-msvc` (MS layout and `isParsingBaseSpecifiers`).
4. Regression: `clang/test/SemaCXX`, `CXX/class`, `CXX/special`, `SemaTemplate` (the `AddOverriddenMethods` dedupe and the pragma's parser cases are the only paths touched outside the pragma).
5. Add, if wanted:
   - `-fsyntax-only -verify` with `-Wunused-private-field` on a removed private field (checks `UnusedPrivateFields`);
   - a CodeGen test (`-emit-llvm`) for remove-1 and add-base 1/4: no vtable for R1, correct vtable and vbase offsets for A1/A4.
6. For deferred completion (once branch T4 exists), port GCC's `lazy-complete-{triggers,lookup,nested,eof,after,base,base-neg,neg,outside,scope,friends,finalize,decorators,template,noflag}.C`. Add Clang-specific tests:
   - completion triggered during tentative parsing (`S::x` in statement/declaration disambiguation) → queued (B);
   - constexpr call of a pending member right after the trigger;
   - `noinline` function declaration with a by-value pending class (site 9);
   - injected-class-name return type by value (site 2);
   - RTTI for a pointer to a pending class in a function emitted before completion.

### Questions for the coordinator / owner

- **Q1.** Should `members_of` (and `bases_of`) on a pending class complete it?
  - GCC does (`lazy-complete` 1.); the task brief says lookup and `members_of` work in the open state without completing.
  - Recommendation: do **not** complete for `members_of`/`bases_of` (otherwise a namespace-scope consteval block cannot inspect then edit). Do complete for `size_of`/`is_complete_type`/layout queries.
  - ADL completes in both compilers; keep it.
- **Q2.** Bodies parsed at (B) see post-completion additions made between (A) and a queued (B). Accept this as "bodies see the final class"? It matches GCC's spirit.

## 8. After the narrowing of 2026-12-02: what survives

The new rules:
- classes complete at `}`;
- `remove` only on the entity itself, by its own decorator, during its own declaration;
- class-level work is additive: `add_members`, `add_base`, `annotate`.

**Deferred completion (§1–§5): dropped. The audit is kept as a note.**
- The routing analysis (§2) and the counts (§3) remain valid if the idea comes back.
- One small upstreamable fix stands on its own: gate the `isCompleteType` call on `noinline` function parameters (`SemaDecl.cpp:11282`) with `LangOpts.HLSL`.
- Design (iii) is now the design: post-completion additions with the allowed kinds and diagnostics (§5.3 #15), about 150 lines **[U]**.
- Gone with it:
  - the pending bit, hook sites 1–14, the parser deferral and the (A)/(B) split;
  - the `Type.cpp:2703` concern, which arises only for pending classes;
  - Q1 and Q2.

**The class-mutation patch: what survives.**

| part of the patch | status | why |
|---|---|---|
| `CXXRecordDecl::recomputeDefinitionData()` | **kept, unchanged** | needed by `add_base` (standard-layout order, measured: S1/S2/A2 fail without it) and by removing a member declaration from the class being defined (R1/R2/R6/R8 fail without it) |
| `FieldDecl::resetCachedFieldIndex`, `CXXFieldCollector::Remove` | **kept** | a decorator removing its own data member runs while the class is being defined, before `ActOnFields` |
| member removal (`Scope`/`IdResolver`, `removeDecl`, `UnusedPrivateFields`, `RemovedMembers`) | **kept, narrowed** | the victim is always the decl the decorator is attached to, which has just been added. Lookup by name, the constructor/destructor name forms and the "no member named" diagnostic exist only for the pragma |
| parser late-parse skips (`ParseLexedMethodDef`, `ParseLexedMethodDeclaration`, `ParseLexedMemberInitializer`) | **kept** | an in-class member function's body, default arguments and NSDMI are cached before its decorator runs, so they must be skipped when it removes itself |
| `add_base`: re-attach all bases + `AddOverriddenMethods` with the dedupe in `SemaDecl.cpp` | **kept** | overriders after `add_base` (measured: A1/O1/O2/O4/O6 fail without it) |
| anonymous-member and using-declaration rejection | **kept** | a decorator cannot be attached to those per the GCC rules anyway (multi-declarator and anonymous members are errors) |
| `#pragma clang __debug class_remove/class_add_base`, the annotation token, the parser handler | **test-only, keep for now** | drive the mechanism until the decorator path (T4) exists; they are also an easy regression harness. Replace with tests in `@d` form once decorators work |
| removing members from a pending or complete class, `CanDeclareSpecialMemberFunction` for pending | **not needed** | — |

**Still needed for the narrowed `remove` (real T4 version):**
- `RemovedAttr` plus `DiagnoseUseOfDecl`, for references formed before the member's own decorator ran. This is rare: the decorator runs right after the declarator, so only the member's own initializer or default arguments could refer to it, and those are skipped.
- Purging `DelayedOverridingExceptionSpecChecks` and the like for the removed method.
- Moving `override`/`final` checks to completion, so that an `add_base` performed by a class decorator can be used by members written with `override`.

Estimated size of the narrowed T4 class-mutation part: about **220 lines** besides the recompute (75) **[U]**.

No `.agent-toolkit` note was written: the rules forbid creating files in dot-directories, and the coordinator commits.
