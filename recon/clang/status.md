# Clang port: status

Current state only; earlier versions of this page are in git history. Rules and procedures:
`/opt/clang-ti/scratch/coord/INTEGRATION.md`. Tickets: `recon/clang/tickets.md` (live tickets, mirror of tk).
Behaviour: `recon/spec/behavior.md` only.

## Where it stands (2026-12-16)

- Latest tag: `ti-t233` = `8c1df2414fbc` (11 lands after t232): CMake import std before CMake 4.5 (the toolchain file
  adds gcpp's options after project()'s compiler checks, also for the MSVC ABI), Qt6::Core and other imported targets in
  target_native_link_libraries (examples/qt-native-meta), native values of templates kept in module files (once per
  template across importers), FIX-NATIVE-1-IMPORT-BOTH, front-end review round 2 batch 1, Windows release ccache.
  Fork token-injection de58afc3b49f, generative-cpp `CLANG_REF=ti-t233` (1b3a531). TAGGED, NOT RELEASED: release CI 49963147527 failed the Windows build
  (clang/lib/Sema/NativeQuiet.cpp: missing #include <initializer_list>, hidden by the precompiled header until the
  Windows build used ccache with PCH off); the fix goes into t234; D: stays on t232.
  Short chain (first with the review round 2 tools): lit subset 8674/0 (with the fork's own tests), serial 22/22,
  ClangdTests 1520/1520 + clangd lit 18/18, fork unit-test cases 30/30, MinGW sweep 0 MinGW-only (both-target list 30:
  2 new, both expected); check-matrix.sh 20/20; local Windows smoke: smoke-win 59/0/1, package sections 11/0/1 skipped
  (/MT), incl. toolchain-oldcmake-{mingw,msvc} (CMake 3.31.1). Off-cost against t232 (Linux WSL2, dev RelWithDebInfo
  -O2, shared libs, assertions; user CPU best of 5) on a LOADED machine (load 13-19, two windows failed; main: timed
  anyway): oc.cpp 5.83 -> 5.83 s, b40 11.14 -> 11.03 s, oc.mod-iface 5.51 -> 5.66 s (+2.7%, ranges overlap), the rest
  equal or faster; no regression.
- `ti-t232` = `5888930ba284` (3 lands after t231): CMake import std with the toolchain files (std units
  get no native version), FIX-UPGRADE-STALE-BMI (native compiles no longer read the program's BMIs from CMake's
  module maps after an upgrade or reconfigure), lazy reading of imported classes with bases (an empty importer of
  a module with <vector>: 200 declarations, was 1921). Known issue: CMake 3.31 import std on Windows still fails
  (CMake's std module lacks gcpp's options); fixed for t233 by 9487a3186243. Fork token-injection d9928bd2e263,
  generative-cpp `CLANG_REF=ti-t232` (0fb3323), release CI 49869136823. Short chain: lit subset 8656/0, serial 22/22,
  clangd tests 18/18 + 18/18, MinGW sweep 0 MinGW-only; check-matrix.sh 18/18 (import-std, upgrade rows); Windows
  smoke: smoke-win 59/0/1, package sections 9/0/1 skipped; Windows in-place upgrade t230 -> t232 of a copy of main's
  vk/cmp/mod (variant B): rebuilt 47 steps, programs run. Installed on D: (.old-t230). Off-cost against t231 (Linux
  WSL2, dev RelWithDebInfo -O2, shared libs, assertions; user CPU best of 5, quiet), 2 runs: oc.cpp 1.29 -> 1.33 /
  1.29 -> 1.34 s (ranges overlap), b40 7.72 -> 7.68 / 7.49 -> 7.42 s; module importers 2-5x faster (b40 empty 0.03 ->
  0.01 s).
- `ti-t231` = `8ac2f598a344`: superseded by ti-t232; no packages (release CI 49847048329 failed twice at apt on a commit
  before the apt retry, generative-cpp 12935a9; the last attempt cancelled, main 2026-12-16).
- `ti-t231` = `8ac2f598a344` (4 lands after t230): display_string_of prints qualifiers on interpolated
  types and calling conventions so the string parses back; the char_traits fast path covers fills and copies into
  fresh string storage (2 MB string in a constant 1.57 -> 0.29 s; native return of 2 MB under GCC 13 libstdc++
  1.46 -> 0.32 s); build-win.sh CCACHE. Fork branch token-injection 86061f68de91, generative-cpp `CLANG_REF=ti-t231`
  (535d64a), release CI 49847048329 (the first with the ccache; it fills the cache). Short chain: lit subset 8654/0
  (now with 28 Sema constant-evaluation tests), serial 22/22, clangd tests 18/18 + 18/18, MinGW sweep 0 MinGW-only;
  check-matrix.sh 14/14; local Windows smoke (parallel quick, 381 s): smoke-win 59/0/1, package sections 9/0/1 skipped
  (/MT). Off-cost against t230 (Linux WSL2, dev RelWithDebInfo -O2, shared libs, assertions; user CPU best of 5,
  quiet): oc.cpp 1.31 -> 1.31 s, b40 7.68 -> 7.71 s; module versions: oc interface 1.67 -> 1.60 s, b40 interface
  8.34 -> 8.24 s, importers 0.01-0.07 s both.
- `ti-t230` = `0322f70bcc8f` (12 lands after t229): native modules request their execution policy
  (request_execution_policy, -fnative-calls-override, per-call mode), call state restored after each native call,
  template-once native calls (4.3), text_origin for tokenize (1.3), identifier_of at constant cost, the char_traits
  fast path back on, native-bug sweep (action options, runtime lifetime, -fvisibility, exit() in a call); t229's
  cross shared-imported known issue fixed. Fork branch token-injection 7976aff9a3d8, generative-cpp
  `CLANG_REF=ti-t230` (0c8776a), release CI 49733900908. Short chain: lit subset 8623/0, serial 22/22, clangd tests
  18/18 + 18/18, MinGW sweep 0 MinGW-only; check-matrix.sh 14/14; local Windows smoke: smoke-win 59/0/1, package
  sections 11/11; main's JNI study with jreflect requesting isolated, no -fnative-calls option: builds and runs, the
  JVM in clang-native-helper. Off-cost against t229 (Linux WSL2, dev RelWithDebInfo -O2, shared libs, assertions; user
  CPU best of 5, quiet), 3 runs: oc.cpp 1.31 -> 1.35 / 1.32 -> 1.31 s, b40 7.47 -> 7.60 / 7.56 -> 7.51 s (one oc run
  without overlap, the others within noise).
- `ti-t229` = `ce2fede43239` (25 lands after t228): spec 16e queries (is_constexpr, linkage_name_of,
  declared_type_of, ...), keywords as macro names (3.1), meta-exception where() (2.1), -Wgcpp-hidden-by-added-member,
  the CMake toolchain file gcpp-toolchain.cmake (4.6), faster native calls (no failed PCH compile; bulk string
  copies), large zero-filled arrays, native cache lock wait, Windows native faults reported as an error; t228's
  fld<T>!() known issue fixed. Known issues: string-heavy constant evaluation slower than t228 (char_traits fast
  path off; back on in t230), SHARED IMPORTED in a mingw cross build (IMPORTED_IMPLIB). Fork branch
  token-injection 7cfcd3c183a7, generative-cpp `CLANG_REF=ti-t229` (f311236), release CI 49711437841 green, installed on D: (t228 kept as .old-t228). Short chain:
  lit subset 8606/0 (now with CodeGenCXX and a CodeGen sample), serial 22/22, clangd tests 18/18 + 17/17, MinGW
  sweep 0 MinGW-only (96 tests; the sweep now skips tests lit never runs on Windows); check-matrix.sh 13/14 (cross
  shared-imported, the known issue); local Windows smoke: smoke-win 59/0/1, package sections 11/11 (crash-cases now
  expect the native-crash error, generative-cpp 0418e27). Off-cost against t228 (Linux WSL2, dev RelWithDebInfo -O2,
  shared libs, assertions; user CPU best of 5, quiet): oc.cpp 1.41 -> 1.37 s, b40 7.41 -> 7.85 s (+5.9%, ranges
  7.41-7.69 / 7.85-8.91; quieter t230-check runs put t229 within noise).
- `ti-t228` = `e87f69294540` (15 lands after t227): both packages ship libclang (Windows zip +35 MB);
  clangd works inside re-read bodies and static blocks; per-statement pack rewrite; behavior changes:
  RESTRICTIVE-OPERATORS-ONLY-WAIT (only operator expressions wait by default), injected member bodies read at use.
  Known issue: under -fexperimental-macro-support `fld<T>!()` is wrongly rejected (clang-fe fixing). Fork branch
  token-injection 35dcd3076745, generative-cpp `CLANG_REF=ti-t228` (80a8b7e), release CI 49619686250 green, installed on D: (t227 kept as .old-t227). Short chain:
  lit subset 7272/0 (now with clang/test/Index), serial 22/22, the fork's clangd tests (ClangdTests 18/18, clangd lit
  15/15), MinGW sweep 0 MinGW-only; check-matrix.sh 12/12; local Windows smoke: smoke-win 58/0/1, package sections
  11/11 (new: libclang embedding). Off-cost against t227 (Linux WSL2, dev RelWithDebInfo -O2, shared libs,
  assertions; user CPU best of 5, quiet): oc.cpp 1.44 -> 1.49 s (+3.5%, 5-run ranges overlap 1.44-1.63 /
  1.49-1.62, so no regression), b40 7.61 -> 7.37 s.
