# Clang port: status

Current state only; earlier versions of this page are in git history. Rules and procedures:
`/opt/clang-ti/scratch/coord/INTEGRATION.md`. Tickets: `recon/clang/tickets.md` (live tickets, mirror of tk).
Behaviour: `recon/spec/behavior.md` only.

## Where it stands (2026-12-14)

- Latest tag: `ti-t225` = `f26e1c22193f` (23 lands after t224): the front-end and native review fixes (front-end
  batches 1-2, native batches 1-11), SPEC-SOURCE-LOCATION, string literals join across insertion and
  is_well_formed gives back depends_on and __COUNTER__, SPEC-TEMPLATE-REREAD step 1 (`-fexperimental-macro-support`),
  the glad import_c_macros fixes, gtl modules gtl.map/hash_map/wire/preprocessor, and gtl names clear of MSVC sal.h
  and MinGW macros. Fork branch token-injection 1bb310bcecea, generative-cpp `CLANG_REF=ti-t225` (739e02a); release
  CI 49402213119 smoke-tests both packages before it releases. Short chain: lit subset 6854/0, the timing-sensitive
  tests serially 22/22; local Windows smoke: smoke-win 50/0/1, package sections 10/10 including the first real
  package-upgrade run over t224. The first cut at c54041a1ff2e failed that smoke (gtl/tokens: `__out` is a sal.h
  macro; floating std::from_chars missing in the package's libc++), so the chain now also runs a MinGW sweep of every
  test module. Off-cost against t224 (user CPU best of 5, alternating, quiet): oc.cpp 1.40 -> 1.40 s, b40 7.43 ->
  7.55 s (+1.6%).
- `ti-t224` = `57c02663cc02` (fork 1116e57687cb, generative-cpp 750d753, release CI green): installing a new
  package over an old one rebuilds CMake projects and clangd's module cache.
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
