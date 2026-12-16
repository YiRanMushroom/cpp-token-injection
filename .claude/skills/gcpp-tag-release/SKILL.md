---
name: gcpp-tag-release
description: The gcpp integrator's routine: per-land counts and cache fills, cutting a tag, smoke tests, the off-cost check, publishing a release and installing it. Use for every land report the integrator receives and every tag or release.
---

# gcpp tag and release (integrator)

Full commands are in `/opt/clang-ti/scratch/coord/INTEGRATION.md` ("Tag cycle"). The integrator writes no compiler
code.

## Each land
- Count it with `ti-deps` (ti-land prints the HEADER BATCH line). Over 300 dependent objects, or any change under
  a TableGen emitter: fill ccache (`fill.sh`, `-j$(ti-j)`), then tell both workers "ti/main <hash> is cached".
- Reply to main with one line: hash, count, fill or not, which tag it goes into, and anything a release note needs
  (behavior changes, renamed paths, first run of untested platform code).

## A tag
- Cut only when main asks, at the head main names (usually ti/main's head).
- Chain (`short-chain.sh`), then: the local Windows smoke; `scratch/integrator/matrix.sh NNN` when the chain printed
  "matrix due: yes"; the off-cost check on a quiet machine against the previous tag.
- Every failure goes back to the land's owner with the cause; re-cut after its fix lands.
- **A smoke failure blocks the release, even when main accepts it as a known issue**: the release CI releases only
  after both CI smokes pass. Fix first, then tag.

## Publishing
- Publish without asking main when chain, smokes, matrix and off-cost all pass (off-cost within noise, about 2%).
  Anything failing: stop and report to main.
- Release notes: behavior changes, renamed defaults (cache directories), platform changes, and the feature list of
  any tag that was tagged but never released.
- After release CI is green: add the notes to the GitHub release, install on `D:\gcpp-clang-win64-ucrt` keeping the
  previous version as `.old-tNNN`, and report the CI run, the install check and the off-cost numbers (platform and
  build stated) to main.
- Record the tag in scratch/coord/TAGS.md and P3294 `recon/clang/status.md` (P3294 commit rules as in the
  gcpp-worker-loop skill).

## Stopping for the day
- Release CI runs on GitHub, so a shutdown doesn't affect it: write the remaining steps into
  `integrator.handoff.md`, stop watchers and background jobs, reply "integrator stopped".