- `ti-t227` = `4434695d1ecc` (12 lands after t226; carries t226's changes, t226 was never released):
  clang emits the typeinfo of `_Float16` and `__ibm128` where used, so mingw native libraries crossing `_Float16`
  link; decl_of and SPEC-REPLACE-SPEC-FORMS, is_well_formed in decorators, decorators on partial specializations,
  R7/R8 (gcpp-test-depends; stale generated headers removed at configure), B25, R6/N5, wider _BitInt on the wire,
  libclang exports the native host. Fork branch token-injection 4634a742a0c8, generative-cpp `CLANG_REF=ti-t227`
  (84a7efe), release CI 49594352448 green, installed on D: (t225 kept as .old-t225). Short chain: lit subset 6886/0, serial 22/22, MinGW sweep 0 MinGW-only;
  check-matrix.sh 12/12; local Windows smoke: smoke-win 58/0/1, package sections 10/10. Off-cost against t226
  (Linux WSL2, dev RelWithDebInfo -O2, shared libs, assertions; user CPU best of 5, quiet): oc.cpp 1.27 -> 1.30 s
  (+2.4%, 5-run ranges overlap: 1.27-1.39 / 1.30-1.37, so no regression), b40 7.05 -> 6.95 s.
- `ti-t226` = `84585be47b21`, tagged, not released (CI gate: _Float16 mingw; release CI 49481363156
  failed its Windows smoke on raw-memory.cpp, so no GitHub release; D: stays on t225). 38 lands after t225: SPEC-TEMPLATE-REREAD (function, class, member,
  lambda and pack bodies read per instantiation), `-frelaxed-dependent-names`, receiver calls do ADL through the
  receiver only (spec 3.5: `p.only!(other::A{})` no longer finds a macro of `other`), every arithmetic type crosses
  native calls exactly, diagnostics carry local stable IDs (a new diagnostic rebuilds about 50 objects, not about
  1900), the native host comes from the executable (N4), native options read by the driver table, gtl modules import
  each other. Fork branch token-injection 4a316a95dcab, generative-cpp `CLANG_REF=ti-t226` (64fe2ea). Short chain: lit subset 6879/0, serial 22/22, MinGW sweep 0 MinGW-only errors; check-matrix.sh 12/12;
  local Windows smoke: package sections 10/10, smoke-win 57/1. The blocker: on mingw a native library whose calls
  cross a `_Float16` value does not link (typeinfo for `_Float16` missing from the mingw runtime); t227 carries the fix. The
  default native cache directory is now `gcpp-native` (first compile after upgrading is cold); Windows child
  processes inherit only their own std handles. The first cut at 6b255c325a81 failed that smoke (MSVC native
  libraries needed `__fixunssfti`; fixed by 84585be47b21 with a Linux test). Off-cost against t225 (user CPU best of
  5, quiet): oc.cpp 1.53 -> 1.52 s, b40 8.44 -> 7.99 s.
- Latest release: `ti-t225` = `f26e1c22193f` (fork 1bb310bcecea, generative-cpp 739e02a, release CI green; installed on D:): the front-end and native
  review fixes, SPEC-TEMPLATE-REREAD step 1, string literals join across insertion.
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
