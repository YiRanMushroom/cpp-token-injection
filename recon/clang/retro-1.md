# Clang port: team retro 1 (2026-12-02, about 4 hours into the ticket team)

Asked by the user: what takes the workers' time, what would make it faster, how hard the work is, what will bite.
Answers condensed from w1–w4 (three of them fresh runs answering from their own work plus their predecessor's notes)
and one reply round. Honest version.

## 1. Answers per worker

| | Time split | Ideas | Hard / hardest ahead | Will bite |
|---|---|---|---|---|
| **w1** (native) | ~75% waiting on builds, 15% reading, 10% writing. Predecessor lost a whole test cycle to a rebuild without cache hits (1 of 554 steps in 10 min) | unit-test pure code against the prebuilt upstream tree (INF-SEQ went from hours to 3 min) — make it a script; syntax-check new files with the tree's flags before switching branches; machine-wide job cap; land all new builtins/diagnostics of a wave in one early merge; keep the integration tree prebuilt | routine: loader, options, diagnostics, test plumbing. Hardest: the native session's handle/lifetime rules once reflections and value tokens cross, and running the bytecode evaluator re-entrantly from inside a native call (`invoke`) | callbacks need a thread-local current session for nested evaluations; no `RTLD_DEEPBIND` (a library with its own C++ runtime may bind to the compiler's libstdc++); a module import cannot turn `NativeCall` on (LangOptions are const) — gate on "NativeCall or a library is loaded" |
| **w2** (T0 parser/effects) | predecessor: ~1.5 h writing INF-PARSER, >3 h waiting on one full rebuild, run ended before the build finished; now: code written 4 h ago still untested; reading ~20%, merge friction ~0 | one shared prebuilt tree per integration head; machine-wide job cap; coordinator lands all central-header edits (Sema.h, Preprocessor.h, SemaProxy.h, .td) as one early merge per wave; unit-test pure pieces against an upstream build | parser save/restore and preprocessor caching: fiddly but tractable. Hardest: the journal's undo of real AST mutations (open-class side lists, lookup tables, IdResolver) and injection at instantiation (T3) | undone parses cannot withdraw diagnostics; per-declaration consumer hand-off needs a reliable "namespace already emitted" test or double emission; journal vs SFINAE traps and the interpreter's speculation depth |
| **w3** (R1) | ~60% builds (each mid-run reconfigure = ~1 h rebuild; a `PropertiesBase.td` edit rebuilds every includer), 25% reading, 15% writing; no merge friction | what helped: the GCC fork as an oracle, compiling one `.cpp` from `compile_commands.json` (1–3 min), shared libs. Ideas: freeze the build configuration before a run; fewer jobs per worker or one build queue; let a worker stack its own review-pending tickets; an "oracle" script per group (same source through the GCC fork and our clang, diff symbols/diagnostics) | routine: mangling, serialization, importer once GCC's output is known. Hard: anything without an oracle — value/object/base/data-member-spec/annotation kinds cannot be created until G3/G6/R5/R7, so their mangling and serialization are written but untested; linkage rules; dependent forms through TreeTransform. Hardest: R11, R2B type/NNS splices, G6 class values in the bytecode adapter | trunk's `ta` alias mangling differs from GCC's (GCC adds `_ <type>`): alias reflections won't link between our clang and the GCC fork; `ReflectionValue::Profile` hashes pointers (fine in a TU, wrong across modules: R13); annotation mangling numbers are per TU (made internal linkage) |
| **w4** (R0/R6) | ~70% builds, 20% reading (fork, Revzin, trunk drift), 10% writing; predecessor's rebuild ran at ~2 steps/min and never reached lit. Merges cheap: PR #188665 had 21 conflicts, all trunk drift, resolved in ~30 min in an edit-only worktree | job cap; build each `r/integration` head once in a shared tree and compile changed files against it (35 s per file); batch every clang-wide-rebuild change (node `.td`, `Sema.h`, `Builtins.inc`, `SemaProxy.h`) into one merge per wave; reserve generic test builtins up front (a new builtin regenerates `Builtins.inc` and rebuilds clang; verifying with a scratch plugin instead); port from Revzin's tree first wherever the fork touches the type AST (he already rewrote for trunk, no `ElaboratedType`) | routine: helper ports, PR rebases. Hard: where the fork and the standard disagree (`template_arguments_of`: declarations in the fork, values/objects per the standard); `members_of` needs a DeclContext chain for out-of-line members that trunk lacks. Hardest: nested evaluation inside a running bytecode evaluation (G6) — blocks expression template arguments, `reflect_invoke`-like features and w1's `invoke` | `SemaProxy.h` is becoming the shared extension point (getMetaSema, getConstevalBlock, getTokenInjectionSema) and every addition rebuilds its includers; the upstream consteval-block PR evaluated without a `SemaProxy` (fixed in R6; audit other mandated-evaluation sites); `MetaContext` has no `evaluate(Expr)` yet |

Reply round: w3 confirmed to w1 that reflection equality/Profile is already value-based within one TU, so NAT-REFL
need not wait for R13; all agreed the cheapest fix is a machine-wide job cap plus one early merge per wave for
central-header and `.td` edits.

## 2. What is going on, in one paragraph

**The work itself is not where the time goes: building is.** All four report 60–75% of their time waiting on
builds. Most of that was self-inflicted in the last four hours: three configuration changes (cache launcher, no PCH,
and the bytecode default pending) each forced a near-full rebuild in every tree at once, and four workers at `-j16` on
30 CPUs keep the load at 110–150, so every build runs about 4x slower and ccache cannot help until the first tree has
compiled a file. On top of that, every ticket that touches a clang-wide header (`Sema.h`, `Preprocessor.h`,
`SemaProxy.h`, node `.td`, `Builtins.inc` via a new builtin) costs each tree that merges it a full rebuild. Result so
far: 13 tickets merged (most small), and two finished series (INF-PARSER, R1-SER) still waiting on builds.

## 3. Adopted now (done with this retro)

1. **Machine-wide load cap**: every ninja runs with `-j16 -l 28` (ninja's load limit: no new job starts while the
   load average is above 28). Four builds share the machine instead of oversubscribing it 4x. In the brief; workers
   told.
2. **Build configuration frozen**: no more reconfigures in worker trees. The pending bytecode-default flip happens
   only at a tree's next unavoidable full rebuild; any future configuration change is made in one tree first (to warm
   ccache), then the others.
3. **Integration tree built right after every merge** (coordinator), so ccache is warm before workers merge it; and
   workers compile single changed files against a prebuilt tree (`compile_commands.json`) before full builds.
4. **One "header batch" per wave**: clang-wide edits (new builtins, `SemaProxy` virtuals, node kinds, `Sema.h`) go
   into a dedicated early series that the coordinator merges first; feature series add no new clang-wide edits. A
   ticket INF-HDRBATCH-1 reserves generic test builtins and the `SemaProxy` hooks the next wave needs
   (`getTokenInjectionSema`, `getConstevalBlock`) in one commit.
5. **Workers may stack their own review-pending tickets** on one branch (as w3 did), to avoid branch switches with
   rebuilds; the coordinator merges in order.
6. New tickets: **INF-UTEST** (script: build and run a unit test of new pure code against the prebuilt upstream tree,
   w1's method); **TST-ORACLE** (per-group script: same source through the GCC fork and our clang, diff
   symbols/diagnostics, w3's method); **R-PROXY-AUDIT** (every mandated-evaluation site passes a `SemaProxy`, w4's
   finding); **G6-NESTED** (design: evaluating an expression from inside a running bytecode evaluation, the blocker
   w1, w3 and w4 all name).
7. Ticket notes: NAT-CALL gates on "NativeCall or a library loaded"; NAT-LOAD records the DEEPBIND trade-off;
   G3/R8: follow the standard where the fork disagrees (`template_arguments_of` values/objects); "port from Revzin
   first where the fork touches the type AST" added to the brief.

## 4. Needs the user's decision

1. **Alias reflection mangling** (w3): trunk/the ABI proposal mangle a reflection of an alias as `ta <type>`; GCC
   (and so our GCC fork) emit `ta _ <type>`. Follow GCC (objects of the two compilers link), or the proposal (what
   upstream Clang will do)? Recommendation: follow GCC for now behind one switch, raise it with the ABI issue later.
2. **A shared prebuilt LLVM** (w2, w4: build Clang standalone against one prebuilt LLVM): it would save the LLVM half
   of every rebuild but changes the configuration of every tree once more. Recommendation: not now (ccache already
   shares the LLVM objects; the cost is in Clang), revisit if builds still dominate after the load cap.

## 5. Coordinator's own view

**How hard is it?** Not intellectually overwhelming so far. The parts done — options, diagnostics, the native
headers, the token buffer, the reflection representation, `^^` on all operands, template-argument mangling, the
builtin infrastructure — were routine porting or careful plumbing, and the spikes removed the big unknowns of the
plan (the parser callback works re-entrantly, effects fit Clang through `SemaProxy` and a journal, the bytecode
interpreter runs our code). The difficulty is concentrated and still ahead:
- **nested evaluation inside a running bytecode evaluation** (G6, `invoke`, expression template arguments): no
  design yet, and all three reflection/native workers name it;
- **injection at instantiation** (T3) and the **journal's undo of real AST mutations** (INF-EFFECTS, T4): correct in
  the spikes, but the real versions meet every corner of Sema;
- **splices through `TreeTransform`** (R2B) and **P4101's value walk** (R11);
- **kinds that cannot yet be created** (values, objects, bases, data member specs, annotations): their mangling and
  serialization are written blind until G3/G6/R5/R7; expect a burst of bugs when they become reachable.

**What will bite** (beyond the workers' list):
- Throughput, not difficulty, decides the calendar. With 60–75% waiting, the plan's agent-day estimates are not the
  constraint; wall-clock per build cycle is. If the load cap and the header batching do not bring builds back to the
  measured incremental numbers (Sema `.cpp` ≈ 40 s), the next lever is fewer concurrent full rebuilds (3 workers
  instead of 4 during header-batch waves).
- `token-injection` and `r/integration` have not met yet; both widened builtin language bits and both extend
  `SemaProxy`. The first merge of the two will be a full rebuild with conflicts to reconcile; doing it early (next
  milestone) is cheaper than late.
- Context limits: three of four workers hit them after 3–4 tickets; each restart costs ~20 minutes of re-reading.
  Smaller tickets and good ticket notes keep this cheap; it is acceptable.

## 6. Workflow change of the same evening (user's direction), as applied

| User's point | Applied | How / deviation |
|---|---|---|
| 1. Write ahead, cheap check | as stated | `/opt/clang-ti/tools/ti-check <files>`: each file's exact compile command from the verifier build's `compile_commands.json`, pointed at the worker's source tree, `-fsyntax-only`, run directly and in parallel. Limit: generated headers come from the verifier build, so `.td` changes are invisible to it — they go into a header batch landed first (INF-HDRBATCH-n) |
| 2. One shared tree | **changed to the fallback the user allowed** | one shared branch `ti/main` (token injection and reflection merged: `token-injection` + `r/integration`, conflicts resolved), but each worker keeps a *source-only* worktree and its own local branch, because four agents in one working directory would race on git's index. Landing is `/opt/clang-ti/tools/ti-land`: rebase onto `ti/main`, then a compare-and-swap of the branch ref (`git update-ref` with the old value), retried if someone landed in between. Per-worker build directories are retired. File ownership stays with `tk`. Layers stay separable by commit prefix and file, no longer by branch |
| 3. Periodic wrap-up and tag | as stated | coordinator calls "wrap up", workers land, tag `ti-tNNN`; rhythm: whenever the verifier is free and something landed since the last tag |
| 4. Background verification | as stated | one verifier tree (`/opt/clang-ti/wt-infra`, detached at the tag; bytecode interpreter default on, no PCH): `/opt/clang-ti/tools/ti-verify <tag>` builds with `-j30 -l 40` (workers no longer build, so the verifier has the machine) and runs the TokenInjection, Reflection and related lit tests. Unit tests (`AllClangUnitTests`, one big binary upstream) only at milestones |
| 5. Going back | as stated | a failing tag becomes a ticket for the author; the fix lands on the tip |
| 6. Broad suites at milestones | as stated | unchanged |

First tag: **`ti-t001` = `b4738a367814`** (merge of `r/integration` into the shared branch: options, diagnostics, converted
tests, native headers, dependency hook, DynamicLibrary flags, T0 skeleton, TokenSequence; R1 contract, `^^` on all
operands, template-argument mangling, R0 builtin infrastructure). Its verification build is running.
