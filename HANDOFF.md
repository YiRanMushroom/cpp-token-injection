# Handoff: where things are and how the work is done

For a person or an agent taking this project over. It points to the sources; it does not repeat them.

## What the project is

gcpp (Generative C++): a Clang fork that adds token injection (`^^{ ... }`, `\(x)`), macros (`name!(...)`),
decorators (`@name`), `consteval { }` blocks, native compile-time code, a generated-source view and the `gtl`
library, on top of C++26 reflection (P2996).

## Where things are

| What | Where |
|---|---|
| Language rules (the only source of behavior) | `recon/spec/archive/behavior-restrictive.md`: the default (strict) mode. All work is on it. |
| Frozen permissive mode (`-fexperimental-macro-support`) | `recon/spec/behavior.md`: not edited any more |
| Rules for every session | `CLAUDE.md` |
| How each role works | `.claude/skills/gcpp-*/SKILL.md` (worker loop, tag and release, spec ruling, measuring speed, a day's start and stop) |
| User guide and examples | `docs/guide/`, `examples/` |
| Paper | `paper/generative-cpp/` (committed by the owner only) |
| The fork | WSL `Ubuntu-24.04`, `/opt/clang-ti/llvm-project`, branch `ti/main`; pushed to the `token-injection` branch of the fork on GitHub at each release |
| Worker trees | `/opt/clang-ti/wt-w4` (front end), `wt-w8` (native, values, clangd, gtl), `wt-infra` (integration) |
| Tickets | `/opt/clang-ti/tickets/tk list` |
| Releases | GitHub `YiRanMushroom/generative-cpp`, tags `clang-ti-tNNN`; the fork's tag is `ti-tNNN` |
| Windows package in use | `D:\gcpp-clang-win64-ucrt` (its `VERSION` file names the tag) |
| Larger test projects (not in git) | `E:\code\C++\gcpp-studies\jni`, `...\vulkan` |
| Working notes (not in git) | `.agent-toolkit/index/entries/`: `status.md` (state and next steps), one handoff note per worker, `restrictions-audit.md`, `restrictions-origins.md` |

## How a change is made

1. The rule is written in the strict spec first: one place, a conclusion and an example, no history.
2. A worker implements it in its tree, runs only the tests that cover it with `ti-lit`, and lands on `ti/main`.
3. The integrator counts lands; about every 20 lands it cuts a tag and runs everything once: the full test chain,
   the toolchain matrix, the Windows smoke test, a speed check against the previous tag. Then it publishes the
   release and installs the package on `D:`.
4. A failure found there goes back to the land that caused it. Read the output and the diff first; no bisecting.

Flags for trying something by hand: `-std=c++26 -freflection -ftoken-injection -fdecorators`
(Linux builds also need `--gcc-toolchain=/opt/clang-ti/toolchains/gcc17`).

## What decides a design question

- Nothing is forbidden unless allowing it is contradictory, unsound, undefinable or changes valid standard C++.
- Something not implemented yet is a gap with a "not implemented yet" error, never a rule.
- `restrictions-origins.md` says, for the restrictions that were examined, which the owner ruled and which were
  only written by an assistant.
- The owner decides language semantics when two sound behaviors are open; everything else is decided by the rules
  in `CLAUDE.md` and reported.

## State

`status.md` holds the current state, the open tickets and what is next. Read it first; it is kept current at each
milestone. The last published release and the lands since are listed there.
