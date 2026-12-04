# Clang port: differences from the GCC fork

Rule (user, 2026-12-03): the GCC fork (mainline `token-injection`, /opt/p3294/gcc) is the behavioural reference for
every observable question (results, accepted programs, order of effects, mangled names). Diagnostic wording is not
compared.

Rule (user, 2026-12-04): "gcc-divergences.md有这些差异你明显可以确定哪个是错的，比如这个clang显然是有缺陷的，直接通知改就行了".
This file records only real choices: both behaviours defensible, or a deliberate project decision. A clear Clang
defect gets a ticket and a fix, never a row. A clear GCC defect is reported to the main session so the GCC side
fixes it; until then it is listed in the second section, and the entry is deleted once GCC is fixed. Rows resolved
on the GCC side are in this file's git history (before 2026-12-04).

## Real choices

Upstream ABI differences outside this project's scope (not GCC logic errors; Clang keeps upstream behaviour because changing it would change Clang's existing C++20 ABI):
- cv-qualification of array elements in template parameter object values: GCC keeps it (`tlA3_KcLS_104E`, and `tl1StlA3_KcLS1_104E` for `struct S{const char a[3];}` as a C++20 class NTTP), Clang drops it (`A3_cLc104E`). Reflections of `reflect_constant_string/array` results inherit this; a reflection-only exception would buy no link compatibility because the reference form above differs anyway (w6, RG-TPO-MANGLE, 2026-12-03).

- `display_string_of(function_body_of(...))` for members of class template specializations (`C<int>::cm`): Clang prints the instantiated class, `T C<int>::cm(T, int)`; GCC prints the pattern with bindings, `T C<X>::cm(T, X) [with X = int]`. User preference, both acceptable (2026-12-04: "C<int>这个clang的我更喜欢，不过这个有差异不要紧，维持现状"). Applied as one rule (main session in the user's style, 2026-12-04): a class is written with its arguments and only the function's own template parameters get `[with ...]`, e.g. `int C<int>::plain(int)` (GCC `X C<X>::plain(X) [with X = int]`) and `T C<int>::D<char>::dt(T) [with T = double]` (GCC binds X and Y as well). Test: `clang/test/TokenInjection/gcc/token-reflections/function-body-template.cpp`.

## Reported GCC defects, pending the GCC fix (delete each entry when GCC is fixed)

Reported to the main session 2026-12-04 (the alias-template and subobject mangling entries on 2026-12-03). Clang implements the correct behaviour; Clang tests
that expect it differ from the GCC tests until the fix. Not a defect, so not listed: printed token text need not re-lex (user 2026-12-02: `display_string_of` is debugging output with no re-parse guarantee; Clang tests must not depend on spacing or re-lexing).

Earlier entries reported on 2026-12-03/04 were fixed on the GCC side: alias-template mangling earlier; the reflection defects in 33dd6be13b5; subobject (template parameter object) mangling now Itanium `so ... E` with shared substitutions; statement-expression double destruction. They are in this file's git history.

| Case | GCC behaviour | Why it is wrong | Clang | Reproducer |
|---|---|---|---|---|
| `has_linkage(^^ns_alias)` for a namespace alias | true | [basic.link]p4 lists the names that have linkage; a namespace alias is not among them | false | GCC g++.dg/reflect/has_linkage1.C (reported 2026-12-04) |
| `has_linkage(^^cls_tmpl_alias)` for an alias template | false | an alias template is a template, and [basic.link]p4 gives templates linkage | true | GCC g++.dg/reflect/has_linkage1.C (reported 2026-12-04) |
