# One general mechanism for parsing injected tokens (Clang port)

Status: design note for a stop-and-discuss point. No code was changed. Sources: GCC fork
`/opt/p3294/gcc` (`IMPLEMENTATION_NOTES.md` sections M3, M4, M6, M7, M8, "Round 2026-12-02 b/c",
X2, "Decorators on the open entity"; `KNOWN_ISSUES.md` 62–65, 178–180, 506–507; `gcc/cp/parser.cc`,
`pt.cc`, `call.cc`, `class.cc`, `semantics.cc`, `constexpr.cc`), `recon/gcc-notes/macros-in-templates-round3.md`
(R1–R6), `recon/clang/architecture.md` §5 and §8, and Clang `ti/main` = `33e4f2c055c9`
(`TokenInjectionHandler.h`, `TokenInjectionParser.h`, `ParseTokenInjection.cpp`).

## 1. Short answer

- GCC has **two different mechanisms** mixed together, and that is the main reason it has so many cases:
  (i) **nested parse of a complete unit** ("parse these tokens as member-declarations of C"), and
  (ii) **splicing into the token stream** (macro calls since round 2026-12-02 b: the expansion replaces
  the call and the parse goes on, like a C macro). Mechanism (i) can be made fully general. Mechanism (ii)
  needs no saved context, but it has to be recognized at grammar positions, and that part cannot be removed.
- Counts in the GCC fork (grep of the current tree, grouped as in §2; ±2 depending on grouping):
  **16 nested-parse runners**, **9 splice-recognition positions plus 2 tentative-parse workarounds**,
  **operator macros in 5 grammar functions (+8 `tsubst_expr` sites)**, **1 rest-of-block deferral site with
  4 auxiliary hooks**, and **about 10 decorator lifecycle hooks in the parser (+7 in Sema/pt)**. In total,
  24 core grammar functions of `parser.cc` have injection/macro code, plus about 12 functions in 6 other files.
