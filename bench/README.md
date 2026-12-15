# Compile-time benchmark

How much compile time do the features of this fork cost, compared with writing the same code by hand and with
what P2996 alone can do?

## Results (2026-12-15, Clang fork ff5f64adfc1c)

One run on the Clang fork, the only implementation now: workloads 1, 3c, 5 and the fixed costs at N = 100 and
1000, workload 7 at N = 100. Linux WSL2 (24 logical CPUs), the fork's dev build (RelWithDebInfo `-O2`, shared
libraries, assertions on, ByteCode interpreter) built from ff5f64adfc1c (ti/main d0f715311d66 plus
GAP-GUIDE-CTOR-COMPARE), libstdc++ of GCC 17. Quiet machine (an integrator's quiet window, load 0.8-1.2, nothing
else built), one compile at a time, median of 3 runs. Assertions make this build slower than a release build,
and it is a different compiler from the GCC release measured below, so the two sets of numbers are not
comparable with each other. Every variant printed the same checksum as H (`run.py --check`), and the native
`println!` printed the same as the consteval one on the cases of `native/println_cases.cpp`.

User+sys seconds at N = 100 / 1000, and the slope per item between them:

| workload | variant | N = 100 | N = 1000 | per item | peak RSS at 1000 |
|---|---|---:|---:|---:|---:|
| 1 accessors | H | 0.12 | 1.04 | 1.02 ms | 159 MB |
| | P | 0.85 | 1.93 | 1.20 ms | 192 MB |
| | T-cb (consteval block) | 1.04 | 2.32 | 1.42 ms | 252 MB |
| | T-dec (`@accessors`, `replace`) | 1.00 | 2.41 | 1.57 ms | 254 MB |
| 3c `println!` | H (`std::println`) | 1.14 | 1.34 | 0.22 ms | 185 MB |
| | T (consteval macro) | 1.97 | 3.81 | 2.04 ms | 249 MB |
| | T-native (native module) | 1.96 | 2.35 | 0.43 ms | 250 MB |
| 5 body wrapping | H | 0.04 | 0.24 | 0.22 ms | 109 MB |
| | T-cb | 1.04 | 1.44 | 0.44 ms | 219 MB |
| | T-dec (`@logged`, `replace`) | 1.07 | 1.65 | 0.64 ms | 223 MB |
| 7 hash (N = 100 only) | H / P / T (`@hashable`, `add_members`) | 3.92 / 4.16 / 4.38 | | | 303 / 334 / 360 MB at 100 |

Fixed costs (user+sys, peak RSS): empty TU 0.01 s (86 MB; all feature flags 0.01 s, 98 MB); `#include <meta>`
0.62 s (148 MB; with all feature flags 0.81 s, 189 MB); the standard headers of the workloads 1.00 s (183 MB);
the native `println!` prelude without a call 1.76 s (228 MB), with one call 1.95 s (236 MB); the consteval
prelude with one call 1.77 s (234 MB).

- Decorators cost about what a consteval block in the class costs: `@accessors` 1.57 ms per struct against
  1.42 ms for the block (H 1.02 ms); `@logged` 0.64 ms per function against 0.44 ms (H 0.22 ms).
- The consteval `println!` adds 1.82 ms per call over H; the native one adds 0.21 ms, 9x less. Its first call
  costs 0.19 s (generating and loading the native code, found in the cache: the cache directory was filled by the
  first compile of the run, as a build fills it once).
- Removed since the run below: the cppsyn variants of 3c (T-cppsyn, T-native-cppsyn; cppsyn ran on
  `support/token_injection.hpp` and its metalib, which have no current counterpart), T-lib of workload 7
  (`@gtl::hashable` of that header; gtl has no `hashable`), the `support` fixed cost, and T-native-plain, which
  used the old native C API (`native_call`, `tin_api`) and is now T-native over the native-module interface.
  The tables of the run below keep their rows as measured.

## Results (2026-12-02, GCC implementation a35b6f74241; workload 3c and its fixed costs: dc6917caf7d)

