# GCC patches

Snapshot of the committed work in the local GCC tree (WSL, `/opt/p3294/gcc`), exported with `git format-patch` on 2026-11-30. The GCC history itself is not in this repository.

Base: `gcc-mirror/gcc` commit `871ec62eab32d9d079279b95aa308c837b3a3c95` (snapshot gcc-17-20261122).

| Directory | Applies on | Content |
|---|---|---|
| `token-injection/` | the base commit | 2 metalib reflection patches, M1 (5), M2 (5). Tip `f58c3b165be` |
| `m3-queue-injection/` | patch 7 of `token-injection/` (M1 tip `b468bddbc67`) | M3 queued injection, written against the M1 representation; not yet merged with M2 |
| `spike-late-parse/` | patch 2 of `token-injection/` (`11bd34f69fc`) | Experiment: parse saved tokens during template instantiation |
| `spike-template-reflect/` | patch 7 of `token-injection/` (`b468bddbc67`) | Experiment: reflect template parameters and template patterns |

Apply a series with `git am <directory>/*.patch`.
