# GCC patches

Snapshot of the committed work in the local GCC tree (WSL, `/opt/p3294/gcc`), exported with `git format-patch` on 2026-11-30. The GCC history itself is not in this repository.

Base: `gcc-mirror/gcc` commit `871ec62eab32d9d079279b95aa308c837b3a3c95` (snapshot gcc-17-20261122).

| Directory | Applies on | Content |
|---|---|---|
| `token-injection/` | the base commit | 2 metalib reflection patches, M1 (5), M2 (5). Tip `f58c3b165be` |
| `m3-queue-injection/` | patch 7 of `token-injection/` (M1 tip `b468bddbc67`) | M3 queued injection, written against the M1 representation; not yet merged with M2 |
| `spike-late-parse/` | patch 2 of `token-injection/` (`11bd34f69fc`) | Experiment: parse saved tokens during template instantiation |
| `spike-template-reflect/` | patch 7 of `token-injection/` (`b468bddbc67`) | Experiment: reflect template parameters and template patterns |
| `merged-m1-m2-m3.diff` | the base commit | One combined diff of the merged tree at `d4c4835dc4a` (metalib patches, M1, M2, M3 merged onto the M2 type model). Use this, not the two series above, to get the current state: `git apply merged-m1-m2-m3.diff` |
| `x1-token-reflections/` | patch 12 of `token-injection/` (M2 tip `f58c3b165be`) | X1 token reflections, first version (superseded by `x1-token-reflections.diff`) |
| `merged-m1-m4.diff` | the base commit | One combined diff of the mainline at `c082a3d789d` (M1 to M5: literals, library, queued and immediate injection, raw-token macros). Superseded by `merged-mainline.diff`; kept because the M10 diff applies on it |
| `x1-token-reflections.diff` | the M2 tip `f58c3b165be` (patch 12 of `token-injection/`) | X1 at `37b94b76167`: function body as a reflection, `body_tokens_of`, `member_initializers_of`, `class_definition_of`, `member_specification_tokens_of`, `base_clause_tokens_of`, `class_key_of`; not yet merged into the mainline |
| `x5-splice-ctor-dtor.diff` | the merged tree at `d4c4835dc4a` (`merged-m1-m2-m3.diff`) | X5: splicing constructors and destructors, `-fsplice-ctor-dtor`; not yet merged into the mainline |
| `m10-declaration-cloning.diff` | the mainline at `c082a3d789d` (`merged-m1-m4.diff`) | M10 declaration cloning at `12efeeebd79`; not yet merged into the mainline |
| `merged-mainline.diff` | the base commit | One combined diff of the mainline at `cf2879792a2` (2026-12-02): everything — M1 to M8, M6, M10, X1, X2 decorators `@metafn`, X4 (Linux and Windows hosts), X5, parse cache, macros-only receiver rule, splicing for all macro kinds, rest-of-block deferral, operator macros re-parsed in templates, `-fmacro-lookup=lexical`, pack arguments and operator macros in folds, comma and call operator macros, token sequences and macro state in modules, interpolation of handles convertible to `info`, the structured native interface (v2: `invoke`, `lookup`, `error_at`, `depend_on_file`) with `contrib/token-injection/include/`, compile-time `std::meta::error_at`/`warning_at`/`note_at` and `entity_of`/`constant_of`, combination-test round 2 fixes, `std::meta::annotate`, `queue_injection(cls, seq)`, `-fdecorator-eager-instantiation`, decorator grammar with braced initializers, decorator macros, `std::meta::decorator_result` (also on templates, `on_instantiation`), decorators on members of class templates, `deannotate`, `at_runtime`, the PR127131 fix, a fix for reflections of variadic member templates as template arguments, no void decorators (`keep`, `on_finalize`), `on_class_completing`, `on_definition`, `on_derived`, `queue_injection` in result-returning decorators. Tests on that commit: token-injection 2044 passes (12 expected failures), decorators 281, token-reflections 61, splice-ctor-dtor 75, reflect 4968, modules 12639, 0 failures. The release binary of 2026-12-01 is the earlier commit `ff7136df37f` |
| `m6-templates.diff` | the mainline at `c082a3d789d` (`merged-m1-m4.diff`) | M6 at `e00023574b9`: injection in class and function templates, parsed at instantiation; bodies of injected member functions parsed on first use; not yet merged into the mainline |
| `x4-native-call.diff` | the mainline at `ff7136df37f` | X4 at `0b10790a412`: `std::meta::native_call` (Linux and Windows hosts), `-fnative-macro-lib=`, `contrib/token-injection/cmake/NativeMacros.cmake` and a CMake example; not yet merged into the mainline |
| `integration.diff` | the base commit | Branch `integration` at `9b66151059c`: the mainline at `8f23c33b6f8` with M6, X5, M10, X1 and X4 (including Windows hosts) merged. All features together; rerun by the main session: token-injection 1740 passes, token-reflections 49, splice-ctor-dtor 59, 0 failures. Will become the mainline once the parse-cache round is merged into it |

Apply a series with `git am <directory>/*.patch`.
