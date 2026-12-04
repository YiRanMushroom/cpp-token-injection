# Feasibility: calling templates through native code at compile time

Question (user, 2026-12-04): a call of a template passes the template and its arguments; the compiler wires everything; the implementation side instantiates and compiles that specialization; one compile per instantiation, cached for the same arguments. Is it possible, and is it fast enough?

Scope: **Clang only.** General template support will not be done for GCC (user: "gcc基础设施不行"); GCC keeps explicit instantiation (step b).

Baseline assumed: `<gtl/native_eval>` (wire values, `@native_consteval`, signature check value), step (a) native sources built by the compiler into a two-level content-addressed cache (objects keyed by compiler version, options and source+header contents; libraries keyed by the set of object hashes; shared across TUs and projects, parallel, concurrent-safe), step (b) explicit instantiation dispatched by a signature check that includes the template arguments.

## Verdict

Yes, for a well-defined subset of template arguments, and the cost is acceptable once the native side's headers are precompiled. Recommended path:

1. **Variant A (out of process) on top of the step (a) cache**: one generated TU per new specialization, compiled against a cached PCH/PCM of the native headers into a **small per-instantiation library that links against the already-loaded base library**. Never relink the base library.
2. Optional later: **C1' (in-process side interpreter)**, the same generated text compiled by a persistent host-triple `clang::Interpreter` and JIT-linked. It cuts the miss cost from about 0.3 s to tens of ms and reuses A's argument rule and cache keys.
3. Do not pursue Variant B (JIT of the compile-time TU's own template), C2 as a separate mechanism, or relaxing the bytecode interpreter.

## 1. Variant A: generated TU, out of process

On a call of `@native_consteval` template `f<Args...>` with no matching symbol in the loaded libraries (an explicit instantiation from step (b) wins if present):

```
// generated: <cache>/inst/<key>.cpp
#include <gtl/native_eval>
#include "<every header the native sources include, in order>"   // or: -include-pch / import of the native prelude
template double geo::area<geo::point>(const geo::poly<geo::point>&);   // spelled from the call
// the @native_consteval_implementation wrapper template is instantiated the same way,
// its exported symbol named from the signature check value (identical to step (b)'s naming)
```

Compile it with the compiler's own driver, using the host triple and the `-fnative-source-options=`, then link it as a shared library against the base native library, load it, and call. The cache key is (compiler version, options, hash of the native prelude, canonical text of the instantiation line).

**Consequence for native code layout:** templates offered this way must be *defined in headers* of the native side, as in ordinary C++. Including the native `.cpp` files would duplicate their non-inline definitions in every instantiation library.

### Spelling template arguments: the rule

The generated TU is a different world: a different TU, possibly a different triple, possibly a different standard library build. A template argument is meaningful there only if it names *the same entity*. Clean rule:

> **Every template argument must be a type, value or template that the native side can name by the same fully qualified name, with every class, enum and template it involves defined in a header the native sources include.**

Mechanically checkable in Clang: walk the canonical argument; for each `TagDecl`/`TemplateDecl` require external linkage, namespace scope (or a member of such a class), not in an anonymous namespace, and a defining file that is in the native prelude's header set (known from step (a)'s `-M` of the native build). Diagnose otherwise: "template argument 'X' is not visible to the native side (defined in 'main.cpp', not in a header of the native sources)".

