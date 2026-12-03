# R-I1-GCC remaining failures, classified (base ti-t019: 412/665 = 62.0%)

Scope: the "other" area (190 tests, 112 pass, 78 fail) and the "ill-formed reflection diagnostics" area (23 tests,
0 pass). Method: line-level comparison of expected (GCC) and Clang errors over the whole file (no error limit), then each
accept/reject difference reproduced against the GCC fork (/opt/p3294/install-rel6). Reproducers:
/opt/clang-ti/scratch/w4/triage/rep/. Per-test details: /opt/clang-ti/scratch/w4/triage/{other19,diag19}.txt.
Harness change at t018/t019: dg-* directives convert to `expected-* 1+` (DejaGnu prunes every matching message on the
line, so one directive stands for one or more diagnostics).

## Behaviour bugs (accepts/rejects differently from GCC, or crash), with ticket

| test(s) | ticket | owner | state |
|---|---|---|---|
| range_args | FIX-CRASH-BC-CACHE-LATEST (bytecode Init over a live Pointer) | w4 | fixed in ti-t020 |
| pr122634-2 | FIX-SPLICE-BASE-TYPENAME-NNS (`typename [:^^N:]::A` base now accepted; regression at t019) | w2 | open |
| p2996-11, p2996-3 | FIX-SPLICE-TMPL-NNS-DECL (`template [:^^T:]<3>::type v = 4;` parsed as explicit instantiation; `[:^^T:]<3>::type` without template accepted) | w3 | open |
| ns11, ns12 | FIX-SPLICE-DEP-USING-BLOCK (block-scope `using [typename] [:ns:]::S;` through a dependent namespace splice rejected) | w3 | open |
| expr10 | FIX-ODR-DISCARDED-CAPTURE (upstream: `r;` of a constexpr local in a lambda/consteval block taken as odr-use; design in ticket, needs Sema.h) | free | open |
| diag1a, diag1b | FIX-SPLICE-TMPLKW-PERMERROR (missing `template` before a template splice: GCC permerror under -Wmissing-template-keyword; default behaviour matches) | w3 | open, low |

## GCC divergence (Clang follows the wording; row for gcc-divergences.md)

| test | case | GCC | Clang |
|---|---|---|---|
| expr7 | `^^S::R` with `struct S { using enum Color; };` | accepts, reflects a separate entity (`^^S::R != ^^Color::R`; the test has a TODO to reject) | error: a using-enum-declaration is equivalent to using-declarations ([enum.udecl]), so [expr.reflect] makes the reflection ill-formed (landed e701c8bca11a, after t020) |

## Missing feature, with ticket

| test(s) | ticket |
|---|---|
| anon6, anon7 | CWG3130-ANON-TYPE: uses of an anonymous union/struct type obtained through a splice (variable, member, parameter, temporary, array, base, throw/typeid operand) are not diagnosed; shape: one helper called from the declaration/temporary/throw sites |

## Test environment

| test(s) | reason |
|---|---|
| contract1-5 | C++26 contracts (not implemented in Clang) |
| json-parser | `#embed "test.json"`: the harness does not copy the data file next to the converted test |
| p3394-1 | dg-output with multi-line regex not convertible to FileCheck |
| init4 | the GCC test's dg-bogus is xfail: the GCC fork itself emits the error (pointer to a consteval function in a consteval-only constexpr object); Clang matches GCC |

## Wording only (same constructs rejected; text, location, count or notes differ)

"other" (60): anon1, anon2, bitfield1, compare2, crash2-13, crash19-24, expr2, expr3, expr6, expr9, expr11, expr15, init2,
init7, init18, lwg4556, ns2, ns4-8, ns10, override1, p2996-1, -2, -8, -10, -12, -14, -21, p3491-2, pr123612, pr124689,
pr125007, pr125412, pr126036, pr126343, type1, type2, type7, type9, type10, type13.
"ill-formed reflection diagnostics" (21 of 23): diag1, diag2-7, error1-6, error8-15. Confirmed: none differs in
accepted/rejected under the default options (diag1a/diag1b only under -fpermissive/-Wno-missing-template-keyword, above).

Subclasses: diagnostic text (most); location (declaration start / consteval block vs GCC's call line: crash24, p2996-21,
p3491-2, pr124689); Clang SFINAE vs GCC hard error, both reject the program (crash19, crash22, crash23, error15);
Clang reports only the first error of an instantiated function body (ns4, ns7, ns8); Clang follow-on errors after a
correct first error (pr123612, pr125412, init2, error13, crash11, crash13); GCC-only notes ("the comparison reduces
to", "add constexpr": pr125007, pr126343, diag3, diag5); GCC's extra "defined static in constexpr context" error
explaining a non-constant call (error8).

## Fixed during this triage (t017 -> t019)

w4: FIX-R1-BLOCK-EXTERN (pr123612, error13), FIX-R1-USING-DECL (error6), FIX-R1-PACK-FOLD (expr17),
FIX-P3795-REQUIRES-SCOPE (p2996-18), FIX-META-TYPEOF-DEDUCE (type_of3), FIX-META-EXTRACT-STRUCTURAL (crash24 line 23),
FIX-R11-CWG3153 (cwg3153-2), FIX-CRASH-BC-CACHE-LATEST (range_args, t020).
w2 (routed): FIX-CRASH-SPLICE-TYPE-CLEANUPS (init1), FIX-SPLICE-BASE-TYPENAME (pr122634-1), FIX-SPLICE-USING-ENUM
(type5), FIX-SPLICE-ANON-NS-MEMBER + FIX-CRASH-SPLICE-ANON-MEMBER (anon1, anon2 now wording).
