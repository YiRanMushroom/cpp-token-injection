# Spike: open classes in Clang, compared with the GCC fork

Read-only research, 2026-12-03. Nothing was built, and no source tree was changed.

Trees read:
- GCC fork: `/opt/p3294/gcc`, branch `token-injection`, tip `6d89382266b`.
  - Read: `IMPLEMENTATION_NOTES.md` (M3, M4, M6, X2, "Decorators on the open entity", add_base, set_body/set_initializer, remove, "Additions to a complete class", the own-decorator rule, "Replace at instantiation", adversarial rules 1–13 including 6a–6c, added-member hash) and `KNOWN_ISSUES.md`.
  - Code: `gcc/cp/parser.cc`, `pt.cc`, `class.cc`, `decl.cc`, `reflect.cc`.
- Clang upstream base: `/opt/clang-ti/llvm-project` working tree at `300a2bcecfda`.
- Our port, `ti/main` = `ceda5d6f07c3`. It was read through `git show`/`git grep` on the object store; the other session's worktrees were not touched.

Earlier project notes used: `spikes/s3-completion-and-class-mutation.md` (S3), `injection-mechanism.md`, `architecture.md` §5 and §8, `tickets.md` (T1-INJECT, T3-INST, T4-*), and `milestones-r1.md` (decorator redesign; Parts 13, 18–23, 29–38).

Markers: **[V]** = checked in source, with file:line (Clang upstream unless the note says `ti/main`). **[U]** = estimate or inference.

---

## 0. Answer

**Yes. Clang can make classes open in exactly the sense the GCC fork uses, and it needs no new class state for it.**

**The two compilers have the same open window.** GCC's open class is `TYPE_BEING_DEFINED && !COMPLETE_TYPE_P`. In Clang this is `CXXRecordDecl::isBeingDefined()`:
- it is set by `TagDecl::startDefinition` (`Decl.cpp:5018`) **[V]**;
- it is cleared by `completeDefinition` (`Decl.cpp:5034`) **[V]**, which `ActOnFields` calls (`SemaDecl.cpp:20605`) **[V]**.

**The window is just as protected in Clang as in GCC.** While a class is in it:
- there is no layout: `getASTRecordLayout` asserts a complete definition (`RecordLayoutBuilder.cpp:3472`) **[V]**;
- no implicit special members are declared: `CanDeclareSpecialMemberFunction` returns `!isBeingDefined()` (`SemaLookup.cpp:1020`) **[V]**;
- `RequireCompleteType` fails;
- abstractness, the selected destructor and the eagerly declared implicit members are all computed at completion (`SemaDecl.cpp:20555–20605`) **[V]**.

**Everything GCC does to a class fits that window, or is a non-layout addition after it.** This holds for:
- queued and immediate injection in the body;
- decorators and the work queue at `}`;
- add_base;
- self-edits;
- per-specialization injection, decorators and replace;
- additions after completion by the class's own `on_finalize`/`on_definition`.

Deferred completion was dropped, and nothing here needs it.

**What is missing is a structure, not a capability.** On `ti/main` the knowledge of how to add to an open class is spread across five places that each guess the class's state:
- the parser decides by searching `ClassStack` (`ParseTokenInjection.cpp:412–441`, ti/main);
- `CXXFieldCollector` only knows the innermost class being parsed;
- the effect journal undoes additions with its own copy of those rules (`SemaTokenInjectionEffects.cpp`, ti/main);
- `SemaClassMutation.cpp` (ti/main) handles add_base and member removal;
- the class-template instantiation path has no owner at all for injected fields or late-parsed parts.

**Recommendation (§4): one Sema object per open class, `OpenClass`.**
- It is created when the definition starts, by the parser or by the instantiator, and retired at completion.
- It owns the field sink, the late-parts sink, the work queue and the template-parameter frames.
- It is the only way to add members or bases, used by every producer: queued and immediate injection, decorators and hooks, instantiation injection, replacement, and on_finalize additions.
- It comes with two mechanical checks:
  - a **freeze check**: definition data must not change after completion;
  - an **open-read tracking mode**: it reports any definition-data property that was read while the class was open and changed later.

**Cost: about 1,100–1,400 lines plus tests [U].** About 350 of them already exist on `ti/main` and would move rather than be rewritten.

---

## 1. What "open" means in the GCC fork

### 1.1 The life of a class in GCC

