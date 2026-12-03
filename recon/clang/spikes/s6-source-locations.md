# S6: source-location budget and cost of expansion locations for injected tokens

Phase-0 spike for plan §5.2 (Notes), §6.2 P1/P2/P10, §6.3 and §6.4 S6.

**Setup.**
- Trunk `/opt/clang-ti/llvm-project` at `300a2bcecfda` (2026-12-02).
- Harness linked against the main build `/opt/clang-ti/build`: RelWithDebInfo, shared libs, **assertions on**.
- Everything is in `/opt/clang-ti/scratch/s6-locations/`:
  - `s6.cpp`, `build.sh`, `run.sh`;
  - results: `results.txt`, instruction counts `cg.txt` and `cg.sh`, the real-macro run `part3.txt` and
    `part3.sh` (inputs `m_*.cpp`, `h_*.cpp`, `genmacro.py`), the diagnostics demo from `./s6 diag 1`.

**Measurement caveat.**
- The machine ran at load average 77–94 on 30 vCPUs throughout. Times below are **thread CPU time**, inflated by
  SMT and cache contention, so read them as upper bounds.
- The **instruction counts (callgrind) are exact** and are the numbers to compare.

**[V]** = checked in source or measured; **[U]** = estimate.

## 0. Conclusions

1. **The budget is not a risk with per-run entries.**
   - A 100-token injection uses **357 B** of the 2^31 offset space, whatever the number of runs or entries. It
     exhausts the space only after **6.0×10^6** injections.
   - Our benchmark sizes, 10^4 macro calls, use 3.6 MB (0.17%) [V].
2. **Offset ≈ characters, entries ≈ memory and time.**
   - Offset per entry is `span + 1`. So per-token entries use the *same* offset as per-run entries, but they cost
     100× the entries: 2.8 GB RSS at 10^6 injections, and ~100 instructions per entry [V].
   - Rule: **one entry per run (per literal), never per token.**
3. **Receiver chains are the one pattern that matters.**
   - Re-wrapping the receiver in a new nested macro-arg entry at each of 8 stages costs **3276 B, 72 entries and
     66.6K instructions per call**. That exhausts the space at **6.5×10^5 calls**; measured, the run stopped at
     653,063.
   - The entry count grows quadratically with chain depth: d + d², because each stage's receiver is split into
     2s−1 runs across the previous stages' entries.
   - **Reusing** the locations of re-injected unchanged tokens costs **112 B, 8 entries and 7.9K instructions per
     call**, so 1.9×10^7 calls.
   - In the existing renderer the nested entries add **no visible note** for a diagnostic inside the receiver (§3).
   - Recommendation: reuse.
4. **Synthesized tokens.**
   - `CreateString`-style per-token scratch + expansion costs 814 B and 100 entries per 100 tokens.
   - Batching into scratch with one expansion entry per scratch run costs 726–913 B and 1.1–1.2 entries.
   - Scratch spelling costs about 2× the offset of source spelling: still 2.4–3.0×10^6 injections.
5. **Replay cost.**
   - `EnterTokenStream` + `Lex` of 101 tokens is 24.6K instructions with file locations and 25.7K with run5
     expansion locations.
   - Locations add **≈5%** to the replay itself [V].
6. **Wording.**
   - Today an expansion whose start is not a macro name prints "expanded from macro 'consteval'" or "expanded from
     macro '!'", and scratch-spelled tokens print "expanded from here" [V, demo].
   - Fix: a **kind byte in `ExpansionInfo`'s padding** (no size change), a switch in
     `DiagnosticRenderer::emitSingleMacroExpansion`, and one field in the `SM_SLOC_EXPANSION_ENTRY` record (§4).

## 1. How offset space and entries are consumed [V]

**Cost of one entry.**
- `SourceManager::createExpansionLocImpl` (`clang/lib/Basic/SourceManager.cpp:703-731`) pushes one `SLocEntry`
  onto `LocalSLocEntryTable` and one offset onto `LocalLocOffsetTable`. It advances `NextLocalOffset` by
  **`Length + 1`**.