Measured with nothing else of ours running. Workloads 1-4 and 8 were measured at a load average of about 2 on 24
CPUs, 5 at 2-4, 6 at 1-11, 7 at 1.6-2.5 (the load comes from other agents' builds; each table states it). A
first pass of workloads 1 and 2 at load 15-33 was discarded: under that load even user+sys time was 3-4x higher.
The coordinator plans a final rerun on a quiet machine with `run_all.sh`; treat these as provisional.

**Summary.** Per-item cost (user+sys slope) of this fork's features relative to the hand-written equivalent:

| workload | T vs H | extra per item | where the time goes (T, `-ftime-report`) |
|---|---:|---:|---|
| 1 accessors (decorator, consteval block) | 1.3x | +0.95 ms per struct | 70% code generation; constant evaluation 13-16% |
| 2 enum to string (injected switch) | 1.4-1.6x | +0.9-1.4 ms per enum | constant evaluation 20-23%; P2996 `template for` is 1.5x too |
| 3a macro call `sq!(x)`, `sqe!(x)` | 1.4-1.5x | +0.03 ms per call | parsing; constant evaluation negligible |
| 3b receiver chain of 8 | 5x | +0.22 ms per chain (~28 us per stage) | parsing |
| 3c `println!` (real macro, string processing) | **9.1x** | **+5.6 ms per call** | **91% constant evaluation** |
| 3c the same macro as a native function | **1.1x** (plain C++), 1.2x (cppsyn) | +0.08 / +0.15 ms per call | like H: `std::println`'s own consteval format check |
| 4 dependent macro call in a template | 1.2x | +0.05 ms per instantiation | template instantiation |
| 5 wrap function bodies (token reflections) | **2.3-3.2x** | +1.0-1.8 ms per function | constant evaluation 25%, parsing the re-emitted body |
| 6 variant visit, 40 alternatives | **0.3x** | -75 ms per site | instantiation and overload resolution, not injection |
| 7 derive hash (`annotate` + partial spec.) | 1.0-1.1x | within noise | `unordered_set` instantiation (80 ms, 4.5 MB per class) |

- Fixed costs: `#include <meta>` 0.33 s / 97 MB; all feature flags add 0.05 s / 14 MB to it; the macro and
  generator definitions of a T file add another 0.05-0.3 s; `support/token_injection.hpp` costs 1.9 s / 316 MB.
  At N = 100, every T variant is therefore dominated by fixed cost (0.35-0.7 s against 0.02-0.5 s for H).
- Memory is consistently higher: +30-130% per item (accessors 204 vs 150 KB per struct, wrapped functions 78 vs
  52 KB, macro calls 16-17 vs 7 KB).
- Where the generator logic does real work at compile time, the constant evaluator is the bottleneck: `println!`
  spends 57 of 63 s in constant evaluation, about 5.7 ms per call to rewrite one format string. Simple macros and
  injections are cheap; anything written as ordinary string or vector processing in a `consteval` function is
  slow.
- Moving that logic into a native function (`std::meta::native_call`) removes almost all of it: the native
  `println!` costs 0.76 ms per call (plain C++) or 0.84 ms (cppsyn in the support library's run-time mode)
  against 0.69 ms for the hand-written `std::println` and 6.26 ms for the consteval macro, so the macro's own
  work drops from 5.6 ms to 0.08-0.15 ms per call (40-70x less; the difference to H is near the noise). The
  same cppsyn code run by the constant evaluator costs 25.8 ms per call: dual-mode code gives a 30x faster
  macro by compiling it as a library, with no change to its source. Loading the library costs nothing
  measurable (dlopen + dlsym 0.5-0.9 ms, at the first `native_call`); building it once costs 1.2 s (plain) or
  7.3 s (cppsyn), which the per-call saving repays after a few hundred calls.
- The one clear win is generated code that is simpler than the library alternative: the injected `switch` for
  `std::variant` is 3x cheaper per visit site than libstdc++'s `std::visit` (36 vs 111 ms, 1.3 vs 7.3 MB) and the
  only variant that finished N = 10000 (365 s, 13 GB). P2996's `template for` is as cheap per site at N <= 1000
  but did not finish N = 10000 within 600 s.
- All costs are linear in N except where noted (P at workload 6).
- Correctness: every variant of every workload prints the same checksum at N = 100 (`results/check.json`).

**Not measured.** P variants of macros (3), deferred regions (4) and body wrapping (5): P2996 has no
equivalent. Named accessors in P (only `get<I>()`). A void-decorator variant of accessors: a void decorator runs on
the completed class, which can then only receive hidden friends (rejected with "can be added to a complete
class"). N = 10000 for workload 6 H (extrapolated > 600 s) and P (timed out), and for all of workload 7
(extrapolated > 600 s; the cost is the container, not the feature). T-lib in workload 7 and the support baseline
use `support/token_injection.hpp` from commit d70b35f: the current copy (bf64b43) needs
`std::meta::decorator_result`, which this compiler did not have.

**Compiler bugs.** None found: no crash or wrong code in any workload. One paper error: the first example of
"A short tour" (`return \(m);` for a data member in an injected member function) does not compile ("cannot
implicitly reference a class member through a splice", P2996's rule for splices applies to entity tokens);
`this->\(m)` works. Repro: `/opt/p3294/scratch/bench/bugs/tour-getter.cpp`.

**Method notes.** An earlier version of workload 2 put all N `to_string` overloads in one scope, which made every
call's overload resolution scan all of them (quadratic: H took 123 s instead of 22 s at N = 10000); each enum now
has its own namespace. H's `std::hash` call operator was `noexcept` in the first measurement of workload 7 (P and
T's were not; it changes libstdc++'s hash caching); it is not any more, and H was re-measured.

### Tables

Cells: wall / user+sys seconds (`*`: one run), peak RSS. "per item": slope between the two largest N.
For 3b an item is one tenth of a chain site (N/10 sites).

#### 1. Accessors (N structs x 4 fields, get/set each)

Load average before the first compile: 2.0; range over this workload 2.0 to 2.0. Cells: wall / user+sys seconds, peak RSS.

| N | H | P | T-cb | T-dec |
|---:|---:|---:|---:|---:|
| 100 | 0.29 / 0.29 s, 55 MB | 0.59 / 0.64 s, 123 MB | 0.71 / 0.71 s, 139 MB | 0.70 / 0.72 s, 140 MB |
| 1000 | 2.91 / 2.90 s, 257 MB | 3.00 / 3.26 s, 314 MB | 4.02 / 4.07 s, 369 MB | 4.08 / 4.12 s, 352 MB |
| 10000 | 30.53 / 30.34 s, 1577 MB | 31.41 / 31.42 s, 1481 MB | 39.74 / 39.71 s, 2038 MB | 40.03 / 40.15 s, 2140 MB |
| per item | 3.07 / 3.05 ms, 150 KB | 3.16 / 3.13 ms, 133 KB | 3.97 / 3.96 ms, 190 KB | 3.99 / 4.00 ms, 204 KB |
| cpu slope vs H | 1.0x | 1.0x | 1.3x | 1.3x |

**H**: hand-written getters/setters; **P**: get<I>() via splice of define_static_array (named accessors impossible); **T-cb**: consteval block + queue_injection in the class; **T-dec**: replacing decorator @accessors.

`-ftime-report`, T-cb at N=10000: total 38.01 s (parsing 11.2 s, lang. deferred 0.1 s, opt and generate 26.8 s); top timers: constant expression evaluation 5.1 s, integrated RA 4.7 s, parser struct body 2.7 s, LRA non-specific 2.6 s, callgraph ipa passes 2.2 s.

`-ftime-report`, T-dec at N=10000: total 37.79 s (parsing 11.1 s, lang. deferred 0.1 s, opt and generate 26.6 s); top timers: constant expression evaluation 6.2 s, integrated RA 4.7 s, LRA non-specific 2.6 s, rest of compilation 2.2 s, callgraph ipa passes 2.1 s.

#### 2. Enum to string (N enums x 8 enumerators)

Load average before the first compile: 2.0; range over this workload 2.0 to 2.0. Cells: wall / user+sys seconds, peak RSS.

| N | H | P | T-ns | T-tmpl |
|---:|---:|---:|---:|---:|
| 100 | 0.48 / 0.47 s, 105 MB | 0.66 / 0.65 s, 129 MB | 0.65 / 0.65 s, 134 MB | 0.63 / 0.69 s, 140 MB |
| 1000 | 2.38 / 2.37 s, 250 MB | 3.43 / 3.41 s, 317 MB | 3.05 / 3.32 s, 326 MB | 3.63 / 3.76 s, 329 MB |
| 10000 | 22.33 / 22.51 s, 1500 MB | 33.71 / 33.69 s, 1356 MB | 31.41 / 31.23 s, 1733 MB | 36.69 / 36.57 s, 1965 MB |
| per item | 2.22 / 2.24 ms, 142 KB | 3.36 / 3.36 ms, 118 KB | 3.15 / 3.10 ms, 160 KB | 3.67 / 3.65 ms, 186 KB |
| cpu slope vs H | 1.0x | 1.5x | 1.4x | 1.6x |

**H**: switch per enum; **P**: template for over enumerators_of; **T-ns**: consteval block per enum injects a non-template to_string; **T-tmpl**: function template whose instantiation injects a switch.

`-ftime-report`, T-ns at N=10000: total 29.67 s (parsing 10.6 s, lang. deferred 0.1 s, opt and generate 19.0 s); top timers: constant expression evaluation 5.9 s, integrated RA 3.4 s, LRA non-specific 1.8 s, parser (global) 1.6 s, expand 1.6 s.

`-ftime-report`, T-tmpl at N=10000: total 34.8 s (parsing 15.3 s, lang. deferred 0.1 s, opt and generate 19.4 s); top timers: constant expression evaluation 8.0 s, template instantiation 4.8 s, integrated RA 3.4 s, LRA non-specific 1.9 s, garbage collection 1.7 s.

#### 3a. Macro calls (N calls of sq)

Load average before the first compile: 2.1; range over this workload 2.1 to 2.1. Cells: wall / user+sys seconds, peak RSS.

| N | H | F | T-expr | T-raw |
|---:|---:|---:|---:|---:|
| 100 | 0.02 / 0.02 s, 33 MB | 0.02 / 0.01 s, 33 MB | 0.35 / 0.38 s, 109 MB | 0.34 / 0.36 s, 111 MB |
| 1000 | 0.08 / 0.07 s, 39 MB | 0.08 / 0.07 s, 38 MB | 0.46 / 0.46 s, 123 MB | 0.42 / 0.44 s, 121 MB |
| 10000 | 0.71 / 0.69 s, 97 MB | 0.65 / 0.65 s, 85 MB | 1.34 / 1.37 s, 274 MB | 1.22 / 1.32 s, 259 MB |
| per item | 0.07 / 0.07 ms, 7 KB | 0.06 / 0.06 ms, 5 KB | 0.10 / 0.10 ms, 17 KB | 0.09 / 0.10 ms, 16 KB |
| cpu slope vs H | 1.0x | 0.9x | 1.5x | 1.4x |

**H**: expansion written by hand; **F**: constexpr function call; **T-expr**: expression macro sqe!(x), 3 overloads; **T-raw**: raw-token macro sq!(x).

`-ftime-report`, T-expr at N=10000: total 1.39 s (parsing 0.8 s, lang. deferred 0.1 s, opt and generate 0.5 s); top timers: parser function body 0.3 s, integrated RA 0.1 s, constant expression evaluation 0.1 s, template instantiation 0.1 s, LRA non-specific 0.1 s.

`-ftime-report`, T-raw at N=10000: total 1.27 s (parsing 0.7 s, lang. deferred 0.1 s, opt and generate 0.5 s); top timers: parser function body 0.3 s, integrated RA 0.1 s, constant expression evaluation 0.1 s, template instantiation 0.1 s, LRA non-specific 0.1 s.

#### 3b. Receiver chains (N/10 sites, chains of 8)

Load average before the first compile: 2.0; range over this workload 2.0 to 2.0. Cells: wall / user+sys seconds, peak RSS.

| N | H | F | T |
|---:|---:|---:|---:|
| 100 | 0.01 / 0.01 s, 32 MB | 0.02 / 0.01 s, 32 MB | 0.36 / 0.35 s, 108 MB |
| 1000 | 0.02 / 0.02 s, 33 MB | 0.04 / 0.03 s, 39 MB | 0.39 / 0.38 s, 115 MB |
| 10000 | 0.08 / 0.07 s, 41 MB | 0.26 / 0.25 s, 59 MB | 0.64 / 0.63 s, 201 MB |
| per item | 0.01 / 0.01 ms, 1 KB | 0.02 / 0.02 ms, 2 KB | 0.03 / 0.03 ms, 10 KB |
| cpu slope vs H | 1.0x | 4.4x | 5.0x |

**H**: expansion written by hand; **F**: nested constexpr function calls; **T**: receiver chain (x+k).inc!() x8.

`-ftime-report`, T at N=10000: total 0.66 s (parsing 0.6 s, lang. deferred 0.1 s); top timers: parser function body 0.2 s, template instantiation 0.1 s, constant expression evaluation 0.1 s, parser inl. meth. body 0.1 s, preprocessing 0.1 s.

#### 3c. println! (N calls)

Compiler dc6917caf7d (`/opt/p3294/install-rel6`, same configuration as the default one), measured 2026-12-02 after
the other workloads. Load average before each measurement 0.9 to 3.4 (median of 5 runs; T at 10000 and T-cppsyn
of 3, T-cppsyn at 10000 one run). Every point was taken at load below 6 and redone if the load passed 8 during
it; see "Noise" below. Cells: wall / user+sys seconds, peak RSS.

| N | H | T | T-cppsyn | T-native-cppsyn | T-native-plain |
|---:|---:|---:|---:|---:|---:|
| 100 | 1.34 / 1.36 s, 192 MB | 1.74 / 1.76 s, 265 MB | 4.46 / 4.50 s, 463 MB | 1.27 / 1.31 s, 228 MB | 1.25 / 1.26 s, 226 MB |
| 1000 | 2.02 / 2.05 s, 263 MB | 6.60 / 6.70 s, 323 MB | 27.68 / 27.95 s, 449 MB | 2.23 / 2.27 s, 300 MB | 1.89 / 1.93 s, 295 MB |
| 10000 | 8.12 / 8.22 s, 368 MB | 63.14 / 63.07 s, 466 MB | 260.15 / 260.07 s*, 631 MB | 9.74 / 9.79 s, 407 MB | 8.92 / 8.81 s, 401 MB |
| per item | 0.68 / 0.69 ms, 12 KB | 6.28 / 6.26 ms, 16 KB | 25.83 / 25.79 ms, 21 KB | 0.83 / 0.84 ms, 12 KB | 0.78 / 0.76 ms, 12 KB |
| cpu slope vs H | 1.0x | 9.1x | 37.6x | 1.2x | 1.1x |

**H**: std::println as the macro would write it; **T**: println! (examples/println.cpp); **T-cppsyn**: the
cppsyn code of `native/println_dual.hpp` as a consteval macro; **T-native-cppsyn**: println! calling a native
function, the same cppsyn code compiled in the support library's run-time mode; **T-native-plain**: println!
calling a native function, plain C++ over the gtl::native C++ layer (`native/println_plain.cpp`).

- **Per call** (user+sys slope): native plain +0.08 ms over H, native cppsyn +0.15 ms, consteval +5.6 ms,
  consteval cppsyn +25.1 ms. The native macro's own work is within about 0.1 ms of the noise of H's slope; the
  consteval macro spends 70x (plain) to 40x (cppsyn) more on the same rewrite.
- **Fixed cost** (table 8): the native prelude (`<meta>`, `<print>`, the declarations) costs 0.74 s; the first
  call of println! adds 0.44 s whichever implementation runs it (1.18 s plain, 1.17 s cppsyn, 1.21 s consteval),
  which is the instantiation of `std::println`'s formatting code, not the macro. Loading the library is below
  the 10 ms resolution of `time`: dlopen (`RTLD_NOW | RTLD_LOCAL | RTLD_DEEPBIND`, as the compiler does) plus
  dlsym takes 0.5 ms for either library at load 2 and 0.9 ms at load 9, measured directly (a C program timing
  the two calls, median of 15 processes; it pulls in the fork's `libstdc++.so.6` and `libgcc_s`, since
  `cc1plus` links libstdc++ statically). The compiler loads the library at the first `native_call`, not at
  start-up. T-cppsyn's intercept includes `support/token_injection.hpp` (1.5 s).
- **Building the library** (once, not part of any compile above; `run.py` does it before timing; median of 5 at
  load 9): `println_plain.so` 1.2 s user+sys (1.7 s wall; C++17 `-O2`, 36 KB), `println_cppsyn.so` 7.3 s
  (7.9 s wall; `-std=c++26 -freflection -O2` over `support/token_injection.hpp`, 139 KB). At the per-call
  saving of 5.5 ms against the consteval macro, the plain library pays for its build after about 220 calls,
  the cppsyn one (against T-cppsyn, 25 ms saved per call) after about 300.
- **Where the time goes.** T: 91% constant evaluation (55 of 60 s at N = 10000). T-cppsyn: 96% (347 of 361 s;
  metalib's `code`, `token_source` and cppsyn's nodes are much heavier for the constant evaluator than the
  plain `std::string` / `token_sequence` code of T). Native: the profile is H's. At N = 10000, back to back
  under the same load, H spends 7.6 of 12.3 s in constant evaluation and T-native-plain 7.2 of 11.3 s: that is
  `std::println`'s consteval format-string check, which both have; the native call itself (the compiler's
  token handles, the library, building the result) is counted in the same timer and is too small to separate.
  GC memory per call: +14 KB over H (tokens and handles of the call).
- **Native call, instruction counts** (callgrind on the unstripped `cc1plus` of dc6917caf7d, slope between
  N = 100 and 1000): H 6.57 M instructions per call; T-native-plain +250 K (+3.8%), T-native-cppsyn +313 K
  (+4.8%). The timed slopes (+12%, +22%) are larger, so part of the timed difference is noise or memory
  effects. Of the plain variant's +250 K per call: the macro call 163 K, i.e. constant evaluation of the
  consteval wrapper and `<meta>`'s `native_call` 83 K, `native_call` itself 44 K (the library's own code 2.5 K;
  `seq_append_text` re-lexing the generated text 18 K; the token callbacks the rest), building the call 14 K
  and injecting the result 22 K; plus 66 K for `cp_parser_macro_call_p`, the test for `name!` that
  `-fproc-macro` runs about 270 times per `println!` line (any macro file pays it, T as well). The cppsyn
  library spends 102 K per call instead of 38 K: its own code 20 K, and 34 K in `token_spelling`, which
  copies (`xstrdup`) every spelling it hands out.
- **Correctness.** At N = 100 all five variants print the same output (`run.py --check`), and
  `native/println_cases.cpp` (the cases of `examples/println.cpp` plus escapes, a comma inside a call and a
  parenthesised comma expression) prints the same with all four implementations; the first six lines are
  identical to the output of `examples/println.cpp` itself.
- **Noise.** This machine is an i9-13900HX (8 performance and 16 efficiency cores; WSL sees 24 logical CPUs).
  While other agents' test suites ran, the same compile alternated between two speeds about 1.7x apart (for
  example 1.2 and 2.1 s for one TU in one series) without the load average showing it, presumably depending on
  the core type it ran on. A first pass at load 3-6 gave T-native-plain 12-30 s at N = 10000; all points here
  are from later passes with tight spreads (e.g. 8.6-9.2 s for that one).