| Phase | Non-template class (`cp_parser_class_specifier`) | Class template specialization (`instantiate_class_template`, `pt.cc:13192`) |
|---|---|---|
| **P1 body** | member-specification parsed; consteval blocks drained in place | snapshot of the specialization (`pt.cc:13266`); `cp_begin_class_instantiation_injection` (`pt.cc:13418`: one parser per instantiation, template parameter names bound in a block scope); members made from the pattern; member consteval blocks evaluated and injected in the walk |
| **P2 at `}`, open** | `cp_decorated_class_closing` (`parser.cc:50492`): the class's decorators, then `cp_class_work_queue` (`parser.cc:46168`) | `cp_decorated_class_open` (`pt.cc:13732`): decorators after the template-head, on_instantiation, member decorators, work queue, replace |
| **P3 completion** | `finish_struct` (`parser.cc:50505`): layout, vtables, overriders (`check_methods`), implicit members, `cp_check_added_base_inits` (`class.cc:8224`) | `finish_struct_1` (`pt.cc:13743`) |
| **P4 late parse** | when `num_classes_being_defined` reaches 0: `cp_parser_late_parse_class_members` (`parser.cc:50664`) | `cp_end_class_instantiation_injection` (`pt.cc:13779`): late passes; member function bodies deferred to first use (`cp_defer_injected_bodies`, `cp_maybe_parse_injected_body`) |
| **P5 after** | `cp_fin_drain` (`parser.cc:50667`): on_finalize, on_definition, define_outside, discards | `cp_decorated_class_instantiated` (`pt.cc:13794`) |

All locations are **[V]**.

**Open** = P1 + P2. **Frozen** = from P3 on, except for the allow-listed additions in P5.

### 1.2 Every way a class gets new members, bases or changed members

| # | Mechanism | Phase | GCC machinery | What keeps the class consistent |
|---|---|---|---|---|
| G1 | `queue_injection(ts)` in a consteval block in the body | P1, at the block's end | `cp_parser_drain_injections` (`parser.cc:6442`): nested `cp_parser_member_specification_opt` on the same parser | late parts (bodies, default arguments, NSDMIs, noexcept) join the outermost class's queues, parsed in P4. Buffers are never freed (M3) |
| G2 | `immediate_injection(ts)` in a body block | P1, during the evaluation | `cp_immediate_injection` (`parser.cc:6564`) | as G1. Visible to the rest of the same block |
| G3 | `add_members` from a decorator of the class, or from on_class_completing / on_derived / on_instantiation | P2 | `cp_open_class_add_members` (`parser.cc:45963`), which calls `cp_parser_metaclass_final` (`parser.cc:46284`) with the parser at `}`, or `cp_inject_into_class_instantiation` | as G1. Decorators on the added members run as they are parsed. Work-queue rounds are limited to 256 |
| G4 | `queue_injection(cls, ts)` from a decorator or hook | P2 | turned into add_members (`cp_injections_to_ops`) | as G3 |
| G5 | `add_base(cls, base, init)` | P1 or P2 (any class being defined, also an enclosing one) | `cp_append_base` (`decl.cc:19358`): a new binfo, existing base binfos kept, flags as `xref_basetypes` would set them | everything else is computed at P3 from the binfo: layout, vtables, overriders (so a member written before the addition, with `override`, overrides), the implicit members. Lookups made before are not redone (KI 335/336). Base initializers are applied to user-provided constructors only, and checked at P3 |
| G6 | `annotate` | any time | attribute chain | no layout effect |
| G7 | self-edits by a member's own decorator: `discard`, `replace`, `set_body`, `set_initializer` (also default arguments) | P1, during the member's own declaration (rule 6a: first declaration only) | `remove_class_member` (`reflect.cc:4856`) recomputes the special-member flags; the late-parse skip `cp_removed_member_p`; token swap in `DECL_PENDING_INLINE_INFO`, `unparsed_nsdmis`, `DEFERRED_PARSE` default arguments | flags recomputed. Late parts are swapped before P4. Uses of a removed member are diagnosed at splice, entity token or odr-use |
| G8 | `replace` / `discard` of the class by its own decorator | P2 | `cp_replace_discard`, `discard_members`, `discard_friends`; `cp_decorated_class_closing` returns before the work queue | members' late parts are not parsed. Hooks move to the new class |
| G9 | `is_open(r)` | query | `cp_meta_is_open` (`reflect.cc:5298`) | a class being defined and not complete; a member function whose body is not parsed yet; and so on |
| G10 | injection into a class template specialization | P1 of the instantiation | M6 runners (`parser.cc:6699–6874`) | late passes after `finish_struct_1`; bodies lazily at first use; template parameter names bound. The class template counts as having a dependent base (`any_dependent_bases_p`), so `this->x` waits |
| G11 | per-specialization decorators, on_instantiation, member decorators, work queue | P2 of the instantiation | `cp_decorated_class_open` | as G3 |
| G12 | `replace` of a specialization, or of a member of one | P2 of the instantiation | `cp_replace_specialization`: discard members, restore the snapshot, parse the new head and body; `cp_replace_template_member` | the lookup mark (I4). The class is still open |
| G13 | X2 `class(metafn) Name {}` | superseded | prototypes and reserved scopes were removed when decorators moved to the open entity. Its per-instantiation machinery is G10/G11 | — |
| G14 | additions after completion: `add_members` / `queue_injection(cls)` from `on_finalize`/`on_definition` of the class's own decorators or its members' decorators | P5 | `cp_inject_into_named_class` (`parser.cc:50251`): reopens with `TYPE_BEING_DEFINED` for the duration, a new parser, late parts parsed at once, the class lookup cache invalidated | allow-list `cp_complete_class_addition_ok` (`parser.cc:50102`, called at `semantics.cc:4338`). Allowed: non-virtual non-special functions, conversion functions, static data members, nested types, aliases, member templates (no constructor templates), hidden friends and friends. Rule 3: only names new to the class and its bases. Content-hash ABI tags. Anything else is an error with "complete since its definition" |
| G15 | members added by others after completion | — | refused: "'C' is complete; only its own decorators can still add to it" | — |
| G16 | rule 6c: a decorator on a declaration that only declares the class | — | add_members / on_finalize refused at that declaration | — |