| Argument kind | Status | Notes |
|---|---|---|
| Built-in and compound types (`int`, `T*`, `T&`, `const T[4]`, function types) | sound | Spell the target's canonical type. `long`/`wchar_t`/`size_t` differ between Windows and Linux; the signature check value catches a mismatch when host ≠ target. |
| Class/enum types from a shared header, wire or not | sound | Only *wire* types may cross as values (parameters/results). A non-wire class is fine as a pure type argument (`area<point>` where only `poly<point>` crosses as a wire). |
| Specializations (`std::vector<geo::point>`) | sound, recursively | `std::` types exist on both sides, but the host standard library may differ from the target's; values cross only as wire tuples, so this is harmless. |
| Types defined only in the main TU | rejected | No definition on the native side. Remedy: move to a shared header. |
| Closure types (lambdas), local classes, unnamed or anonymous-namespace types | rejected | Not nameable, or a distinct entity per TU. No sound spelling exists. |
| Integral/enum/`bool`/`char` NTTPs | sound | Spell the value as a literal of the parameter type; check it fits the host type. |
| Floating-point NTTPs | sound | Hexadecimal float literal (exact). |
| Class-type NTTPs (C++20 structural) | sound only for aggregates of the above, in a shared header | Spelled as `T{...}` recursively. Reject classes with private members (no spelling) unless they are wire types with a constexpr constructor. |
| Pointer/reference NTTPs | rejected (except `nullptr`) | Addresses belong to the compile-time side; even a named object with linkage would be a *different object* in the native process. |
| Template template arguments | sound if the template is in a shared header | Spell the qualified name. |
| Packs | sound | Element-wise, each element under the same rule. |
| Reflections (`std::meta::info`) as NTTP | rejected | Use the structured native interface instead. |

## 2. Variant B: in-process JIT of the compile-time template (rejected)

The idea: instantiate the template in the current `Sema`, CodeGen it into a side `llvm::Module` (`CreateLLVMCodeGen` on the same `ASTContext`, as `clang/lib/Interpreter/IncrementalAction.cpp` does with `GenModule()`), then JIT it with ORC (`OrcIncrementalExecutor`). No separate native source would be needed. It fails on four counts:

- **Layout is the target's.** The AST and CodeGen are laid out for the TU's target triple. When cross-compiling (Windows host for a Linux target, or any embedded target) the code cannot run on the host. `Interpreter` deliberately uses `llvm::sys::getProcessTriple()`. B would work only when target == host *and* the C++ ABI and runtime match. The wire design exists precisely so that values cross without sharing layout.
- **Runtime library inside the compiler process.** JIT code compiled from the user's headers needs *that* standard library's symbols. On Linux our clang is linked against the system libstdc++ (`LLVM_ENABLE_LIBCXX=OFF`), so headers from a newer GCC can reference symbols the loaded `.so` lacks. On Windows the clang package is built with llvm-mingw's libc++; a user on libstdc++ headers would need `libstdc++-6.dll` loaded explicitly into `clang.exe` alongside libc++ (two C++ runtimes in one process, workable only because nothing crosses but wires). If libc++ is linked statically into `clang.exe`, its symbols are not resolvable by the JIT at all. Exceptions through JIT'd code on Windows x64 also need `.pdata` registration (ORC COFF platform), which is less mature than ELF.
- **Calls out of the instantiation.** CodeGen emits references to every ODR-used function. Inline and template functions can be instantiated and emitted on demand, but a non-inline function of the user's TU (declared, defined later or in another TU of the user's program) has no address anywhere. Such calls must be diagnosed; in practice that excludes most real code.
- **Sema/CodeGen coupling mid-TU.** Constant evaluation can run anywhere, including inside an incomplete class or before key functions are defined. Instantiating is fine (Clang already instantiates constexpr functions on demand, and [temp.point] allows the extra point of instantiation, IFNDR if meanings differ). But forcing `PerformPendingInstantiations` for non-constexpr callees early, emitting vtables whose key function is not yet seen, and running a second CodeGenModule over a live ASTContext are each a source of asserts. None of it is exercised by clang-repl, whose units are always complete top-level declarations.

**Why the constant-expression bytecode interpreter cannot just run non-constexpr code (confirmed).** `clang/lib/AST/ByteCode/Pointer.h`: a `Pointer` is `Storage { Int, Block, Fn, Typeid, String, Opaque }`, and a `Block` is a descriptor-managed abstract object (inline descriptors, init maps), not target bytes at an address. Calling a non-inline function means real addresses and real memory layout (FFI). Passing a `Block` out would need marshalling every object reachable from it, and pointers coming back could not be mapped to Blocks. Beyond FFI, non-constexpr bodies may contain `reinterpret_cast`, inline asm, type punning and syscalls, which have no abstract semantics. The only FFI the evaluator can soundly do is scalars and wire values to a native function, which is exactly `native_call`.

## 3. Variant C: an intermediate form the compiler evaluates

