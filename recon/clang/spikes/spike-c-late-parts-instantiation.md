# Spike C: late-parsed parts of members injected into a class template specialization

Read-only research, 2026-12-03. Nothing was built and no tree was changed. Probes ran only in
`/opt/clang-ti/scratch/w4/spike-c/`.

Trees read:
- Clang port: `/opt/clang-ti/wt-w4/llvm-project`, branch `w4`, `git rev-parse HEAD` = `41b2b9a187309cf1ee2ff634a678b21eeae2180b`.
  All Clang file:line references below are to this tree.
- GCC fork: `/opt/p3294/gcc`, branch `token-injection`, `6d89382266b` (behavioural reference only).
- Revzin prior art: `/opt/clang-ti/scratch/prior-art/brevzin`, branch `compiler-explorer/barry`, `954c3dae`.

Inputs: `class-openness.md` (§2.2, §2.4, §3 G10, §4.1, §4.3, §6), `injection-mechanism.md` §4.7 and §5.4c,
`architecture.md` §5.1–§5.2 and §8.

Markers: **[V]** = checked in source or by a probe. **[U]** = estimate or inference.

---

## 0. Answer

**AtCompletion: reuse the parser's own `ParsingClass` / `LateParsedDeclarations` machinery; only its owner changes.**
- The specialization's `OpenClass` owns one `Parser::ParsingClass` (opaque handle). Each injection parse during the
  member walk pushes it onto `ClassStack` and pops it without freeing it, inside `InjectedParseScope` as today.
- A new handler call, `finishInjectedClass(OC)`, runs the passes in the parser's order (`ParseLexedPragmas`,
  `ParseLexedAttributes`, `ParseLexedMethodDeclarations`, `ActOnFinishCXXMemberDecls`, `ParseLexedMemberInitializers`,
  `ParseLexedMethodDefs`). It is called **after `CheckCompletedCXXClass` (`SemaTemplateInstantiate.cpp:3878`) and before
  `if (ParsingClassDepth == 0) ActOnFinishCXXNonNestedClass()` (`:3883`)**: the parser's place for a parsed class
  (`ParseDeclCXX.cpp:3941–3954`), and before the delayed exception-spec drain (`:3891`).
- No other Clang path parses cached member tokens after a class is complete. The w4 "second path" already runs these
  exact passes, only too early.

**LazyBodies: a Sema-owned map `FunctionDecl` → lazy body, parsed through `TokenInjectionHandler`.**
- Modelled on `Sema::LateParsedTemplateMap`, in `SemaTokenInjection`. Holds the tokens, the `InjectionSite` (with the
  template-parameter frames), `FPOptions`, the point of instantiation, later the lookup mark.
- At completion, `finishInjectedClass` moves eligible `LexedMethod`s into the map instead of parsing them (GCC's rule:
  non-template, non-friend members, not in a local class; ctors, dtors and nested-class members included). A new
  handler virtual parses one body on demand (`InjectedParseScope` around `ParseLexedMethodDef`).
- Triggers: `MarkFunctionReferenced` (`SemaExpr.cpp:19845`, plus an early check for constexpr and undeduced `auto`),
  `DeduceReturnType` (`SemaTemplateDeduction.cpp:5728`), explicit instantiation definitions (`InstantiateClassMembers`,
  `SemaTemplateInstantiate.cpp:4335`), vtables via `MarkVirtualMembersReferenced` → `MarkFunctionReferenced`.

**`LateTemplateParser` does not serve parser re-entry and should not be generalised** [V]. Sema receives the callback
only at end of TU (`Parser.cpp:709`); before that, uses are postponed into `LateParsedInstantiations`
(`SemaTemplateInstantiateDecl.cpp:6158–6165`). `ParseLateTemplatedFuncDef` stacks scopes on the current scope, does not
save `ClassStack`, the bracket counters or the preprocessor caching state, and parses a dependent *pattern* body (no
bound arguments). `TokenInjectionHandler` / `InjectedParseScope` already re-enters from any point (S2) and is the
generalisation. Borrow only the shape (Sema-owned token map + parser callback), the "postpone if no parser" rule and the
serialization precedent (`ASTWriter::WriteLateParsedTemplates`, `ASTWriter.cpp:5281`).

**Three defects to fix with this work.**
1. **[V] code, [U] scenario.** An injected field's NSDMI used before it is parsed reaches
   `assert(Pattern && "We must have set the Pattern!")` (`SemaExpr.cpp:6092`), because injected fields of an implicit
   instantiation have no pattern. It should fall through to the existing "not yet parsed" diagnostic.
2. **[V] mechanism.** The instantiation's `ParsingClass` must not keep `Sema::ParsingClassDepth` raised between
   injections. Otherwise `:3883` skips `ActOnFinishCXXNonNestedClass` (dllexport work) with nobody left to run it.