- On overflow past `CurrentLoadedOffset` it reports `err_sloc_space_too_large` and then
  `report_fatal_error("ran out of source locations")` (`:718-727`). This is not recoverable.
- `CurrentLoadedOffset` starts at `MaxLoadedOffset = 2^31` (`SourceManager.h:756`). Loaded (PCH/module) entries
  grow down from it and local ones grow up from 0, so both share 2^31.
- Files cost `size + 1` (`SourceManager.cpp:651-665`).

**Memory per entry.**
- `sizeof(SLocEntry) == 24` (measured). It holds a 31-bit offset and an `IsExpansion` bit, then a union of
  `FileInfo`, which has a pointer and so forces 8-byte alignment, and `ExpansionInfo`.
- `ExpansionInfo` holds 3 `SourceLocation`s and a bool: 13 bytes used of 16, **3 bytes of padding**
  (`SourceManager.h:362-378`, `475-500`).
- Plus 4 B in `LocalLocOffsetTable`, so **28 B per entry**, about 40 B on average with vector growth.

**Clang macros** (`clang/lib/Lex/TokenLexer.cpp`).
- **Body.** One entry per expansion covers the **whole definition text** (`MacroDefLength`, `:63-81`). Body
  tokens get `MacroExpansionStart + relative offset` (`getExpansionLocForMacroDefLoc`, `:1015-1027`).
- **Arguments.** Each *use* of a parameter gets macro-arg entries for the argument tokens, one per run
  (`updateLocForMacroArgTokens` `:1119-1138`, `updateConsecutiveMacroArgTokens` `:1038-1116`).
  - A run is the same `FileID` with tokens at most 50 bytes apart (`MaxDistance`, `:1050`).
  - The length is the character span of the run.
  - A single token gets its own entry.

**Scratch** (`clang/lib/Lex/ScratchBuffer.cpp:21-80`).
- Chunks are 4060 B, each a `FileID` costing 4061.
- `getToken` writes `'\n' text '\0'` (`Len + 2`). Each call does a `getFileID` and clears the chunk's
  `SourceLineCache`.
- `Preprocessor::CreateString` (`Preprocessor.cpp:529-541`) adds an expansion entry of `Len + 1` per token.

**Lookup.**
- `getFileID` (`SourceManager.h:1921-1926`) first tries the one-entry cache `LastFileIDLookup`.
- `getFileIDLocal` (`SourceManager.cpp:837-904`) then does 8 linear probes backwards and a binary search over
  `LocalLocOffsetTable`.
- `getDecomposedSpellingLoc` and `getDecomposedExpansionLoc` do one `getFileID` per nesting level.
- `getPresumedLoc` adds a line-table binary search.
- `getFileLoc` follows the *spelling* for macro-arg entries and the expansion start for body entries
  (`getFileLocSlowCase`, `SourceManager.cpp:943-957`).

## 2. Harness measurements [V]

`s6.cpp` builds a real `SourceManager`, `Preprocessor`, `ScratchBuffer` and `TextDiagnosticPrinter`.
- A definition buffer holds the 100-token literal once: C++ token mix, 257 chars of tokens with one space between
  them. With `\(x)` interpolations at the run boundaries, the literal is 356–451 chars.
- It also holds the stage literal `((\(r)) + 1)` and a 100-token receiver (356 chars).
- The main file has one call-site line per injection.
- Per injection, the patterns create:

| Pattern | Per injection |
|---|---|
| `runR` | R expansion entries (spelling = run start, expansion = call site) |
| `tok` | 100 entries |
| `chain_nested` | for each of 8 stages: 1 body entry for the stage literal, plus macro-arg entries for the receiver runs, partitioned exactly as `updateConsecutiveMacroArgTokens` does |
| `chain_reuse` | 1 body entry per stage; the receiver keeps its locations |
| `synth_tok` | `ScratchBuffer::getToken` + 1 entry per token |
| `synth_run` | `getToken` per token, then 1 entry per run of consecutive scratch tokens |
| `synth_join` | one `getToken` of the space-joined text + 1 entry |
| `replay_*` | `EnterTokenStream(…, DisableMacroExpansion=true, IsReinject=true)` of 100 tokens + `eof` sentinel, then `Lex` until the sentinel |