`-ftime-report`, T at N=10000 (load 1.8): total 60.01 s (parsing 58.0 s, lang. deferred 0.3 s, opt and generate 1.7 s); top timers: constant expression evaluation 54.9 s, garbage collection 1.5 s, parser function body 1.1 s, template instantiation 0.4 s, integrated RA 0.3 s.

`-ftime-report`, T-cppsyn at N=10000 (load rose from 1.9 during the run; total 361 s against 260 s timed): total 360.58 s (parsing 356.7 s, lang. deferred 0.7 s, opt and generate 3.2 s); top timers: constant expression evaluation 347.1 s, garbage collection 6.8 s, parser function body 1.7 s, template instantiation 0.9 s, integrated RA 0.6 s.

`-ftime-report`, H at N=10000: total 12.27 s (parsing 8.6 s, lang. deferred 0.5 s, opt and generate 3.2 s); top timers: constant expression evaluation 7.5 s, integrated RA 0.7 s, template instantiation 0.5 s, parser function body 0.4 s, LRA non-specific 0.4 s.

`-ftime-report`, T-native-plain at N=10000: total 11.30 s (parsing 8.7 s, lang. deferred 0.4 s, opt and generate 2.2 s); top timers: constant expression evaluation 7.2 s, parser function body 0.6 s, template instantiation 0.5 s, integrated RA 0.4 s, garbage collection 0.3 s.

