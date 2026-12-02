# dg2lit: converting our GCC DejaGnu tests to Clang lit tests

Date 2026-12-02. Phase-0 task from plan §7.1.

- Converter: `/opt/clang-ti/scratch/dg2lit/dg2lit.py` (Python 3, `--src`, `--dst`, `--report`, plus `--ignore-notes`).
- Checker: `/opt/clang-ti/scratch/dg2lit/verify_check.py`.
- Output tree: `/opt/clang-ti/scratch/dg2lit/out/clang/test/TokenInjection/gcc/{token-injection,decorators,modules}/`.
- Generated summary: `/opt/clang-ti/scratch/dg2lit/report.md`. Per-file data: `report.json`.

Input snapshot: GCC fork `/opt/p3294/gcc` at 7351b3ab6e7, plus the uncommitted test changes staged there at
13:00 local. The test directories are changing while the GCC agents work: `decorators/` grew from 126 to 132
`.C` files during this task. Re-running the converter picks up new files. It is idempotent: two runs in a row
gave byte-identical trees and reports **[V]**.

Command:
```
python3 dg2lit.py --src /opt/p3294/gcc/gcc/testsuite/g++.dg --dst out --report report.md
python3 verify_check.py out/clang/test/TokenInjection/gcc
```

## 1. Scope correction: `modules/token-*` are not ours

