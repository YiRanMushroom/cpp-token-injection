# Spike: parsing a saved token range during template instantiation

**Verdict: feasible, with restrictions.** A token range saved in a template body can be parsed at instantiation by a fresh `cp_parser`, with parameters, locals, members and (after a small scope set-up) template parameters found by name; 12 of the 14 checklist items work as compiled and run examples.
**Biggest obstacle:** the parser reports errors unconditionally, so a late parse cannot be a SFINAE context, and anything GCC does *not* re-create by name at instantiation is invisible to the tokens: packs, function parameters in a signature, requires-parameters, and enclosing-function locals inside a generic lambda.
The feared problems (no parser at end of TU, main parser in a tentative parse, GC, the declarator obstack) did not materialise.

- Branch `spike-late-parse` in `/opt/p3294/gcc-b`, commits `d6f76492791` and `0102671e60a` (on top of `wt-b` = `11bd34f69fc`). Local only.
- Tests: `gcc/testsuite/g++.dg/spike-late-parse/` (hand-run with `t.sh`, see `README` there; they have no dg directives). Working copies in `/opt/p3294/scratch/spike-late-parse/`.
- Vehicle: `__late_expr( tokens )` as a primary-expression and `__late_stmt( tokens );` as a statement. Outside a template both parse at once; inside a template they become a `LATE_PARSE_EXPR` node that `tsubst_expr` / `tsubst_stmt` parse.
- Two schemes for template parameter names were built. **Bind** (default): bind each parameter name to its argument, parse non-dependently. **Retemplate** (`LATE_RETEMPLATE=1` in the environment, expressions only): re-create the template parameter scope, parse as a template, then `tsubst_expr` the result at once.

## 1. Checklist

"Run" means compiled to assembly with the spike `xg++ -std=c++26`, linked with the system `gcc`, executed, exit status 0.

