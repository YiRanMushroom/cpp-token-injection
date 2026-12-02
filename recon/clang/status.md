# Clang port: status

Last updated: 2026-12-02 (phase 0 in progress).

Plan: `recon/clang-port-plan.md` (v3). Architecture: `recon/clang/architecture.md`. C++26 milestone:
`recon/clang/c++26-milestone.md`. Spike write-ups: `recon/clang/spikes/`.

## Trees (WSL, `/opt/clang-ti/`)

| Path | What |
|---|---|
| `llvm-project/` | blob-less clone of upstream llvm-project; sparse: `llvm clang cmake third-party libcxx libcxxabi libunwind runtimes libc` (trunk needs `libc` for configuration). Base commit **`300a2bcecfda`** (2026-12-02 12:47 -0800, "[clang codegen] Add align attributes to inalloca arguments"), branch `upstream-base`, tag `ti-base-20261202`. Checked-out branch `token-injection` (integration). |
| `build/` | development build of `llvm-project/` (configuration below) |
| `wt-<name>/llvm-project`, `wt-<name>/build` | git worktrees and their builds. This layout (`<dir>/llvm-project` next to `<dir>/build`) keeps relative paths equal, so ccache hits across trees. |
| `clang-p2996/` | blob-less clone of `bloomberg/clang-p2996`, branch `p2996` at `562409c7942` (2026-11-02), sparse `clang libcxx`; reference only, not built |
| `ccache/` | ccache for all Clang trees (`ccache.conf`: 25 GB, `base_dir=/opt/clang-ti`, `hash_dir=false`, sloppiness for ctime/mtime/time macros/pch) |
| `tools/configure-dev.sh` | the development configuration |
| `tools/timed-build.sh` | `timed-build.sh <build-dir> <log-name> <targets...>`: ninja -j12 under `nice`, time and load to `logs/<log-name>.log` |
| `scratch/` | temporary files of agents |
| `logs/` | build and measurement logs |

## Branches

See `architecture.md` §9 for the layout. Current state:

| Branch | Worktree | Contents |
|---|---|---|
| `upstream-base` | `llvm-project` (detached at it, for measurements) | upstream trunk at the base commit |
| `r/integration` | — | upstream-base + merged R tickets (none yet) |
| `ti/t0-base` | `wt-infra` | diagnostic component, test directory, language and driver options (3 commits) |
| `ti/tests-gcc` | `wt-infra` | dg2lit.py + 466 converted tests (2 commits) |
| `token-injection` | — | integration: = `ti/tests-gcc` (8ede50215710) |
| `spike/s2`, `spike/effects`, `spike/class-mutation` | `wt-s2`, `wt-effects`, `wt-mut` | throwaway spikes |
| `ti/nat-hdr`, `ti/inf-skel`, `r/r1`, `r/r0` | `wt-w1` … `wt-w4` | workers' first tickets |

## Ticket team (from 2026-12-02 15:00)

- Ticket tree: `/opt/clang-ti/tickets/tree.json`, tool `/opt/clang-ti/tickets/tk` (atomic claims under a file lock,
  file-overlap check), mirror `recon/clang/tickets.md`. Worker brief: the shared notes folder,
  `clang-port-worker-brief.md`.
- Workers w1–w4 (opus, high effort), one worktree + build each (`/opt/clang-ti/wt-w<N>/`). First wave: w1 NAT-HDR
  (native interface headers), w2 INF-SKEL (T0 skeleton), w3 R1 (reflection representation), w4 R0 (builtin
  infrastructure).
- Load policy (user): greedy; limits are memory, disk, never piping a build into `head`.
- Rules: targeted tests per ticket; broad suites only at milestones, in the background; failures become tickets.

## WSL restart of 2026-12-02 ~14:50

Killed: main `clang-test-depends` (638/1027), `wt-infra` build (2511/3309), the spike builds, S4 trunk run. All
resumed after the restart (ninja incremental from ccache).

## Build configuration

`tools/configure-dev.sh <src> <build>`: Ninja; `LLVM_ENABLE_PROJECTS=clang`; runtimes `libcxx;libcxxabi;libunwind`;
X86 only; `RelWithDebInfo` with `-O2 -gline-tables-only` (line tables only, for symbolized backtraces) and
`LLVM_USE_SPLIT_DWARF=ON`; assertions on; `BUILD_SHARED_LIBS=ON`; host compiler clang-20 with lld-20 (`-fuse-ld=lld`,
`--gdb-index`); ccache launcher; `LLVM_PARALLEL_COMPILE_JOBS=12`, `LLVM_PARALLEL_LINK_JOBS=2`; optimized tablegen;
`CLANG_ENABLE_CIR=OFF` (trunk turns ClangIR on by default, which pulls in MLIR); static analyzer, ObjC rewriter,
benchmarks, examples, docs, zstd, libxml2, bindings off.

## Commands

```
# WSL
cd /opt/clang-ti
tools/configure-dev.sh /opt/clang-ti/llvm-project /opt/clang-ti/build    # once per build dir
CCACHE_DIR=/opt/clang-ti/ccache ninja -C build -j12 clang                # compiler
CCACHE_DIR=/opt/clang-ti/ccache ninja -C build -j12 clang-test-depends   # tools needed by lit
build/bin/llvm-lit -sv llvm-project/clang/test/TokenInjection            # our tests
CCACHE_DIR=/opt/clang-ti/ccache ninja -C build -j12 check-clang          # milestones only
```

## Measurements

| What | Value | Conditions |
|---|---|---|
| clone (blob-less, sparse) | clone 3 min 14 s, checkout 2 min 56 s; `.git` 2.3 GB, checkout 2.3 GB | |
| configure | 13 s | |
| cold `ninja clang` | **4,766 s wall**, CPU 23,935 s user + 996 s sys | -j12, nice, load average 35–45 (GCC test suites); ≈ 18–20 min on a quiet 24–30-CPU machine |
| largest job RSS | 1.2 GB | |
| build dir after `clang` | 1.9 GB | shared libs, split DWARF line tables |
| ccache after cold build | 0.6 GB | |
| incremental (Sema .cpp, Parse .cpp, Sema.h), link, check-clang, targeted lit | not yet measured | rerun after the restart |

## Done / verified / open / next

- Done: trees and configuration; cold build; spikes S3, S4 (system compilers), constexpr exceptions, C++26 milestone
  breakdown, dg2lit; T0 base commits (options, diagnostics, test dir); ticket tree; 4 workers started.
- Being verified: build of `ti/tests-gcc` + `clang/test/TokenInjection` lit run (resumed after the restart).
- Open: spikes S2, effects, S6, class mutation (finishing); S4 on trunk; incremental and check-clang measurements.
- Next: merge reviewed tickets; milestone test runs in the background.