`-ftime-report`, T-native-cppsyn at N=10000: total 13.15 s (parsing 10.2 s, lang. deferred 0.5 s, opt and generate 2.5 s); top timers: constant expression evaluation 8.3 s, parser function body 0.7 s, template instantiation 0.6 s, integrated RA 0.5 s, garbage collection 0.4 s.

The three time reports were taken back to back at load 9-11, where this machine runs a compile about 1.4x slower
than in the timed runs (12.3 s for H against 8.2 s); compare them with each other, not with the table.

#### 4. Function template with a dependent macro call (N instantiations)

Load average before the first compile: 2.0; range over this workload 2.0 to 2.0. Cells: wall / user+sys seconds, peak RSS.

| N | H | T |
|---:|---:|---:|
| 100 | 0.04 / 0.04 s, 36 MB | 0.41 / 0.40 s, 113 MB |
| 1000 | 0.33 / 0.32 s, 63 MB | 0.72 / 0.71 s, 148 MB |
| 10000 | 3.34 / 3.35 s, 320 MB | 4.19 / 4.26 s, 464 MB |
| per item | 0.33 / 0.34 ms, 29 KB | 0.39 / 0.39 ms, 36 KB |
| cpu slope vs H | 1.0x | 1.2x |

**H**: template <class T> int dr(T t) { ... t.v ... }; **T**: same with t.getv!() (deferred region).

