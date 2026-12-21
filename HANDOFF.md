# Handoff: where things are and how to run them

For a person or an agent taking this project over, with or without the tools used so far. Everything needed to
find, build, test and release the project is named here. Commands marked (Windows) run in PowerShell, (WSL) in the
WSL distribution as root, (Git Bash) in Git Bash on Windows.

Contents: 1 the project, 2 where things are, 3 try it, 4 the WSL side, 5 build and test the compiler, 6 land a
change, 7 release, 8 the source code, 9 rules for decisions, 10 state and next steps, 11 what exists only on this
machine, 12 setting up another machine, 13 pitfalls.

## 1. The project

gcpp (Generative C++) is a Clang fork. On top of C++26 reflection (P2996) it adds token injection (`^^{ ... }`,
`\(x)`), macros (`name!(...)`), decorators (`@name`), `consteval { }` blocks, native code that runs at compile time,
a generated-source view with clangd support, and the `gtl` library.

It has two modes. The default (strict) mode is the one being developed. The permissive mode
(`-fexperimental-macro-support`) is frozen: it stays as it is and its tests keep passing.

There are four repositories:

| Repository (GitHub, `YiRanMushroom/...`) | Visibility | Content | Local copy |
|---|---|---|---|
| `cpp-token-injection` | public | this one: spec, guide, examples, paper, notes | `E:\code\C++\P3294` |
| `clang-token-injection` | public | the compiler; branch `token-injection`, tags `ti-tNNN` | WSL `/opt/clang-ti/llvm-project` |
| `generative-cpp` | public | release builds (GitHub Actions), smoke tests, releases `clang-ti-tNNN` | `E:\code\C++\generative-cpp` |
| `gcpp-infra` | private | the `ti-*` tools, release scripts, tickets | WSL `/opt/clang-ti`, git directory `infra.git` |

## 2. Where things are

On Windows:

