# Clang port: status

Current state only; earlier versions of this page are in git history. Rules and procedures:
`/opt/clang-ti/scratch/coord/INTEGRATION.md`. Tickets: `recon/clang/tickets.md` (live tickets, mirror of tk).
Behaviour: `recon/spec/behavior.md` only.

## Where it stands (2026-12-13)

- Latest tag and release: `ti-t218` = `62e3699aff57` (2 lands after t217: 12.5 decorators on member templates
  before the class head, 2.6 diagnostic). Fork branch token-injection 32b751caa750, release clang-ti-t218,
  generative-cpp `CLANG_REF=ti-t218` (8782a61); installed at `D:\gcpp-clang-win64-ucrt` (t217 kept as `.old-t217`).
  Short chain: lit subset 6791/0, Windows package, short Windows smoke 49/0/1 (CMake example mingw and MSVC: build,
  run 12, no-op rebuild; `import std.all` on the package's libc++; clangd on the example 0 diagnostics;
  starter-native default preset). Off-cost against t217 (user CPU best of 5, alternating, 1- and 5-minute load
  under 4): oc.cpp 1.42 -> 1.29 s, angelscript b40 6.94 -> 6.99 s (+0.7%).
- `ti-t217` = `1adb546b1578` (fork bddf8293d1f1, generative-cpp cf7e1d2), the tag before it, 50 lands after t216:
  spec sweep of all examples as lit tests; 3.7 macro calls in templates expand at the definition; 2.4 and
  2.6 rulings; `import std.all` (5.5); members_of lists using-declarations (5.4a) and macros; the gtl.native module;
  the MSVC `<sal.h>` macro `__in` no longer clashes with `<meta>` (found by the t217 smoke).
- Off-cost, t217 against t216 (user CPU best of 5, alternating, quiet): oc.cpp 1.40 -> 1.35 s, angelscript b40
  6.93 -> 6.93 s (ranges 6.93-7.03 / 6.93-7.14 s). `std.all` precompile: Linux dev 4.29 s user, Windows package
  4.05 s wall.
- Known failure: the cppsyn record repro (written native import).
- Next tag (t219) when the main session asks.
- Upstream tests failing on ti/main and left alone: `known-fail-filter.txt`; UPSTREAM-SEMA-24 (24 tests in Sema,
  SemaCXX, SemaTemplate; all pass with the classic evaluator, so ByteCode differences). Full check-clang baseline
  postponed until the user says the fork is stabilizing.

## Speed (Linux WSL2, dev RelWithDebInfo -O2, shared libs, assertions, quiet machine)

angelscript bindings 40 / 80 / 512 classes: std injection 2.61 / 3.70 / 29.05 s, gtl 1.90 / 2.42 / 11.85 s,
native 1.73 / 2.04 / 7.30 s. Native call about 3 us per query, linear; injected-code parse about 1.9 us per token,
linear.