`-ftime-report`, T at N=10000: total 4.2 s (parsing 0.6 s, lang. deferred 0.6 s, opt and generate 2.9 s); top timers: template instantiation 0.6 s, integrated RA 0.5 s, LRA non-specific 0.3 s, rest of compilation 0.2 s, callgraph ipa passes 0.2 s.

#### 5. Token reflections: wrap N function bodies

Load average before the first compile: 3.8; range over this workload 1.9 to 3.8. Cells: wall / user+sys seconds, peak RSS.

| N | H | T-cb | T-dec |
|---:|---:|---:|---:|
| 100 | 0.07 / 0.06 s, 38 MB | 0.47 / 0.45 s, 139 MB | 0.49 / 0.51 s, 140 MB |
| 1000 | 0.73 / 0.64 s, 92 MB | 1.49 / 1.54 s, 241 MB | 1.94 / 1.97 s, 278 MB |
| 10000 | 7.70 / 7.76 s, 548 MB | 24.59 / 24.54 s, 954 MB | 18.12 / 18.19 s, 965 MB |
| per item | 0.77 / 0.79 ms, 52 KB | 2.57 / 2.56 ms, 81 KB | 1.80 / 1.80 ms, 78 KB |
| cpu slope vs H | 1.0x | 3.2x | 2.3x |

**H**: impl + counting wrapper by hand; **T-cb**: consteval block reads the body, injects a counting copy; **T-dec**: replacing decorator @logged (function_body_of).

`-ftime-report`, T-cb at N=10000: total 14.56 s (parsing 8.0 s, lang. deferred 0.1 s, opt and generate 6.5 s); top timers: constant expression evaluation 3.7 s, parser (global) 2.1 s, parser function body 1.5 s, integrated RA 1.2 s, LRA non-specific 0.7 s.

`-ftime-report`, T-dec at N=10000: total 17.28 s (parsing 7.8 s, lang. deferred 0.1 s, opt and generate 9.4 s); top timers: constant expression evaluation 4.3 s, parser function body 1.9 s, integrated RA 1.8 s, LRA non-specific 1.0 s, parser (global) 0.9 s.

#### 6. Variant of 40 alternatives, N visit sites with distinct lambdas

Load average before the first compile: 5.2; range over this workload 1.3 to 11.2. Cells: wall / user+sys seconds, peak RSS.

| N | H | P | T |
|---:|---:|---:|---:|
| 100 | 30.00 / 29.72 s, 727 MB | 4.21 / 4.23 s, 423 MB | 7.81 / 8.04 s, 382 MB |
| 1000 | 129.98 / 129.79 s, 7167 MB | 37.52 / 36.66 s, 2005 MB | 40.47 / 40.66 s, 1542 MB |
| 10000 | skipped | timeout | 365.19 / 364.54 s*, 13340 MB |
| per item | 111.09 / 111.19 ms, 7327 KB | 37.01 / 36.03 ms, 1800 KB | 36.08 / 35.99 ms, 1342 KB |
| cpu slope vs H | 1.0x | 0.3x | 0.3x |

**H**: std::visit; **P**: template for over the indices; **T**: injected switch (visit1).

`-ftime-report`, T at N=10000: total 292.44 s (parsing 111.2 s, lang. deferred 1.3 s, opt and generate 179.9 s); top timers: template instantiation 87.1 s, integrated RA 29.2 s, garbage collection 24.4 s, callgraph ipa passes 23.3 s, LRA non-specific 15.5 s.

