# Contributing

## Licenses

Everything in this repository is licensed under the GNU General Public License, version 3 or (at your option) any later version; see `LICENSE`. By contributing you agree to license your contribution under the same terms. You keep the copyright of what you write; there is no copyright assignment.

One part carries an additional permission:

| Part | License |
|---|---|
| Changes to the GCC compiler (`gcc-patches/`, files under `gcc/`) | GPL-3.0-or-later, as GCC itself |
| Changes to libstdc++ (`gcc-patches/`, files under `libstdc++-v3/`, for example `<meta>`) | GPL-3.0-or-later with the GCC Runtime Library Exception (`COPYING.RUNTIME`), as libstdc++ itself |
| Support library (`support/`, `cppsyn/`, `metalib/`), examples, benchmarks, scripts, the paper | GPL-3.0-or-later |

Programs compiled with the modified compiler are not covered by the GPL because of that; the Runtime Library Exception applies as it does for GCC. Note that the support library is GPL without that exception: a program that includes it is a work based on it.

Native macro libraries are loaded into the compiler process. Treat them like GCC plugins: publish them under a GPL-compatible license. The Runtime Library Exception does not cover compilations in which GPL-incompatible software takes part in the compiler.

## Sign-off

Add a `Signed-off-by:` line to every commit (`git commit -s`). It states that you wrote the change or have the right to submit it under the license above, as in the [Developer Certificate of Origin](https://developercertificate.org/). GCC accepts contributions under the DCO, so signed-off commits keep the way to upstream open.

## Changes written with AI tools

Most of this code base was written by AI sessions under the direction of the first author. If you use such tools, say so in the commit message or pull request, and make sure you have read and tested what you submit. Whether such changes can go upstream depends on GCC's policy at the time; it is not settled by this repository.

## Practical notes

- The compiler work is a branch of GCC. `gcc-patches/merged-mainline.diff` is the combined diff against the base commit named in `gcc-patches/README.md`.
- Design decisions are recorded with date and reason in `recon/milestones-r1.md` (Chinese). A change of language design needs a decision there first.
- Tests live in the GCC tree under `gcc/testsuite/g++.dg/token-injection/` and `g++.dg/decorators/`; a change comes with tests.
