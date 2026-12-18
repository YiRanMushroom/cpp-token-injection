---
name: gcpp-worker-loop
description: How a code-writing worker on the gcpp Clang fork (clang-fe, native-2) takes an item, builds, tests, lands and reports. Use at the start of every ticket, after every context summary, and before every land, build or test run in /opt/clang-ti/wt-*. Its testing rules override any test list in INTEGRATION.md, a handoff note or an earlier message.
---

# gcpp worker loop

The details live in `/opt/clang-ti/scratch/coord/INTEGRATION.md` (WSL). This skill is the short form of
what workers keep getting wrong. Run WSL commands from Git Bash with `w '...'`.

## Taking an item
- Work the queue main gave you, in order, without waiting for main between items. Report each land, then go on.
- The spec (`recon/spec/behavior.md`; restrictive version `recon/spec/archive/behavior-restrictive.md`) is the
  only source of intended behavior. A gap or contradiction: send main the question with your recommendation;
  meanwhile land the spec as written. No restriction the spec doesn't state.
- Before editing a file the other worker may be in, ask it which files it is in. If they overlap, tell main.

## Building
- Your own tree only, `-j$(ti-j)`, never a fixed -j. Build `clang` plus only the tools your tests need
  (`clang-scan-deps` for Spec/4-6-1.cpp, `gcpp-test-depends` on trees that have it).
- Never build or run lit during someone's quiet window (`ti-quiet` shows it).
- Long builds and test runs go in the background; keep working meanwhile. Never pipe ninja into `head`;
  never `pkill -f`; stop only your own processes (find them by your tree's path).

## Testing (user rule: minimal testing, speed first)
- These rules win over any list of whole test directories in INTEGRATION.md, a handoff note, a summary or a
  message (user, 2026-12-17: "我不是都写到skills里了吗怎么没有用"). A land run of more than 2-3 minutes is wrong.
- A break the tag chain finds is the system working: fix it, add at most one targeted check of seconds, and do not
  widen your land set.
- Run only the tests that cover your change: the new or changed tests and a few neighbours, at most 2-3 minutes.
- When you change a header the package ships (<meta>, __meta, gtl), also run `/opt/clang-ti/tools/ti-libcxx-check`
  (seconds): lit uses libstdc++, and this is the only libc++ check before the tag.
- Run another suite only when you change that subsystem's own code (for example all of TokenInjection when you
  change code every injection goes through). No upstream suites.
- The integrator's tag chain is the one place that builds and tests everything. A tag failure comes back to you;
  the fix goes into the next tag.
- Code that runs only on Windows or macOS is untested until the tag's Windows smoke: say so in the land message.
- Prefer a Linux test that catches a platform class of break (for example checking an object or assembly for a
  symbol) over waiting for the Windows smoke.
- A test run that saw the tree change while it ran proves nothing: run it again on the final tree.
- A test that loads a library from the tree fails on a stale one, which is not a defect: after a merge,
  `TokenInjection/native/host-embedded.cpp` says "does not include the native builder" until `ninja libclang`.

## Writing code (user, 2026-12-17: the fork's new code "逻辑可能是对的，但是极其sloppy")
- Write for a reader who knows Clang and has never seen this project. Comments say what the code does and why.
  No ticket names, spec section numbers, rulings or history ("now", "used to", "fix for") in code or comments:
  they go in the commit message.
- Follow the LLVM Coding Standards. Run `git clang-format` on your change before landing.
- One job per function; split a function longer than about a screen. Reuse Clang's helpers and your area's
  before writing a new one; never copy a block.
- No dead code, commented-out code, unused parameters or debug leftovers. Delete superseded code; never just
  comment out its uses.
- These rules are for code you write or change. Don't rewrite older code now (user: "老的等有空之后慢慢整理").
- Before landing, read your whole diff once as a reviewer would, and fix what you would object to.

## Landing
- `/opt/clang-ti/tools/ti-land "<message>"` lands every commit on your branch: finish or set aside WIP first.
  Close the ticket in the same step.
- Tell main and the integrator: the hash, the HEADER BATCH line ti-land printed, what changed in one line each,
  the tests you ran with platform and build, anything untested. Write it for a reader who has not seen your work.
- Header batch (>300 dependent objects): only the integrator builds to fill ccache; merge ti/main after it says
  "cached". Otherwise merge at once.
- No speed number in a land message unless the ticket is about speed; then direct timing, platform and build stated
  (see the gcpp-measure skill).

## P3294 commits (the spec repository, E:\code\C++\P3294)
- Author `Yiran Wang <114495322+YiRanMushroom@users.noreply.github.com>`, no attribution lines, explicit paths only
  (`git commit -- <paths>`), never the user's uncommitted docs/, examples/starter-native/, paper/ files.
- Every session shares this one checkout and its index: never `git add` and leave files staged, never a plain
  `git commit`. Always `git commit -- <paths>`, which commits exactly those paths.
- Don't push: send main the hash; main pushes.

## Stopping for the day
- When main says stop: finish the item in hand (land it if its tests pass, else commit it to your branch as WIP),
  start nothing new, update your handoff note (`.agent-toolkit/index/entries/<area>.handoff.md`) with the next
  items and anything half-done, leave no background job running, then send main one line.