- Clang is already partly general: one RAII (`InjectedParseScope`) serves 4 grammar positions
  (statements, member-declarations, namespace declarations, expression) plus `ParseAsExpression`
  (#208877). The 11 parser hooks (`onStatementStart` … `onDeferrableClassEnd`) exist but are still empty stubs.
- Proposal: **one entry point `ParseInjected(Position, Tokens, InjectionContext)`** for mechanism (i), replacing all 16
  GCC runners. For mechanism (ii), **one splice helper** called from about 7 Clang positions, and **no
  splice-jump machinery**, because Clang's preprocessor lexer stack already does what GCC's `CPP_SPLICE_JUMP`
  tables emulate. Expected outcome: about 17 hook points in Clang, compared with GCC's 24 grammar functions,
  16 runners and about 10 patched lexer primitives. The big saving is in the runners and the lexer. The grammar hooks
  shrink only a little, because they encode *when* (an event) and *where scopes are right*, and that is the context
  dependence.

## 2. GCC: the distinct sites

**(i) Nested-parse runners.** All of them share `cp_materialize_injection` → `cp_parser_push_lexer_for_tokens` →
grammar loop → `cp_parser_require_end_of_injection` → `cp_parser_pop_lexer`. They differ only in how the context is set up,
and that is exactly what a context object would describe.

| # | Where (function) | Context it sets up / needs | Why a separate case in GCC | Clang position + context |
|---|---|---|---|---|
| N1 | `cp_parser_consteval_block` → `cp_parser_drain_injections` | current parser; commits a pending tentative parse; picks member-spec / statement-seq / declaration-seq from scope | 3 loops chosen inline | position from the current scope; context = now |
| N2 | `cp_inject_into_namespace` (also from N1, instantiation, at_runtime) | new `cp_parser`, `push_nested_namespace`, GC guard (`function_depth`) | fresh parser so that no class/function is open | DeclarationSeq; namespace chain |
| N3 | `cp_begin/_inject_into/_end_class_instantiation_injection` (`instantiate_class_template`) | one parser per instantiation, block with bound template parameters, `num_classes_being_defined = 1`, late passes after `finish_struct_1` | the main parser is elsewhere | MemberSpecification; frames = bound params; late parts at the owner's completion |
| N4 | `cp_inject_into_function_instantiation` | parameters bound in the instantiated block, `in_function_body` | statements go into the list that `tsubst_stmt` is building | StatementSeq; frames |
| N5 | `cp_late_parse_expression` / `cp_late_parse_cache`, modes 0/1/2 (from `cp_macro_expr_instantiate`, `cp_operator_macro_instantiate`, `cp_operator_mark_end`, `cp_fold_operator_macro`) | bound params, loop/switch flags restored, locals of the instantiation | waiting macros at instantiation | Expression / StatementSeq / ExpressionList; frames + flags |
| N6 | `cp_immediate_injection` | consteval block's parser, or the instantiation frame | builtin called from the evaluator | as N1/N3/N4 |
| N7 | `cp_parser_metaclass_final` via `cp_open_class_add_members` (where 0/1/2) | parser at the class's `}` | decorator result / add_members on an open class | position by scope; class being defined |
| N8 | `cp_inject_into_named_class` | new parser; bodies parsed at once; `TYPE_FIELDS` chained | add to a *complete* class (on_finalize) | MemberSpecification; class complete, late parts now |
| N9 | `cp_decorator_define_outside` | new parser in the target namespace | define_outside | DeclarationSeq |
| N10 | `cp_parse_replacement` (from `cp_parser_decorated_declaration_1`) | the declaration's own scope; first declaration takes the remaining decorators | replace | position of the replaced declaration + `Replaces` |
| N11 | set_body / set_initializer: token swap in `cp_parser_function_definition_from_specifiers_and_declarator`, `cp_parser_init_declarator`, `cp_parser_static_member_initializer`; at instantiation `cp_set_body_instantiate`, `cp_set_init_instantiate`, `cp_set_nsdmi_instantiate` | current parser or a new one with bound params | 3 parse sites + 3 instantiation variants | FunctionBody / Initializer; owner decl |
| N12 | `cp_maybe_parse_injected_body` (from `do_type_instantiation`, odr-use) | context saved by N3 | lazy bodies | FunctionBody; saved frames |
| N13 | `cp_parse_base_initializer` | constructor's mem-initializer context | add_base initializer | MemInitializer |
| N14 | `cp_emit_at_runtime` | end of TU, wrapped as a variable initializer | at_runtime | DeclarationSeq |
| N15 | parse-cache reparse in `cp_parser_primary_expression` | context key differs (`cp_parse_context_key`) | a cached operand is reused elsewhere | Expression; context = now |
| N16 | `cp_decorators_expand_macros` / `cp_decorator_expand` | the open entity | decorator macros | as N7 |

**(ii) Splice-recognition positions** (`cp_parser_splice_macro`, kinds 0/1/2/−1/−3):
S1 `cp_parser_statement`, S2 `cp_parser_declaration`, S3 `cp_parser_member_declaration_1`,
S4 `cp_parser_decl_specifier_seq` (also the R6 rewrite `cp_parser_macro_declaration_rewrite`),
S5 `cp_parser_type_specifier_seq`, S6 `cp_parser_cast_expression`, S7 `cp_parser_unary_expression`,
S8 `cp_parser_postfix_expression` (plain call, token sequence variable, receiver `.name!`, `[:M:]!`),
S9 `cp_parser_binary_expression` after an operand. Workarounds for tentative parsing:
W1 `cp_parser_receiver_macro_in_place` (statement / declaration / type-specifier pre-scan, KNOWN_ISSUES 62–64),
W2 a pre-pass in `cp_parser_decltype_expr`. Infrastructure: the jump-token tables, which every lexer walker follows
(consume, peek_nth, purge, rollback, set position, bracket scans).

**(iii) Operator macros** (`cp_parser_operator_macro`, which Sema's selection arms through `macro_expr_op_slot`):
`cp_parser_assignment_expression`, `cp_parser_binary_expression`, `cp_parser_expression` (comma),
`cp_parser_unary_expression`, `cp_parser_postfix_expression` (+ `cp_parser_postfix_open_square_expression`);
at instantiation, 8 sites in `tsubst_expr` and the operator marks in `tsubst_stmt`.

**(iv) Deferred regions:** `cp_parser_statement_seq_opt` → `cp_parser_statement_or_defer` (probe, buffer diagnostics,
undo the statement, save the rest of the block); `cp_splice_defer_hit` from 4 callers; auxiliary hooks
`cp_parser_lookup_name` (`cp_region_known_type`), `outer_var_p` (semantics.cc), `cp_region_note_captures`, and the R2
lookup mark in name-lookup.cc.

**(v) Decorator lifecycle hooks:** start of `cp_parser_declaration` / `_member_declaration_1` / `_statement`,
`cp_parser_single_declaration` (template-head), `cp_parser_class_specifier` (take; `cp_decorated_class_closing`),
function definition (`cp_decorated_function_open`), `cp_parser_init_declarator` (before the initializer; after the declarator),
`cp_parser_static_member_initializer`, the fallback in `cp_parser_decorated_declaration_1`, and `cp_parser_lambda_expression`
(clears pending). Outside the parser: `instantiate_class_template` (`cp_decorated_class_open`) and `cp_decorated_spec_used`
×6 (call.cc ×3, class.cc, pt.cc ×2).

## 3. Proposal for Clang

**3.1 Nested parse: one entry point.**

```
enum class InjectedPosition { StatementSeq, MemberSpecification, DeclarationSeq, Expression,
                              ExpressionList, FunctionBody, Initializer, MemInitializer,
                              /* only on demand: */ TypeId, TemplateArgumentList };
struct InjectionContext : InjectionSite {      // Context, Frames, TemplateDepth, Loc: as today
  AccessSpecifier Access;                       // MemberSpecification
  Decl *Owner;                                  // class / function / variable / constructor the tokens belong to
  enum { JoinOwner, AtEnd, Lazy } LateParts;    // member bodies, NSDMIs, default args
  enum { CallersSema, EnterContext } SemaState; // ContextRAII or not (today: implicit per method)
  Decl *Replaces;                               // replace(): first declaration takes the remaining decorators
  LookupMark Point;                             // R2: definition point of a deferred region; empty = now
  NoteKind Notes;                               // injection / macro / decorator / replace wording
};
bool ParseInjected(InjectedPosition, ArrayRef<Token>, const InjectionContext &, InjectedResult &);
```

It is implemented once on top of `InjectedParseScope`: the constructor (saving parser state, preprocessor isolation, SFINAE trap)
and `enterSite` stay as they are. One switch selects the per-position prologue (evaluation context, `ContextRAII`,
`PushParsingClass` / `FieldCollector`, joining the owner's `ParsingClass`), the item loop (shared `finishItem` /
`skipStrayCloseBrace`) and the epilogue (late passes according to `LateParts`, `HandleTopLevelDecl` according to `isBeingParsed`).
The four current methods become one-line wrappers. `ParseAsExpression` keeps its #208877 signature. All 16 GCC runners
map onto this as listed in the table (right-hand column). Each GCC "new parser + bind parameters + push namespace + class
counter + GC guard" becomes a value of `Frames`/`Context`/`LateParts`. Clang needs no GC guard. Risk: low, because spike S2
already parsed injected tokens at every point tried (end of TU, function and class bodies, template argument lists,
tentative parses, from the evaluator).

**3.2 Splice: one helper, few call sites.** A macro call is not a nested parse: the context is the current parse.
`trySpliceMacroCall()` recognizes the lexical shape (`id ! (`, `[` or `{`; this shape never occurs in standard C++, because `!`
is only a prefix operator), looks the name up in the current scope, evaluates it, consumes the call and pushes the expansion
with `EnterTokenStream`. Under backtracking, the call's cached range is replaced by an annotation token that carries the
expansion (`AnnotateCachedTokens`, as template-ids do), so a replay reads the expansion and does not evaluate again.
That is GCC's "a splice is permanent", without the jump tables. Clang call sites:
`ParseStatementOrDeclaration`, `ParseExternalDeclaration`, `ParseCXXClassMemberDeclaration` (hooks already declared),
`ParseDeclarationSpecifiers` (which also covers GCC S5 through `ParseSpecifierQualifierList`), `ParseCastExpression`
(covers GCC S6+S7 and primary), `ParsePostfixExpressionSuffix` (receiver), `ParseRHSOfBinaryExpression` (after an
operand). That makes **7 call sites for GCC's 9 + W1/W2**. Each call site is one line: "splice, then restart the current production".

## 4. What stays irreducible, and why

1. **Receiver form.** The receiver is the token range of the postfix-expression parsed so far. Member-first lookup needs the
   receiver's *type*, so the hook must sit in `ParsePostfixExpressionSuffix` with the LHS. In statement position, Clang decides
   declaration vs expression (`isCXXDeclarationStatement`, a token scan) *before* the receiver is parsed. So `s.ty!() x = 3;`
   needs either GCC's pre-scan (W1) or a restart of the statement from the postfix hook. Uncertain which one is cheaper in Clang.
2. **Operator macros.** Sema's overload resolution selects them after both operands are parsed. The splice must then re-enter
   the precedence loop with the operator stack as it is. That needs a Sema→Parser signal (GCC's `macro_expr_op_slot`) and hooks
   in `ParseRHSOfBinaryExpression` (Clang also handles assignment, conditional and comma there, so GCC's 3 functions become 1),
   `ParseCastExpression` (unary) and `ParsePostfixExpressionSuffix` (subscript, `++`/`--`, call): **3 sites instead of 5**.
   At instantiation the tree already exists, so GCC abandons the substitution and reparses the rest of the block (the operator
   marks). Clang needs the same in `TreeTransform`, and that cannot be expressed as a grammar position.
3. **Deferred regions (R1/R2/R5).** The *instantiation* side folds into `ParseInjected(StatementSeq, …)` with frames and the
   lookup mark (architecture §5.2–5.3, `InjectedTokensStmt`). The *capture* side cannot fold, because its extent depends on block structure:
   it needs a hook in the compound-statement loop. It must undo a half-parsed statement (Sema has already acted: Scope, IdResolver,
   DeclContext), buffer and drop the parser's diagnostics (Clang has no ready-made mechanism for parser diagnostics),
   find the `}` without expanding anything (R5: `ConsumeAndStoreUntil`, as for late-parsed bodies), and derive lambda implicit
   captures from the tokens. **R2 (lookup as of the region's start) has no Clang equivalent**: DeclContext lookup tables are not
   versioned. That is the largest open cost.
4. **Tentative parsing / ambiguity.** Plain calls met during a disambiguation scan (statement vs declaration, `isCXXTypeId` in
   template arguments) can be spliced on first sight, because the scope is right at those starts. Receiver and operator forms cannot,
   because they need types. A call inside a template argument that is tried as a type-id is not expanded in GCC (KNOWN_ISSUES 178).
   Clang would have the same limit unless the type-id path splices. Probably Clang needs nothing like GCC's decltype pre-pass (W2),
   because `ParseDecltypeSpecifier` parses its operand once. Not verified.
5. **Decorators run during a declaration.** Their hooks are *events* in the declaration's life (start, class `}`, before the body,
   before the initializer, after the declaration, specialization first used) and not grammar positions. Each stays a hook (Clang
   has already declared 4 of them, and about 6 Sema sites remain for specializations). What they *parse* (add_members, define_outside,
   replace, set_body/set_initializer) folds into `ParseInjected`.
6. **replace and redeclaration chains.** Parsing goes through `ParseInjected` with `Replaces`. Removing the old declaration
   (DeclContext, Scope, IdResolver, late-parse lists), re-linking the redeclaration chain to the old declaration's previous
   declaration, checking "same name and kind" and moving the remaining decorators and queued hooks are semantic work in
   `SemaOpenEntity::replaceSelf` (§8.2), and `ParseInjected` only needs an "after the first declaration" callback.
7. **Class completion order.** When the late parts run depends on the caller. Today `ParseInjectedMemberDeclarations` runs
   them before returning whenever the class is not being parsed. For a class template instantiation, GCC runs them after
   `finish_struct_1` (the class is complete) or lazily at odr-use (N3, N12). Clang's current behaviour may see an incomplete
   class there. That is why `LateParts` is a field of the context and not a fixed choice. Not tested yet.

## 5. Recommended next steps (for discussion, no rewrite now)

1. Decide on the **two-mechanism split** (nested parse = `ParseInjected`; macro call = splice) as the architecture, and record it in architecture.md §5.
2. Agree on the **position set**: the 4 existing positions plus FunctionBody, Initializer, MemInitializer and ExpressionList (all needed by GCC runners).
   Add TypeId and TemplateArgumentList only when a feature asks for them (no GCC runner does).
3. Agree on the **InjectionContext fields**. Leave `Point` (R2) out until the owner decides whether Clang must reproduce R2
   exactly. It is the only field that needs new Sema infrastructure.
4. **Spikes before any refactor**, each about a day: (a) annotation-token splice under backtracking and template-id annotation;
   (b) a statement-position receiver whose expansion is a declaration; (c) late parts of members injected into a class template
   instantiation (`LateParts`); (d) undoing a half-parsed statement and dropping its diagnostics (deferral capture).
5. Then turn the 4 methods into wrappers over `ParseInjected` (behaviour unchanged, existing tests as the check), and only after
   that fill the hook stubs feature by feature.