**GCC does not edit an existing class in any other way.** The only further exception is deferred completion, which exists only on the dropped branch `lazy-complete-full`.

### 1.3 The invariants GCC relies on

1. Nothing computed at P3 exists before P3, so changes before P3 need no invalidation.
2. Lookups and checks made during P1 are not redone, with two exceptions: name lookup after removal (bindings are recomputed lazily), and overriders, which `check_methods` computes at P3.
3. Late parts are parsed after P3, so they see the final class.
4. After P3, additions must not change layout, special members, the virtual functions, or (rule 3) any existing name's meaning.

### 1.4 Are there logic problems in GCC's behaviour?

None found. Two GCC implementation limitations are worth knowing; Clang need not copy them:
- **KI 358.** The class-specifier is recognized lexically. A class-key reached through a macro, or through `alignas`, makes the decorators run after completion. In Clang, `ParseClassSpecifier` knows it is parsing a definition.
- **KI 464.** An explicit instantiation does not emit injected members.

---

## 2. The life of a class in Clang

### 2.1 A parsed class (`Parser::ParseCXXMemberSpecification`, `ParseDeclCXX.cpp:3573`)

| Step | Location | State |
|---|---|---|
| `ActOnTagStartDefinition` | `ParseDeclCXX.cpp:3626` | `isBeingDefined()` |
| `ActOnStartCXXMemberDeclarations`: `FieldCollector->StartClass()` | `ParseDeclCXX.cpp:3746` → `SemaDecl.cpp:19383,19391` | open; the class `Scope` is pushed |
| member loop; `ActOnCXXMemberDeclarator` → `FieldCollector->Add` (`SemaDeclCXX.cpp:3790`); `CheckOverrideControl` (`:3784`) | `ParseDeclCXX.cpp:3760–3768` | open. `addHiddenDecl` → `addedMember` updates the definition data incrementally (`DeclBase.cpp:1835`) |
| `T.consumeClose()`, trailing GNU attributes | `:3768–3776` | open: **the place for GCC's P2** |
| `ActOnFinishCXXMemberSpecification` → `ActOnFields` (fields of the innermost `FieldCollector` segment) → `AddImplicitlyDeclaredMembersToClass`, final-overrider check, `completeDefinition` → `CheckCompletedCXXClass` | `:3780` → `SemaDeclCXX.cpp:11384–11406`, `SemaDecl.cpp:20249,20555,20605`, `SemaDeclCXX.cpp:7103` | **complete** |
| non-nested only: `ParseLexedPragmas/Attributes/MethodDeclarations`, `ActOnFinishCXXMemberDecls`, `ParseLexedMemberInitializers`, `ParseLexedMethodDefs`, `ActOnFinishCXXNonNestedClass` | `:3796–3809` | complete; late parse (GCC's P4) |
| `ActOnTagFinishDefinition`: `FieldCollector->FinishClass()`, `PopDeclContext`, `Consumer.HandleTagDeclDefinition` | `:3813` → `SemaDecl.cpp:19424,19438,19472` | the consumer sees the class: **the last point for GCC's P5 additions to be seen with the class** |
| `ParsingDef.Pop()` | `:3816` | the `ParsingClass` and its cached tokens are freed |

Late-parsed parts live in `Parser::ParsingClass::LateParsedDeclarations` (`Parser.h:2918–2937`); `ClassStack` is at `Parser.h:2942`. Nested classes push a `LateParsedClass` into their parent's list. **[V]**

### 2.2 An instantiated class (`Sema::InstantiateClassImpl`, `SemaTemplateInstantiate.cpp:3681`)

| Step | Location |
|---|---|
| `SavePendingParsedClassStateRAII` (instantiation inside another class) | `:3742` |
| `startDefinition` (open) | `:3748` |
| `SubstBaseSpecifiers` | `:3758` |
| member walk; fields collected in a **local** `SmallVector<Decl*> Fields` | `:3762–3840` |
| `ActOnFields(…, Fields, …)`, `CheckCompletedCXXClass` (complete) | `:3843–3845` |
| `ActOnFinishCXXNonNestedClass` only if `ParsingClassDepth == 0` | `:3850` |
| late attributes, `ActOnFinishDelayedMemberInitializers` | `:3854–3858` |
| `Consumer.HandleTagDeclDefinition` | `:3917` |

All **[V]**. On `ti/main`, `TemplateDeclInstantiator::VisitConstevalBlockDecl` (`SemaTemplateInstantiateDecl.cpp:2470`, ti/main) evaluates the block during the walk, so an injection made there happens while the specialization is open, as in GCC. **[V]**

`define_aggregate` (ti/main, `SemaMetaDefine.cpp:320–383`) defines a class from an evaluation. It goes through the same `ActOnTagStartDefinition` … `ActOnTagFinishDefinition` sequence. **[V]**

### 2.3 Caches and derived state: when they are computed, and what breaks them

| State | Computed | Can change while open? | After completion |
|---|---|---|---|
| 57 definition-data bits (`CXXRecordDeclDefinitionBits.def`), `Conversions`, `FirstFriend` | incrementally in `setBases` / `addedMember` (`DeclCXX.cpp:750`), plus Sema extras | yes; add_base and remove need `recomputeDefinitionData` (S3, on ti/main) | **must stay constant.** Not enforced: `addedMember` still runs on a complete class (it does so for lazily declared implicit members, `DeclCXX.cpp:809–811`) |
| `HasOnlyCMembers` → `isCLike()` | `addedMember`: any non-field, non-implicit member clears it | fine | **read by CodeGen:** `X86_32ABIInfo::canExpandIndirectArgument` (`CodeGen/Targets/X86.cpp:444`). A member function added after completion would flip it and change the IR-level argument passing of the class on i386 (non-Windows). **[V]** A concrete case where a post-completion addition changes a bit a reader depends on |
| `VisibleConversions` | lazily, **across classes**: a derived class caches its bases' conversion functions (`DeclCXX.cpp:1989–2003`, `ComputedVisibleConversions`) | — | a conversion function added to a base after a derived class has computed its cache is invisible through the derived class. GCC allows adding the first conversion function (rule 9). **[V]** |
| `ODRHash` | lazily (`DeclCXX.cpp:496`) | — | stale if computed before an addition; must also exclude added (tagged) members, otherwise modules report ODR mismatches for different additions (§4.4) **[U]** |
| `ASTRecordLayout`, `KeyFunctions`, `MemoizedTypeInfo` (`ASTContext.h:366,372,381`); `VTableLayouts`, `MethodVTableIndices` (`VTableBuilder.h:362,367`) | at first use, only after completion (assert at `RecordLayoutBuilder.cpp:3472`) | impossible | unaffected by the allowed additions (no fields, bases or virtual functions). Only Objective-C has a layout reset (`ASTContext::ResetObjCLayout`, `ASTContext.cpp:12451`); C++ needs none |
| `Sema::SpecialMemberCache` (`Sema.h:9600`) | lazily, after completion | lookup is forbidden while open | unaffected (no special members may be added) |
| `ASTContext::OverriddenMethods` (`ASTContext.h:710`) | at each method declaration (`AddOverriddenMethods`, `SemaDecl.cpp:9419`) | add_base needs a recompute (on ti/main) | unaffected (no virtual functions or overriders) |
| `CXXFieldCollector` | parsed classes, **innermost class only**; instantiations use a local vector | must receive every field injected into the class | not used |
| `ParsingClass` late-parse lists | parsed classes only; freed at `ParsingDef.Pop()` | must receive late parts of injected members (ti/main does this for the parsed case) | a new one for each addition |
| CodeGen | `HandleTagDeclDefinition` at `ActOnTagFinishDefinition`; `EmitTopLevelDecl(CXXRecord)` walks `decls()` for static data members and nested types (`CodeGenModule.cpp:8145–8158`) | — | **static data members or nested classes added after the class's top-level declaration reached the consumer are never emitted unless passed on separately.** [V] Debug info: methods added after the composite type is built get standalone subprogram DIEs, like lazily declared implicit members [U] |
| Serialization | `AddedVisibleDecl` is notified unless the context is a tag being defined (`DeclBase.cpp:2196–2198`); `AddedCXXImplicitMember` covers implicit methods only (`ASTWriter.cpp:7846`) | — | fine as long as additions happen in the class's own TU before it is written, which the own-decorator rule (G15) guarantees **[U]** |
| `override`/`final` | `CheckOverrideControl` at the declaration (`SemaDeclCXX.cpp:3784`); skipped for classes with dependent bases (`:3314`) | **a member with `override` written before an add_base is an error in Clang today; GCC accepts it** (check_methods at P3) | — |

### 2.4 What `ti/main` already has (all [V], ti/main)

- `CXXRecordDecl::recomputeDefinitionData`, `saveDefinitionData` / `restoreDefinitionData` (`DeclCXX.h`).
- `SemaTokenInjection::addBaseToOpenClass`, `removeMemberOfOpenClass`, `markRemovedMember` / `isRemovedMember`, and the late-parse skips in `ParseCXXInlineMethods.cpp`.
- `CXXFieldCollector::RemoveFromCurrent`. It works for the innermost class only.
- `TokenInjectionHandler::ParseInjectedMemberDeclarations` (`ParseTokenInjection.cpp:404–472`):
  - when the outer parse is parsing the class, it joins that `ParsingClass`;
  - otherwise it pushes a fresh `ParsingClass` and a fresh `FieldCollector` segment, and runs the late passes before returning.

  The second path is wrong for an instantiation: the fields never reach `InstantiateClassImpl`'s `Fields`, so `ActOnFields` skips its per-field checks and its RecordDecl bits for them, and the late parts are parsed while the class is still incomplete (`injection-mechanism.md` §4.7 already flagged the second problem).
- `EffectJournal::AddedMembers::undo` (`SemaTokenInjectionEffects.cpp`): undoes additions to an open class. It contains a third copy of the rules: `FieldCollector`, `UnusedPrivateFields`, removed-member marks, friend unlinking, recompute.
- The hook stubs `onMemberSpecificationEnd` and `onDeferrableClassEnd` (`ParseTokenInjection.cpp:63,71`). They are empty and not called from the core parser yet. `onDeferrableClassEnd` belongs to the dropped deferred completion and should be deleted.

---

## 3. Each GCC mechanism in Clang

| GCC | Clang point | Existing machinery | Missing | At risk if done ad hoc | Same as GCC? |
|---|---|---|---|---|---|
| G1 queued injection in the body | after the consteval block in the member loop (`onAfterConstevalBlock`) | `ParseInjectedMemberDeclarations`, joining the `ParsingClass` | drain call; T1-INJECT | none: same parser, same segment | yes |
| G2 immediate injection | inside the evaluation; ti/main `testAddMembers` already parses into the open class with undo | journal, handler | the real builtin | journal undo must use the same removal path as G7 (today a copy) | yes |
| G3/G4 add_members at `}` | `onMemberSpecificationEnd`, after `consumeClose`, before `ActOnFinishCXXMemberSpecification` (`ParseDeclCXX.cpp:3780`): class open, `Scope` still pushed | as G1 | hook call; decorators and work queue (T4-DEC/T4-ADD) | none | yes (order, rounds, 256 limit) |
| G5 add_base | any open class (also an enclosing one from a nested body) | `addBaseToOpenClass` (recompute + `AddOverriddenMethods` with dedupe; measured in S3) | base initializers into user-provided constructors (`SetCtorInitializers` path) and the completion check; dependent-base treatment of templates with consteval blocks (`hasAnyDependentBases` analog) | **`override` written before the base exists**: early error at `SemaDeclCXX.cpp:3784` | differs until `override`/`final` checks of open classes move to completion (§4.6) |
| G6 annotate | any time | `CXX26AnnotationAttr` (R7) | — | — | yes |
| G7 self-edits | member's own decorator, right after the member declaration | `removeMemberOfOpenClass`, parser skips | `set_body` / `set_initializer` / default-argument swap needs **Decl → late-parse entry** lookup (`LexedMethod::Toks`, `LateParsedMemberInitializer::Toks`, `LateParsedDefaultArgument::Toks`); turning a declared-only member into an in-class definition means creating a `LexedMethod` | swapping tokens in a list the parser has already consumed: needs one index owned by the open class | yes |
| G8 replace/discard of the class at `}` | `onMemberSpecificationEnd` | removed-member marks | removing a class from its namespace lookup; parsing replacement tokens at the same place (T4-REPLACE) | members' late parts must be skipped: the mark covers nested members through `isRemovedMemberSlow` | yes |
| G9 is_open | query | `isBeingDefined`, late-parse index | the index for "body not parsed yet" | — | yes |
| G10 instantiation injection | `VisitConstevalBlockDecl` during the walk (`SemaTemplateInstantiate.cpp:3769`) | handler, InjectionSite frames | **a late-parts sink that outlives the walk**, run after `CheckCompletedCXXClass` (`:3845`); **fields into the local `Fields`**; lazy bodies (hook in `MarkFunctionReferenced` / `DeduceReturnType` / constexpr definition lookup) | the two bugs in §2.4 | yes, once the sink exists |
| G11 per-specialization decorators and work queue | after the walk, before `ActOnFields` (`:3843`) | — | hook | — | yes |
| G12 replace of a specialization or member | same point | `removeMemberOfOpenClass`, recompute | `resetOpenClass`: drop all members and bases, keep identity and annotations, re-run `SubstBaseSpecifiers`-like attachment from the tokens' base-clause | — | yes (Part 32 / I1–I6) |
| G13 X2 | — | — | nothing (superseded) | — | n/a |
| G14 additions after completion | after `ActOnFinishCXXNonNestedClass` (`ParseDeclCXX.cpp:3809`), before `ActOnTagFinishDefinition` (`:3813`), so the consumer sees the class with them. For a specialization, after `CheckCompletedCXXClass` and before `HandleTagDeclDefinition` (`:3917`) | `addDecl` to a complete class is routine (lazy implicit members) | allow-list and rule 3 at one Sema point; **no change to definition data** (`HasOnlyCMembers`!); `VisibleConversions` invalidation across classes; ODR-hash policy; consumer hand-off for nested types and static data members added after the top-level declaration reached the consumer; content tags (T4-HASH) | everything in the "After completion" column of §2.3 | yes, given those fixes. DWARF placement of added methods may differ [U] |
| G15/G16 refusals | the entry point's "who" check | — | — | — | yes |

---

## 4. Recommended design

### 4.1 One object: `sema::OpenClass`

A small per-class record in Sema (`SemaOpenEntity`, architecture §8.2). It is reached through `S.OpenEntity().getOpenClass(RD)`, a map from the class to an `OpenClass*` that is non-null exactly while `RD->isBeingDefined()`.

| Member | Replaces / unifies |
|---|---|
| `CXXRecordDecl *RD` | — |
| `FieldSink`: the list `ActOnFields` will receive (the class's `FieldCollector` segment for a parsed class, or `InstantiateClassImpl`'s `Fields` for a specialization) | `FieldCollector->Add` for injected members; `RemoveFromCurrent` (works for an enclosing class too) |
| `LateParts`: an opaque handle from the parser (`TokenInjectionHandler::beginClass(RD, Mode)`): the class's own `ParsingClass` while it is parsed; for a specialization, one owned for the duration of the instantiation; `Mode` = JoinOuter / AtCompletion / LazyBodies | the `ClassStack` search in `ParseInjectedMemberDeclarations`; the missing instantiation sink |
| `LateIndex`: Decl → late-parse entry (body, NSDMI, default arguments, noexcept) | what set_body, set_initializer, is_open and the removal skips need. The `RemovedMembers` set becomes a flag on the entry |
| `WorkQueue`: on_class_completing, on_derived, on_instantiation entries, round counter | T4-ADD's per-class data |
| `Site`: the InjectionSite with template-parameter frames and the lookup mark | per-instantiation frames (M6), the I4 mark |
| `Access`: the access left by injected tokens | GCC's `injected_access` (M6 follow-up) |
| `Snapshot`: `DefinitionDataSnapshot` taken at completion (verify mode, §4.5) | — |

Lifecycle:
- **Created** in `ActOnStartCXXMemberDeclarations` (`SemaDecl.cpp:19383`) and in `InstantiateClassImpl` after `startDefinition` (`:3748`). Only when token injection is on; standard C++ creates nothing.
- **Hook points:**
  - after the member loop (P2): one call `S.OpenEntity().runClassClosing(RD)` from the parser's `onMemberSpecificationEnd`, and from the same function in `InstantiateClassImpl` before `ActOnFields`;
  - after completion and late parse (P5): `runClassFinal(RD)`.
- **Retired** at `completeDefinition`: the field and work-queue parts are dropped; `LateParts` and `LateIndex` live until the late parse is done, or until the lazy bodies have been parsed.

`define_aggregate` keeps its own Act* sequence and needs no `OpenClass`: it never injects.

### 4.2 One entry point per operation (Sema)

| Operation | Entry | Notes |
|---|---|---|
| add members (tokens) | `addMembers(OpenClass&, Tokens, Origin)` | calls `Handler->ParseInjectedMemberDeclarations(OC, …)`; the parser takes field and late-part sinks from `OC` instead of guessing. Records one journal entry whose undo calls `removeMember` |
| add base | `addBase(OpenClass&, Spec, InitTokens)` | today's `addBaseToOpenClass` plus base initializers |
| remove member (own decorator, journal undo, replace) | `removeMember(OpenClass&, NamedDecl*)` | today's `removeMemberOfOpenClass`, with `LateIndex` and `FieldSink`; the journal's `AddedMembers::undo` calls it instead of copying it |
| swap late tokens | `setLateTokens(OpenClass&, Decl*, Kind, Tokens)` | set_body, set_initializer and default arguments of members; declared-only member → in-class definition |
| reset (replace of a specialization) | `resetOpenClass(OpenClass&)` | drop members and bases, `recomputeDefinitionData`, keep annotations |
| add to a complete class | `addMembersToCompleteClass(RD, Tokens, Origin)` | §4.4 |

Who uses them:
- queued and immediate injection: `addMembers`;
- decorators and work-queue results: `addMembers`, `addBase`;
- self-edits: `removeMember`, `setLateTokens`;
- instantiation injection: `addMembers` on the specialization's `OpenClass`;
- replace: `removeMember` / `resetOpenClass`, then `addMembers`;
- on_finalize: `addMembersToCompleteClass`.

A new feature that touches classes goes through one of these six. It does not touch `FieldCollector`, `ClassStack`, `RemovedMembers` or the late-parse lists directly.

The "who, when" rule (architecture §8.1) is checked once, inside each entry, from `Origin`: own decorator / class decorator / work queue / body block / own on_finalize / other.

### 4.3 The parser side

`ParseInjectedMemberDeclarations` gets the `OpenClass` instead of the bare `CXXRecordDecl`. Its "is the class being parsed" branch goes away:
- **JoinOuter:** push the class's own `ParsingClass` (what the parsed case does now).
- **AtCompletion** (specialization): push the instantiation's `ParsingClass` and do not run the late passes; `endClass(OC)` runs them after `CheckCompletedCXXClass`, under `SavePendingParsedClassStateRAII`.
- **LazyBodies:** as AtCompletion, but method bodies are moved to a lazy map keyed by `FunctionDecl`, parsed on first need (`MarkFunctionReferenced`, return-type deduction, constexpr definition lookup, explicit instantiation definition). This is GCC's `lazy_injected_bodies`.

This is the "`LateParts` field" of `injection-mechanism.md` §3.1. The design here gives it a single owner.

### 4.4 After completion: one function with every guard

`addMembersToCompleteClass(RD, Tokens, Origin)`:
1. **Who:** only the class's own decorators' `on_finalize`/`on_definition` (G15), and not from a declaration that only declares the class (G16).
2. **Parse:** a fresh `ParsingClass` with late parts parsed at once, as ti/main's second path does today; the class is complete, so that is correct.
3. **Allow-list and rule 3:** one Sema check where a member is added to its class (`ActOnCXXMemberDeclarator` / `ActOnFriendFunctionDecl` / alias / nested tag), active only while an addition to a complete class is running. It encodes GCC's `cp_complete_class_addition_ok` list and the "name new to class and bases" lookup.
4. **Freeze the definition data:** take the snapshot before the addition; afterwards restore `HasOnlyCMembers` and assert all other bits unchanged. `Conversions` may grow; `isCLike()` keeps its completion-time meaning.
5. **Caches:**
   - `VisibleConversions`: a generation counter in `ASTContext`, bumped when a conversion function is added to a complete class; `getVisibleConversionFunctions` recomputes when the stored generation is older. About 20 lines; it covers derived classes without a reverse map.
   - `ODRHash`: clear `HasODRHash`; `ODRHash::AddCXXRecordDecl` skips members that carry the added-member tag (Part 23: they are separate entities).
6. **Consumer:** run before `ActOnTagFinishDefinition` for the outermost class, which is the normal case. Otherwise, pass added static data members and nested classes to the consumer explicitly (the `EmitTopLevelDecl(CXXRecord)` walk has already happened).
7. **Mark:** each added declaration gets the "added" flag that T4-HASH reads.

### 4.5 Mechanical checks

The project already uses a stress switch for splice wrappers. These checks follow the same idea.

1. **Freeze check (always on in assertion builds, cheap).** At `completeDefinition`, when an `OpenClass` existed, store the 57-bit snapshot in it, or in a side map in verify mode. At every later `addedMember` on that class, and at end of TU, compare: any difference asserts with the bit name (a macro over `CXXRecordDeclDefinitionBits.def`). Lazily declared implicit members are part of the rule too: they must not change the bits either, and today they don't (S3 §6.2). This catches the `HasOnlyCMembers` class of bug, and any future addition kind that touches layout facts.
2. **Open-read tracking (`-ftoken-injection-verify-open-reads`, cc1 only).**
   - The 64 public `return data().X` getters in `DeclCXX.h` (counted: 64) go through `readData(BitIndex)`. That is a mechanical edit, or a macro generated from the `.def`.
   - While `isBeingDefined()` and the flag is on, the getter sets the bit in a per-class `ReadWhileOpen` mask and records the first read location.
   - `recomputeDefinitionData` and `addedMember` compute the changed bits. `changed & ReadWhileOpen` is reported as "property X of class C was read at L while C was open and changed later by …".
   - The check flags only reads whose answer later became wrong, so it needs no allow-list for correct readers. Prefix reads that standard C++ already makes on purpose are annotated at their site with a scoped "prefix read" marker.
   - Run it over check-clang (expected noise: a handful of Sema sites [U]) and over every token-injection test.
3. **Lifecycle assertions.**
   - `addMembers`/`addBase`/`removeMember` assert that an `OpenClass` exists. The map and `isBeingDefined()` must agree, and `getASTRecordLayout`/`getCurrentKeyFunction` assert no `OpenClass` exists for the class.
   - The late-parts sink asserts it is drained before its class leaves the parser or the instantiation.

### 4.6 Smaller changes that belong to the same infrastructure

- **`override`/`final` of an open class (exact GCC behaviour).** When token injection is on and the class is open, `CheckOverrideControl` (`SemaDeclCXX.cpp:3302`) treats the class like one with dependent bases (`:3314`) and returns. `CheckCompletedCXXClass`'s method walk (`:7215`) runs it again at completion. This also fixes the S3 pitfall "an `override` specifier written before the base exists".
- **Delete `onDeferrableClassEnd`** (deferred completion is dropped).
- **Class templates with a member consteval block or decorators after the head** count as having unknown bases for lookup, the analog of GCC's `any_dependent_bases_p` and of Revzin's `d371d652` (T3-INST reference). The `OpenClass` of the pattern does not exist; this is a flag on the template decided at definition.

---

## 5. What Clang reproduces exactly, and what differs

**Exact** (same semantics, same order):
- G1–G4 and G6 (queued and immediate injection; add_members at `}`, with the work-queue order and the 256-round limit; annotate);
- G7 (self-edits, including set_body and set_initializer);
- G8–G12 (class replace/discard at `}`; is_open; injection, per-specialization hooks and replace at instantiation);
- G14 (additions after completion, with the allow-list and rule 3);
- G15–G16 (the refusals);
- late parts after completion, and lazy injected bodies;
- the add_base results of S3 (standard-layout order, overriders, abstractness).

**Exact after the §4.6 change:** G5 with `override` written before the base exists.

**Differs, by design or harmlessly:**
1. `members_of` order on an open class: GCC reverses `TYPE_FIELDS` while open and un-reverses it at completion; Clang's `decls()` order is the declaration order. Both answer in declaration order. Nothing to do.
2. Debug info: methods added after completion appear as standalone subprograms with the class as scope, not inside the class's composite DIE [U]. Only the DWARF layout differs; the semantics do not.
3. Clang can drop GCC's limitations KI 358 (lexical class-key) and KI 464 (explicit instantiation and injected members); record them in `gcc-divergences.md` if the behaviour then differs.
4. Clang-only hazards that GCC does not have: `isCLike()`, cross-class `VisibleConversions`, and the ODR hash for modules. All three are handled in §4.4; they cause no user-visible difference once handled.

**Cannot do, and not wanted:** layout changes after `}` (the same as GCC; deferred completion was dropped).

---

## 6. Cost and risk [U]

| Part | Lines | Exists on ti/main |
|---|---:|---|
| `OpenClass` record, map, lifecycle hooks (parsed + instantiation) | 180 | — |
| entry points (§4.2) with the who/when checks | 250 | ~150 (add base, remove member, recompute) moves in |
| parser: sinks, `beginClass`/`endClass`, `LateIndex`, token swap | 220 | ~70 (`ParseInjectedMemberDeclarations`, skips) adapted |
| lazy injected bodies | 120 | — |
| complete-class additions: allow-list, rule 3, freeze/restore, conversions generation, ODR policy, consumer hand-off | 200 | ~40 (second parse path) |
| `resetOpenClass` (replace at instantiation) | 100 | — |
| `override`/`final` deferral | 30 | — |
| verify modes (§4.5): freeze assert, read tracking over 64 getters, flag | 160 | snapshot exists (~40) |
| journal undo rewritten on `removeMember` | −60 net | yes |
| **total** | **≈ 1,200** (range 1,100–1,400), of which ~350 moves | |
| tests: port GCC `open-entity-*`, `add-base-*`, `complete-class-add-*`, `set-body-*`, `set-initializer`, `inst-replace-*`, `template-*` (M6) | 1,500–2,500 test lines | — |

**Risk.**
- **Low for parsed classes.** Every operation happens in a window Clang already protects, and the S3 patch measured the hard part (recompute and overriders): 34 cases, 0 regressions in 1,932 tests.
- **Medium for instantiation.** The late-parts sink and lazy bodies must survive nested instantiations: `SavePendingParsedClassStateRAII` and `ParsingClassDepth` interplay (`:3850`). A spike of about a day is recommended before T3-INST (`injection-mechanism.md` §5.4c).
- **Low–medium for complete-class additions.** The listed caches are all the lazily cached per-class state found here; the freeze check catches anything missed in definition data, but not in other side tables.

**Order.**
1. `OpenClass` + entry points, moving the existing ti/main pieces (behaviour unchanged, existing tests as the check).
2. The verify modes.
3. Then the features in ticket order (T1-INJECT, T4-DEC/ADD/SELF/REPLACE, T3-INST), each only calling entry points.

---

## 7. Questions for the owner

1. **Read-tracking mode:** cc1 flag only (as proposed), or also on by default in assertion builds whenever `-ftoken-injection` is on? The freeze check is cheap enough to be always on.
2. **`isCLike()`:** keep the completion-time value (proposed; no ABI change from additions), or let additions count? GCC has no such notion. The proposal keeps code generation identical with and without on_finalize additions.
