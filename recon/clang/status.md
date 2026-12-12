# Clang port: status

Current state only; earlier versions of this page are in git history. Rules and procedures:
`/opt/clang-ti/scratch/coord/INTEGRATION.md`. Tickets: `recon/clang/tickets.md` (live tickets, mirror of tk).
Behaviour: `recon/spec/behavior.md` only.

## Where it stands (2026-12-12)

- Latest tag and release: `ti-t216` = `b5fdfd057d85`. Fork branch token-injection 2a1356a6bdf7, release
  clang-ti-t216 (CI 48921590937 green), generative-cpp `CLANG_REF=ti-t216` (d3a36d0). Short chain: lit subset 6565/0,
  Windows package, short Windows smoke 49/0/1 (CMake example mingw and MSVC: build, run 12, no-op rebuild; clangd on
  the example 0 diagnostics; starter-native default preset). The fork also builds with assertions off (rel-noassert).
- Known failure: the cppsyn record repro (written native import).
- ti/main is ahead of the tag (7f1135c49525 on 2026-12-12): spec 2.7 complete-class contexts in is_well_formed, 16d
  static blocks, define_outside in local classes, decorator queued tokens before results, decorator exception note,
  macro step-1 lookup, 4.4 structural values by category, module expansion-statement crash fix. Next tag (t217) when
  the main session asks.
- Upstream tests failing on ti/main and left alone: `known-fail-filter.txt`; UPSTREAM-SEMA-24 (24 tests in Sema,
  SemaCXX, SemaTemplate). Full check-clang baseline postponed until the user says the fork is stabilizing.

## Speed (Linux WSL2, dev RelWithDebInfo -O2, shared libs, assertions, quiet machine)

angelscript bindings 40 / 80 / 512 classes: std injection 2.61 / 3.70 / 29.05 s, gtl 1.90 / 2.42 / 11.85 s,
native 1.73 / 2.04 / 7.30 s. Native call about 3 us per query, linear; injected-code parse about 1.9 us per token,
linear.