#### 7. Derive-style hash (N classes in unordered_set)

Load average before the first compile: 1.6; range over this workload 1.6 to 2.5. Cells: wall / user+sys seconds, peak RSS.

| N | H | P | T | T-lib |
|---:|---:|---:|---:|---:|
| 100 | 6.39 / 6.60 s, 505 MB | 6.82 / 6.90 s, 490 MB | 7.30 / 7.57 s, 500 MB | 8.59 / 8.81 s, 663 MB |
| 1000 | 75.26 / 75.44 s, 4455 MB | 83.66 / 83.11 s, 4490 MB | 79.76 / 79.64 s, 4545 MB | 86.61 / 86.07 s, 4606 MB |
| 10000 | skipped | skipped | skipped | skipped |
| per item | 76.52 / 76.49 ms, 4495 KB | 85.38 / 84.68 ms, 4550 KB | 80.51 / 80.08 ms, 4603 KB | 86.69 / 85.84 ms, 4486 KB |
| cpu slope vs H | 1.0x | 1.1x | 1.0x | 1.1x |

**H**: explicit std::hash specialization per class; **P**: [[=hash_tag{}]] + generic specialization with template for; **T**: @hashable: annotate + hidden friend + generic specialization; **T-lib**: @gtl::hashable from support/token_injection.hpp.

`-ftime-report`, T at N=1000: total 75.3 s (parsing 11.3 s, lang. deferred 20.4 s, opt and generate 43.7 s); top timers: template instantiation 26.4 s, integrated RA 6.6 s, callgraph ipa passes 5.4 s, garbage collection 3.7 s, LRA non-specific 3.6 s.

`-ftime-report`, T-lib at N=1000: total 78.91 s (parsing 15.1 s, lang. deferred 20.6 s, opt and generate 43.2 s); top timers: template instantiation 26.3 s, integrated RA 6.5 s, callgraph ipa passes 5.4 s, garbage collection 4.3 s, constant expression evaluation 4.2 s.

#### 8. Fixed costs

| TU | wall | user+sys | max RSS | load before |
|---|---:|---:|---:|---:|
| empty TU, -std=c++26 | 0.01 s | 0.00 s | 29 MB | 1.6 |
| empty TU, all feature flags | 0.01 s | 0.01 s | 29 MB | 1.6 |
| #include <meta>, -freflection | 0.32 s | 0.33 s | 96 MB | 1.6 |
| #include <meta>, all feature flags | 0.37 s | 0.37 s | 110 MB | 1.6 |
| <print> <string> <unordered_set> <variant> <vector>, no reflection | 0.87 s | 0.87 s | 181 MB | 1.6 |
| #include <token_injection.hpp>, all flags | 1.88 s | 1.91 s | 316 MB | 1.7 |
| 3c, compiler dc6917caf7d, median of 10: | | | | |
| consteval println! (3c T prelude), one call | 1.21 s | 1.22 s | 218 MB | 1.2 |
| println! declared as a native macro, no call (3c T-native prelude) | 0.74 s | 0.75 s | 181 MB | 1.4 |
| the same, one call, println_plain.so | 1.19 s | 1.21 s | 219 MB | 1.4 |
| the same, one call, println_cppsyn.so | 1.17 s | 1.20 s | 219 MB | 1.3 |



## GCC vs Clang constant evaluator (2026-12-04)

How fast is the Clang port's constant evaluator (the bytecode interpreter) compared with GCC's, on the workload
where constant evaluation dominates: 3c `println!`, variants T (the consteval macro of `examples/println.cpp`)
and T-cppsyn (the cppsyn code of `native/println_dual.hpp` run by the constant evaluator).

**Result.** Per call (user+sys slope between N = 0 and N = 1000, fastest of 3 runs), Clang's bytecode interpreter
is **2.0x faster on T** (4.8 against 9.6 ms per call) and **3.0x faster on T-cppsyn** (11.7 against 35.6 ms),
with an assertions-enabled Clang against a release GCC. Constant evaluation is most of the time in both
compilers. Under heavy machine load, so absolute times are about 1.4-1.7x the quiet-machine figures above
(GCC T: 9.6 ms here against 5.6 ms on 12-02); compare the two compilers with each other.

| user+sys | GCC T | Clang T | GCC T-cppsyn | Clang T-cppsyn |
|---|---:|---:|---:|---:|
| N = 0, 3 runs | 1.32 / 2.85 / 2.93 s | 1.55 / 3.91 / 4.26 s | 2.81 / 5.67 / 6.20 s | 3.26 / 6.11 / 6.74 s |
| N = 1000, 3 runs | 10.90 / 12.46 / 22.45 s | 6.34 / 7.25 / 15.05 s | 38.44 / 47.87 / 75.53 s | 14.96 / 18.62 / 37.01 s |
| per call, min of 3 | **9.6 ms** | **4.8 ms** | **35.6 ms** | **11.7 ms** |
| per call, median of 3 | 9.6 ms | 3.3 ms | 42.2 ms | 12.5 ms |
| peak RSS at N = 1000 | 611 MB | 205 MB | 2128 MB | 271 MB |
| constant evaluation, one run at N = 1000 | 9.16 of 10.91 s (84%) | 4.56 of 7.08 s (64%) | 58.7 of 63.7 s (92%) | 50.4 of 56.3 s (90%) |
| ratio GCC / Clang, per call (min) | 2.0x | | 3.0x | |

- **Builds.** GCC: `/opt/p3294/install-bench/opt/gcc-token-injection/bin/g++` (mainline a35b6f74241, release
  checking, `-O2`, the compiler of the 12-02 results; `/opt/p3294/build` is unoptimized with extra checking and
  was not used). Clang: the verified snapshot of tag ti-t040 (`/opt/clang-ti/verified`, 6b15052552f7, clang
  24.0.0git): RelWithDebInfo (`-O2 -g`), **assertions on, shared libraries**, `CLANG_USE_EXPERIMENTAL_CONST_INTERP=ON`
  (the bytecode interpreter is the default evaluator). Assertions and shared-library calls make it somewhat
  slower than a release build would be, so the ratios understate Clang's speed, if anything.
