# Bytecode constant interpreter: is it mature enough for our metafunctions?

Trunk 300a2bcecfda (clang 24.0.0git, assertions), checked 2026-12-02. **[V]** = compiled or read in source at this commit;
**[U]** = estimate or second-hand. Tests are in `/opt/clang-ti/scratch/bytecode-maturity/t/*.cpp` (the harness
scripts `run.sh` and `run2.sh` were in the session scratchpad). Every test ran with `-std=c++26 -fsyntax-only`,
once with the classic evaluator and once with `-fexperimental-new-constant-interpreter`. Library rows ran
against both the built libc++ (`-nostdinc++ -isystem .../c++/v1 -isystem .../x86_64-unknown-linux-gnu/c++/v1`)
and the system libstdc++.

## 1. Few or many patches of our own?

**Few, for ordinary metafunction-style code.** A consteval function that uses `std::vector<std::string>`,
`std::optional`, `std::variant`, `unique_ptr`, loops, recursion and a recursive generic lambda gives the same
result in both evaluators with both standard libraries **[V]** (`lib.cpp`, `recur.cpp`, `lambdas.cpp`). The work
that remains is in areas we would have to build in any case:

- **Constexpr exceptions do not exist in either evaluator.** `throw` inside a constant expression is rejected
  by both ("subexpression not valid"; `exc.cpp`) **[V]**. `Compiler::VisitCXXThrowExpr` emits `emitInvalid`
  (`clang/lib/AST/ByteCode/Compiler.cpp:3860-3864`) **[V]**. This is our planned R10 work, not a gap in the
  interpreter.
- **The bytecode reflection support is a stub.** `VisitCXXReflectExpr` handles only `ReflectionKind::Type`. Any
  other kind hits `assert(false && "unknown or unimplemented reflection entities")` (`Compiler.cpp:4655-4675`)
  **[V]**. The only metafunction builtin is `__builtin_meta_is_type` (`InterpBuiltin.cpp:4813, 6979`) **[V]**. So
  every reflection kind beyond types (declarations, values, namespaces, templates, bases, data members), splices
  and all our metafunctions must be added. They belong in the evaluator-independent core, with a thin bytecode
  hook per builtin. This work is planned, not a maturity problem.
- **The 10^6-element default step limit.** Filling and summing a 10^6-element heap array exceeds the default
  `-fconstexpr-steps` (1048576) in both evaluators. That is expected behaviour, not a bug **[V]**.
- **Remaining upstream failures.** These are about 35 clang-test failures with the interpreter forced on (see
  section 3). Array fillers are named as the next large piece of work **[U]** (Red Hat 2026 update).
  None of our tests hit any of these **[V]**.
- **Diagnostic wording differs.** In 97 clang test files with new-interpreter RUN lines, the `ref-` and
  `expected-`/`both-` prefixes split, which means the two evaluators' notes differ **[V]**. So anything that
  matches diagnostic text (our `-verify` tests) needs bytecode-specific expectations **[U]**.

Estimate **[U]**: no patches to the interpreter itself are needed for the data-structure and control-flow part
of our generators. The patches that are needed are exceptions (planned) and reflection-kind and builtin plumbing
(planned), plus perhaps a few small bug fixes found when we port the GCC test suite.

## 2. Feature table

All rows use a small `static_assert` test of about 5 lines. "ok" means it compiles cleanly, and for the
"expect error" rows it means the right diagnostic was emitted.

