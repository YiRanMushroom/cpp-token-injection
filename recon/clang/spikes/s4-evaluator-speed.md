# Spike S4: speed of Clang's two constant evaluators on `println!`-style code

Date 2026-12-02. Plan references: §5.3, §6.3, §6.4 row S4, decision D3, pitfall P12.
Everything (generator, sources, scripts, raw results) is in `/opt/clang-ti/scratch/s4-bench/` (WSL).

## Summary

- **Classic evaluator vs our GCC fork: about the same on `std::string`/`std::vector` code.** Per call,
  clang-20 classic needs 0.88x the instructions of the GCC fork and 0.86x its time (libstdc++ 13). With
  libc++ it is 1.14x / 1.12x. The plan's fear that `println!` could be much slower on Clang than in GCC
  (§6.3, "could be *slower* than GCC's 5.6 ms") does not hold for this kind of code. **[V, measured]**
- **On fixed-size arrays the classic evaluator is 1.5x slower than GCC** (instructions and time agree).
  The likely cause is that it copies whole aggregates (`APValue` arrays) on every by-value use **[U]**; the ratio itself is measured **[V]**.
- **The bytecode interpreter in clang-20 is about 2.4x faster than classic, where it works** (fixed arrays:
  0.42x the time, 0.63x the instructions; also 0.64x the GCC fork's time). **But clang-20's bytecode
  interpreter rejects the `std::string`/`std::vector` version outright, with both libstdc++ and libc++.**
  So on clang-20 it cannot run `println!`-style code at all (details under "Failures"). Trunk has to be
  measured before D3 can lean on bytecode (`run-trunk.sh` is ready; trunk was still building).
- **Clang evaluates a consteval call twice when it initializes a `constexpr` (or `const`) variable**, in
  both evaluators: once as the variable's initializer and once as the immediate invocation. That doubles
  the cost (exactly 2.0x in instructions). GCC evaluates it once. Our macro calls must not go through
  this path, and consteval blocks should be checked for the same thing (S8). **[V, measured with -ftime-trace]**
- **Step limit (P12): one `println!`-style call needs 18,269 classic steps** (libstdc++; 26,699 with libc++;
  4,518 for the fixed-array version), i.e. 1.7–2.5% of the default 1,048,576. The limit applies to each
  evaluation separately, so N calls do not add up. For the same work Clang's default is 4–6x tighter than
  GCC's (`-fconstexpr-ops-limit` 33,554,432), but no macro of this size comes close to it.
- **Memory: Clang uses 5–18 KB per call, GCC 1.25 MB per call** (`std` version; 272 KB fixed). At
  N = 1000 that is 130 MB against 1.3 GB peak RSS.

## 1. The benchmark

`s4.hpp` is the consteval part of `examples/println.cpp` (the macro of bench workload 3c), line by line, with
no reflection. The algorithm is the same: split the arguments at top-level commas, check that the first
part is a string literal, sort the other arguments into positional and `name = expr`, rewrite the format
string char by char (`{{`, `{}`, `{0}`, `{name}`, `std::to_string` of the index), build the argument list,
re-lex the new format string and append it all to the result sequence. What the compiler provides becomes
plain constexpr code:

| macro (examples/println.cpp) | s4.hpp |
|---|---|
| `std::meta::token_sequence`, a handle | `std::vector<token>`; `token` = kind + `std::string_view` (cheap to copy, like a handle) |
| arguments already lexed by the compiler | `lex()` of the argument text, a loop over chars |
| `std::meta::split_commas` | `split_commas()` |
| `display_string_of(t)` | `token::text` |
| `^^{ ... \(x) ... }` | appending tokens to a `seq` |
| `std::meta::tokenize` | `lex()` |
| the returned sequence, injected | `serialize()` into a `char[256]` plus a hash |

`std::string`, `std::vector<std::string>`, `std::vector<seq>` and the char-by-char loops are the macro's
own. `-DS4_FIXED` swaps `std::string`/`std::vector` for hand-written fixed-capacity arrays with the same
member functions (`fstr<N>`, `fvec<T, N>`), with no other change. That separates what the library costs
from what the evaluator costs.

`gen.py` writes N calls, each with its own format string (the 3c site plus `k`, so no call can be
memoized):

```cpp
constexpr s4::result r_k = s4::run(R"("[{a}] {} {b:>4} k", k, b = a + k)");
```

`s4::run` is `constexpr`, not `consteval`, because of the double evaluation (§4). `--consteval` also writes
`*_ce.cpp` files where it is consteval. `--repeat R` repeats the field group R times (R = 4 was used only
for step counts). Every compiler that accepts the code produces identical output (`-DS4_PRINT`, md5 of the
rewritten calls at N = 10, R = 1 and 4). `s4_owning.hpp` is a first version where tokens own a
`std::string`. It was about 2x heavier and is not measured further.

**Calibration against the real macro** (instruction counts, GCC fork dc6917caf7d, `install-rel6`, the
compiler of the 3c measurement). The real `println!` costs 53.0 M instructions per call, of which
`std::println`'s own check (H) is 6.6 M (the README gives 6.57 M), so the macro's own work is 46 M. s4
(`std`) costs 108 M per call (2.3x the macro) and s4 fixed costs 22.9 M (0.5x). Taking H's 6.6 M ≈
0.69 ms on a quiet machine, s4 `std` would be about 11 ms per call in the GCC fork on a quiet machine
**[U]**. That is "a few ms", heavier than the macro because its token sequences are real vectors rather
than compiler builtins. It is the right kind of work: in GCC, 77% of an N = 100 compile is "constant
expression evaluation" (`-ftime-report`; the remainder is headers).

## 2. Method

- Compilers: GCC fork release `/opt/p3294/install-rel6/opt/gcc-token-injection/bin/g++` (dc6917caf7d,
  libstdc++ of GCC 17); system `g++-13`; system `clang++-20` (20.1.2), with libstdc++ 13 and with libc++ 21
  (headers of `/opt/clang-ti/clang-p2996/libcxx/include` plus a hand-written `__config_site` in
  `libcxx21-site/`, which stubs P2996's `__is_consteval_only`. No libc++ is installed on the system.
  Compile only). All runs use `-std=c++20 -c -O0 -o /dev/null`, with `-fconstexpr-steps=2147483647` for clang.
- **The machine was heavily loaded**: a trunk LLVM build and GCC builds were running, with a load average
  of **27–58** during the timings (each run's load is in `results/times-system.csv`). At that load the
  README warns that times are 3–5x inflated. The GCC fork's s4 time is 55 ms per call measured against
  about 11 ms estimated quiet. So:
  - **Instruction counts** (valgrind cachegrind, `icount.sh`: total instructions of `cc1plus` or of
    clang's in-process cc1) at N = 10 and 100. They do not depend on load and are the primary measure.
  - **Times**: user+sys and peak RSS (`/usr/bin/time`, the fields of `-v`), 3 rounds at N = 100 and 1000,
    interleaved (round → file → compiler), so every compiler saw the same load. Use the time *ratios*, not
    the absolute times.
- Per call = slope between the two N. That removes header costs.
- `-ftime-trace` (clang) and `-ftime-report` (GCC) at N = 100 confirm where the time goes
  (`results/timetrace/`).

## 3. Results

### 3.1 Instructions per call (load-independent; M = 10^6, slope between N = 10 and N = 100)

| configuration | s4 `std` (string/vector) | s4 fixed arrays | `std` / fixed |
|---|---:|---:|---:|
| GCC fork (GCC 17, libstdc++ 17) | **108.0 M** | **22.9 M** | 4.7x |
| g++-13 (libstdc++ 13) | 80.5 M | 18.2 M | 4.4x |
| clang-20 classic, libstdc++ 13 | **95.4 M** | **34.4 M** | 2.8x |
| clang-20 classic, libc++ 21 | 123.6 M | 30.7 M | 4.0x |
| clang-20 bytecode, libstdc++ 13 | rejected | **21.8 M** | – |
| clang-20 bytecode, libc++ 21 | rejected | 20.4 M | – |
| consteval form (`*_ce.cpp`): GCC fork | 108.0 M (same) | 22.9 M (same) | |
| consteval form: clang-20 classic | 190.9 M (2.00x) | 68.5 M (1.99x) | |
| consteval form: clang-20 bytecode | rejected | 43.4 M (1.99x) | |

Reference: the real `println!` in the GCC fork costs 53.0 M per call, 46 M of it the macro's own work.

### 3.2 Time and memory per call (user+sys slope N = 100 → 1000, median of 3; load 27–58, inflated ~5x)

| configuration | `std`: ms per call | `std`: RSS per call | fixed: ms per call | fixed: RSS per call |
|---|---:|---:|---:|---:|
| GCC fork | 54.8 | 1247 KB | 9.86 | 272 KB |
| g++-13 | 40.7 | 1236 KB | 8.14 | 273 KB |
| clang-20 classic, libstdc++ | 47.4 | 5 KB | 15.06 | 7 KB |
| clang-20 classic, libc++ | 61.6 | 7 KB | 13.27 | 6 KB |
| clang-20 bytecode, libstdc++ | rejected | | 6.34 | 18 KB |
| clang-20 bytecode, libc++ | rejected | | 5.72 | 18 KB |

Totals at N = 1000 (`std`): GCC fork 55.8 s / 1308 MB, g++-13 41.2 s / 1276 MB, clang classic 48.7 s /
130 MB, clang classic + libc++ 64.6 s / 166 MB. Full table: `results/times-system.md`; raw rows:
`results/times-system.csv`.

### 3.3 Ratios

| ratio | `std`, instructions | `std`, time | fixed, instructions | fixed, time |
|---|---:|---:|---:|---:|
| clang classic / GCC fork | **0.88** | **0.86** | **1.50** | **1.53** |
| clang classic / g++-13 (same libstdc++) | 1.19 | 1.16 | 1.89 | 1.85 |
| clang classic + libc++ / GCC fork | 1.14 | 1.12 | 1.34 | 1.35 |
| clang bytecode / GCC fork | – | – | **0.95** | **0.64** |
| clang bytecode / clang classic | – | – | **0.63** | **0.42** |
| clang bytecode / classic, libc++ | – | – | 0.66 | 0.43 |

For bytecode, time and instructions disagree (0.42 against 0.63). The interpreter retires its instructions
at a higher rate. Under this load the time ratios are less certain than the instruction ratios, but they
come from interleaved medians with tight spreads, and the classic/GCC rows agree to within 3%.

### 3.4 Where the time goes

- clang-20 classic, `std`, N = 100 (`-ftime-trace`, consteval form): of the 14.5 s total, 6.29 s is
  `EvaluateAsInitializer` (one per `r_k`) plus 6.09 s `EvaluateAsConstantExpr` (one per immediate
  invocation). They happen one after the other for each variable (for example `r_4`: 86 ms, then 81 ms), so
  85% of the compile is constant evaluation, done twice. Headers take 2.0 s. In the constexpr form only
  `EvaluateAsInitializer` remains, once per call (`count-evals.sh`: 10 events for 10 calls).
- GCC fork, N = 100 (`-ftime-report`): constant expression evaluation 5.93 of 7.72 s (77%) for `std`, 0.80
  of 1.60 s for fixed. The rest is headers.
- clang `-ftime-report` has no evaluator timer. `-ftime-trace` is the tool for this.

## 4. Failures and differences in behaviour

1. **clang-20 bytecode rejects `std::vector<T>` for class types T**, with libstdc++ 13 and libc++ 21 alike,
   on the second `push_back`: "placement new would change type of storage from 'void *' to 'T'" (in
   `std::construct_at` on storage from `std::allocator::allocate`). `std::vector<int>` works.
   `std::vector<std::string_view>` fails the same way. Repro: `repro/vec.cpp -DB`, `-DC`, `-DF`. **[V]**
2. **clang-20 bytecode rejects `std::string` longer than the SSO buffer** (more than 15 chars):
   - libstdc++: "read of member '_M_local_buf' of union with no active member is not allowed in a constant
     expression", in `_M_mutate` → `char_traits::copy` → `construct_at`;
   - libc++: "implicit use of 'this' pointer is only allowed within the evaluation of a call to a
     'constexpr' member function".

   Repro: `repro/vec.cpp -DD`, `-DE`. **[V]**
3. No crash in any configuration. Every configuration that accepts the code produces the same output.
4. **clang-20 bytecode ignores `-fconstexpr-steps`**: the fixed version passes with `-fconstexpr-steps=1`.
   Trunk counts one step per taken jump (`clang/lib/AST/ByteCode/Interp.cpp:72-90`, `InterpState.h:170`,
   trunk 300a2bcecfda). The classic evaluator counts one per statement (`ExprConstant.cpp:971, 6011`). So
   the same limit means different budgets in the two evaluators. **[V]**
5. **Double evaluation of consteval calls in variable initializers** (clang-20, both evaluators): a consteval
   call that initializes a `constexpr` or `const` variable is evaluated as the initializer and again as the
   immediate invocation. A consteval or constexpr call inside `static_assert` is also evaluated twice
   (`EvaluateAsRValue`, 20 events for 10 asserts). A constexpr call that initializes a constexpr variable is
   evaluated once. GCC evaluates once in every case (identical instruction counts). Files:
   `repro/dbl/{ce,cx}/{cvar,constvar,sa}.cpp`. **[V, measured; the code path in Sema was not read]**

## 5. Step counts (P12)

Minimum `-fconstexpr-steps` (classic) for one call, found by bisection (`bisect.sh`, file with one call),
next to GCC's minimum `-fconstexpr-ops-limit`:

| variant | clang-20 classic, libstdc++ | clang-20 classic, libc++ | GCC fork ops | g++-13 ops | classic steps / GCC-fork ops |
|---|---:|---:|---:|---:|---:|
| `std`, R = 1 (the 3c call) | **18,269** (1.7% of default) | 26,699 (2.5%) | 156,409 | 149,329 | 0.12 |
| fixed, R = 1 | 4,518 | 3,467 | 24,169 | 31,555 | 0.19 |
| `std`, R = 4 | 34,830 | 52,656 | 328,873 | 296,771 | 0.11 |
| fixed, R = 4 | 11,331 | – | 62,605 | – | 0.18 |
| `std`, consteval form | 18,269 (the limit is per evaluation) | | | | |

- Clang's default (1,048,576, `LangOptions.def:395`) leaves 40–60x headroom for one `println!`-style call.
  Calls do not accumulate.
- One classic step is worth 5–9 GCC operations, so GCC's default (33,554,432, `c.opt:1912`) corresponds to
  about 3.9–6.3 M Clang steps. **For the same work, Clang's default is 4–6x tighter than GCC's.**
- One evaluation would need about 1 M / 18.3 K × 95 M ≈ 5 G instructions (roughly 0.5–1 s on a quiet
  machine **[U]**) before hitting Clang's default. `println!` and similar macros never get there. A large
  consteval block (such as those in `support/token_injection.hpp`, 1.9 s in GCC) could.

## 6. What this means for D3 and P12

**D3 (builtins in which evaluator).**
- Speed does not force bytecode-first. On the code that matters (`std::string`/`std::vector` processing),
  the classic evaluator matches our GCC fork (0.86–0.88x with libstdc++, 1.12–1.14x with libc++), and the
  GCC fork's 5.6 ms per `println!` call is the baseline users already have. Its weak spot is
  aggregate-heavy code (1.5x GCC on fixed arrays).
- The bytecode interpreter is clearly faster where it works (2.4x classic in time, 1.6x in instructions;
  faster than GCC). But on clang-20 it cannot run the standard containers that every generator uses.
  Bytecode-first is only an option if trunk's interpreter accepts the `std` variant. If it does,
  bytecode is attractive for T.
- Recommendation **[U, pending trunk]**: implement T builtins in the classic evaluator first. It works with
  every library today, it is what clang-p2996 uses, and it is as fast as GCC. Also add the bytecode
  versions ("both", as upstream practice wants), and decide on the order after `run-trunk.sh`. If trunk
  bytecode accepts the `std` variant and keeps a ≥ 2x lead there, write each builtin for bytecode at the
  same time rather than later. Speed is a bonus, not a requirement.
- Independently of D3: macro calls must invoke the evaluator once on the call (not through a consteval call
  in a variable initializer, which Clang evaluates twice). Phase-0 spike S8 should check consteval blocks
  and `define_static_*` paths for the same double evaluation.

**P12 (step limit).**
- No change is needed for `println!`-class macros. They use under 3% of the default per call.
- Under `-ftoken-injection`, raise the default to about 2^22–2^23 (4–8 M steps). That roughly matches
  GCC's budget for the same work, so code ported from the GCC fork does not fail on Clang first. It is
  cheap, because the limit only matters for runaway evaluations. Measure the largest single evaluation in
  `support/token_injection.hpp` in phase 1 to confirm.
- Document that bytecode and classic count steps in different units (per taken jump against per
  statement). On clang-20 the bytecode interpreter ignored the limit.

## 7. Trunk clang (not yet measured)

When this spike ran, the trunk build (`/opt/clang-ti/build`, Release + assertions, shared libraries) was at
about 2100 of 3305 steps, and `bin/clang++` did not exist. `run-trunk.sh [CLANG]` does the rest:
- acceptance of the `std`, fixed and consteval files by both evaluators, with libstdc++ and (if the runtimes
  were built into the build tree) trunk libc++;
- step bisection for both evaluators;
- the evaluation count per call (double evaluation);
- instruction counts at N = 10 and 100;
- 3 interleaved timing rounds with the GCC fork and clang-20 classic as load references;
- `-ftime-trace`;
- a summary table.

Assertions inflate trunk's absolute numbers (typically 1.3–2x **[U]**). Compare trunk's two evaluators
with each other and with clang-20 in the same run.

## Files (`/opt/clang-ti/scratch/s4-bench/`)

| file | what |
|---|---|
| `s4.hpp` | the benchmark (both variants; `S4_FIXED`, `S4_CONSTEVAL`) |
| `s4_owning.hpp` | first version, tokens own a `std::string` (not used further) |
| `gen.py` | generator (`--n`, `--repeat`, `--consteval`); sources in `src/` |
| `run.sh`, `configs-system.txt` | interleaved timing; `summarize.py` makes the tables |
| `icount.sh`, `icount-all.sh` | instruction counts (cachegrind) |
| `bisect.sh` | minimum step or ops limit |
| `count-evals.sh` | evaluation events per kind from `-ftime-trace` |
| `run-trunk.sh` | everything for trunk clang |
| `libcxx21-site/` | `__config_site`, `__assertion_handler` for p2996's libc++ headers |
| `real/` | bench workload 3c generated with `bench/gen.py` (calibration) |
| `repro/vec.cpp`, `repro/dbl/` | minimal repros: bytecode rejections, double evaluation |
| `results/` | `times-system.{csv,md}`, `icount-system.txt`, `icount-calibration-gccfork.txt`, `steps-clang20.txt`, `timetrace/`, uptime |

## Addendum: trunk clang (300a2bcecfda), measured by the coordinator after the trunk build

Development build (Release + assertions, shared libraries), so absolute numbers are inflated; instruction counts
(cachegrind, load-independent), slope between N = 10 and N = 100 = per call:

| | `std::string`/`vector` variant | fixed-array variant |
|---|---:|---:|
| trunk classic | 99.0 M instructions per call | 37.3 M |
| trunk bytecode (`-fexperimental-new-constant-interpreter`) | **40.2 M** | 18.3 M |
| bytecode / classic | **0.41x** | 0.49x |
| (GCC fork release, §1 calibration) | 108 M | 22.9 M |

- **Trunk's bytecode interpreter accepts the `std` variant** with libstdc++ (all three files: constexpr, consteval,
  fixed). The clang-20 failures (placement new into `std::vector` storage, union member of short strings) are fixed
  on trunk.
- Steps for one call (minimum `-fconstexpr-steps`): classic 18,269 (`std`) / 4,518 (fixed); bytecode 2,682 / 1,370
  (bytecode counts taken jumps, so the numbers are not comparable across evaluators).
- So on trunk, for `println!`-style generator code, the bytecode interpreter is about 2.5x cheaper than the
  classic evaluator even with assertions, and below the GCC fork's per-call cost.

Consequence for D3: R0's design already writes each metafunction once in an evaluator-independent core with a thin
adapter per evaluator, so "both" costs little more than one. The coordinator's recommendation becomes: keep both
(upstream practice), test every builtin in both, and use the bytecode interpreter for the benchmarks and for our
library's heavy generators; consider making `-fexperimental-new-constant-interpreter` the default under
`-ftoken-injection` once T1's builtins pass in it (a user decision).