- **Flags.** Both: `-std=c++26 -freflection -ftoken-injection -fproc-macro -I include -I native -fsyntax-only -w`.
  Clang adds `-nostdinc++ -isystem /opt/clang-ti/build/include/c++/v1 -isystem
  /opt/clang-ti/build/include/x86_64-unknown-linux-gnu/c++/v1`: libc++ from the upstream base build
  (300a2bcecfda), since the system libstdc++ (GCC 13) has no `<print>`. The Clang port's `<meta>` is a compiler
  header, so it works over libc++. GCC uses its own libstdc++. **The standard libraries differ**: the
  evaluators run different `std::string` / `std::vector` code, which is part of what is measured.
- **Source.** Generated by `gen.py` (`--n 0 50 200`, then 1000) with one edit applied to both compilers' source:
  libc++'s `std::to_string` is not `constexpr`, so `std::to_string(index)` (one call in `println!` of T, one in
  `println_dual.hpp` of T-cppsyn) is replaced by a five-line consteval/`METALIB_EVAL` `idx_str` that builds the
  decimal digits. Everything else is unchanged; both compilers accept the macro declaration
  (`consteval auto println(seq, seq args) -> seq`, called as `println!`) and interpolate only token sequences,
  so neither the new `consteval name!(...) = impl;` syntax nor the `reflect_constant` rule for `\( )` comes into
  it. T-cppsyn includes the current `support/token_injection.hpp` on both.
- **Breakdown.** GCC: `-ftime-report` (timer "constant expression evaluation"). Clang: `-ftime-trace` at
  granularity 0 (passed as `-Xclang -ftime-trace=FILE`, since the driver writes no trace under `-fsyntax-only`),
  the union of all `Evaluate*` events over `ExecuteCompiler`; nearly all of it is `EvaluateAsMandatedConstantExpr`
  (the macro calls). No instantiation or parsing events are nested inside the evaluation events, so the inclusive
  and exclusive figures are the same. The Clang T-cppsyn trace run took 56 s against 15-37 s timed (load 7.6;
  the trace itself or a slow core), so its share is more reliable than its absolute time.
- **Load and noise.** Other agents' builds were running: load average (30 logical CPUs visible to WSL) 4-27
  during the timed runs, 6-8 during the breakdowns. Runs were strictly one at a time, the two compilers
  interleaved (GCC, Clang, GCC, Clang for each N and repeat) so both saw the same load. Even so, the same compile
  varied up to 2.5x between repeats (the performance/efficiency core effect described in 3c "Noise"), which is
  why the fastest of 3 is the main estimator. The N = 50 and N = 200 points were also measured (3 runs each) but
  their spread (for example 1.3-2.9 s for GCC T at N = 0) is larger than the signal at those N, giving slopes
  of the wrong sign; they are not used.
- **Memory.** Under `-fsyntax-only` GCC's peak RSS grows by 0.44 MB per call for T and 1.86 MB for T-cppsyn
  (611 MB and 2.1 GB at N = 1000, against 323 / 449 MB with `-c` in the 3c table on 12-02), apparently because
  no garbage collection runs between function bodies when nothing is emitted. Clang grows by 37-39 KB per call.
  The memory figures are therefore not
  comparable with the 3c table.
- **Not checked.** Output (compile-only; nothing was linked or run). The Clang session reports an upstream
  bytecode-interpreter miscompile at t040 (`if (!p)` on a mutable global or `thread_local` `const T *p = nullptr`
  folded to true at CodeGen), which affects run-time output, not compile time.
- **Raw data.** `/opt/p3294/scratch/bench-cmp/` (`times.tsv` N = 0-200, `times1k.tsv` N = 1000, `tr/` and `tr1k/`
  time reports and traces, `run.sh`, `run1k.sh`, `summ.py`, `trace.py`).

## Method

- **Compiler.** Release build of mainline `token-injection` at `a35b6f74241` (GCC 17 trunk base,
  `--enable-checking=release`, `-O2`, installed with `make install-strip`):
  `/opt/p3294/install-bench/opt/gcc-token-injection/bin/g++`. The figures in the paper's Measurements section
  were taken with an unoptimized checking compiler and are several times slower than these.
- **Machine.** WSL2 (Ubuntu 24.04) on Windows 11, 24 logical CPUs and 47 GB given to WSL. Other agents' GCC
  builds and test suites were running during the measurements; the load average before the first compile of each
  workload (and its range) is printed above each table. Our compiles ran strictly one at a time. Wall time and
  user+sys CPU time are both reported; where they agree, the compile had a core to itself.
- **What is timed.** `g++ FLAGS -c -O0 file.cpp -o /dev/null` under `/usr/bin/time -f "%e %U %S %M"`: wall time,
  user+sys time and peak RSS (of the compiler proper, `cc1plus`), median of 3 runs (1 run where marked `*`, for
  compiles over 180 s). Compiles that take longer than 600 s are stopped and the larger N of that variant skipped.
- **Per item** is the slope between the two largest N measured, `(t(N2) - t(N1)) / (N2 - N1)`, in ms (wall /
  user+sys) and KB per item. It removes the fixed costs (headers, `<meta>`, flags) that differ between variants;
  those are in table 8. "cpu slope vs H" divides a variant's user+sys slope by H's.
- **Flags.** Each variant gets the smallest set it needs: H and F `-std=c++26`; P adds `-freflection`; T adds
  `-ftoken-injection` and, as needed, `-fproc-macro`, `-fdecorators`, `-ftoken-reflections`. H files do not
  include `<meta>`, P and T files do.
- **Correctness.** Every generated program prints a checksum; `run.py --check` links and runs each variant at the
  smallest N and requires all variants of a workload to print the same output.
- **Where the time goes.** `-ftime-report` once for the largest N of each T variant; the top phases are listed
  under each table, the full reports are in `results/timereport/`.

## Workloads

