# Clang port: status

Current state only; earlier versions of this page are in git history. Rules and procedures:
`/opt/clang-ti/scratch/coord/INTEGRATION.md`. Tickets: `recon/clang/tickets.md` (live tickets, mirror of tk).
Behaviour: `recon/spec/behavior.md` only.

## Where it stands (2026-12-13)

- Latest tag and release: `ti-t224` = `57c02663cc02` (2 lands after t223, TOOL-PACKAGE-UPGRADE: installing a new
  package over an old one makes CMake projects rebuild and clangd drop its module cache; a native module built by
  another version gives an error; a fast version check in the CMake package). Fork branch token-injection
  1116e57687cb, generative-cpp `CLANG_REF=ti-t224` (750d753); installed at `D:\gcpp-clang-win64-ucrt` (t223 kept
  as `.old-t223`). Short chain: lit subset 6821/0, short Windows smoke 49/0/1 with every section passing (the new
  package-upgrade section skips until the installed package has the fix: first real run t225). Off-cost against
  t223 (user CPU best of 5, alternating, quiet): oc.cpp 1.31 -> 1.30 s; angelscript b40 6.72 -> 6.89 s best, but
  the 5-run ranges overlap (6.72-6.98 / 6.89-6.94 s; medians 6.87 / 6.91 s), so no regression.
- `ti-t223` = `a94be06b27bd` (fork 8cd89702a72a, generative-cpp e846706): clang-format `template for` and splices;
  clangd hints and hover on macro calls.
- `ti-t222` = `00c3a8f1eb57` (fork bf57c98ab0d0, generative-cpp d411085, release CI green): split_commas and
  list_builder in gtl; nested macro calls reuse their expansion.
- `ti-t221` = `0a66a48cdb33` (fork ce3deddbda8e, generative-cpp e4151ed, release CI green): native code builds with
  the static MSVC runtime /MT and /MTd; decorators at statement places.
- `ti-t220` = `7503c3cc2d8d` (fork 2009caf3484c, generative-cpp 79c1f65): a crash, abort() or assert() in native
  code on Windows ends the compile with an error instead of a dialog.
- `ti-t219` = `9c05e0cfe5b8` (fork 7e9b6a639fb0, generative-cpp ddf74a7): clang-format in the Windows package, release
  runs wait for each other (concurrency group). Its native crash cases fail (exit 3; assert() hangs on a dialog).
- `ti-t218` = `62e3699aff57` (fork 32b751caa750, generative-cpp 8782a61; release CI green).
- `ti-t217` = `1adb546b1578` (fork bddf8293d1f1, generative-cpp cf7e1d2; release CI green): the spec sweep, 3.7,
  `import std.all`, members_of using-declarations and macros. `std.all` precompile: Linux dev 4.29 s user, Windows
  package 4.05 s wall.
- Known failure: the cppsyn record repro (written native import).
- Next tag (t225) when the main session asks.
- Upstream tests failing on ti/main and left alone: `known-fail-filter.txt`; UPSTREAM-SEMA-24 (24 tests in Sema,
  SemaCXX, SemaTemplate; all pass with the classic evaluator, so ByteCode differences). Full check-clang baseline
  postponed until the user says the fork is stabilizing.

## Speed (Linux WSL2, dev RelWithDebInfo -O2, shared libs, assertions, quiet machine)

angelscript bindings 40 / 80 / 512 classes: std injection 2.61 / 3.70 / 29.05 s, gtl 1.90 / 2.42 / 11.85 s,
native 1.73 / 2.04 / 7.30 s. Native call about 3 us per query, linear; injected-code parse about 1.9 us per token,
linear.