3. **[U] risk, not probed.** Under `-fdelayed-template-parsing`, an injected member function template, or a
   namespace-scope function template injected at instantiation, is routed into `MarkAsLateParsedTemplate`
   (`ParseCXXInlineMethods.cpp:147–165`, `Parser.cpp:1265–1293`). It is then parsed at end of TU without the
   template-parameter frames. Gate that branch off for injected tokens.

**Cost [U]:** about 250–350 lines (sink and passes about 90, lazy map and triggers about 150, fixes about 30,
serialization later) plus 400–700 test lines. This is less than `class-openness.md` §6 counted for "lazy injected
bodies" (120) plus the instantiation share of the parser sinks.

---

## 1. GCC behaviour (fork, `6d89382266b`)

All **[V]**.

**What happens at class instantiation** (`IMPLEMENTATION_NOTES.md:1958–2005`).

| Step | Location | What happens |
|---|---|---|
| Decide | `pt.cc:13399–13419` | `inject_p` is true if the pattern has a consteval block (a scan of `CLASSTYPE_DECL_LIST`) or a decorator |
| Begin, before `pushclass` | `cp_begin_class_instantiation_injection`, `parser.cc:6699–6721` | opens a block scope; `cp_bind_template_parms` (`:6632`) binds each parameter name to its argument (a `TYPE_DECL`, the template, or a `CONST_DECL`; packs are skipped); creates one `cp_parser` per instantiation with `num_classes_being_defined = 1` (`:6715`), pushed on the `injection_parser_frames` stack |
| Each block | `cp_inject_into_class_instantiation`, `:6874–6886` | parses the tokens as a member-specification on that parser; bodies, default arguments, noexcept and NSDMIs are queued in **that parser's** queues |
| End, after `finish_struct_1` and `popclass` | `pt.cc:13778–13779` → `cp_end_class_instantiation_injection`, `parser.cc:6840–6870` | runs `cp_defer_injected_bodies` first (`:6798–6830`), then `cp_parser_late_parse_class_members` (`:50698`), drops the parser and the scope |

Late-pass order: default arguments and noexcept, then NSDMIs, then bodies (`parser.cc:50698ff`), as in Clang. The
end call is unconditional (also after errors). Nested instantiations each get their own frame, parser and queues.

**What waits for first use** (`IMPLEMENTATION_NOTES.md:2081–2120`, `cp_defer_injected_bodies`): member functions with a
pending inline body (`DECL_CLASS_SCOPE_P && DECL_PENDING_INLINE_P`), `!DECL_TEMPLATE_INFO` (no member templates, no
members of injected class templates), not OMP reductions, not in a local class. Friends are excluded (not class-scope);
ctors, dtors and members of injected nested classes are included (same queue). Each goes into the GC map
`lazy_injected_bodies` (`parser.cc:6725`) with `(tparms, targs[, lookup mark])`. **Default arguments, noexcept and NSDMIs
are not deferred**: probe p3 gives both errors at `W<int> w;`, default argument first (col 73), NSDMI second (col 43).

**Triggers** (`cp_maybe_parse_injected_body`, `parser.cc:6733–6792`): `mark_used` for a `constexpr` or undeduced-`auto`
function before the deduction check, also in unevaluated operands such as `decltype(w.deduced())`
(`decl2.cc:7110–7118`); `mark_used` at odr-use (`decl2.cc:7160–7164`); explicit instantiation definitions
(`pt.cc:29247–29249`); vtables via `mark_vtable_entries` → `mark_used`.

**The parse**: `push_tinst_level(fn)` ("In injected member …: required from here"), `push_to_top_level`, the class's
namespace, a block scope with the parameters re-bound, a new parser, `cp_parser_late_parsing_for_member`. **It happens
at the use, not at end of TU**: probe p1 (use before `later` is declared) fails, p2 (use after) succeeds, so lookup in a
lazy body is "as of the first use".

---

## 2. Clang paths (w4 `41b2b9a1`)

### 2.1 Parser late-parse machinery (`ParsingClass`)

All **[V]**. `ParsingClass {TopLevelClass, IsInterface, TagOrTemplate, LateParsedDeclarations}` (`Parser.h:2926–2945`),
`ClassStack` (`:2950`), `ParsingClassDefinition` RAII (`:2958–2981`). `Parser::PushParsingClass` allocates and pushes,
then `Actions.PushParsingClass()` increments `Sema::ParsingClassDepth` and does `DelayedDiagnostics.pushUndelayed()`
(`ParseDeclCXX.cpp:4412–4419`, `Sema.h:6813–6820`). `PopParsingClass` (`ParseDeclCXX.cpp:4427–4456`) **frees** a
top-level class; a nested class with pending parts becomes a `LateParsedClass` in its parent.