| Feature | classic | bytecode | How checked |
|---|---|---|---|
| `new`/`delete[]`, `std::allocator`, `construct_at`/`destroy_at`, constexpr destructor | ok | ok | `alloc.cpp`, libc++ and libstdc++ **[V]** |
| Non-transient allocation diagnostic | ok ("pointer to heap-allocated object…") | ok (same text, column differs) | `nontransient.cpp` **[V]** |
| constexpr `std::string`/`vector`/`optional`/`variant`/`unique_ptr` | ok, both libs | ok, both libs | `lib.cpp` (heap-sized string, vector of 20 strings) **[V]** |
| Recursive string splitting + recursive `fib` in consteval | ok, both libs | ok, both libs | `recur.cpp` **[V]** |
| P2647 `static constexpr` local | ok | ok | `p2647.cpp` **[V]** |
| P2448 relaxed constexpr (non-literal local on a path not taken) | ok | ok | `p2448.cpp` **[V]** |
| `if consteval` | ok | ok | `ifconsteval.cpp` **[V]** |
| P2564 immediate escalation | ok | ok | `p2564.cpp` **[V]** |
| P2280 unknown references (`sz(r)` on a reference parameter) | ok, both libs | ok, both libs | `p2280.cpp` **[V]** |
| C++26 cast from `void*` + placement `new` | ok, both libs | ok, both libs | `voidcast.cpp` **[V]** |
| constexpr virtual, `dynamic_cast`, `typeid`, virtual `delete` | ok | ok | `virt.cpp` **[V]** |
| Union active-member change; inactive-read diagnostic | ok | ok (identical note) | `unions.cpp` **[V]** |
| `std::bit_cast` (float, struct) | ok | ok | `bitcast.cpp` **[V]** |
| Lambdas (capture by reference, recursive generic) | ok | ok | `lambdas.cpp` **[V]** |
| 10^6-element heap array, `-fconstexpr-steps=0` | ok, **69.6 s**, 189 MB | ok, **17.9 s**, 104 MB | `bigarr.cpp`, `/usr/bin/time`, machine load avg ~90 so absolute times are inflated **[V]** |
| Default step limit hit by the above | yes | yes | **[V]** |
| `-fconstexpr-steps=1000` honored | yes | yes | `steps.cpp`; passes without the flag **[V]** |
| `std::meta::info` values (`^^int != ^^double`), `__builtin_meta_is_type` | ok | ok | `meta.cpp`, needs `-Xclang -freflection` (cc1 option, `<meta>` is a clang resource header) **[V]** |
| constexpr `throw`/`try`/`catch` | rejected | rejected | `exc.cpp` **[V]** (not implemented on trunk) |

## 3. Pass rate, CI, default

- **The tree has no known-failure lists.** No `XFAIL`/`UNSUPPORTED` marker in `clang/test` or `libcxx/test`
  refers to the new interpreter **[V]**. Divergence is recorded through `-verify` prefixes instead: 515 clang
  test files carry a `-fexperimental-new-constant-interpreter` RUN line, as do 46 of the 76
  `SemaCXX/*constexpr*`/`*consteval*` files, plus the 117 files in `clang/test/AST/ByteCode/` **[V]**.
- **libc++ has no bytecode CI configuration.** Nothing in `libcxx/utils`, `libcxx/test/configs` or `.github`
  mentions the interpreter **[V]**.
- **Default.** `option(CLANG_USE_EXPERIMENTAL_CONST_INTERP ... OFF)` (`clang/CMakeLists.txt:537`) **[V]**. When it
  is ON, the driver flips the default and keeps `-fno-experimental-new-constant-interpreter` as the opt-out
  (`clang/lib/Driver/ToolChains/Clang.cpp:6946`) **[V]**. No upstream build or distribution is known to ship with
  it ON **[U]**.
- **Upstream statements** **[U]**, second-hand from the web:
  - Timm Baeder's Red Hat update (2026-10-19) says the CMake option has existed since Clang 23 and that the
    remaining clang-test failures were "almost halved". It reports few regressions in clang and libc++, and it
    states no date for switching the default.
  - His stats page reports **35 clang-test failures as of 2026-09-23** with the interpreter forced on, down from
    54 on 2026-06-08. It gives no libc++ number.
  - An older Discourse thread ("Updating expectations for the new constexpr engine") said it was "not quite yet
    ready to enable by default".
  - I did not find any PR or RFC that flips the default.

## 4. Judgement

Running our metafunctions and constexpr exceptions on the bytecode interpreter, and everything else on the
classic one, is safe **[U]**:

- For metafunction-style code the interpreter is at parity with classic on every feature we tested. It was
  about 4x faster on the large-array case.
- Its remaining gaps (about 35 clang tests) are niche.
- Reflection is equally embryonic in both evaluators.

The fallback when a metafunction hits an interpreter gap is to fix it upstream-style in `clang/lib/AST/ByteCode`.
Those fixes are small and tbaederr merges them quickly **[U]**. Meanwhile, keep the metafunction core
evaluator-independent so that exception-free code can still run on the classic evaluator. The cost of that
fallback is that the code cannot throw.

Sources: https://developers.redhat.com/articles/2026/10/19/clang-bytecode-interpreter-update-2026 ,
https://tbaederr.github.io/stats/ , https://discourse.llvm.org/t/updating-expectations-for-the-new-constexpr-engine/88853 ,
https://clang.llvm.org/docs/ConstantInterpreter.html