### 2.1 Cost per injection

Offset, entries and Ir are exact. µs is CPU time, the median of the 10^4/10^5/10^6 runs.

| Pattern | Offset per injection | Entries per injection | Ir per injection (callgrind) | µs per injection | Exhausts 2^31 at |
|---|---:|---:|---:|---:|---:|
| run1 | 357 B | 1 | 1,555 | 0.37 | 6.0×10^6 |
| run5 | 357 B | 5 | 2,041 | 0.73 | 6.0×10^6 |
| run20 | 357 B | 20 | 3,919 | 1.96 | 6.0×10^6 |
| tok | 357 B | 100 | 11,520 | 8.1 | 6.0×10^6 |
| chain_nested (8 stages, per call) | 3,276 B | 72 | 66,610 | 19.9 | **6.56×10^5** (run stopped at 653,063) |
| chain_reuse (8 stages, per call) | 112 B | 8 | 7,854 | 2.3 | 1.9×10^7 |
| synth_tok | 814 B | 100.1 | 21,567 | 10.9 | 2.6×10^6 |
| synth_run | 913 B | 1.23 | 13,491 | 3.7 | 2.35×10^6 |
| synth_join | 726 B | 1.09 | 11,711 | 3.9 | 3.0×10^6 |
| replay_noloc (101 tokens lexed) | 0 | 0 | 24,578 | 7.9 | — |
| replay_run5 (101 tokens lexed) | 357 B | 5 | 25,747 | 9.3 | 6.0×10^6 |

**Reading the table.**
- About 1.45K Ir per injection is harness overhead (sampling RNG, loops). The marginal cost is **≈100 Ir per
  entry**: (tok − run1) / 99 = 101.
- The offset is the same for run1 … tok (357 B). The offset of a set of entries is Σ(span + 1). With
  single-space separators that is Σ token length + number of tokens, however the tokens are split. Whitespace and
  comments inside a run count. In general: **offset ≈ characters of the spelled text (+1 per entry)**.
- `synth_*` include the harness's string building; the scratch `getToken` is about 100 Ir per token.
- The 72 entries of `chain_nested` are Σ over s = 1..8 of (1 + (2s−1)). Stage s sees a receiver made of tokens from
  the previous stages' body and arg entries, which are different `FileID`s, so the runs break at every boundary.
  - Depth 32 would give 1,056 entries per call [U].
  - Offset grows linearly: one receiver span per stage, ≈410 B here.

### 2.2 Memory (RSS at the end; the process baseline is 29 MB)

| Pattern | 10^4 | 10^5 | 10^6 |
|---|---:|---:|---:|
| run1 | 33 MB | 38 MB | 83 MB |
| run5 | 34 MB | 48 MB | 194 MB |
| run20 | 39 MB | 91 MB | 603 MB |
| tok | 60 MB | 311 MB | **2.79 GB** |
| chain_nested | 53 MB | 232 MB | 1.34 GB (at 653K calls, space exhausted) |
| chain_reuse | 35 MB | 58 MB | 276 MB |
| synth_tok | 65 MB | 357 MB | **3.26 GB** |
| synth_run | 38 MB | 84 MB | 553 MB (scratch buffers: 0.9 GB of offset is mostly memory) |
| synth_join | 37 MB | 75 MB | 462 MB |

### 2.3 Lookups on random injected locations

ns per call, CPU time on the loaded machine. These are random accesses, so the worst case: no cache hits, cold
memory.

