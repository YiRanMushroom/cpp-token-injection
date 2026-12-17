---
name: gcpp-measure
description: How to measure and report compile-time speed on the gcpp Clang fork. Use before taking any timing, profiling a slow case, or putting a number in a message or the spec.
---

# Measuring speed on the gcpp fork

- Time directly: user CPU and wall time, `ti-bestof N CMD...` (best and median of N runs). For where the time
  goes: `-ftime-trace`, `-fconsteval-profile`, `perf`.
- callgrind/valgrind only on small inputs: a run that finishes in about 2 minutes (oc.cpp, the 40-class binding,
  a reduced case), one at a time. Never on the 512-class benchmark or a lit set.
- A number that will be reported as a result needs a quiet machine: ask the integrator for a quiet window
  (load < 4, no build). A number taken under load is a rough guide only; say so.
- Every number states platform and build, for example "Linux WSL2, dev RelWithDebInfo -O2, shared libs,
  assertions, quiet, best of 5".
- Off-cost (has the fork become slower for code without our features) is checked once per tag by the integrator
  (`ti-offcost`), not per land.
- Never bisect lands or tags to find a slowdown or a failure unless every other method has been tried (quiet
  re-time with alternating pairs, reading the suspect diffs, profiling, a reduced case); ask main first (user,
  2026-12-17). A slowdown that holds on a quiet machine becomes a ticket to look at later.
- Compare against the same build configuration only. When two ranges overlap, there is no difference to report.
- For scaling, measure at N and 4N (or more points) and say whether it is linear; quadratic behavior is a bug to fix.
