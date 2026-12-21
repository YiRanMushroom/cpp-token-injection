---
name: gcpp-spec-ruling
description: How the main session writes a user ruling or its own decision into the gcpp spec (recon/spec/behavior.md or the restrictive archive). Use whenever the user decides a language rule, or a worker asks a spec question.
---

# Writing a gcpp spec ruling (main session)

- Before answering or asking, read the spec section and use its exact syntax and names. Compile a probe with the
  installed compiler when a claim about current behavior matters.
- The spec is the single source of each behavior: one place states a rule, every other place refers to it. Write
  the conclusion, once you understand it exactly, in your own clear English with an example that compiles or shows
  the error. Never record the user's words, a date, who decided, or what the rule used to be: no "(user, ...)",
  no "decided by main", no history. This holds for every record (spec, status, handoff notes, tickets, tests,
  code comments, messages to workers).
- A new ruling replaces the old text in the same commit, everywhere it appears: grep the whole file for the old
  rule and for text that only made sense under it, and fix each place. Two places that disagree are a bug.
- If you cannot state the ruling as one exact rule with an example, you have not understood it: ask the user with
  a compiled example before writing anything. Don't present your own spec text as the user's design.
- Small gaps the user's rules already imply: decide them yourself and tell the user. Choices that are the user's
  (a new restriction, a language change): ask, with one recommendation.
- No restriction without a user ruling or a logical reason (logical error, large loss, inconsistency, great
  difficulty).
- Two versions: `recon/spec/behavior.md` is the permissive one (`-fexperimental-macro-support`);
  `recon/spec/archive/behavior-restrictive.md` is the restrictive one (default mode). Say which one a rule is for.
- Both files are CRLF. Edit with Python (`newline=''`, `'\r\n'`), matching indentation exactly; check each old
  string occurs once.
- Commit only the spec file (`git -c core.autocrlf=false -c user.name="Yiran Wang"
  -c user.email="114495322+YiRanMushroom@users.noreply.github.com" commit -q -m "..." -- <file>`), push to origin
  main, then send the worker that implements it the commit and what to test.
- Use the local date (`date`), not the WSL or UTC date.