| Entries in TU | getFileID | getDecomposedSpellingLoc | getPresumedLoc |
|---|---:|---:|---:|
| 10^4 (run1 ×10^4) | 218 | 351 | 817 |
| 10^5 (run1 ×10^5) | 412 | 716 | 1,328 |
| 10^6 (run1 ×10^6) | 725 | 1,125 | 4,322 |
| 5×10^6 (run5 ×10^6) | 2,035 | 1,936 | 5,844 |
| 2×10^7 (run20 ×10^6) | 2,625 | 2,313 | 6,064 |
| 10^8 (tok ×10^6) | 3,278 | 3,051 | 7,572 |
| 4.7×10^7 nested 8 deep (chain_nested) | 3,164 | 5,367 | 6,504 |
| file locations only (replay_noloc) | 2.5 | 8.5 | 94 |

- Cost grows with log(entries) and with cache misses; nesting multiplies the decomposition cost by the depth.
- The parser's lookups are mostly local: the one-entry cache and the linear probes from the newest entry. So these
  random costs matter for diagnostics and serialization, not for parsing.
- Keeping entries per run keeps a realistic TU in the 10^4–10^6 range.

## 3. Real-world analogue and the current diagnostics [V]

**Part 3**, trunk `bin/clang -cc1 -fsyntax-only -print-stats`.
- Input: 10^5 expansions `s += M(s + i);` of a function-like macro with a 97-token body.
- `m_1` uses the parameter once and `m_16` uses it 16 times. `h_*` is the `-E` output (hand-written equivalent).

| File | Local SLocEntries | Offset used | Per call (minus the main file, ≈2.09 MB) | `-E` user | `-fsyntax-only` user |
|---|---:|---:|---:|---:|---:|
| m_1_10000 | 20,004 | 1.98 MB | ≈177 B | | |
| m_1_100000 | 200,004 (2 per call) | 19.8 MB | ≈177 B | 3.68 s | 26.5 s |
| h_1_100000 | | | | 2.76 s | 29.5 s |
| m_16_10000 | 170,004 | 3.31 MB | ≈325 B | | |
| m_16_100000 | 1,700,004 (17 per call) | 34.6 MB | ≈325 B | 5.96 s | 35.4 s |
| h_16_100000 | | | | 3.20 s | 34.0 s |

- Each parameter use is one more entry with the argument's span. The body is one entry of the full definition
  length (≈160 chars).
- 10^5 heavy macro calls use 1–1.6% of the space.
- The `-fsyntax-only` time is Sema-bound. Hand-written code is as slow or slower under this load, so location
  work is invisible.
- `-E` shows about 9–28 µs per expansion of preprocessing, including printing. The assertions build is slower than
  system clang-20, which gave the same entry counts.

**Diagnostics demo** (`./s6 diag 1`, real `TextDiagnosticPrinter` on locations built as we would build them).

| Expansion start (`ExpansionLocStart`) | What prints |
|---|---|
| `m` of `m!(x)` | `main.cpp:1:1: error` at the call, then `def.hpp:1:78: note: expanded from macro 'm'` at the spelling inside the literal. **Already right for macro calls.** |
| `!` | `note: expanded from macro '!'` |
| `consteval` (block injection) | `note: expanded from macro 'consteval'` |
| synthesized token in scratch | `<scratch space>:2:1: note: expanded from here` (`getImmediateMacroNameForDiagnostics` returns empty for scratch spellings, `Lexer.cpp:1158-1181`) |
| receiver token interpolated with a macro-arg entry, 1 or 2 stages nested | error at the **receiver's own spelling** (`def.hpp:3:22`) and **no notes**. `getFileLoc` follows the spelling of arg entries, and `emitMacroExpansions` drops arg levels whose ranges stay inside the argument (`DiagnosticRenderer.cpp:475-540`, `IgnoredEnd`). |
| stage-1 literal token, through stage 2 | error at the call, then `note: expanded from macro 'm'` at `((\(r)) + 1)` |

**Layout.**
- `DiagnosticRenderer::emitDiagnostic` puts the error at `getFileLoc()`, the outermost site
  (`DiagnosticRenderer.cpp:85-101`).
- It then prints one note per level, outer to inner, each at the level's **spelling**
  (`emitSingleMacroExpansion`, `:401-423`).