| # | Item | Result | Essential lines | What it took / why not |
|---|---|---|---|---|
| 1 | Non-template use | **Works** (run, `t01.C`) | `int f(int a){ return __late_expr(a + 1); }`, also in a member function and a `constexpr` variable initialiser | `parser.cc:cp_parser_late_capture` calls the instantiation routine directly when `processing_template_decl == 0` |
| 2 | Function template, parameter + local in nested blocks | **Works** on the first build (run, `t02.C`) | `{ int loc = 10; if (p) { T twice = p + p; r = __late_expr(p + loc * 2 + twice); } }` | Nothing beyond the fresh parser: `tsubst_stmt` has already re-pushed the instantiated decls by name |
| 3 | Members of the enclosing class template | **Works** (run, `t03.C`) | `__late_expr(this->x + 1)`, `__late_expr(x + 2)`, `__late_expr(m() + x + sm())`, member template, and plain `x` from a *dependent base* | Nothing. A dependent-base member is found without `this->`, because lookup is non-dependent by then |
| 4 | Template parameters by name | **Works with binding** for type, non-type (incl. class-type and `auto`), template template parameters, and outer levels (run, `t04.C`). Without binding: `error: 'T' was not declared in this scope`. **Packs fail** in the bind scheme (`t04b.C`): `'Ts' has not been declared`, `no unexpanded parameter packs in binary fold` | `__late_expr(sizeof(T) + N)`, `T{}`, `(T)u + static_cast<T>(1)`, `p.v` for `template<P p>`, `sizeof(TT<char>)` | `parser.cc:late_bind_template_parms`, see §2 step 6. With `LATE_RETEMPLATE=1`, type and non-type **template parameter packs work** (`sizeof...(Ts)`, `(sizeof(Ts) + ... + 0)`, `cnt<Ts...>()`, `(Ns + ...)`; run). A **function parameter pack** fails in both schemes: `'ts' was not declared in this scope; did you mean 'ts#0'?` (`t04b.C -DFNPACK`) |
| 5 | Result type depends on the instantiation | **Works** (run, `t05.C`) | `auto g(T t){ return __late_expr(t.size()); }` gives `int` / `long`; `decltype(__late_expr(t.size())) v` in a body | Node has a null `TREE_TYPE`, so it is type-dependent. `decltype(__late_expr(T().size()))` **in a signature** substitutes correctly (`-fsyntax-only` passes) but code generation stops with `sorry, unimplemented: mangling late_parse_expr` (`t05.C -DSIG`) |
| 6 | End of TU, and mid-TU under the main parser | **Works** (run, `t06.C`; every other test covers end of TU) | `static_assert(cf(21) == 42); int arr[cf(3L)]; int z = X<cf((short)4)>::v; int(cf((unsigned char)7));` | A fresh parser per late parse. `LATE_TRACE=1` shows late parses with the main parser gone (`at_eof 1`), alive, alive inside a committed tentative parse, and alive inside an **uncommitted** tentative parse (3 of the 11 in `t06.C`); also with a pushed lexer on the main parser (`t13.C`) |
| 7 | Names declared after the template | **Found** (run, `t07.C`) | `template<class T> int f(T t){ return __late_expr(later(t) + glob + Late::k); }` then the declarations | Lookup happens where GCC performs the instantiation. That point is not stable: a `constexpr` template used in a `static_assert` *before* the declaration gives `'later2' was not declared in this scope` (`-DEARLY`), while the ordinary function instantiated at end of TU sees everything |
| 8 | Errors in the late tokens | **Sensible, no ICE** (`t08.C`) | `__late_expr(t.nope + )`, `__late_expr(t + 1 2)`, `__late_expr()`, `__late_expr(undeclared_name + t)` | Locations point into the template text, each error is preceded by `In instantiation of 'int g(T) [with T = int]': required from here`, and each instantiation reports separately. Leftover tokens need an explicit `CPP_EOF` check. End-of-tokens errors point at the closing `)` because the synthetic EOF token gets that location |
| 9 | SFINAE | **Hard error** in the bind scheme (`t09.C -DV=1`: `error: request for member 'size' in '0', which is of non-class type 'int'`, printed once per substitution attempt). `-DV=6` likewise in a requires-expression | `template<class T> auto f(T t) -> decltype(__late_expr(T().size()));` plus `long f(...)` | The parser passes `tf_warning_or_error` everywhere. With `LATE_RETEMPLATE=1` the same two tests **pass**: failures that depend on a template parameter surface in the `tsubst_expr` step, which honours `complain`. Failures in non-dependent parts stay hard errors. Two more failures, both schemes: `-DV=3` / `-DV=4`, a function parameter or requires-parameter named in the tokens is `not declared in this scope`; `-DV=2`, in a concept whose only use of `T` is inside the tokens, `T` is `not declared` because the atomic constraint's parameter mapping is computed by walking the tree and comes out empty (diagnostic says `in requirements [with ]`) |
| 10 | Nesting | **Works** (run, `t10.C`): non-generic lambda with `[=]`, `[&]`, `[t]`; generic lambda with an explicit capture; outer template parameter inside a generic lambda (`-DBAD3`, run); a lambda written inside the tokens; a local class; `__late_expr(__late_expr(t) + 1)`; a namespace-scope generic lambda. **Fails**: generic lambda whose implicit capture is named only in the tokens (`-DBAD`, `-DBAD4`): `'t' was not declared in this scope` | `auto l = [t](auto u){ return __late_expr(t + u); };` | A generic lambda's body is instantiated after the enclosing function's scope is gone; captures are reachable only through their proxies, which ordinary lookup skips. `name-lookup.cc:lookup_name` now accepts capture proxies while a late parse is running (without it, `LATE_NO_PROXY=1`, the explicit-capture case fails too). The implicit-capture case cannot work: the closure type is complete before the tokens are parsed |
| 11 | Late statement | **Works** (run, `t11.C`): assignments, `if`, `continue` inside a loop, `return`, declarations. A variable declared by a late statement **is visible to later late tokens** in the same block and **is not visible to ordinary statements**: `error: 'v' was not declared in this scope [-Wtemplate-body]`, at template **definition** (`-DBAD`) | `__late_stmt(int v = t * 3;); return __late_expr(v);` | `tsubst_stmt` case; `cp_parser_statement_seq_opt` adds straight to the current statement list. `continue` needed `parser->in_statement` copied from the capture point (first attempt: `continue statement not within a loop`). `__late_stmt(return t + 1;);` gives a false `-Wreturn-type` warning at definition |
| 12 | Three argument sets in one TU | **Works** (run, `t02.C`: `int`, `long`, `char`) | `f(1) == 23 && f(2L) == 26 && f('\3') == 29` | Tokens are copied into a new buffer for every parse |
| 13 | Other positions | **All work with the same mechanism** (run, `t13.C`): member function body, mem-initializer, default member initializer, default argument (member, static member, free function template), array bound of a member, `noexcept(...)`, variable template initializer, alias template (`decltype(__late_expr(T()))`); and all of them in a non-template class | `int y = __late_expr(x + 1); S(T a) : x(__late_expr(a * 2)) {} int f(int d = __late_expr(sizeof(T)));` | Outside a function body the template parameter names need a scope of their own (`begin_scope (sk_block)` / `poplevel`). Not covered by the mechanism: a function parameter named in a default argument or trailing return type (item 9, `V=3`) |
| 14 | Cost | **About 20–25 µs per late expression** on the `-O0` checking compiler | `gen14.py 10000`: one template with 100 late expressions × 100 instantiations: 2.13–2.36 s user against 1.89–2.10 s plain. 10,000 instantiations with one each: 7.8–8.7 s against 7.4–9.2 s (inside the noise) | Retemplate scheme: 2.46–2.81 s on the first shape, roughly double the overhead. Memory: +7–8 MB per 10,000. Sanity: `check-g++ RUNTESTFLAGS="dg.exp=template/crash1*.C"` gives 284 expected passes, no failures |