**C1, native sources as a module (BMI/PCM).** There are two readings:
- *Import into the current TU* and instantiate there. This inherits all of B's problems (target layout, runtime library, mid-TU CodeGen), plus it makes native-side declarations visible to and mergeable with user code. Rejected.
- **C1': a side host-triple `clang::Interpreter`** (separate `CompilerInstance`/`ASTContext`/`Sema`, created lazily once per compilation) that loads the cached PCM/PCH of the native prelude, then for each new specialization parses the *same generated line as Variant A* incrementally (`IncrementalParser::Parse`), CodeGens it and JIT-links it against the already-loaded base library. This is Variant A done in-process. It keeps A's naming rule and has none of B's layout problems: host triple, host-parsed headers, values cross as wires. Remaining risks: runtime library resolution in the compiler process (the same issue as B, but only for the native side's own library, which is chosen by `-fnative-source-options=`, not by the user's target), and Windows ORC/COFF maturity. One more caution: the `wt-infra` build's clang-repl currently asserts on startup (stale shared libraries in a `BUILD_SHARED_LIBS` build), so it was not usable for the measurement; the upstream baseline build's clang-repl was used instead.
- **ORC `ObjectCache`** lets the JIT'd object be stored in step (a)'s object level under A's key. A hit then JIT-links a cached object, with no frontend and no linker.

**C2, native sources as cached bitcode, JIT-linked on load.** This adds nothing over the native cache. A cached `.so` loads in **0.6 ms** (`dlopen` + call), versus 60-120 ms for `lli` on an equivalent module, and bitcode cannot instantiate new templates. Its only good idea, caching the compiled unit and linking it in-process, is covered by C1' with `ObjectCache`. Rejected as a separate mechanism.

## 4. Efficiency (measured)

WSL, 30 cores. The Clang builds are RelWithDebInfo with assertions and `BUILD_SHARED_LIBS=ON`, so absolute times are pessimistic (a Release, static build typically starts noticeably faster). The TU includes `<string>`, `<vector>` and `<cmath>`, defines a small polygon template, explicitly instantiates two functions and links a shared library (`/opt/clang-ti/scratch/nattmpl-timing`).

| Step | Time |
|---|---|
| Empty TU to `.so` (driver + cc1 + link floor) | 0.27 s |
| Instantiation TU to `.so`, textual headers, -O0 / -O2 | 0.77 s / 0.72-0.92 s |
| Same, plus `<meta>` and `<gtl/native>` with `-freflection -ftoken-injection` | 0.93-1.03 s |
| Split: frontend only / compile to `.o` / link `.o` to `.so` | 0.49 / 0.50 / 0.19 s |
| **With a PCH of the native header** (built once in 0.86 s) | **0.31 s** |
| **With a PCM of the native module** (built once in 0.57 s, 6.8 MB): compile `.o` / link | **0.07 s / 0.17 s** |
| Cache-key work: preprocess + sha256 of the TU | 0.08 s (or hash the cached header set, which is near 0) |
| Cache hit: `dlopen` + `dlsym` + call | 0.6 ms |
| In-process stand-in (upstream clang-repl): headers + instantiation + JIT, including process start | 0.39 s; headers alone 0.21 s, so about 0.2 s for the instantiation, unoptimised path |
| `lli` on the linked bitcode (startup + JIT) | 0.06-0.14 s |

Reading:
- **Miss cost.** About 0.8-1.0 s cold; **about 0.25-0.3 s with the native prelude precompiled**, where the link and process start dominate; tens of ms with C1' after a one-time 0.2-0.5 s side-interpreter start. A TU needing 20 *new* specializations costs about 6 s with A+PCH. That is acceptable for a one-time miss, since the cache is shared across TUs and projects.
- **Hit cost.** Hashing the key plus about 1 ms per library load. Negligible.
- **Precompiling the native prelude belongs in step (a)'s cache.** Key it by the header set hash; it is the single largest saving.