The `g++.dg/modules/token-*` files (token-1.C … token-16.C, token-2_a/_b.C) are **GCC upstream tests**
**[V]**. `git log --diff-filter=A` shows them added by upstream commit 6aff491f7b1 ("testsuite: C++ module
tests", 2020-12-22) and by 1ae24f7e0bd (P3034R1, 2024-11-01). They test module-declaration and macro rules,
not token injection.

Following the "do not convert upstream tests" rule, the converter does **not** write them. Our module tests are
`modules/tokseq-1_a.C` and `modules/tokseq-1_b.C`, added by YiRanMushroom in a369d190800 (2026-12-01). They are
the only files in `modules/` added by the fork's authors since June 2026. The converter's modules glob is
therefore `tokseq-*`. The pair becomes one `split-file` test, `modules/tokseq-1.cpp`.

## 2. Conversion rate

| dir | test files | fully automatic | automatic with caveats | manual |
|---|---|---|---|---|
| token-injection | 333 | 313 (94.0%) | 18 | 2 |
| decorators | 132 | 115 (87.1%) | 13 | 4 |
| modules (tokseq) | 1 (2 sources) | 0 | 1 | 0 |
| **total** | **466** | **428 (91.8%)** | **32 (6.9%)** | **6 (1.3%)** |

Notes on the table:
- By kind: 291 compile tests and 175 run tests.
- Auxiliary files were copied unchanged to `<dir>/Inputs/`, and every one of them is used:
  - 5 `dg-additional-sources` `.cc` files and 4 headers.
  - `receiver-type-id.C`, which `receiver-type-id-lexical.C` includes.
- Plan §7.1 estimated [U] 60% automatic, 25% small fixes and 15% GCC-specific. The real split is much better.
- **Caveat on what "automatic" means:** the directives convert mechanically. Whether Clang then produces the
  same diagnostics (same texts, same locations, same number per line) depends on the Clang implementation; see §7.

Directive totals in the converted files **[V]**:
- 882 `expected-*` directives, 161 of them in `-re` form.
- 27 files with FileCheck lines.
- 111 RUN lines with `-verify-ignore-unexpected=note`.
- Diagnostics: 171 files with `expected-*` directives (60 of them check notes) and 124 with
  `expected-no-diagnostics`.

## 3. Mapping table (as implemented)

| dg | count | lit |
|---|---|---|
| `dg-do compile [{ target c++26 }]` | 292 | `// RUN: %clang_cc1 <flags> -fsyntax-only -verify [-verify-ignore-unexpected=…] %s` |
| `dg-do run [{ target c++26 }]` | 174 | `// REQUIRES: token-injection-run`, `// RUN: %clangxx <flags> %s [Inputs/x.cc] -o %t`, `// RUN: %t [\| FileCheck %s]`. Also a `%clang_cc1 … -fsyntax-only -verify` RUN line when the test has diagnostic directives (3 files: decorators/decorator-macro, decorators/on-derived, add-base-more) |
| `dg-module-do run` + `dg-module-cmi M` | 1 | `split-file --leading-lines`. Interface: `%clang_cc1 -emit-module-interface -verify … -o %t/M.pcm`. Importer: `-fmodule-file=M=%t/M.pcm`, link with `%clangxx -c %t/M.pcm` |
| `dg-options` / `dg-additional-options` | 155 / 313 | flags on the RUN line, see §5 |
| `dg-error "re"` (own line) | 434 | `// expected-error {{text}}` (plain, 419) or `expected-error-re {{lit{{re}}lit}}` (15) |
| `dg-error "re" "" { target *-*-* } N` / `.-K` / `.+K` | 263 | `expected-error[-re]@+K` / `@-K`. Absolute line numbers are turned into **relative** offsets computed after the header is inserted, so they stay right |
| `dg-error … 0` (line 0) | 2 | `expected-error@*:*` |
| `dg-warning` | 8 | `expected-warning[-re][@…]` |
| `dg-message` | 175 | `expected-note[-re][@…]` (one with line 0: `@*:*`) |
| `dg-bogus` | 2 | dropped (`-verify` rejects any unexpected diagnostic anyway) |
| `dg-output` | 37 in 27 files | the patterns are concatenated as GCC does, then split at newline atoms (`\n`, `[\r\n]+`, `(\n\|\r\n\|\r)`, `\r?\n`). This gives `CHECK:` then `CHECK-NEXT:` (or `CHECK-EMPTY:` for an empty middle piece), appended after the body under `// dg-output of the original test:` |
| `dg-prune-output` | 46 | dropped (comment left on the line). Covered by `-verify-ignore-unexpected=note` when the test checks no notes, otherwise a caveat |
| `dg-excess-errors` | 6 | `-verify-ignore-unexpected=error` (caveat) |
| `dg-skip-if "… (tag)" { *-*-* }` | 5 | `// REQUIRES: token-injection-<tag>` (4, tag `open-entity`), or `// UNSUPPORTED: true` when there is no tag (1). Caveat |
| `dg-additional-sources "x.cc"` | 5 | `%S/Inputs/x.cc` on the `%clangxx` line, plus `-I %S/Inputs` |
| `#include "sibling"` | 6 files | sibling copied to `Inputs/`, plus `-I %S/Inputs` |
| `dg-require-visibility` | 2 | dropped (ELF hosts); both files are manual anyway |
| `{ target { c++26 && lp64 } }` | 1 | lp64 dropped (caveat) |
| `dg-final scan-assembler*/scan-hidden/scan-not-hidden` | 36 in 5 files | **manual** |
| `dg-begin/end-multiline-output` | 3 pairs in 1 file | **manual** (caret output) |
| `dg-module-cmi` | 1 | dropped; the module name sets the `.pcm` name and `-fmodule-file=` |

Regex translation, Tcl ARE to the `-verify` / FileCheck `{{…}}` syntax:
1. Tcl backslash substitution of the quoted word, the same as dejagnu's `catch "$op"`. For example `\\(` becomes
   regex `\(`, which becomes literal `(`.
2. ARE parse:
   - Escaped punctuation is literal.
   - `.`, bracket expressions, groups, alternation and quantifiers become regex segments.
   - `\d \s \w` become POSIX classes. `\m`/`\M` become `[[:<:]]`/`[[:>:]]`.
   - `{m,n}` bounds are expanded, because a `}` before the closing `}}` would end the segment early.
   - Non-greedy `?` is dropped, since it does not change match versus no match.
   - `[^\n]` becomes `.`. `^`/`$` anchors, back-references and `(?…)` are rejected; none occur in our tests.
3. Plain text (no regex atom) becomes `expected-<kind> {{text}}`. Otherwise it becomes `-re` with the literal
   text verbatim and regex parts in `{{…}}`. Literal `{`/`}` become `{{[{]}}`/`{{[}]}}`, which also forces the
   `-re` form when plain text would start with `{` or end with `}`.
4. The GCC column prefix `"31:msg"` is stripped, since Clang `-verify` has no columns (caveat).
5. GCC's ubiquitous `.` for a quote character (for example `macro .later.`) stays the regex `{{.}}`. It is not
   rewritten to `'`.

Line numbers:
- Pure `dg-do`/`dg-options`/… lines in the leading comment block are deleted. The header block is inserted at
  the top: the `Converted from` line, then any `DG2LIT-MANUAL` lines, then `REQUIRES`, `RUN` and
  `expected-no-diagnostics`. It is padded with `//` lines when it is shorter than the deleted block.
- As a result, most files keep the original line numbering exactly. In the spot checks, line N of the `.cpp`
  was line N of the `.C`.
- Every other dg comment is replaced on its own line: by the lit directive, or by `// dg2lit: was { … }`.
- 4 tests use `__LINE__`/`source_location`: macro-check-token-walk, macro-exit-assert-text,
  macro-query-source-location and tokenize-no-preprocess. They get only the first header line on top, with the
  RUN lines at the end of the file, so their line numbers are unchanged.

## 4. Manual cases (6) and caveats (32)

Manual: the file is written, with `// DG2LIT-MANUAL: <reason>` on line 2.

| file | reason |
|---|---|
| token-injection/expansion-range.C | `dg-begin-multiline-output` (caret ranges with `-fdiagnostics-show-caret`). The `dg-error`s in it are converted |
| token-injection/macro-mangle.C | `scan-assembler` / `scan-assembler-not` (mangling `u12__macro_call…`). Needs an `-emit-llvm \| FileCheck` rewrite by hand |
| decorators/decorator-macro-attr-linkage.C | scan-assembler/scan-hidden; x86-linux && lp64 selector; dg-require-visibility |
| decorators/decorator-macro-attr-opt.C | the same, plus scan-not-hidden; `-O2` |
| decorators/exit-variable-remove.C | scan-assembler-times |
| decorators/remove-function.C | scan-assembler / scan-assembler-not |

Caveats, by kind (some files have several):

| count | caveat | files |
|---|---|---|
| 8 | dg-prune-output removes notes, but the test also checks notes, so Clang will see the pruned notes as unexpected (no `-verify-ignore-unexpected=note` under the coordinator's rule) | decltype-macro-neg, interp-levels-neg, operator-template-reparse-2, remove-use-neg, template-lazy-bodies-neg; decorators/diag-reserved-names, remove-function-neg, set-body-errors |
| 6 | dg-excess-errors gives `-verify-ignore-unexpected=error` | defer-block-neg-2, macro-escape-neg-1/3/4/6, tokenize-no-preprocess-2 |
| 5 | skipped on all targets in GCC (dg-skip-if) | decorators/class-head-extras-needs-remove (`UNSUPPORTED: true`), exit-fn-template-fallback, exit-fn-template-signature, exit-member-template-needs-remove, operator-templates-needs-remove (`REQUIRES: token-injection-open-entity`) |
| 5 | dg-additional-sources compiled from Inputs/ | macro-mangle-two-tu; decorators/annotate-hash-tu, at-runtime-tu, mangle, void-order-tu |
| 2 | dg-prune-output of a non-note: an error in GCC | add-base-neg ("non-constant condition for static assertion" is an `error`); decorators/annotate-inject-neg ("injects into the class", kind unknown) |
| 2 | column numbers dropped | macro-exception-chain (4 directives), meta-error-at (4) |
| 2 | `#include "../../../../contrib/token-injection/include/…"` points into the GCC tree | native-call-structured (token_injection_native.h), wire-compile-time (token_injection_wire.hpp) |
| 1 | lp64 dropped | inject-exit-literal-testing |
| 1 | option `-Wunused` kept as is (Clang's -Wunused differs) | decorators/decorator-macro-attr-layout |
| 1 | assembled with split-file | modules/tokseq-1 |

## 5. Flags

Real option names, from the fork's `gcc/c-family/c.opt` at 7351b3ab6e7 **[V]** (lines 2123-2424):

| option | implies |
|---|---|
| `-freflection` | |
| `-ftoken-injection` | `-freflection` |
| `-fproc-macro` | `-ftoken-injection` |
| `-fmetaclass` | `-ftoken-injection` |
| `-ftoken-reflections` | `-ftoken-injection` |
| `-fnative-call` | `-ftoken-injection` |
| `-fnative-macro-lib=<path>` | `-fnative-call` |
| `-fsplice-ctor-dtor` | `-freflection` |
| `-fdecorator-eager-instantiation` | nothing |
| `-fmacro-lookup=full\|lexical` | |

Corrections to the brief:
- There is **no `-fdecorators`**: the decorator tests use **`-fmetaclass`** (the decorators flag).
- Lexical lookup is spelled **`-fmacro-lookup=lexical`**, not `-fmacro-lookup-lexical`.

How the RUN flags are built:
- RUN flags are `-std=c++26` (or the test's own `-std=`), then `-freflection` and `-ftoken-injection` **if the
  GCC options imply them**, then the test's other options in their original order.
- The 5 tests whose options do not imply token injection keep it off: flag-off, meta-invoke, meta-invoke-neg,
  splice-access-fn, stray-backslash. They have only `-freflection`, which is what they test. This is a
  deliberate departure from the brief's fixed `-freflection -ftoken-injection` prefix.
- Implied flags are not added beyond those two. For example `-fnative-macro-lib=` appears without
  `-fnative-call`, so **Clang must implement the same implications**.

| Clang flag needed (same spelling) | files |
|---|---|
| `-freflection` | 466 |
| `-ftoken-injection` | 461 |
| `-fproc-macro` | 135 |
| `-fmetaclass` | 133 |
| `-ftoken-reflections` | 28 |
| `-fdecorator-eager-instantiation` | 9 |
| `-fmacro-lookup=lexical` | 5 |
| `-fnative-call` | 4 |
| `-fnative-macro-lib=` | 2 |
| `-fsplice-ctor-dtor` | 1 |

Other options:
- Kept as is: `-Wno-pedantic` 2, `-Wreturn-type` 2, `-Wno-parentheses` 1, and, only in manual or caveat files,
  `-Wall -Wextra -Wunused -O0 -O2 -fvisibility=hidden`.
- Dropped: `-fmodules`/`-fmodules-ts` (the RUN lines set up modules), `-fdiagnostics-show-caret` (manual file)
  and `-save-temps` (manual files).
- Both drivers need these flags: `%clang_cc1` for compile tests and `%clangxx` for run tests.

Lit features introduced:
- `token-injection-run`: 175 tests.
- `token-injection-open-entity`: 4 tests.

## 6. Headers the Clang side must provide

Counts are files that include the header.
- `<meta>` 458.
- Standard headers: `<string_view>` 85, `<type_traits>` 79, `<vector>` 40, `<cstdio>` 27, `<string>` 25,
  `<utility>` 19, `<concepts>` 17, `<cstddef>` 15, `<algorithm>` 13, `<ranges>` 10, `<optional>` 7,
  `<compare>` 6, `<cstring>` 6, `<functional>` 6, `<memory>` 4, `<unordered_set>` 4, `<cstdint>` 3,
  `<initializer_list>` 3, `<source_location>` 3, `<cassert>` 2, `<format>` 2, `<list>` 2, `<tuple>` 2,
  `<variant>` 2, and 1 each for `<chrono>`, `<coroutine>`, `<cstdlib>`, `<iterator>`, `<ostream>`,
  `<sstream>`, `<typeinfo>`.
- Ours, in `Inputs/`: `annotate-hash.h` 2, `mangle.h` 1, `void-order-tu.h` 1, `macro-mangle-two-tu.h` 1,
  `receiver-type-id.C` 1.
- From the GCC tree's `contrib/token-injection/include/`: `token_injection_native.h` 1 and
  `token_injection_wire.hpp` 1. These need a copy in the LLVM tree and the include rewritten, or an `-I` and a
  rewritten include.
- The `<meta>` used must be our library's `<meta>`: `std::meta::token_sequence`, `queue_injection`,
  `macro_expr`, `remove`, `define_outside`, … in libc++. That is a prerequisite for all 458 files, not a
  converter issue.

## 7. Known limitations

These are semantic differences between DejaGnu and `-verify`; the converter cannot settle them.

1. **Count per line.** One `dg-error` consumes *every* matching error on its line, since dejagnu uses
   `regsub -all`. A Clang directive consumes exactly one. The converter emits count 1, the Clang convention.
   Where Clang reports the same message twice on a line (for example nested "in token sequence injected here"
   notes), the directive needs `2` or `1+`. Not detectable statically.
2. **Notes.** GCC never requires notes: `testsuite/lib/prune.exp:64` removes every `: note:` line before the
   excess-errors check **[V]**. The coordinator's rule adds `-verify-ignore-unexpected=note` only when a test
   checks no notes (111 files).
   - That flag still *checks* the expected notes and only ignores unexpected ones.
   - It is therefore the faithful mapping for **all** tests with expected diagnostics. That means 60 more
     files: of the 171 files with `expected-*` directives, those 60 check notes. They include the 8 caveat
     files of §4.
   - `--ignore-notes=always` switches to that.
   - Recommendation: use it, or Clang notes that GCC never printed will fail tests.
3. **`dg-message` is not only notes.** GCC's dg-message matches any diagnostic kind. All 175 were mapped to
   `expected-note`. A few match messages that may not be notes in Clang, such as `constexpr_print_str`
   output (`dg-message "q0"`).
4. **Quote characters.** `.` stays a regex wildcard, so the GCC texts must be kept, as plan §7.1 intends ("our
   diagnostic texts are ours"). Plain-text directives (551 errors, 163 notes) require Clang to print exactly
   GCC's wording, including the quotes `'…'`, and GCC's way of printing types (`'int early(int)'`,
   `decltype(auto)`, `long int`). Some texts are GCC's own, not ours: "was not declared in this scope", "no
   matching function for call to", "invalid conversion … [-fpermissive]". They will not match Clang's built-in
   diagnostics. Counting those needs a pass once Clang emits something; an estimate is in the GCC-specific 15%
   of the plan [U].
5. **Locations.** Directives use GCC's line attribution (for example a note "in token sequence injected here"
   on the `queue_injection` line). Clang's locations for injected tokens are a design choice of the port.
   Column checks (8 directives) are dropped.
6. **`-pedantic-errors`.** In GCC, `dg-additional-options` tests run with the g++.dg default
   `-pedantic-errors -Wno-long-long` and `dg-options` tests do not. Clang RUN lines do not add
   `-pedantic-errors`.
7. **`-fsyntax-only`.**
   - GCC compile tests run through code generation (`-S`), so errors raised only at gimplification or mangling
     time are not seen by `-fsyntax-only`. Use `-emit-llvm -o /dev/null` if that matters.
   - The `.so`-building native tests do not exist in this snapshot: the native tests are compile-only.
   - `-fnative-macro-lib=/nonexistent/…` is kept literally.
8. **FileCheck.**
   - `CHECK-NEXT` is weaker than GCC's concatenated regex. GCC requires the next piece at the start of the next
     line; `CHECK-NEXT` accepts it anywhere on the next line.
   - `[\r\n]+` (one or more newlines) is mapped to exactly one, via `CHECK-NEXT`.
   - The first piece is unanchored in both.
9. **Skipped tests.** The 5 `dg-skip-if` tests never run in GCC. They stay disabled behind lit features and are
   not verified.
10. **Modules.** Only tokseq-1 exists. The split-file layout is untested against a Clang that has the features,
    and the `.pcm` is compiled to an object (`%clangxx -c x.pcm`) for linking.
11. **Upstream GCC tests** (`g++.dg/reflect`, `modules/token-*`) are not converted. Plan §7.1's line "the same
    converter also brings over g++.dg/reflect" should be revisited under the no-upstream rule.

## 8. Validation

- **Directive grammar [V].** `verify_check.py` re-implements Clang's `ParseDirective` from
  `clang/lib/Frontend/VerifyDiagnosticConsumer.cpp` at trunk 300a2bcecfda (lines 460-745; regex building at
  1425-1450). It checks:
  - the token, `-re`, `@+N`/`@-N`/`@N`/`@*:*`, and the count;
  - `{{` and the closing brace under the `SearchClosingBrace` nesting rule;
  - that `-re` texts contain `{{`, and `\n` conversion;
  - that relative targets lie inside the file (inside the part, for split-file);
  - that `expected-no-diagnostics` is not mixed with other directives, and that every `-verify` RUN has a
    directive.

  It builds the regex the way Clang does (`Regex::escape` on verbatim parts, `(…)` around `{{…}}` parts) and
  compiles it in Python. It also compiles all 161 together with LLVM's regex engine, as one FileCheck file of
  `CHECK-NOT: {{…}}` lines run on empty input.

  Result: **466 files, 882 directives, 161 regex directives: 0 errors, 0 LLVM regex failures**. Sanity
  checks: a deliberately broken file triggers each error class (missing `}}`, `-re` without `{{`, target out of
  range, unbalanced bracket).
- **FileCheck [V].** For each of the 27 files with CHECK lines, `/usr/lib/llvm-20/bin/FileCheck` was run on
  empty input. Every one failed only with "expected string not found", so all patterns parse. 0 failures.
- **Hand spot check of 10 tests [V]**, each diffed original against converted. All were correct: line numbers
  identical to the original (except the header), offsets right, regexes faithful.

  | test | what it covers |
  |---|---|
  | defer-block-neg | plain, `-re` `{{.}}`, warning; absolute 25 and 39 became `@-18` and `@-5` |
  | decorators/at-runtime-basic | `[\r\n]+` became CHECK/CHECK-NEXT ×4 |
  | decorators/remove-function-neg | 17 notes, absolute targets, prune caveat |
  | macro-escape-neg-1 | excess-errors gives ignore=error; `@-9` |
  | native-call-bad-lib | `[^\n]*` became `{{.*}}`, `\\(` became `(`, implied `-fnative-call` |
  | macro-query-source-location | line-sensitive: RUN at the end, line numbers kept |
  | decorators/at-runtime-tu | `Inputs/at-runtime-tu2.cc`, `-I %S/Inputs` |
  | decorators/exit-fn-template-signature | skip-if became `REQUIRES: token-injection-open-entity` |
  | meta-error-at | column prefixes stripped |
  | modules/tokseq-1 | split-file, emit-module-interface, `-fmodule-file=`, run |

- Not done: running the tests. Clang has none of the features yet, and `clang++-20 -verify` is pointless.
