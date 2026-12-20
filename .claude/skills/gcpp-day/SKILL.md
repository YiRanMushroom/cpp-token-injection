---
name: gcpp-day
description: How the gcpp main session starts the day, supervises the workers, and stops for the night (including shutting the computer down). Use when the user says to continue, asks for progress, or says to stop or shut down.
---

# gcpp: starting, supervising, stopping (main session)

## Starting
- Check WSL is up (`w 'uptime; free -g'`) and the last release CI (`gh run view <id> --repo
  YiRanMushroom/generative-cpp`); read `.agent-toolkit/index/entries/status.md`.
- Send each worker its next items from its handoff note, in order, and tell it to go on without waiting between
  items. Two code-writing workers by area (clang-fe, native-2) plus the integrator; at most three writers.
- An idle worker with work left means its turn ended: send it the next item.
- A worker that chains items keeps one turn running, so a message to it waits in its queue until that turn
  ends. For anything that must come first (a crash, a blocker, an answer it waits on), send the message, then
  stop its turn with `stop_session` right after its next land report (a clean point); the queued message runs.
  Say in the message that the stop is not a hold: the worker carries on after reading it.

## Supervising
- For every land report, check it against the spec and the user's rules before relaying: a claim about behavior
  can be checked by compiling with `D:/gcpp-clang-win64-ucrt/bin/clang++.exe`. Correct the worker directly.
- Move items between workers when one runs out, by file area; they coordinate files before editing.
- Tell the user results in Chinese, short, one point at a time, with what is untested.
- Process decisions (publishing, test rules, who does what) are main's: decide, then tell the user.

## Stopping
- Tell each worker to finish its item in hand (land or WIP), start nothing, update its handoff note and leave no
  background job; wait for each "stopped" reply.
- Check WSL has no ninja or lit left, update status.md, then `shutdown /s /t 60` if the user asked for a shutdown.
  Release CI runs on GitHub and is not affected.
