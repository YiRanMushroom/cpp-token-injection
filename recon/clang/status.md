# Clang port: status

Current state only; earlier versions of this page are in git history. Rules and procedures:
`/opt/clang-ti/scratch/coord/INTEGRATION.md`. Tickets: `recon/clang/tickets.md` (live tickets, mirror of tk).
Behaviour: `recon/spec/behavior.md` only.

## Where it stands (2026-12-13)

- Latest tag and release: `ti-t219` = `9c05e0cfe5b8` (14 lands after t218: operator lookup fix, decorator hooks
  saved in AST files, clang-format support for gcpp syntax, clangd work, native code in clangd, REVIEW-1213, the
  first Windows crash-dialog fix). Fork branch token-injection 7e9b6a639fb0, generative-cpp `CLANG_REF=ti-t219`
  (ddf74a7, which also makes release runs wait for each other); installed at `D:\gcpp-clang-win64-ucrt` (t218 kept
  as `.old-t218`). The Windows package now ships clang-format (with git-clang-format and the share/clang editor
  helpers). Short chain: lit subset 6810/0, short Windows smoke 49/0/1 (CMake example mingw and MSVC; `import
  std.all`; clang-format on ^^{ } and decorators, idempotent; clangd; starter-native). Off-cost against t218 (user
  CPU best of 5, alternating, 1- and 5-minute load under 4): oc.cpp 1.39 -> 1.35 s, angelscript b40 6.99 -> 6.93 s.
- `ti-t218` = `62e3699aff57` (fork 32b751caa750, generative-cpp 8782a61; release CI green).
- `ti-t217` = `1adb546b1578` (fork bddf8293d1f1, generative-cpp cf7e1d2; release CI green): the spec sweep, 3.7,
  `import std.all`, members_of using-declarations and macros. `std.all` precompile: Linux dev 4.29 s user, Windows
  package 4.05 s wall.
- Known failure: the cppsyn record repro (written native import).
- Next tag (t220, with the widened FIX-NATIVE-WIN-CRASH-DIALOG) when the main session asks.
- Upstream tests failing on ti/main and left alone: `known-fail-filter.txt`; UPSTREAM-SEMA-24 (24 tests in Sema,
  SemaCXX, SemaTemplate; all pass with the classic evaluator, so ByteCode differences). Full check-clang baseline
  postponed until the user says the fork is stabilizing.

## Speed (Linux WSL2, dev RelWithDebInfo -O2, shared libs, assertions, quiet machine)

angelscript bindings 40 / 80 / 512 classes: std injection 2.61 / 3.70 / 29.05 s, gtl 1.90 / 2.42 / 11.85 s,
native 1.73 / 2.04 / 7.30 s. Native call about 3 us per query, linear; injected-code parse about 1.9 us per token,
linear.