**Two-level cache and growing libraries.** A per-instantiation build adds one *object* to the shared object level, which is right. At the library level there are two options:
- *Relink the base library with the new object:* about 0.2 s per new specialization, and it grows with base size. Worse, it **cannot replace a library already loaded during this constant evaluation**. `dlopen` of the same path returns the old handle, and Windows locks the loaded DLL. A new path loads a *second copy* of every native global, so state silently diverges between calls. **Do not relink.**
- *One small library per instantiation (or per batch), linked against the base library:* Linux uses `DT_NEEDED` on the base `.so`; DynamicLibrary opens with `RTLD_GLOBAL`, so vague-linkage symbols unify. Windows links against the base DLL's import library, which needs the base built with `--export-all-symbols` or explicit exports. Template static data members and inline variables are *not* unified across DLLs on Windows: each library gets its own copy. Document this as a restriction ("no mutable state in inline variables of instantiated templates on Windows"), or make the wrapper instantiate such state only in the base library. Library key = {base library hash, object hash}.
- *Batching:* within one TU, every request is needed immediately by constant evaluation, so requests cannot be batched before the first result. Batching only helps across a build. A build-system pre-pass is possible (record misses with `-fnative-instantiations-out=`, build them in parallel, recompile), but it doubles the compile of affected TUs. Parallelism comes for free across TUs, since concurrent misses on different keys build in parallel and identical keys are coalesced by the cache's atomic publish.

**Build systems.**
- *Dependency tracking:* the main TU's `-MD` output must list every native source and every header of the native prelude. The existing `depend_on_file` hook and the native library loader already add to dependency output.
- *ccache:* it hashes the preprocessed TU plus the command line, so changing a native source would give a **false hit**. Treat `-fnative-source=` as "unsupported, do not cache" unless ccache is configured with `extra_files_to_hash`. The CMake function should set this.
- *Distributed builds* (distcc, icecc, remote execution): native sources and headers must be shipped, and native code runs on the remote host, which must be the declared host OS (Linux or Windows UCRT only).
- *Reproducibility:* a hit and a miss must give the same compile result. That holds if native code is deterministic; library bytes do not need to be identical. Include `-fnative-source-options=` and the host triple in every key.

## 5. Determinism and safety

- The same input gives the same output provided native code is a pure function of its wire arguments and of files it declares with `depend_on_file`. Instantiation order does not matter, since each call is independent. The cache is a pure memo: it must never change results, only latency.
- Native code is arbitrary code run by the compiler. This is already true for native macros, so templates add no new trust boundary. They do add *new compiles triggered by user code*. The generated TU contains only names and literals derived from the checked template arguments (never user-supplied text), so no injection beyond what the native sources already allow.
- Failures (compile error in the generated TU, link error) must surface as a diagnostic at the call. Include the generated TU path and the first error lines, and do not cache failed builds (or cache them with a key that includes the diagnostics, for speed).

## 6. Recommendation and effort (Clang)

| Item | Effort | Risk |
|---|---|---|
| **A**: argument printer and nameability checker, generated TU, per-instantiation library linked to base, cache keys | about the size of step (b) again (one worker round) | low; the checker is the main work |
| Prelude PCH/PCM in step (a)'s cache | small | low (PCH first: simpler, measured 0.31 s) |
| **C1'**: side host-triple `Interpreter`, JIT link against base, `ObjectCache` | 1-2 worker rounds | medium on Linux, high on Windows (COFF JIT, runtime DLL resolution) |
| B | several rounds | high, and wrong under cross compilation; not recommended |

**Build first, so that step (a)'s code is reusable:**
1. Make step (a)'s build request take **generated TU text as well as files**, with the same option set, host triple and object/library levels. A then reuses it unchanged.
2. Record the **native prelude** in step (a): the header set from `-M`, its hash, and a PCH (later a PCM). Both A and C1' start from it.
3. Let the loader hold **multiple libraries with dependencies** (base first; later ones link against it) and **never reload or relink a loaded library**.
4. Make the **exported symbol of a specialization identical** whether it came from an explicit instantiation (step b) or was generated. A call then looks up the symbol first and builds only on a miss, and explicit instantiations act as a prebuilt cache.
5. Put the **nameability rule** in Sema now, in step (b): explicit instantiation dispatch already needs the canonical, qualified spelling of template arguments for the signature check value, and A uses the same printer.
