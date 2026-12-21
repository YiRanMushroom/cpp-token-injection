# gcpp: rules for every session

These lines override a handoff note, a summary, INTEGRATION.md or an earlier message.

## Scope

- All work is on the default (strict) mode. Its spec is `recon/spec/archive/behavior-restrictive.md`.
- The permissive mode (`-fexperimental-macro-support`) is frozen as it is: `recon/spec/behavior.md` is not edited,
  no permissive-only work is started, and its tests keep passing. A strict-mode change that cannot avoid changing
  what the option does says so in its land report.

## What the language does

- The spec is the single source of each behavior. A rule is stated in one place; every other record (status,
  handoff notes, tickets, tests, comments, messages) refers to it and never restates it differently. Two places
  that disagree are a bug: fix both in one commit.
- Records hold conclusions only: the rule and an example that compiles or shows the error. No quotes, no dates of
  a ruling, no "the user said", no "decided by", no history of what a rule used to be.
- A new rule replaces the old text everywhere it appears, in the same commit, including text that only made
  sense under the old rule.

## Restrictions

- Nothing is forbidden unless allowing it has a logical problem: it would be contradictory, unsound, impossible to
  define, or would change the meaning of valid standard C++. "Harder to implement", "rarely needed", "safer" and
  "consistent with another restriction" are not reasons.
- A case the spec does not cover: make it work the way the nearest existing rule and standard C++ imply. Do not
  add an error, a limit, or a difference between two forms (for example a block with and without brackets) that
  no rule states.
- Something that cannot be implemented yet is a gap: report it and give a "not implemented yet" error. Never write
  it into the spec, a test or a comment as a rule.
- Before calling a behavior a rule, check the spec states it. Text nobody ruled is not a rule; if it restricts
  something without a logical reason, remove it.

## Questions to the user

- Do not ask whether a restriction may be lifted, how to rank work, or what to document: decide by the rules
  above and report the result.
- Ask only when a real semantic choice is open: two behaviors are both sound and the rules do not pick one (for
  example how an injected constructor takes part in class template argument deduction). Ask once, with one
  compiled example and the two outcomes.
- If you cannot state the rule you are about to write as one exact sentence with an example, you have not
  understood it: ask before writing, and change nothing on a guess.

## Testing before a land (workers)

Minimal testing while developing: everything is built and tested once, in the integrator's tag chain.

- Build `clang` and only the tools the change needs.
- Run only the lit tests that cover the change: the tests you added or changed and a few neighbours. A land run
  longer than 2-3 minutes is wrong.
- Run them with `ti-lit`, not plain `llvm-lit`: plain lit reports tests that need the standard library as
  UNSUPPORTED and skips them. The count must say passed.
- A change to a diagnostic's text or place: grep the test suites for the old text and run every hit.
- A header the package ships (`<meta>`, `__meta`, gtl): also run `/opt/clang-ti/tools/ti-libcxx-check` (seconds).
- `gcppConfig.cmake`, the toolchain file or the module plan: also run the toolchain matrix (about 14 minutes).
- Run another suite only when you change that subsystem's own code.
- A fork expectation in an upstream test is never reverted by a cleanup.
- A break is normal and nothing to rush: the tag chain finding it is the system working. Its owner takes it
  before starting a new item. Read the output and the diff and find the cause before changing anything; do not
  guess, and do not call it a regression before you know what changed. Then fix it, add at most one targeted check
  of seconds, and do not widen your land set.

Details: the `gcpp-worker-loop` skill (`.claude/skills/gcpp-worker-loop/SKILL.md`).