Each at N = 100, 1000, 10000. Variants: **H** hand-written C++ (what the generated code looks like), **F** a plain
function instead of a macro, **P** P2996 only (consteval, `define_static_array`, `template for`, splices),
**T** this fork.

1. **Accessors.** N structs with 4 fields, a getter and a setter each, every accessor called once.
   H by hand. P cannot create named members; the closest is a member template `get<I>()` returning
   `this->[: fields_of<S>[I] :]`. T-dec: replacing decorator `@accessors struct S { ... };` (returns the struct
   re-emitted with accessors). T-cb: a consteval block in the class that queues the accessors. A void decorator
   cannot do this: it runs on the completed class, which can then only receive hidden friends.
2. **Enum to string.** N `enum class` of 8 enumerators, each in its own namespace with its `to_string` found by
   argument-dependent lookup (with all N overloads of `to_string` in one scope, every call's overload resolution
   scans all of them, which made H and T-ns quadratic in a first version). H: a switch per enum. P: one function template with
   `template for` over `enumerators_of`. T-ns: a namespace-scope consteval block after each enum injects a
   non-template `to_string` with a switch. T-tmpl: one function template whose instantiation injects the switch.
3. **Macros.** (a) N calls `sq!(x + k)` of a raw-token macro, and `sqe!(x + k)` of an expression macro (3
   overloads), against the expansion written by hand (H) and a constexpr function (F); 100 calls per function.
   (b) N/10 receiver chains `(x + k).inc!().inc!()...` of length 8. (c) N calls of the Rust-style `println!`
   of `examples/println.cpp` (named arguments, string rewriting at compile time) against the `std::println` call
   it expands to. T-native: the same rewrite as a native function (spec 4.3), the native module
   `native/println_native.cppm` (`@std::meta::native_consteval_implementation`, reading the tokens with the
   `std::meta::native` queries); the program declares it with `native_consteval_as` and the macro returns its
   result. `run.py` builds the module file and the library (`-O2`) with `--cxx` before compiling anything; the
   program gets `-fnative-module-file=`, `-fnative-macro-lib=` and `-fnative-cache-path=native/cache`, so
   the code generated for the call is made by the first compile and found in the cache by the later ones (spec
   4.1). `--check` also compiles `native/println_cases.cpp` (the cases of `examples/println.cpp` plus escapes
   and nested commas) with both implementations and requires the same output.
4. **Templates.** `template <class T> int dr(T t) { int a = 1; return t.getv!() + a; }` instantiated with N
   distinct types `V<k>`: the dependent macro call makes the rest of the block a deferred region, parsed at each
   instantiation. H is the same template with `t.v`.
5. **Token reflections.** N functions `int f(int x, int y) { ... }`. T-dec: replacing decorator `@logged`
   that re-emits the body (`body_tokens_of(function_body_of(f))`) under a reserved name and defines `f` as a
   counting wrapper. T-cb: an undecorated function, then a consteval block that reads its body and injects a
   counting copy. H: impl and wrapper by hand.
6. **Variant visit.** `std::variant` of 40 alternatives, N call sites each visiting with its own lambda (N
   instantiations of the visit function, 40 lambda specializations each). H `std::visit`, P a `template for`
   over the indices, T the injected `switch` of the paper (`visit1`).
7. **Derive-style hash.** N classes, each used in a `std::unordered_set` and hashed once. H: explicit
   `std::hash` specialization per class. P: `[[=hash_tag{}]]` on each class and one generic constrained
   `std::hash<T>` that hashes the members with `template for`. T: `@hashable`, a void decorator that annotates
   the class (`std::meta::annotate`) and injects a hidden friend `hash`, plus one generic constrained
   `std::hash<T>` (the paper's design).
8. **Fixed costs.** Empty TUs: plain, with all feature flags, with `<meta>`, with the standard headers the
   workloads use. For 3c: the native prelude without a call (the native code is loaded at the first native
   call, not at start-up), with one call, and the consteval prelude with one call.

## Running it

Everything, from scratch, one compile at a time (sources, check, timings, time reports, tables; raw results are
copied to `bench/results/`):

```sh
bash bench/run_all.sh /tmp/bench --cxx "/opt/clang-ti/rel-assert/bin/clang++ --gcc-toolchain=/opt/clang-ti/toolchains/gcc17" \
  --ldflags=-Wl,-rpath,/opt/clang-ti/toolchains/gcc17/lib64
```

Step by step:

```sh
python3 bench/gen.py /tmp/bench                       # sources for N = 100, 1000, 10000
python3 bench/run.py /tmp/bench --check               # link and run at N = 100, compare outputs
python3 bench/run.py /tmp/bench                       # timings -> /tmp/bench/results.json
python3 bench/run.py /tmp/bench --time-report         # -ftime-report of the largest T cases
python3 bench/report.py /tmp/bench                    # Markdown tables
```

`run.py --cxx` selects the compiler (the default is the old GCC install; for the Clang fork give clang++ and
its `--gcc-toolchain`, and `--ldflags=` the run-time path of that toolchain's `lib64`), `--only w1_accessors ...` a
subset of workloads, `--variants T-native ...` a subset of variants, `--min-n` / `--max-n` a range of N,
`--redo` measures the selected files again, `--jobs` parallel compiles (default 1). The run-time path of
`--ldflags` defaults to the `lib64` next to `--cxx`. Workload 3c was measured with
`--cxx /opt/p3294/install-rel6/opt/gcc-token-injection/bin/g++` (dc6917caf7d, same configuration as the default
install; rows of `results.json` measured with it carry a `compiler` field). The default compiler (a35b6f74241)
also has the structured native interface (version 2) and compiles every 3c variant, the current
`support/token_injection.hpp` included; at N = 1000 its instruction counts are within 0.1% of dc6917caf7d's
(H 13.61 G against 13.62 G, T-native-plain 14.45 G against 14.46 G), so the choice does not change the 3c
numbers. `results/` holds the raw `results.json`, `timereport.json` and
the `-ftime-report` outputs of the run reported here.