- GCC (`gcc/cp/error.cc:4626-4670`) prints context lines innermost first, *at the sites*.

## 4. Recommendations

### 4.1 Location scheme

1. **One body-like entry per literal evaluation.**
   - Create it with `createExpansionLoc(spelling = start of the literal's spelled span, start = end = injection
     site)`, covering the literal's whole spelled span including the text of its interpolations, as `TokenLexer`
     does for a macro body.
   - Literal tokens get `entry + (offset in the literal)`.
   - The cost is 1 entry and about the literal's character length, whatever the number of interpolations.
   - Never one entry per token.
2. **Interpolated sequences and re-injected unchanged tokens keep their existing locations. No new entry.**
   - This covers a receiver, a macro argument, or a sequence spliced with `\(s)`.
   - It is what `chain_reuse` measures: 8 instead of 72 entries, 112 B instead of 3,276 B, and 7.9K instead of
     66.6K Ir per 8-stage call.
   - It gives the same diagnostics as a Clang macro argument in the common case (error at the argument's spelling,
     no note).
   - The one loss is a straddling range, such as `(r) + 1` underlined across receiver and literal: it gets no
     "through stage k" note.
   - If that turns out to matter, use macro-arg entries (`createMacroArgExpansionLoc`, expansion = the `\(…)`
     location) only for sequences that came straight from source tokens. Their run count stays 1.
3. **Synthesized tokens** (`tokenize`, identifiers and strings made from values, `info` and entity tokens).
   - Write all tokens of one injection consecutively into a scratch buffer: one `getToken` of the space-joined
     spellings, or a scratch writer of our own with the same `<scratch space>` name.
   - Cover them with **one expansion entry per scratch chunk** (expansion = injection site).
   - Do not use `CreateString` per token: that is 100× the entries, and 3.3 GB RSS at 10^6.
   - Tokens with no spelling text (annotation and entity tokens) can take the location of the injection site.
4. **Macro calls `name!(...)`.** Set `ExpansionLocStart` to the `name` token and `ExpansionLocEnd` to the `)`.
   Clang then already prints "expanded from macro 'name'".

### 4.2 Budget limits and a guard

- **Rule of thumb.** Offset per injection ≈ characters of the literal's spelled text, plus 2× the characters of
  synthesized tokens, plus, in the nested variant only, the span of every re-wrapped sequence per stage.
- **Budget for us** [U]: half of 2^31 (1 GB). That leaves the other half for files, headers, PCH/module entries and
  ordinary macros. Large real TUs use tens to a few hundred MB.

| Workload | Per call | Benchmark (10^4 calls) | Calls that fit in 1 GB |
|---|---:|---:|---:|
| macro call or injection, 100-token literal | 0.36 KB | 3.6 MB (0.3%) | **3×10^6** |
| same, all 100 tokens synthesized (batched) | 0.73–0.91 KB | 9 MB | **1.2×10^6** |
| receiver chain 8 × 100 tokens, reuse | 0.11 KB | 1.1 MB | **10^7** |
| receiver chain 8 × 100 tokens, nested arg entries | 3.3 KB | 33 MB (3%) | **3.3×10^5** |
| same, chain of 32 [U] | about 13 KB, about 1,100 entries | 130 MB | about 8×10^4 |

- **Guard (cheap, recommended).** Before creating an injection's entries, check
  `SM.getNextLocalOffset() + needed > 1.5 GB`.
  - Past that, stop creating expansion entries for the rest of the TU. Injected tokens then take the injection
    site's location: one location for the whole sequence, zero offset.
  - Warn once ("too many injected tokens; injected code is no longer traced in diagnostics").
  - This turns the fatal "ran out of source locations" into degraded notes.
  - Clang itself has no such fallback (FIXMEs at `SourceManager.cpp:721-725`).

### 4.3 Wording of our expansions: least invasive change (which files)

**Kind byte in the padding.**
- **`clang/include/clang/Basic/SourceManager.h`**: add `uint8_t Kind` to `SrcMgr::ExpansionInfo` after
  `ExpansionIsTokenRange`. It goes into the existing padding, so `SLocEntry` stays 24 B.
