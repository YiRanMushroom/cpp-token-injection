# Compile-time benchmark

How much compile time do the features of this fork cost, compared with writing the same code by hand and with
what P2996 alone can do?

RESULTS_PLACEHOLDER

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
  `-ftoken-injection` and, as needed, `-fproc-macro`, `-fmetaclass`, `-ftoken-reflections`. H files do not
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
   it expands to.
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
   `std::hash<T>` (the paper's design). T-lib: the same with `@ti::hashable` from `support/token_injection.hpp`.
8. **Fixed costs.** Empty TUs: plain, with all feature flags, with `<meta>`, with the standard headers the
   workloads use, with `support/token_injection.hpp`.

## Running it

Everything, from scratch, one compile at a time (sources, check, timings, time reports, tables; raw results are
copied to `bench/results/`):

```sh
bash bench/run_all.sh /opt/p3294/scratch/bench/gen   # [--cxx /path/to/g++] to use another compiler
```

Step by step:

```sh
python3 bench/gen.py /tmp/bench                       # sources for N = 100, 1000, 10000
python3 bench/run.py /tmp/bench --check               # link and run at N = 100, compare outputs
python3 bench/run.py /tmp/bench                       # timings -> /tmp/bench/results.json
python3 bench/run.py /tmp/bench --time-report         # -ftime-report of the largest T cases
python3 bench/report.py /tmp/bench                    # Markdown tables
```

`run.py --cxx` selects another compiler (default: the release install above), `--only w1_accessors ...` a
subset, `--jobs` parallel compiles (default 1). `results/` holds the raw `results.json`, `timereport.json` and
the `-ftime-report` outputs of the run reported here.