## 2. The mechanism that worked

Ordered as the real M6/M7/M8 implementation can follow it. File and function names are in the spike branch.

1. **Tree node** (`cp-tree.def`, `cp-objcp-common.cc:cp_common_init_ts`). `LATE_PARSE_EXPR`, `tcc_expression`, null `TREE_TYPE` (which makes it type-dependent with no further change), `TREE_SIDE_EFFECTS` set. The spike keeps the payload in a GC-rooted side table in `parser.cc` (`late_parse_table`, entry type `late_parse_entry` in `parser.h`) and stores the index as operand 0. The real node should own the payload, as `DEFERRED_PARSE` does, but with a `vec<cp_token, va_gc> *` rather than `cp_token_cache`. Keep `current_template_parms` out of the walkable operands: tree walkers such as the pack finder would descend into it.

2. **Capture** (`parser.cc:cp_parser_late_capture`, called from `cp_parser_primary_expression` at `case CPP_NAME` and from `cp_parser_statement` before the label check). Copy the tokens (skipping `purged_p`) into a GC vec. Record with them:
   - `current_template_parms`;
   - `parser->in_statement` and `parser->in_switch_statement_p` (needed for `break` / `continue` / `case`);
   - the location of the closing delimiter, used for the synthetic EOF.

   The tokens are untouched at this point because nothing has parsed them. `cp_parser_skip_to_closing_parenthesis` is unusable for the scan (it stops at `;`); the spike counts parentheses.

3. **Substitution** (`pt.cc:tsubst_expr`, `pt.cc:tsubst_stmt`). If `processing_template_decl` is still set (partial substitution, e.g. a generic lambda inside a function template being instantiated), return the node unchanged; otherwise parse. The statement form is handled in `tsubst_stmt` and returns nothing, since the parser adds statements itself.

4. **Fresh lexer and parser per parse** (`parser.cc:cp_late_parse_instantiate`).
   - New `cp_lexer`, owning a new buffer: the copied tokens plus one `CPP_EOF` token (`keyword = RID_MAX`). `next_token` = first, `last_token` = the EOF.
   - `cp_parser_new (lexer)`. Never the main parser.
   - Root both for the duration through a GTY chain (`late_frames`); the chain makes nesting safe.
   - Save and restore `input_location`.
   - After the parse, require `CPP_EOF` and diagnose leftovers. Then `pop_unparsed_function_queues`, `cp_lexer_destroy`.