Inside a class body Clang always caches inline bodies (`LexedMethod` + `setWillHaveBody(true)`,
`ParseCXXInlineMethods.cpp:171–228`, `:220`), NSDMIs (`:231`), default arguments and noexcept
(`LateParsedMethodDeclaration`), at any nesting depth. No analogue of GCC's `num_classes_being_defined = 1` is needed;
`getCurrentClass()` only has to be the specialization's `ParsingClass`.

**The passes** (each takes a `ParsingClass&`).

| Pass | Location |
|---|---|
| `ParseLexedMethodDeclarations` | `:359` / `:366–564`: default arguments; the noexcept parse is at `:480–560` and ends in `actOnDelayedExceptionSpecification` |
| `ParseLexedMemberInitializers` | `:628–646`; **calls `ActOnFinishDelayedMemberInitializers` itself** at `:645` |
| `ParseLexedMethodDefs` | `:566` / `:573–626` |
| `ParseLexedAttributes` | `:696` |
| `ParseLexedPragmas` | `:869` |

All **[V]**. For a `TopLevelClass` the passes **do not re-enter the class scope**: "we're still within its scope"
(`ReenterClassScopeRAII`, `:334–357`) **[V]**. So the caller must already stand in the class scope. `enterSite(Class, …)`
provides that.

**Re-entry from the token stream.** Each item appends an `eof` carrying the item's identity and then the current
`Tok` to its tokens, and enters them with `EnterTokenStream(..., IsReinject=true)` (e.g. `:582–590`) **[V]**. That
saves only `Tok`. Everything else is assumed to be the class-closing context. The parsed-class sequence is at
`ParseDeclCXX.cpp:3935–3961` **[V]**.

### 2.2 The `LateTemplateParser` path (`-fdelayed-template-parsing`)

All **[V]**. **Capture:** `ParseCXXInlineMethodDef` (`ParseCXXInlineMethods.cpp:147–165`) and `ParseFunctionDefinition`
(`Parser.cpp:1265–1293`) call `LexTemplateFunctionForLateParsing` and `Sema::MarkAsLateParsedTemplate`
(`SemaTemplate.cpp:11833`), which stores `LateParsedTemplate {Toks, D, FPO}` (`Sema.h:16249`) in `LateParsedTemplateMap`
(`Sema.h:11755–11758`) and sets `isLateTemplateParsed`. Conditions: `LangOpts.DelayedTemplateParsing`, not constexpr,
no deduced return type, dependent context or templated declaration. **Driver default:** on only for MSVC targets before
C++20 (`Driver/ToolChains/Clang.cpp:7987–7993`); off for `-std=c++26` unless passed (with a warning).

**Trigger:** `InstantiateFunctionDefinition` postpones into `LateParsedInstantiations` while `LateTemplateParser` is null
(`SemaTemplateInstantiateDecl.cpp:6158–6165`). `Parser.cpp:709` installs the callback only at end of TU, just before
`ActOnEndOfTranslationUnit`; then `LateTemplateParser(OpaqueParser, LPT)` (`:6191–6205`) reaches
`Parser::ParseLateTemplatedFuncDef` (`ParseTemplate.cpp:1486–1568`). Probe d1: with the flag, a body naming a function
declared after the use is accepted (parsed at end of TU); without it, an error at the definition.

**What `ParseLateTemplatedFuncDef` saves and restores** **[V]**:

| State | Handled? |
|---|---|
| `Tok` | appended to `LPT.Toks` (which mutates the stored tokens) |
| template-id annotations | `DestroyTemplateIdAnnotationsRAIIObj` |
| `TemplateParameterDepth` | `TemplateParameterDepthRAII`, plus `ReenterTemplateScopes` for every lexical parent |
| `CurContext`, delayed diagnostics, `this` override, function-scope start | `Sema::ContextRAII` to the TU (`Sema.h:3708–3720`), then pushes each lexical-parent `DeclContext` |
| FP pragmas | `FpPragmaStackSaveRAII` + `resetFPOptions(LPT.FPO)` |
| **`CurScope`** | **not reset**: `MultiParseScope` is stacked on the current scope |
| `ClassStack`, `ParsingClassDepth` | not touched |
| paren/bracket/brace counts, `AngleBrackets`, tentative identifiers, `GreaterThanIsOperator`, colon/offsetof flags, `PrevTokLocation` | not saved |
| preprocessor caching or backtracking | not handled (the S2 hazard) |
| SFINAE, evaluation context | left to the caller |

All of this is harmless only at end of TU, where the current scope is the TU scope and nothing is in flight.

