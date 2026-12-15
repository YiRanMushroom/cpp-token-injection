---
name: gcpp-spec-ruling
description: How the main session writes a user ruling or its own decision into the gcpp spec (recon/spec/behavior.md or the restrictive archive). Use whenever the user decides a language rule, or a worker asks a spec question.
---

# Writing a gcpp spec ruling (main session)

- Before answering or asking, read the spec section and use its exact syntax and names. Compile a probe with the
  installed compiler when a claim about current behavior matters.
- Write the rule in your own clear English with an example that compiles or shows the error; the user's Chinese
  words are provenance, quoted once with the date. When you widen or deviate from their words, say so to the user.
- Small gaps the user's rules already imply: decide them yourself, mark "decided by main <date>", and tell the user.
  Choices that are the user's (a new restriction, a language change): ask, with one recommendation.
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