- Values: `enum class ExpansionKind : uint8_t { Macro, MacroCall, Injection, AtRuntime, SetBody, SetInitializer }`.
- Add a getter, a parameter on `ExpansionInfo::create`, and a `Kind` parameter (default `Macro`) on
  `SourceManager::createExpansionLoc`.
- Body-like entries keep start and end valid, so `isMacroBodyExpansion`, fix-it suppression and
  `isAtStartOfMacroExpansion` treat them as macro bodies unchanged.

**Pass-through.**
- **`clang/lib/Basic/SourceManager.cpp`**: pass the kind through. Optionally print it in the SLocEntry dump.

**Renderer.**
- **`clang/lib/Frontend/DiagnosticRenderer.cpp`**, `emitSingleMacroExpansion` (`:401-423`): if the entry's kind is
  not `Macro`, choose the text by kind and skip `getImmediateMacroNameForDiagnostics`.
  - `MacroCall` uses the name token at the expansion start, read directly, so it also works for scratch-spelled
    bodies.
- Proposed texts in Clang's layout (the note sits at the spelling inside the literal; the error is at the site):

| Kind | Note text |
|---|---|
| MacroCall | "expanded from macro 'name'" |
| Injection | "expanded from injected token sequence" |
| AtRuntime | "expanded from code queued by at_runtime" |
| SetBody | "expanded from body set by set_body" |
| SetInitializer | "expanded from initializer set by set_initializer" |

- `TextDiagnostic` and `SARIFDiagnostic` inherit this, so nothing else changes there.

**Name lookups elsewhere.**
- **`clang/lib/Lex/Lexer.cpp`**: `getImmediateMacroName` and `getImmediateMacroNameForDiagnostics` (`:1111`,
  `:1158`) return `{}` for the non-macro kinds.
- Sema warnings that compare macro names (`NULL`, `true`, …; e.g. `SemaChecking.cpp:13552`, `ParseExpr.cpp:2391`)
  then never see "consteval" as a macro name.

**Serialization.**
- **`clang/lib/Serialization/ASTWriter.cpp`**: the `SM_SLOC_EXPANSION_ENTRY` record (`:2458`) and its abbreviation
  in `CreateSLocExpansionAbbrev` (`:2122`).
- **`clang/lib/Serialization/ASTReader.cpp`**: the reader at `:2076`.
- Write the kind as one more field, or pack it with `ExpansionIsTokenRange` in `Record[4]`, so the abbreviation is
  unchanged. Needed so that PCH, modules and clangd preambles keep the wording.

**Alternative (owner decision): GCC's layout.**
- GCC puts the error at the spelling inside the literal and prints the notes "in token sequence injected here" at
  the sites.
- In Clang that would mean changing `getFileLoc()` for injection kinds in `DiagnosticRenderer::emitDiagnostic` and
  emitting the notes at `getImmediateExpansionRange(L).getBegin()`.
- It is more invasive: `-verify` matches diagnostics at the file location, so converted tests would expect errors
  at different lines, and SARIF and clangd use `getFileLoc()` too.
- Clang's own layout with the kind wording is the minimal change.

### 4.4 Relation to the plan

- **P1 confirmed.** Per-run entries cost about 100 Ir each, and locations add about 5% to replay.
- **P2: the plan's 480 MB estimate for 10^5 eight-stage calls was pessimistic.**
  - Measured with nested entries: 328 MB (3.3 KB per call).
  - With reuse: 11 MB.
- **§6.3: "`SLocEntry` memory about 24–40 bytes per entry" holds.** 24 B plus 4 B, so 28–40 B with growth.
- **For 3b (receiver chain), reuse brings Clang's location cost to about 1K Ir per stage.** GCC's
  `cp_materialize_injection` costs about 36K Ir per 8-stage call.
- **P10 (tooling): unchanged.** Expansion locations with source or scratch spellings satisfy the `SourceManager`
  invariants; the `IsReinject` token-watcher gap remains.