| What | Where |
|---|---|
| Language rules, the only source of behavior | `recon/spec/archive/behavior-restrictive.md` (strict mode, despite the folder's name) |
| Frozen spec of the permissive mode | `recon/spec/behavior.md` |
| Rules for every change | `CLAUDE.md` (plain text, useful without any agent) |
| How each job is done | `.claude/skills/gcpp-*/SKILL.md`: worker loop, tag and release, spec ruling, measuring speed |
| User guide | `docs/guide/` (01 setup to 10 pitfalls) |
| Examples | `examples/`: `starter` (copy it for a new project), `starter-native`, `qt-counter`, `qt-widgets`, `qt-native-meta`, `mixin`, `println.cpp` |
| Paper | `paper/generative-cpp/`; build with `sh build.sh` in WSL (latexmk). The owner commits it |
| Installed compiler package | `D:\gcpp-clang-win64-ucrt`; the file `VERSION` names the commit. Older ones: `D:\gcpp-clang-win64-ucrt.old-tNNN` |
| Larger test projects (not in git) | `E:\code\C++\gcpp-studies\jni`, `vulkan`, `strict-probe` |
| Working notes (not in git) | `.agent-toolkit/index/entries/`: `status.md`, `integrator.handoff.md`, `front-end.handoff.md`, `native.handoff.md`, `restrictions-origins.md` |

In WSL (`Ubuntu-24.04`, user root), everything is under `/opt/clang-ti`. From Windows Explorer it is
`\\wsl.localhost\Ubuntu-24.04\opt\clang-ti`.

| Path under `/opt/clang-ti` | What |
|---|---|
| `llvm-project` | the main clone. Its checkout stays at the upstream base; the trunk is the local branch `ti/main` |
| `wt-w4/llvm-project`, `wt-w4/build` | work tree and build, branch `spec-fe`: front end (tokens, macros, decorators, templates) |
| `wt-w8/llvm-project`, `wt-w8/build` | work tree and build, branch `spec-native`: native code, CMake package, clangd, `gtl` |
| `wt-infra/llvm-project`, `wt-infra/build` | integration tree. The scripts switch its commit; do not edit there |
| `wt-w9/llvm-project` | source tree of the Windows package build |
| `tools/` | the `ti-*` tools (section 4) |
| `scratch/integrator/` | release scripts (section 7) |
| `scratch/coord/` | `INTEGRATION.md` (the full procedure), `tag-tests.txt` (tests of a release), `known-fail-filter.txt` |
| `tickets/` | ticket tool `tk` and its data `tree.json` |
| `toolchains/gcc17` | the libstdc++ that Linux tests use (has `<print>` and `import std`) |
| `toolchains/cmake-4.2.3` | an old CMake for the toolchain matrix |
| `verified`, `offcost-keep/` | builds of earlier tags, for speed comparison |
| `win/` | Windows package zips, llvm-mingw, the package's build directory |
| `logs/` | logs of every tool |
| `ccache/` | compiler cache, 24 GB, can be deleted (the next build is slow) |

## 3. Try it

One file (Windows):

```powershell
D:\gcpp-clang-win64-ucrt\bin\clang++.exe -std=c++26 -freflection -ftoken-injection -fdecorators hello.cpp -o hello.exe
```

The default target is MinGW, which needs nothing else installed. Add `--target=x86_64-pc-windows-msvc` for the
Microsoft ABI, which needs Visual Studio's C++ tools and a Windows SDK.

A CMake project (Windows): in `examples\starter`, copy `.env.example` to `.env` if there is no `.env`, set
`GCPP_ROOT` in it to the package's folder, then:

```powershell
cmake --preset default
cmake --build build
.\build\app.exe
```

`default` is the Microsoft ABI, `mingw` builds into `build-mingw`. The other examples and the studies are built the
same way. Differences:

- `gcpp-studies\vulkan` builds into `build-msvc`; the program is `vk_main.exe`.
- `gcpp-studies\jni` needs JDK 21 (`C:\Program Files\Java\jdk-21`), and at run time JDK 21's `jvm.dll` must be the
  first on `PATH`. With an older JDK first, the program ends with "JNI_CreateJavaVM failed":

  ```powershell
  $env:PATH = "C:\Program Files\Java\jdk-21\bin\server;$env:PATH"; .\build\demo.exe
  ```

- `gcpp-studies\strict-probe\injection`, `native` and `macros` are test collections: configure and build with a
  preset, then `ctest --test-dir build`. `p01r_label` in `macros` is expected to fail.

VS Code: configuring a project writes `.vscode/settings.json`, which points the clangd extension at the package's
clangd.

## 4. The WSL side

From Git Bash, `w '<command>'` (`C:\Users\Yiran\bin\w`) runs a command in WSL as root, starting in `/opt/clang-ti`,
with `tools/` on `PATH`. Without it:

```powershell
wsl -d Ubuntu-24.04 -u root --cd /opt/clang-ti
```

and in that shell: `export PATH=/opt/clang-ti/tools:/snap/bin:$PATH` (CMake is in `/snap/bin`).

WSL stops when no Windows process is attached to it, and background jobs stop with it. Keep a terminal open during
long runs.

Tools for daily work (each file starts with a comment that explains it):

| Tool | What it does |
|---|---|
| `ti-j` | prints the `-j` that fits the machine's free cores and memory |
| `ti-quiet` | shows the load and running builds or tests |
| `ti-cxx ARGS` | runs the `clang++` of the tree you are in, with all language flags and the right libstdc++; `ti-cxx -e 'CODE'` checks one line |
| `ti-lit PATH...` | runs lit tests, for example `ti-lit clang/test/TokenInjection/spec` |
| `ti-check FILE...` | syntax check of changed `.cpp` files without a build |
| `ti-libcxx-check` | checks the shipped headers against libc++ (seconds) |
| `ti-land "MESSAGE"` | merges your branch into `ti/main` (section 6) |
| `ti-deps OLD NEW` | counts how many objects a change rebuilds |
| `ti-bestof N CMD` | best and median time of N runs |
| `ti-infra log`, `ti-infra snap "MSG"` | history of the tools repository; commit a change to a tool |
| `tickets/tk list`, `tickets/tk show ID`, `tickets/tk --help` | tickets |

Used by the release scripts: `ti-verify`, `ti-snapshot`, `ti-clangd-tests`, `ti-unit-tests`, `ti-native-sweep`,
`ti-fork-tests`, `ti-offcost`, `ti-hostquiet`; `ti-env` and `ti-lock` are read by the other tools.

## 5. Build and test the compiler

(WSL)

```bash
cd /opt/clang-ti/wt-w8/build
ninja -j$(ti-j) clang                        # the compiler
ninja -j$(ti-j) clang-scan-deps clangd       # only when the change needs them
cd ../llvm-project
ti-lit clang/test/TokenInjection/spec/block-at-definition.cpp
```

`ti-lit` must report the tests as passed. Plain `llvm-lit` skips tests that need the standard library as
UNSUPPORTED, which looks like success.

Where tests are, in the fork:

| Directory | Tests |
|---|---|
| `clang/test/TokenInjection/` | the features; `spec/` follows the spec's rules, `native/` native code, `macros/`, `decorators/` |
| `clang/test/Spec/` | the spec's own examples |
| `clang/test/Reflection/` | C++26 reflection |
| `clang-tools-extra/clangd/` | clangd unit and lit tests |
| `clang/utils/token-injection/example/check-matrix.sh` | the CMake package with several CMake versions and targets |

To create a new build directory: `tools/configure-dev.sh <source tree> <build directory>`. The builds use clang-20,
lld, ninja, ccache, shared libraries, assertions, and the bytecode constant evaluator, which is the only evaluator
the features are implemented for.

## 6. Make and land a change

1. If behavior changes, write the rule in the strict spec first: one place, a conclusion and an example.
2. Work in one work tree on its branch. Before starting: `git merge ti/main`.
3. Build `clang`, run the tests that cover the change and a few neighbours.
   - Changed the text of an error: search the tests for the old text and run every hit.
   - Changed a shipped header: run `ti-libcxx-check`.
   - Changed `gcppConfig.cmake`, the toolchain file or `GcppVersions.cpp`: run `scratch/integrator/matrix-head.sh`
     after landing (about 15 minutes).
4. Commit, then `ti-land "what it does"`. It makes one merge commit on `ti/main` and moves your branch to it.
   `ti/main` exists only locally until a release.

One person can do all of this in one tree. The two trees exist so that two workers do not block each other.

## 7. Release

A release has a number NNN; the compiler's tag is `ti-tNNN`, the release `clang-ti-tNNN`. The details are in
`scratch/coord/INTEGRATION.md`, "Tag cycle". The steps:

1. (WSL) Build and test everything, set the local tag, build the Windows package:

   ```bash
   scratch/integrator/short-chain.sh NNN <commit> <previous NNN>
   ```

   Summary: `logs/chain-tNNN.summary`. If it says "matrix due: yes", also `scratch/integrator/matrix.sh NNN`.
2. (WSL) Speed check on an idle machine, new build first:
   `ti-offcost /opt/clang-ti/verified /opt/clang-ti/offcost-keep/t245`. More than 2% slower needs a second look.
3. Windows smoke test: (WSL) `scratch/integrator/stage.sh NNN`, then (Windows)
   `pwsh -File $env:TEMP\gcpp-smoke-tNNN\smoke-short.ps1 -d $env:TEMP\gcpp-smoke-tNNN`.
4. (Git Bash) Push the tag and the branch `token-injection` to GitHub:

   ```bash
   export MSYS_NO_PATHCONV=1
   GHTOK=$(gh auth token) WSLENV=GHTOK wsl.exe -d Ubuntu-24.04 -u root --exec \
     /opt/clang-ti/scratch/integrator/publish.sh NNN <commit> <previous NNN>
   ```

5. In `E:\code\C++\generative-cpp\versions.env` set `CLANG_REF=ti-tNNN` and `EXAMPLES_REF` to this repository's
   commit; commit and push. GitHub Actions builds the Windows and Linux packages, runs the smoke tests and publishes
   the release only when both pass.
6. Install: rename `D:\gcpp-clang-win64-ucrt` to `.old-t<previous>`, unpack the release's zip on `D:\`, then build
   the examples, the studies and the probes with it.

On GitHub, `token-injection` is a chain of merge commits, one per release, so its hash differs from the tag's. The
tag's commit has the full history of the lands.

A failure goes back to the change that caused it: read the output and the diff, reduce the case. Bisecting is the
last resort.

## 8. The source code

The fork is based on upstream commit `300a2bcecfda` (branch `upstream-base` in the local clone). To see everything
it changes: `git diff upstream-base ti/main`. Most of the work is in files of its own; upstream files hold short
calls into them.

| Area | Files (under `clang/` unless noted) |
|---|---|
| Lexing of `^^{ }`, `\( )`, names with `!` | `lib/Lex/PPTokenInjection.cpp` |
| Parsing injected tokens, macro calls, decorators | `lib/Parse/ParseTokenInjection.cpp`, `ParseMacroCall.cpp`, `ParseDecorator.cpp`, `ParseAddedMembers.cpp`; interface `include/clang/Parse/TokenInjectionParser.h` |
| Injection, open classes, undoing failed evaluations | `lib/Sema/SemaTokenInjectionHandler.cpp`, `SemaOpenEntity.cpp`, `SemaTokenInjectionEffects.cpp` |
| Macros, decorators | `lib/Sema/SemaMacroCall.cpp`, `SemaDecorator.cpp` |
| Reflection and splices | `lib/Sema/SemaReflect.cpp`, `SemaSplice.cpp`, `lib/AST/Reflection.cpp` |
| Functions of `std::meta` | `lib/AST/Meta/`, `lib/AST/ByteCode/InterpBuiltinMeta.cpp` |
| Token sequence values | `lib/AST/TokenSequence.cpp`, `lib/AST/Meta/MetaTokens.cpp` |
| Native code | `lib/Sema/SemaNative.cpp`, `NativeBuildCache.cpp`, `SemaNativeQuery.cpp` |
| Build plan for modules and native code | `tools/clang-scan-deps/GcppVersions.cpp`, `utils/token-injection/cmake/` |
| Generated view | `lib/AST/TokenInjectionView.cpp`; `clang-tools-extra/clangd/GeneratedView.cpp` |
| Error texts | `include/clang/Basic/DiagnosticTokenInjectionKinds.td` |
| Shipped headers | `lib/Headers/cxx/meta`, `cxx/__meta/`, `gtl/`, `gcpp/std.all.cppm` |
| Package builds | `utils/token-injection/win/` (Windows), `generative-cpp/docker/` (CI, both) |

Reading order: the strict spec's chapter 0 (what happens when), `recon/clang/architecture.md` (the design of the
layers, from the start of the port: right about the structure, not about details), then the header comments of
`SemaTokenInjection.h` and `TokenInjectionParser.h`. `front-end.handoff.md` and `native.handoff.md` say for recent
changes which function does what.

