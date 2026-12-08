# Generative C++ (gcpp)

**Code generation in C++** with token injection, macros, decorators and native compile-time code — a research project on how C++ could generate code at compile time, built as an experimental fork of GCC on top of C++26 reflection (P2996).

The draft paper is the best place to start: [`paper/token-injection.tex`](paper/token-injection.tex) (PDF on the [releases page](https://github.com/YiRanMushroom/cpp-token-injection/releases)).

## What this research is about

C++26 reflection can *inspect* a program, but it can generate very little of one. The most developed proposal for generation, token sequence injection (WG21 P3294, now P4380), treats code as a value: a fragment of source captured as tokens, filled in with values computed at compile time, and handed back to the compiler to be parsed.

This project implements that model in GCC and pushes it in directions the proposal does not take, to find out which designs can be made to work in a real compiler, what they cost, and where they break:

- **Macros as functions from tokens to tokens.** `name!(...)` calls an ordinary `consteval` function; its expansion is spliced into the token stream like a C macro. Macros can be called like methods (`xs.map!{ v => v + 1 }.filter!{ ... }`), and a second kind is selected by overload resolution, operators included.
- **Decorators.** `@metafn` before a declaration either replaces it with what the metafunction returns or, if the metafunction returns `void`, leaves it alone and generates code around it (e.g. a `std::formatter` specialization). Works on classes, functions, variables, aliases and templates.
- **Token reflections.** Function bodies, class definitions and declarations can be read back as tokens and re-injected.
- **Native functions.** `native_call` runs ordinary host code from a shared library at compile time, for work constant evaluation cannot do (reading files, running a shader compiler).
- **Macros in templates.** The hard part: a macro whose meaning depends on a template parameter forces the compiler to give up two-phase lookup for part of a function body.

The idea goes back almost two years of thought experiments and prototypes by the first author; AI-assisted programming made it practical to change a production compiler and test the designs on real code. The implementation was written by Claude sessions under the first author's direction, and every design decision is recorded with its reasons.

## What we learned

The examples we wanted can be written: accessors, enum operators, wrappers, a `std::variant` switch with one case per alternative, TypeScript-style arrow functions, method chains, mixins, metaclass-style transformations. The difficulties are concentrated in one place. C++'s grammar depends on meaning, and its compilation model treats parsing and constant evaluation as independent; token injection makes evaluation feed the parser again, so every ambiguity the language normally resolves behind the scenes comes back. Other languages avoid this by keeping syntactic macros (Rust, Lisp) and semantic generation (Zig, D) apart.

The paper's main open questions:

- **Two-phase lookup.** Type-directed macros in templates need the code after them to be parsed at instantiation. The most promising way out is a two-tier design: a core of *purely lexical* macros (found where they are written, blind to types, compatible with two-phase lookup) and type-directed macros as an optional extension.
- **Tokens mean nothing until parsed.** Names in tokens are looked up again where they land. We do not think a semantics-based design would do better in C++, and argue that the language should leave openings for libraries rather than pick one answer.
- **Packs.** Reflection sees instantiated entities, tokens see the written text; we think the problem is best sidestepped by working with entities instead of text.

Discussion of any of these is very welcome — please open an issue.

## A taste

```cpp
// A token sequence is a value; \(e) interpolates.
struct Point {
    int x, y;
    consteval {
        for (auto m : nonstatic_data_members_of(^^Point, std::meta::access_context::current()))
            std::meta::queue_injection(
                ^^{ auto \(std::meta::id("get_", identifier_of(m)))() const { return \(m); } });
    }
};

// A macro is a consteval function over tokens.
auto add = lambda!{ a, b => a + b };
auto r = xs.stream!{}.map!{ v => std::to_string(v) }.collect<std::list>!{};

// Decorators.
@interface struct Shape { int area() const; };
@formattable struct P { int x, y; };          // P unchanged, std::formatter<P> generated
template <class T> @value struct Box { T v; }; // applied to every instantiation
```

## Status

Everything listed above is implemented and passes its tests (about 1,900 checks for macros and injection, 120+ for decorators, 60 for token reflections, 75 for constructor/destructor splices; GCC's own reflection tests are unchanged). A few decided parts are being merged or implemented; the paper marks them, and its last section has the full status table. Known gaps are listed in the GCC tree's `KNOWN_ISSUES.md`.

This is a prototype: it has not been reviewed by GCC maintainers, and breadth was chosen over depth. It is not aimed at upstream GCC, and nothing here is a finished proposal.

## Prebuilt compilers

The latest release is [snapshot-2026-12-02d](https://github.com/YiRanMushroom/cpp-token-injection/releases/tag/snapshot-2026-12-02d) (mainline `dc6917caf7d`: decorators with structured results and decorator macros, structured native interface, `annotate`/`deannotate`/`at_runtime`, macros in modules):

- `gcc-token-injection-dc6917caf7d-x86_64-linux.tar.xz`: Linux x86_64 (Ubuntu 24.04, glibc 2.39). Run `bin/g++ ... -Wl,-rpath,<dir>/lib64`.
- `gcc-token-injection-dc6917caf7d-x86_64-w64-mingw32-ucrt.zip`: Windows x86_64, UCRT. Unpack to a short directory such as `C:\gcc` (deep paths exceed the Windows path limit); link with `-static` or put `bin/` on `PATH`.

Flags: `-std=c++26 -freflection -ftoken-injection -fproc-macro`, plus `-fmetaclass` (decorators), `-ftoken-reflections`, `-fsplice-ctor-dtor`, `-fnative-macro-lib=PATH` as needed.

## Building from source

Base: `gcc-mirror/gcc` commit `871ec62eab32d9d079279b95aa308c837b3a3c95` (snapshot gcc-17-20261122).

```sh
git clone https://github.com/gcc-mirror/gcc.git && cd gcc
git checkout 871ec62eab32d9d079279b95aa308c837b3a3c95
git apply /path/to/gcc-patches/merged-mainline.diff
mkdir ../build && cd ../build
../gcc/configure --enable-languages=c++ --disable-bootstrap --disable-multilib --disable-nls
make -j"$(nproc)"
make -C gcc check-g++ RUNTESTFLAGS="dg.exp=token-injection/*"
```

`gperf` is needed to regenerate `gcc/cp/metafns.h`. `scripts/build-win.sh <gcc-source-dir>` builds the Windows package on Linux (Canadian cross with binutils 2.47 and mingw-w64 v14.0.0, patched with `scripts/mingw-w64-stack_chk_guard-uintptr.patch`). `scripts/NativeMacros.cmake` is the CMake helper for native functions.

## Repository layout

The GCC history is not in this repository; the compiler work lives in a local GCC tree and is exported here as diffs.

| Path | Content |
|---|---|
| `paper/` | The draft paper (LaTeX) |
| `gcc-patches/` | Combined diffs against GCC; `merged-mainline.diff` is the current state |
| `recon/milestones-r1.md` | Every design decision with its date and reason (Chinese) |
| `recon/` | Reconnaissance and experiment reports |
| `token-injection-plan.md`, `tests-draft/` | The original plan and test drafts written before implementation (historical) |
| `scripts/` | Windows build script, CMake helper |

## References

- P2996, *Reflection for C++26*.
- P3294R2, B. Revzin, A. Alexandrescu, D. Vandevoorde, *Code Injection with Token Sequences*, 2024.
- P4380R1, B. Revzin, D. Vandevoorde, A. Alexandrescu, *Token Sequence Injection*, 2026.
- P0707R5, H. Sutter, *Metaclass functions for generative C++*, 2024.
- P4395R0, *Reflecting Function Bodies*, 2026.
- The Rust Reference, *Procedural Macros*.

## License

GPL-3.0-or-later (`LICENSE`). The changes to libstdc++ keep the GCC Runtime Library Exception (`COPYING.RUNTIME`), so programs compiled with the modified compiler are not covered by the GPL for that reason. The support library has no such exception. See `CONTRIBUTING.md`.

## Authors

Yiran Wang and Claude (an AI model by Anthropic). The design and its decisions are the first author's; the code, tests and most of the text were written by Claude sessions under that direction.
