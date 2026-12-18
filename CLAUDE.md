# Testing rules for workers on the gcpp Clang fork (clang-fe, native-2)

User rule: minimal testing while developing; everything is built and tested once, in the integrator's tag chain.
These lines override any test list in INTEGRATION.md, a handoff note, a summary or an earlier message.

Before a land:
- Build `clang` and only the tools the change needs.
- Run only the lit tests that cover the change: the tests you added or changed and a few neighbours. A land run
  longer than 2-3 minutes is wrong.
- When you change a header the package ships (`<meta>`, `__meta`, gtl), also run
  `/opt/clang-ti/tools/ti-libcxx-check` (seconds).
- Run another suite only when you change that subsystem's own code.
- A break the tag chain finds is the system working: fix it, add at most one targeted check of seconds, and do not
  widen your land set.

Details: the `gcpp-worker-loop` skill (`.claude/skills/gcpp-worker-loop/SKILL.md`).