## 9. How design questions are decided

- Nothing is forbidden unless allowing it is contradictory, unsound, undefinable or changes valid standard C++.
- Something not implemented yet is a gap with a "not implemented yet" error, never a rule.
- The spec states each rule once. Everything else refers to it.
- When two behaviors are both sound and no rule picks one, the owner decides, with a compiled example of each.
- `restrictions-origins.md` in the working notes says which older restrictions the owner decided and which only an
  assistant wrote. The second kind may be removed.
- An error message says what is wrong in standard terms. A note states the violated rule, and only a cause the
  compiler knows for certain.

## 10. State on 2026-12-21, and what comes next

- Released and installed on `D:`: `ti-t245` = `4db4b558d938`. Probes, examples and studies pass with it, except
  `p01r_label`. No measurable slowdown against t241.
- Not released: 9 lands on `ti/main` after t245, head `5a2e8997e9d7`. They run static blocks in local classes, carry
  `on_substitution` results through modules, let a waiting receiver macro call keep its arguments as tokens, and fix a
  crash.
- The local tag `ti-t246` is on an older commit (`7510799f53c0`), which passed the Linux test chain. It was never
  pushed.
- Known gap: a token decorator on a parameter of a lambda inside a function template ("not supported yet"). The other
  open tickets are rare cases and upstream evaluator bugs (`FIX-BC-*`); `tickets/tk list` shows them.