**Verdict [V]:** not a re-entry mechanism. It parses the **pattern** (template-parameter scopes rebuilt from the
declarations); an injected member of a specialization has no pattern and needs argument bindings (design A). Tied to
the flag / MS mode: the capture branches, the `isLateTemplateParsed` bit (read by `ODRHash.cpp:770`, `Sema.cpp:1155`,
`ASTReader.cpp:11101`), `LateParsedInstantiations` (`Sema.cpp:1263–1334`), the serialized map (`ASTWriter.cpp:5281`,
`ASTReader.cpp:10038`). `InterfaceStubFunctionsConsumer.cpp:279` also calls the callback.

### 2.3 `InstantiateClassImpl` (`SemaTemplateInstantiate.cpp:3714`) and the nested-class state

| Line | Step | Relevance |
|---|---|---|
| 3752–3753 | `NonSFINAEContext`; `InstantiatingTemplate Inst` | errors are hard; "in instantiation of" notes stay active until return |
| 3761 | `ContextRAII SavedContext(*this, Instantiation)` | `CurContext` is the class until `:3936` |
| 3769 | `LocalInstantiationScope Scope` | merged with the parent for local classes |
| 3775 | `SavePendingParsedClassStateRAII` | swaps out the outer `DelayedOverriding/EquivalentExceptionSpecChecks`; its destructor **asserts they are empty** (`Sema.h:14781–14811`) |
| 3781 | `startDefinition` | open |
| 3802–3873 | member walk; fields collected in the local `Fields`; `VisitConstevalBlockDecl` (`SemaTemplateInstantiateDecl.cpp:2470`) evaluates blocks here | injection point |
| 3876–3878 | `ActOnFields`, `CheckCompletedCXXClass` | **complete** |
| 3883–3884 | `if (ParsingClassDepth == 0) ActOnFinishCXXNonNestedClass()` | dllexport classes and defaulted functions (`SemaDeclCXX.cpp:15486–15502`) |
| 3887 | `InstantiateLateAttrs` | pattern members only |
| 3891 | `ActOnFinishDelayedMemberInitializers` → `CheckDelayedMemberExceptionSpecs` (`SemaDeclCXX.cpp:15161`, `:10072`) | drains the delayed checks before the RAII asserts |
| 3936 | `SavedContext.pop()` | |
| 3943–3947 | `MarkVTableUsed` / `MarkVirtualMembersReferenced(ConstexprOnly)` | `MightHaveConstexprVirtualFunctions` is computed from pattern members only |
| 3950 | `Consumer.HandleTagDeclDefinition` | |

All **[V]**. After `startDefinition` there is a single exit, so a failed `static_assert` `break`s the walk but still
reaches `:3876` **[V]**.

