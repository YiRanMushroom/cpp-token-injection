# Code generation in C++ with token injection

An experimental implementation of token-sequence code injection in a GCC trunk fork, built on top of C++26 reflection (P2996). The starting point is the WG21 paper P4380R1 "Token Sequence Injection"; the macro part deliberately departs from it, and several extensions are not in any paper.

This is a research prototype. Its purpose is to find out which designs can be made to work in a real compiler, what they cost, and where they break. It is not aimed at upstream GCC and nothing here is a finished proposal.

A draft write-up of the design, the experiments and the open problems is in [`paper/token-injection.tex`](paper/token-injection.tex).

## What it looks like

```cpp
#include <meta>

// A token sequence is a value. \(e) interpolates.
constexpr auto name = std::meta::id("get_", "x");
constexpr auto body = ^^{ return x; };

struct P {
    int x;
    consteval {
        std::meta::queue_injection(^^{ int \(name)() const { \(body) } });
    }
};

// A macro is an ordinary consteval function over token sequences.
consteval auto assert_eq(std::meta::token_sequence receiver,
                         std::meta::token_sequence args) -> std::meta::token_sequence
{
    auto parts = std::meta::split_commas(args);
    return ^^{ if (!((\(parts[0])) == (\(parts[1])))) fail(\(std::meta::str_lit(std::meta::source_text_of(args)))); };
}

void f(P p) { assert_eq!(p.get_x(), 1); }
```

## Status (2026-12-01)

"Verified" means the main session reran the test subset after the implementer reported; it does not mean the feature is complete. Every milestone has a list of known gaps in the GCC tree's `KNOWN_ISSUES.md`.

| Id | Feature | Flag | State |
|---|---|---|---|
| M1 | `^^{ ... }` literals, `\(e)` interpolation, equality, debug print | `-ftoken-injection` | merged, verified |
| M2 | `std::meta::token`, `token_sequence`, library API (`id`, `str_lit`, `tokenize`, `stringize`, queries), pack interpolation, `${e}` / `$name` | `-ftoken-injection` | merged, verified |
| M3 | `queue_injection(ts)` and `queue_injection(ns, ts)` in class, function and namespace scope | `-ftoken-injection` | merged, verified |
| M4 | Raw-token macros `name!(...)` in statement, declaration and expression position; `immediate_injection` | `-fproc-macro` | merged, verified |
| | Token sequence variables: `name!` expands a constant `token_sequence` | `-fproc-macro` | merged, verified |
| M5 | Builtin helpers `split_commas`, `source_text_of`, `macro_expansion_context` | `-fproc-macro` | merged, verified |
| M7 | Receiver form `expr.name!(...)` | `-fproc-macro` | merged, verified; members first, then raw-token macros; `expr.ns::name!()` |
| M8 | Expression macros selected by overload resolution (`macro_expr`), operator form, `name<targs>!(...)` | `-fproc-macro` | merged, verified |
| M6 | Injection inside templates, parsed at instantiation | `-ftoken-injection` | on a branch, verified (basic cases; packs, SFINAE and visibility rules open) |
| M10 | Declaration cloning (`declaration_of`, `forwarding_call_for`, ...) | `-ftoken-injection` | on a branch, verified |
| X1 | Token reflections: default arguments, default member initializers, function bodies, class definitions | `-ftoken-reflections` | on a branch, verified |
| X5 | Splicing constructors and destructors: `[:ctor:](args)`, `obj.[:dtor:]()` | `-fsplice-ctor-dtor` | on a branch, verified |
| X2 | `class(metafn) Name { }` | `-fmetaclass` | designed, not started |
| M9 | Annotation hooks (`on_complete`, `inject_members`, ...) | | on hold |
| X3 | Template queries (template parameters, requires-clauses) | | on hold; feasibility experiment done |
| X4 | Natively compiled metafunctions: `native_call(^^fn, ts)`, library named with `-fnative-macro-lib=`, CMake helper | `-fnative-call` | merged into the integration branch, verified on Linux and Windows hosts (CMake helper in `scripts/NativeMacros.cmake`) |

Mainline test subset at the last verified point (M1 to M5, M7, M8): 198 test files, 1484 passes, 0 failures. The `g++.dg/reflect` subset is unchanged from the baseline.

## Prebuilt compilers