Next, in order:

1. Release t246: `git -C /opt/clang-ti/llvm-project tag -d ti-t246`, then section 7 with
   `short-chain.sh 246 5a2e8997e9d7 245`. In the Windows smoke test watch `static-block.cpp`: static blocks in local
   classes have never run on Windows.
2. Paper: remove the `\wip` marks of what t246 brings, add the rules of spec 3.10 and 12.3 that changed last.
3. Spec: read it chapter by chapter and remove what is said twice.

Never tested: `import std` with CMake 4.5 on Windows, the `release` presets, the macOS and Emscripten shapes of the
CMake package. Seen once and not reproduced: a MinGW build failure of the probe `n22b_module_diamond`.

`status.md` in the working notes has the longer version.

## 11. What exists only on this machine

If this computer is lost, so is everything in this table.

| What | Size | How to keep it |
|---|---|---|
| The 9 unreleased lands on `ti/main` | small | release t246, or push the branch to the fork: `git push https://github.com/YiRanMushroom/clang-token-injection.git ti/main:refs/heads/ti-main` |
| Working notes `.agent-toolkit/` | 0.7 MB | copy the folder. This repository is public: read them before publishing |
| Paper changes | small | commit `paper/` |
| `E:\code\C++\gcpp-studies` | about 1 GB with builds | copy without the `build*` folders |
| `toolchains/gcc17` | 172 MB | copy it, or use any GCC with `<print>` and `import std` and set its path in `tools/ti-env` |
| `recon/clang/llvm-reports.md` | small | drafts of bug reports for LLVM, never filed |