**Delayed exception-spec checks [V]:** `CheckOverridingFunctionExceptionSpec` skips an `EST_Unparsed` new spec ("we'll
get called again") and queues a check when either spec is not known yet (`SemaExceptionSpec.cpp:952–971`); the late
noexcept parse re-checks via `actOnDelayedExceptionSpecification`. So injected late passes must run before `:3891`;
`ParseLexedMemberInitializers` also drains at `:645`, so running them before `:3883` is enough.

### 2.4 Default arguments, NSDMIs and noexcept of instantiated members

**Members from the pattern** **[V]**:

| Part | How it is instantiated |
|---|---|
| default argument | stored as *uninstantiated*; `CheckCXXDefaultArgExpr` (`SemaExpr.cpp:5767`) calls `InstantiateDefaultArgument` (`SemaTemplateInstantiateDecl.cpp:5801`) at the call |
| NSDMI | `BuildCXXDefaultInitInternal` (`SemaExpr.cpp:6079`): if the field has no initializer and the class is a template instantiation, `FindFieldDeclInstantiationPattern` (`:6061`, which looks up the pattern **by name**), then `InstantiateInClassInitializer` (`SemaTemplateInstantiate.cpp:4010`) |
| noexcept | `EST_Uninstantiated`, instantiated on demand |

**Injected members** have no pattern; their parts use the parsed-class states (`hasUnparsedDefaultArg`, init style
without initializer, `EST_Unparsed`). A use before the parse is diagnosed for default arguments
(`err_use_of_default_argument_to_function_declared_later`, `SemaExpr.cpp:5771–5786`) and noexcept
(`err_exception_spec_not_parsed`, `SemaExceptionSpec.cpp:211`, `:235`) **[V]**. **NSDMIs are wrong:** the
template-instantiation branch runs first, `FindFieldDeclInstantiationPattern` returns null for a name the pattern lacks,
and `:6092` asserts **[V]**. Reached by any use of the default initializer in the open window (a later consteval block
building `W{}`, an early-defined defaulted constructor), or by the dllexport path if passes ran after `:3883` **[U]**.

### 2.5 What w4 has

`TokenInjectionParser::ParseInjectedMemberDeclarations` (`ParseTokenInjection.cpp:404–472`) **[V]**: if the outer parse
is parsing the class, it pushes that `ParsingClass` and leaves the late parts to it; otherwise `PushParsingClass(Class,
TopLevel)` + `FieldCollector->StartClass()`, parse, all five passes at once, `FinishClass` / `PopParsingClass`.
`InjectedParseScope` (`:82–262`) saves and resets the full parser state (`CurScope`→TU, `Tok`, counts,
`TemplateParameterDepth`, flags, `ClassStack`, `TemplateIds`, `AngleBrackets`, preprocessor isolation, SFINAE trap) and
rebuilds the scope chain from the `InjectionSite` (`enterSite`, `:280`) **[V]**. `VisitConstevalBlockDecl` only
rebuilds the declaration (`SemaTemplateInstantiateDecl.cpp:2470–2478`); no injection hook exists yet in instantiation
(T3-INST not written) **[V]**.

### 2.6 Revzin prior art (`954c3dae`)

All **[V]**. Injection into specializations via `inject_members` annotations before `ActOnFields`
(`SemaTemplateInstantiate.cpp:~4115–4141`). **Fields:** re-collected from `Instantiation->fields()` (a valid alternative
to a field sink). **Late parts:** when the target `isBeingDefined()`, the parser moves the `ParsingClass`'s list into
`DeferredInjectedClasses` (`ParseDeclCXX.cpp:1480–1515`); after `CheckCompletedCXXClass`,
`ProcessDeferredInjectedDefsFromParserBridge(Instantiation, !invalid)` (`SemaTemplateInstantiate.cpp:4156`) →
`ProcessDeferredInjectedDecls` (`ParseDeclCXX.cpp:1181–1220`) re-roots at file scope, sets `TemplateParameterDepth = 0`,
pushes one class scope and runs the method-declaration, member-initializer and method-definition passes (no attributes,
pragmas; nothing if invalid). **No lazy bodies, no parameter re-binding.** It confirms the AtCompletion position and a
separately owned `ParsingClass`.

---

## 3. Proposed design

### 3.1 Owners

| Object | Owner | Lifetime | Contents |
|---|---|---|---|
| `LateParts` handle | `sema::OpenClass` (class-openness §4.1); opaque, created by `Handler->beginInjectedClass(RD, Mode)` | `startDefinition` → end of `finishInjectedClass` | a `Parser::ParsingClass` allocated **without** `Parser::PushParsingClass` (`TopLevelClass = true`), and `Mode` |
| `InjectionSite` of the instantiation | `OpenClass::Site` | as `OpenClass`; copied into every lazy body | DeclContext chain (namespaces → specialization), template-parameter frames bound to the arguments (design A, architecture §5.2), `TemplateDepth = 0` |
| `LazyInjectedBody` | `SemaTokenInjection::LazyBodies`, a `MapVector<FunctionDecl*, LazyInjectedBody>` | completion → first need, or end of TU | `CachedTokens Toks` (moved out of the `LexedMethod`), `Decl *D`, `InjectionSite Site`, `FPOptions FPO`, `SourceLocation PointOfInstantiation`, later the lookup mark (R2/I4) |

Lazy bodies belong to Sema, not the parser: the `LateParsedTemplate` precedent; `ASTWriter` can reach them; queries
("is the body still tokens?" for `is_open`, set_body, remove; class-openness `LateIndex`) need no parser.
`CachedTokens` is already usable from Sema **[V]**.

### 3.2 During the member walk

`VisitConstevalBlockDecl` evaluates the block; the queue is drained with `addMembers(OC, …)` →
`Handler->ParseInjectedMemberDeclarations(OC, …)`, which:
1. opens `InjectedParseScope` and `enterSite(Instantiation, OC.Site, false)`: template frames before the class scope,
   GCC's shape (block with parameter names > class);
2. `ClassStack.push(OC.LateParts->PC)`, `State = Actions.PushParsingClass()` (depth and undelayed diagnostics as in a
   class body);
3. parses the members; fields go to `OC.FieldSink` (a pointer to `InstantiateClassImpl`'s `Fields`), or use Revzin's
   re-collect;
4. `Actions.PopParsingClass(State)`, `ClassStack.pop()`, **not `Parser::PopParsingClass`** (which frees the tokens).
   This also drops `ParsingClassDepth` between injections, so nested instantiations behave as from a class body (§3.6).

### 3.3 At completion: `finishInjectedClass(OC)`

**Placement in `InstantiateClassImpl`:**

```
ActOnFields(...); CheckCompletedCXXClass(nullptr, Instantiation);      // :3876-3878
if (OC) TI.finishInjectedClass(*OC);                                   // NEW
if (ParsingClassDepth == 0) ActOnFinishCXXNonNestedClass();            // :3883
... InstantiateLateAttrs; ActOnFinishDelayedMemberInitializers;        // :3887-3891
```

**Why exactly here:** after completion (C++, GCC); before `ActOnFinishCXXNonNestedClass` as in the parser
(`ParseDeclCXX.cpp:3941–3954`), so dllexported defaulted constructors see parsed NSDMIs; before `:3891` and inside
`SavePendingParsedClassStateRAII` (`:3775`), so delayed checks from injected noexcept are drained before the assertion;
while `Inst` (`:3753`) and `SavedContext` (`:3761`) are active (notes "in instantiation of `W<int>`", `CurContext` = class);
before `HandleTagDeclDefinition` (`:3950`). `MightHaveConstexprVirtualFunctions` must also be set for injected constexpr
virtuals, or their bodies are not needed early at `:3946` **[U]**.

**Sequence inside the handler:**
1. `InjectedParseScope IPS(*this, 0, loc)`, `enterSite(Instantiation, Site, false)`; push the `ParsingClass` and
   `Actions.PushParsingClass()`.
2. `ParseLexedPragmas`, `ParseLexedAttributes`, `ParseLexedMethodDeclarations`, `Actions.ActOnFinishCXXMemberDecls()`,
   `ParseLexedMemberInitializers`.
3. **If `Mode == LazyBodies`:** walk `LateParsedDeclarations` (recursing into `LateParsedClass`, skipping
   `isRemovedMember`) and move eligible `LexedMethod`s into `LazyBodies`. `isa<FunctionTemplateDecl>`, a friend
   (`getFriendObjectKind`) or `getParent()->isLocalClass()` keeps a body eager (GCC's rule, §1).
4. `ParseLexedMethodDefs` for the rest (moved entries are left empty and skipped); pop; `DeallocateParsedClasses`.

**Invalid instantiation [U]:** always run step 2 (otherwise `EST_Unparsed` and unparsed default arguments linger and give
confusing later errors); run step 4's bodies only if valid, as Revzin. GCC runs everything; only recovery differs.
**Modes:** `AtCompletion` for local classes (their scope is gone later; as GCC), `LazyBodies` for every other
specialization, `JoinOuter` for parsed classes.

### 3.4 Scopes and contexts for the late pass and for lazy bodies

**Template parameters** are bound as during the walk. The frames' `NamedDecl`s (implicit typedefs, template aliases,
the non-type name-only bindings of architecture §5.2) live in the AST, so storing the `InjectionSite` is enough to
re-bind them later. GCC re-binds from `(tparms, targs)`, with the same effect.

**Lazy parse.** `SemaTokenInjection::parseLazyBody(FD, UseLoc)`:
1. returns if `FD` is not in the map; otherwise erases the entry first (recursion parses once);
2. pushes a CodeSynthesisContext: `InstantiatingTemplate(UseLoc, FD)` or a new kind `InjectedMemberBody` for GCC's
   "In injected member …: required from here" (a few lines in `PrintInstantiationStack`) **[U]**;
3. `NonSFINAEContext`: errors are hard (GCC rule), so `InjectedParseScope`'s SFINAE-trap path must not engage;
4. `ContextRAII(TU)`: fresh function-scope stack, delayed diagnostics, `this` override;
5. `EnterExpressionEvaluationContext(PotentiallyEvaluated)`, so it does not inherit `decltype`'s unevaluated context;
6. `GlobalEagerInstantiationScope` / `LocalEagerInstantiationScope` as `InstantiateFunctionDefinition` (`:6185`) **[U]**;
   `SavePendingParsedClassStateRAII` (cheap insurance) **[U]**.

Then a new handler virtual `ParseInjectedMemberBody(LazyInjectedBody &)`: `InjectedParseScope`,
`enterSite(FD->getParent(), Site, false)` (nested classes work because `enterSite` follows lexical parents),
`FPFeaturesStateRAII` + `resetFPOptions(FPO)`, a `LexedMethod` around the tokens, `ParseLexedMethodDef`
(`ActOnStartOfFunctionDef`, body, `ActOnFinishInlineFunctionDef` → `HandleInlineFunctionDefinition`); then
`Consumer.HandleTopLevelDecl(DeclGroupRef(FD))` as instantiation does (`SemaTemplateInstantiateDecl.cpp:6523`). CodeGen
only queues inline member definitions (`ModuleBuilder.cpp:219–233`), flushes them on the next top-level declaration, and
asserts the queue is empty at destruction (`:92`); a body parsed during the end-of-TU vtable pass would otherwise be lost
**[V] code, [U] that it trips**. **No parser** (AST-file consumer, after `~Parser`): `err_ti_no_parser` at the use;
PCH/modules: §4 risk 4.

### 3.5 Lazy-body triggers in Clang

| GCC trigger | Clang hook | Notes |
|---|---|---|
| `mark_used`, constexpr or undeduced auto (any context) | top of `MarkFunctionReferenced` (`SemaExpr.cpp:19764`), before `NeedDefinition` | Needed because `isImplicitlyDefinableConstexprFunction` (`:19749`) is false for user-provided, non-instantiable functions, so `NeedDefinition` would miss `constexpr int c = W<int>::cx();` in a non-odr context **[V] code** |
| `mark_used` at odr-use | `if (NeedDefinition && !Func->getBody())` (`:19845`) | covers calls, address-taken, constructors, destructors |
| deduced return type | `DeduceReturnType`, next to `if (FD->getTemplateInstantiationPattern())` (`SemaTemplateDeduction.cpp:5728`) | `decltype(w.deduced())` reaches it through `DiagnoseUseOfDecl` [U path] |
| vtable | `MarkVirtualMembersReferenced` → `MarkFunctionReferenced` | free |
| explicit instantiation definition | `InstantiateClassMembers` (`SemaTemplateInstantiate.cpp:4335`), when `TSK == TSK_ExplicitInstantiationDefinition`: parse every lazy body whose parent is the class | injected functions have no `getInstantiatedFromMemberFunction`, so the existing loop skips them **[V]** |
| evaluator needs a definition | not needed: Clang produces constexpr definitions at `MarkFunctionReferenced`, and the evaluator never calls back | reflection paths that call a function **without** building a `DeclRefExpr` would need a hook [U] |

Unused bodies are never parsed, as in GCC (`never()` in `template-lazy-bodies-neg.C`); `willHaveBody()` stays true
(the state between `}` and the late pass). `-Wunused-private-field`'s "fully defined" test (`Sema.cpp:1148`) then stays
silent (acceptable). `ODRHash` (`ODRHash.cpp:766–770`) treats `willHaveBody` functions as definitions: check that it
tolerates a null body, or skip lazy bodies like `isLateTemplateParsed` ones **[U]**.

### 3.6 Nested instantiation interplay

| Case | What happens |
|---|---|
| An injected member's declaration needs `V<T>` complete | nested `InstantiateClassImpl` runs during step 3 of §3.2. It has its own `OpenClass`, its own `ParsingClass` and its own `InjectedParseScope`, nested through `InnermostParse`. Its late pass runs at **its** completion, inside ours. `ParsingClassDepth == 1` there (we raised it for the parse), so it skips `ActOnFinishCXXNonNestedClass`; our `:3883` drains it later, as the parser would |
| An injected body (late pass or lazy) instantiates another class | same; the body parse holds `ParsingClassDepth ≥ 1` only through our push in the late pass; a lazy body runs with whatever depth the use site has |
| The instantiation is triggered inside a parsed class body (`struct Outer { W<long> w; };`, `ClassStack` non-empty, depth ≥ 1) | `InjectedParseScope` swaps `Outer`'s `ClassStack` out, so our `LexedMethod`s never reach `Outer`'s list. `:3775` swaps `Outer`'s delayed checks out; ours are drained at `:645`/`:3891`. `:3883` is skipped, and `Outer`'s `ActOnFinishCXXNonNestedClass` (`ParseDeclCXX.cpp:3954`) runs ours. The late pass itself is **not** deferred to `Outer`: `W<long>` is complete (GCC does the same; probe p4 runs) |
| Instantiation at end of TU (`PerformPendingInstantiations`) | the parser is alive: `ActOnEndOfTranslationUnit` is called from inside `Parser::ParseTopLevelDecl` (`Parser.cpp:709–710`). GCC test `template-tuple-late-instantiation.C` covers it **[V]** |
| Instantiation during a tentative parse or a cached token stream | `InjectedParseScope`'s `IsolatedTokenStreamRAII` (S2) |
| Recursion: a lazy body uses itself | the entry is erased before parsing; the inner use sees `willHaveBody` without a body, the normal recursive-definition state |

### 3.7 Default arguments and NSDMIs

- **Keep them eager at completion** (GCC; probe p3). They need no pattern and no lazy machinery.
- **Fix `BuildCXXDefaultInitInternal`:** when `FindFieldDeclInstantiationPattern` returns null (an injected field), skip
  the instantiation branch and reach the existing `err_default_member_initializer_not_yet_parsed`. That is about
  5 lines. Better still, skip the branch for fields that carry the "added" tag (T4-HASH), because the lookup is by name
  and an unrelated non-field pattern member of the same name also yields null.
- Default arguments and noexcept already diagnose a use before the parse correctly (§2.4).
- After completion, all three are ordinary parsed parts. Nothing calls `InstantiateDefaultArgument` or
  `InstantiateExceptionSpec` for them, because their state is never "uninstantiated".

---

## 4. Risks and open questions

1. **`-fdelayed-template-parsing`** [U]: keep injected tokens out of the `MarkAsLateParsedTemplate` branches (add
   `&& !inInjectedParse()` to the two conditions) or reject the flag with `-ftoken-injection`. **Owner question:** gate
   or reject? Recommendation: gate (2 lines; off by default in C++26).
2. **Lookup point of lazy bodies:** first use (GCC, probes p1/p2), not end of TU. Ordinary members of class templates
   use two-phase lookup and end-of-TU instantiation, so the rules differ by design (GCC parity). GCC's lookup mark for
   decorated templates (R2/I4) has no Clang equivalent yet (`injection-mechanism.md` §4 item 3).
3. **Re-entry during constant evaluation:** a constexpr lazy body can be parsed from `MarkFunctionReferenced` while an
   evaluation is suspended higher up (a consteval block splicing the function). S2 showed Parser → Sema → evaluator →
   instantiation → Parser works; new here is a whole body parse, and the `EffectJournal` (architecture §4.2) must not
   record its declarations as effects of the outer evaluation [U].
4. **PCH/modules:** unparsed lazy bodies of a specialization in an AST file need serialized tokens (a record modelled on
   `LATE_PARSED_TEMPLATE`, `ASTWriter.cpp:5281`; the site frames are decls → DeclIDs) or a forced parse before writing.
   Recommendation [U]: force-parse first (about 15 lines in `ActOnEndOfTranslationUnit` for `TU_Prefix` /
   `TU_ClangModule`), serialize later.
5. **CodeGen hand-off at end of TU** (§3.4): untested [U].
6. **Walk-only bookkeeping** in `InstantiateClassImpl` (`MightHaveConstexprVirtualFunctions`, enum points of
   instantiation, the static_assert bail-out) must see injected members; only the constexpr-virtual flag matters for
   bodies [U].
7. **Local classes** in function template instantiations: late pass at completion, no lazy bodies (as GCC), but the
   `InjectionSite` must carry the enclosing function's local frames, not yet specified for member injection [U].
8. **class-openness §4.3** (`LateParts` as a field of the open class) is answered: the handle holds a `ParsingClass`;
   lazy bodies move to Sema; `LateIndex` (Decl → late entry) can index both.

---

## 5. Probes run (scratch `/opt/clang-ti/scratch/w4/spike-c/`)

| File | Compiler | Result |
|---|---|---|
| `p1.C`: lazy body names `later()`, used before `later` is declared | GCC fork `install-rel6` | error `'later' was not declared`, headed "In injected member 'int ns::W<int>::f()'" at the use **[V]** |
| `p2.C`: same, used after | GCC | accepted **[V]** |
| `p3.C`: NSDMI `= T::nope` and default argument `= T::nope2` injected, `W<int> w;` only | GCC | both errors at the instantiation, default argument first **[V]** |
| `p4.C`: late parts use `sizeof(W)`; instantiated inside `struct Outer`'s body; noexcept on an injected member | GCC | compiles and runs, rc 0 **[V]** |
| `d1.cpp`: class template member names a function declared after the use | verified clang | error without the flag; accepted with `-fdelayed-template-parsing` (parsed at end of TU) **[V]** |
| `d2.cpp`: constexpr member under the flag | verified clang | accepted (constexpr is never delayed) **[V]** |

---

## 6. Test plan

**Port from `gcc/testsuite/g++.dg/token-injection/`** (adapt the diagnostics text):
- `template-lazy-bodies.C` (run: call, address, constant evaluation, deduced `auto`, virtual via pointer, ctors/dtor,
  static member with default argument); `template-lazy-bodies-neg.C` (unused bad bodies silent; errors at the use with
  "required from here"; explicit instantiation definition needs every body; virtual body needed through the vtable).
- `template-contexts.C` (dependent base, injected constructor, NSDMI, default argument and noexcept in the late pass;
  nested classes; partial specializations; parameter kinds).
- `template-member-functions.C`, `template-member-templates.C` (eager vs lazy), `template-basic.C`, `template-tuple.C`,
  `template-tuple-late-instantiation.C` (end of TU), `template-neg.C` (context chain),
  `template-explicit-and-partial-spec.C`, `template-access-specifier.C`.

**New Clang-specific cases:**
1. Instantiation inside a parsed class body (probe p4), with an injected overrider whose noexcept is late
   (exercises the `:3775` assert and the `:645`/`:3891` drain).
2. A nested instantiation from an injected member's declaration, where both classes inject.
3. An NSDMI of an injected field used during the open window: diagnostic, no assert.
4. Lazy body first needed during the end-of-TU vtable pass, with `-emit-llvm`: the function is emitted (§3.4 hand-off).
5. Lazy constexpr body needed from a later consteval block of **another** class: re-entry during evaluation.
6. `-fdelayed-template-parsing` with an injected member function template: parsed with the parameter bindings (gate).
7. `-ast-dump` of `W<int>`: unused injected member functions have no body; used ones do.
8. A dllexport class template on a `*-windows-msvc` target with an injected NSDMI and a defaulted constructor: the
   ordering relative to `ActOnFinishCXXNonNestedClass`.
