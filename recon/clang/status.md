# Clang port: status

Current state only; earlier versions of this page are in git history. Rules and procedures:
`/opt/clang-ti/scratch/coord/INTEGRATION.md`. Tickets: `recon/clang/tickets.md` (live tickets, mirror of tk).
Behaviour: `recon/spec/behavior.md` only.

## Where it stands (2026-12-13)

- Latest tag and release: `ti-t221` = `0a66a48cdb33` (12 lands after t220: native code builds with the static MSVC
  runtime /MT and /MTd; decorators and replacing tokens at statement places, also at instantiation; extract fixes
  for member pointers; meta builtin kind arguments checked). Fork branch token-injection ce3deddbda8e,
  generative-cpp `CLANG_REF=ti-t221` (e4151ed); installed at `D:\gcpp-clang-win64-ucrt` (t220 kept as `.old-t220`).
  Short chain: lit subset 6816/0, short Windows smoke 49/0/1 (CMake example mingw and MSVC; `import std.all`;
  clang-format; clangd; starter-native default, /MT and /MTd; native crash cases: null write, abort(), assert()
  give exit 1 "clang frontend command failed", clangd no hang). Off-cost against t220 (user CPU best of 5,
  alternating, quiet): oc.cpp 1.66 -> 1.58 s, angelscript b40 8.01 -> 8.06 s (both tags ~8 s that night instead of
  the usual 6.9 s: background load in WSL).
- `ti-t220` = `7503c3cc2d8d` (fork 2009caf3484c, generative-cpp 79c1f65): a crash, abort() or assert() in native
  code on Windows ends the compile with an error instead of a dialog.
- `ti-t219` = `9c05e0cfe5b8` (fork 7e9b6a639fb0, generative-cpp ddf74a7): clang-format in the Windows package, release
  runs wait for each other (concurrency group). Its native crash cases fail (exit 3; assert() hangs on a dialog).
- `ti-t218` = `62e3699aff57` (fork 32b751caa750, generative-cpp 8782a61; release CI green).
- `ti-t217` = `1adb546b1578` (fork bddf8293d1f1, generative-cpp cf7e1d2; release CI green): the spec sweep, 3.7,
  `import std.all`, members_of using-declarations and macros. `std.all` precompile: Linux dev 4.29 s user, Windows
  package 4.05 s wall.
- Known failure: the cppsyn record repro (written native import).
- Next tag (t222) when the main session asks.
- Upstream tests failing on ti/main and left alone: `known-fail-filter.txt`; UPSTREAM-SEMA-24 (24 tests in Sema,
  SemaCXX, SemaTemplate; all pass with the classic evaluator, so ByteCode differences). Full check-clang baseline
  postponed until the user says the fork is stabilizing.

## Speed (Linux WSL2, dev RelWithDebInfo -O2, shared libs, assertions, quiet machine)

angelscript bindings 40 / 80 / 512 classes: std injection 2.61 / 3.70 / 29.05 s, gtl 1.90 / 2.42 / 11.85 s,
native 1.73 / 2.04 / 7.30 s. Native call about 3 us per query, linear; injected-code parse about 1.9 us per token,
linear.