Already on GitHub: the spec, guide and examples; the compiler up to t245 with its land history; the tools, release
scripts and tickets (`gcpp-infra`).

To pack the unreleased lands into one file (WSL):

```bash
git -C /opt/clang-ti/llvm-project bundle create /mnt/d/ti-main.bundle ti-t245..ti/main
```

## 12. Setting up another machine

Not tried from start to end; the parts are what this machine uses.

1. Using the compiler only: unpack a release from `generative-cpp` and follow section 3. Nothing else is needed.
2. Developing the compiler: Linux x86_64 or WSL. This machine has 30 threads and gives WSL 52 GB of memory; the
   project uses about 136 GB of disk. Programs: `clang-20`, `lld-20`, `ninja`, `ccache`, `python3`, `git`, CMake 4.5.
3. The scripts contain the path `/opt/clang-ti`, so use the same one:

   ```bash
   mkdir -p /opt/clang-ti && cd /opt/clang-ti
   git clone https://github.com/YiRanMushroom/clang-token-injection.git llvm-project
   git -C llvm-project branch ti/main ti-t245          # or the pushed newer head
   git -C llvm-project branch upstream-base 300a2bcecfda
   git -C llvm-project switch --detach upstream-base
   git -C llvm-project worktree add -b spec-fe ../wt-w4/llvm-project ti/main
   ```

4. Get `tools/`, `scratch/` and `tickets/` from `gcpp-infra` into `/opt/clang-ti`, and `toolchains/gcc17` from the
   old machine.
5. `tools/configure-dev.sh /opt/clang-ti/wt-w4/llvm-project /opt/clang-ti/wt-w4/build`, then section 5. The tools
   for releases also expect `wt-infra` (same way) and `wt-w9` (source tree only).

The Windows package can be built on any Linux with the one script `clang/utils/token-injection/win/build-win.sh`; its
README lists what it needs. CI does the same, so a release does not depend on this machine.

## 13. Pitfalls

- On this machine `llvm-project` is a partial clone: `git log -S` and `git blame` over old upstream history download
  from GitHub and take very long. Do not `git fetch` there without need.
- `known-fail-filter.txt` lists upstream tests that fail and are accepted; reasons are in `known-fail-reasons.txt`.
- WSL's load does not show what Windows is doing. For timings, both must be idle (`ti-hostquiet`).
- Give every speed number with platform and build type, and compare only builds made the same way.
- Do not edit a script in `tools/` while it runs; write a new file and rename it over the old one.
- Editing `include/clang/Basic/Attr.td` or a widely used header rebuilds most of Clang.
- `scratch/coord/TAGS.md` stops at t235; the later tags are in `integrator.handoff.md` and the release notes.
- In this repository, files under `paper/` and untracked files belong to the owner: commit with explicit paths.