5. **Parser state.** This is the complete list the spike sets after `cp_parser_new`:

   | Field | Value |
   |---|---|
   | `in_function_body` | `at_function_scope_p ()` |
   | `in_statement` | copied from the capture point |
   | `in_switch_statement_p` | copied from the capture point |

   Everything else is the `cp_parser_new` default (`local_variables_forbidden_p = 0`, `in_unbraced_linkage_specification_p = false`, `implicit_template_scope = 0`, `num_template_parameter_lists = 0`, empty context stack, own unparsed queues). `current_class_ptr`, `cp_unevaluated_operand`, the binding levels and `current_function_decl` are globals that the instantiation machinery has already set. The declarator obstack and the other statics initialised by `cp_parser_translation_unit` are still usable after end of TU (declarations in late statements at `at_eof` work, `t11.C`, `t15.C`).

6. **Template parameter names, bind scheme** (`parser.cc:late_bind_template_parms`; needs `name-lookup.cc:push_local_binding` exported). For each level of the recorded parameter list that the substitution arguments cover, and each named parameter:

   | Argument | Bound to |
   |---|---|
   | type | a new artificial `TYPE_DECL` with the parameter's name and the argument as `TREE_TYPE`, built with `build_decl` and not passed to `pushdecl` |
   | template | the argument `TEMPLATE_DECL` itself |
   | value | a new `CONST_DECL` with `DECL_INITIAL` = the argument and `DECL_TEMPLATE_PARM_P` set, so `finish_id_expression` returns the value directly |
   | pack | nothing (the name stays undeclared) |

   Bind with `push_local_binding (name, decl, /*is_using=*/true)`: the `TREE_LIST` wrapping keeps the decl's own chain untouched, which matters when the decl is a real template. Scope:
   - inside a function body, bind into the current block, once (skip when the name already resolves to the same binding), so declarations made by a late statement stay in the enclosing block;
   - elsewhere (signature, default argument, NSDMI, class scope), `begin_scope (sk_block, NULL_TREE)` before and `poplevel (0, 0, 0)` after.

7. **Template parameter names, retemplate scheme** (`pt.cc:late_retemplate_begin`, `late_retemplate_end`). `push_inline_template_parms_recursive` on the recorded parameter list (the routine late member-function parsing uses), parse, pop the levels, enter every function-local `PARM_DECL` / `VAR_DECL` found in the result into `local_specializations` as its own specialization, then `tsubst_expr (result, args, complain, NULL_TREE)`. The identity entries are required: without them `tsubst_expr` asserts on an already-instantiated parameter. `register_local_specialization` refuses identity entries, so the spike writes to the map directly.

8. **Capture proxies** (`name-lookup.cc:lookup_name`). While a late parse runs, do not skip capture proxies. Needed for any lambda whose body is instantiated outside its enclosing function.

9. **Places that must know the new code.** Found by running the tests, not by audit:
   - `constexpr.cc:potential_constant_expression_1` (ICE otherwise; return true);
   - `error.cc:dump_expr`;
   - `mangle.cc` (not done; `sorry`).

   Not exercised and likely to need a case: `cp_tree_equal` and template-argument hashing (two declarations of a template whose signature contains the node), constraint normalisation (item 9, `V=2`), modules streaming, the `-Wreturn-type` logic.

### Bind or retemplate