The latest release is [snapshot-2026-12-02b](https://github.com/YiRanMushroom/cpp-token-injection/releases/tag/snapshot-2026-12-02b) (mainline `15b3dd23247`; it predates the decorator syntax `@metafn`, which replaced `class(metafn)` afterwards):

- `gcc-token-injection-15b3dd23247-x86_64-linux.tar.xz`: Linux x86_64, built on Ubuntu 24.04 (glibc 2.39). Run `bin/g++ ... -Wl,-rpath,<dir>/lib64`.
- `gcc-token-injection-15b3dd23247-x86_64-w64-mingw32-ucrt.zip`: Windows x86_64, runs on Windows and produces Windows programs linked against the UCRT. Unpack to a short directory such as `C:\gcc`: deep paths exceed the Windows 260-character path limit when the driver looks up the libstdc++ headers. Link with `-static`, or put `bin/` on `PATH`. No LTO, OpenMP or gdb.

Flags: `-std=c++26 -freflection -ftoken-injection -fproc-macro`, plus `-fmetaclass`, `-ftoken-reflections`, `-fsplice-ctor-dtor`, `-fnative-macro-lib=PATH` as needed.

`scripts/build-win.sh <gcc-source-dir>` rebuilds the Windows package on Linux (Canadian cross with binutils 2.47 and mingw-w64 v14.0.0, which needs `scripts/mingw-w64-stack_chk_guard-uintptr.patch` with this GCC).

## Repository layout

The GCC history is not in this repository. The compiler work lives in a local GCC tree and is exported here as patches.

| Path | Content |
|---|---|
| `paper/` | Draft write-up (LaTeX source) |
| `token-injection-plan.md` | The working plan (Chinese) |
| `recon/` | Reconnaissance and experiment reports. `milestones-r1.md` is the authoritative milestone list with every decision and its date |
| `tests-draft/` | Uncompiled dejagnu test drafts per milestone, written before the implementation; `INDEX.md` lists the open decision points |
| `gcc-patches/` | Patch series and combined diffs against GCC; see its README for what applies on what |

## Building

Base: `gcc-mirror/gcc` commit `871ec62eab32d9d079279b95aa308c837b3a3c95` (snapshot gcc-17-20261122).

```sh
git clone https://github.com/gcc-mirror/gcc.git && cd gcc
git checkout 871ec62eab32d9d079279b95aa308c837b3a3c95
git apply /path/to/gcc-patches/merged-mainline.diff
mkdir ../build && cd ../build
../gcc/configure --enable-languages=c++ --disable-bootstrap --disable-multilib \
    --enable-checking=yes,extra --disable-nls
make -j"$(nproc)"
make -C gcc check-g++ RUNTESTFLAGS="dg.exp=token-injection/*"
```

For a faster development build add `--disable-libsanitizer --disable-libgomp --disable-libitm --disable-libvtv --disable-libquadmath --disable-libssp --disable-lto CFLAGS="-O0 -g1" CXXFLAGS="-O0 -g1"`. `gperf` is needed to regenerate `gcc/cp/metafns.h`.

The branches for M6, M10, X1 and X5 are separate diffs in `gcc-patches/` and have not been merged with each other; they touch the same files and will conflict.

## Where it departs from P4380R1

- **Macros.** The paper has `__macro` declarations with typed parameters that bind parsed expressions. Here a macro is an ordinary consteval function taking two token sequences, `receiver` and `args`, and returning one; the compiler does not split or parse the arguments. Type-based selection is a separate mechanism (`macro_expr`).
- **`immediate_injection`.** Not in the paper: parses tokens at once during the evaluation of a consteval block, so later code in the same block sees the result.
- **Token reflections, constructor and destructor splices, `class(metafn)`.** Project extensions.
- **String concatenation.** Adjacent string tokens in an injected sequence are concatenated when parsed; the paper makes the cross-sequence case an error.

## References

- P2996, *Reflection for C++26*.
- P3294R2, Barry Revzin, Andrei Alexandrescu, Daveed Vandevoorde, *Code Injection with Token Sequences*, 2024.
- P4380R1, Barry Revzin, Daveed Vandevoorde, Andrei Alexandrescu, *Token Sequence Injection*, 2026.
- P0707R5, Herb Sutter, *Metaclass functions for generative C++*, 2024.
- P4395R0, *Reflecting Function Bodies*, 2026.
- The Rust Reference, *Procedural Macros*.

The two reflection fixes at the start of the patch series come from the `metalib` project.