| | Bind | Retemplate |
|---|---|---|
| `typename` / `template` disambiguators in the tokens | not needed (`t15.C` run: `sizeof(T::type)`, `t.get<int>()`) | needed again (`t15.C`: `dependent-name 'T::type' is parsed as a non-type`) |
| Template parameter packs | undeclared | work |
| Failure that depends on a template parameter | hard error | substitution failure |
| Failure in a non-dependent part (a local's member) | hard error | hard error |
| Statements | work | not built |
| Cost per expression | ~20–25 µs | ~2× |

All of `t02`, `t03`, `t04`, `t05`, `t10`, `t13` also run under `LATE_RETEMPLATE=1`.

## 3. What remains unsafe

- **Pragmas in the tokens: ICE.** `tpragma.C` (`#pragma GCC unroll 2` inside `__late_stmt`) segfaults in `cp_parser_pragma` (`parser.cc:58349`), which reads `the_parser->lexer` after the main parser is gone. Mid-TU it would read the wrong parser instead. The real implementation must reject `CPP_PRAGMA` in a deferred sequence or make the pragma code take the parser as an argument.
- **GC: nothing broke, and nothing was exercised.** Every run test, plus `tgc.C` (late parses at `function_depth == 0` in a variable template, NSDMI, static member and default argument whose tokens force function instantiations) passes with `--param ggc-min-expand=0 --param ggc-min-heapsize=0`. A conditional breakpoint on `ggc_collect` during a late parse never fired in `t03`, `t06`, `t10`, `t11`, `t13`, `tgc`: every path from the parser into function finalisation raises `function_depth` first (`decl2.cc:maybe_instantiate_decl`, `constexpr.cc`, the lambda body code), and `cgraph_node::finalize_function` was reached with `function_depth == 3`. The rooting chain is therefore correct by construction but untested by a real collection. Trees held only on the late parser's C stack are protected by the same convention that protects the main parser, no more.
- **Tentative parsing: safe for the template path, repeated for the non-template path.** A late parse inside an uncommitted tentative parse of the main parser works because nothing is shared (item 6), and the instantiation it belongs to is memoised by GCC. Outside a template, `__late_expr` inside a tentative parse is parsed again on every re-scan (`t15.C`, `int(__late_expr([]{ return 1; }()));` compiles); it is not collapsed to a `CPP_PREPARSED_EXPR`, so side effects of the tokens would repeat. The firewall recipe of `m2-m3-injection-points.md` §4 is still needed there.
- **Capture proxies visible to nested lambdas.** With step 8, a lambda written *inside* late tokens that sit in another lambda's body can find the outer lambda's proxy instead of the original variable. Not tested.
- **Lookup point.** Late tokens see whatever is declared when GCC happens to instantiate (item 7). The same template gives different results for a `constexpr` use mid-TU and an ordinary use at end of TU.
- **Not tested at all:** modules, PCH, coroutines, OpenMP, labels / `goto` / `case` in late statements, a late statement that leaves a block unbalanced (the capture scan only counts parentheses), `extern template` / explicit instantiation ordering.

## 4. Restrictions the language design should adopt

1. **Deferred calls are not SFINAE contexts** (item 9). An ill-formed expansion is a hard error with the instantiation context printed. If substitution-failure behaviour is wanted for parameter-dependent failures, the retemplate scheme gives it, at the price of `typename` / `template` in the expansion and double work; it does not cover failures in non-dependent parts, so the rule "hard error" is the only one that is uniform.
2. **A deferred call may not be the only use of a template parameter in a constraint or signature** (item 9 `V=2`, item 5 mangling). Simplest rule: no deferred macro calls in a function template signature, a requires-clause or a concept definition. Bodies, mem-initializers, NSDMIs, default arguments, variable and alias templates all work (item 13).
3. **Expansions name template parameters only if they are not packs** (item 4), or the implementation takes the retemplate scheme. Function parameter packs cannot be named in either scheme; they have to reach the macro as arguments, not as names in the output.
4. **Expansions cannot name function parameters of a declaration that is not being defined** (item 9 `V=3`, `V=4`): trailing return types, default arguments, requires-parameters.
5. **Inside a generic lambda, an expansion can use an enclosing local only if the lambda captures it explicitly** (item 10). An implicit capture cannot be added at instantiation.
6. **Statement position is workable, with the visibility rule spelled out** (item 11): declarations introduced by a deferred expansion are visible to later deferred expansions in the same block and never to ordinary template code after them, which is rejected at definition. If that asymmetry is unwanted, restrict deferred calls to expression position, where none of it arises.
7. **Lookup in an expansion is at the point of instantiation, which GCC does not fix** (item 7). The design should say that names in a deferred expansion are looked up in the instantiation context and that a program whose meaning depends on which point of instantiation is chosen is ill-formed, no diagnostic required, as for ordinary templates.
8. **No pragmas in a deferred expansion** (§3).
