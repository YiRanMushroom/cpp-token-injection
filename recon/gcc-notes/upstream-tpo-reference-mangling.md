# Upstream GCC: mangling of references to template parameter objects

Status: not reported upstream (user, 2026-12-03: "我认为可以把这个abi的问题改掉，可以先记录下来这个问题，暂时不报给gcc。").
Fixed in the fork (branch `token-injection`) behind a new ABI version, 22.

## Symptom

When a mangled name refers to a C++20 template parameter object (a class-type
NTTP object), GCC writes the object's own symbol `_ZTA...` as if it were the
name of a global variable called `_ZTA...`, with a length prefix. The Itanium
C++ ABI's `<expr-primary> ::= L <mangled-name> E` gives `L_ZTA...E`; GCC
emits `L_Z15_ZTA...E`. One object therefore has two manglings in GCC: `_ZTA...`
as a symbol and `_Z15_ZTA...` inside other names. c++filt shows the GCC form
as `k<_ZTAXtl1CLi4EEE>` (a variable named `_ZTA...`), while the Itanium form
reads `k<template parameter object for C{4}>`.

Plain C++20 example:

```c++
struct C { int i; };
template<const C& r> int k() { return r.i; }
template<C c> int g() { return k<c>(); }
template<auto V> struct X { static int f() { return k<V>(); } };
int main() { return g<C{4}>() + X<C{6}>::f(); }
```

| Compiler | `k<c>` with `c = C{4}` |
|---|---|
| g++ 13.3.0 (Ubuntu 24.04) | `_Z1kIL_Z15_ZTAXtl1CLi4EEEEEiv` |
| GCC trunk 8c4c17aabe4 (fork before the fix) | `_Z1kIL_Z15_ZTAXtl1CLi4EEEEEiv` |
| clang++ 18 | `_Z1kIL_ZTAXtl1CLi4EEEEEiv` |
| Clang P3294 port | `_Z1kIL_ZTAXtl1CLi4EEEEEiv` |
| fork, ABI v22 (default) | `_Z1kIL_ZTAXtl1CLi4EEEEEiv` |

The same applies inside expressions (`q<c.i>` for `template<const int& r>`:
GCC `XdtL_Z15_ZTA...E1iE`) and to C++26 reflections of the object
(`m<reflect_constant(C{7})>()`: GCC `_Z1mILDmobL_Z15_ZTAXtl1CLi7EEEEEEiv`,
Clang `_Z1mILDmobL_ZTAXtl1CLi7EEEEEEiv`).

Affected versions: every GCC with C++20 class-type NTTPs that we checked, from
g++ 13.3 through trunk 8c4c17aabe4 (2026-12-01); the reflection form
(`Dm ob`) wherever reflection mangling exists.

## Cause

`mangle_template_parm_object` (gcc/cp/mangle.cc) gives the object's `VAR_DECL`
the identifier `_ZTAX <expression> E` as both `DECL_NAME` and assembler name.
Where another name refers to the object, GCC writes `L _Z <encoding> E`: in
`write_template_arg`'s `DECL_P` branch directly, and through
`write_mangled_name (decl, false)` from `write_expression`. The encoding of a
variable at global scope is its `<source-name>`, so the identifier is written
again with a length prefix after a second `_Z`.

Itanium (cxx-abi issue #63) makes `TA <template-arg>` a `<special-name>`,
i.e. part of a `<mangled-name>`, so a reference is `L _ZTA... E`.

## Fix in the fork

- `write_mangled_name (decl, top_level = false)`: for `VAR_P (decl) &&
  DECL_NTTP_OBJECT_P (decl)` and `abi_check (22)`, write
  `IDENTIFIER_POINTER (DECL_NAME (decl))`.
- `write_template_arg`'s `DECL_P` branch sends template parameter objects to
  `write_mangled_name`; other decls keep `write_encoding` there (routing them
  all would change, at every ABI version, a reference argument to a variable
  with an ABI tag, from `L_Z6taggedE` to `L_Z6taggedB1xE`).
- `latest_abi_version` 22 (c-family/c-opts.cc), documented under
  `-fabi-version` in gcc/doc/invoke.texi; `g++.dg/abi/macro0.C` expects 1022.

ABI gating, as upstream does for mangling fixes: `-fabi-version=21` and
earlier keep the old names; `-Wabi=21` warns for each name that changes; with
the default `-fabi-compat-version` (18) each definition also gets the old name
as an alias, so objects built by older GCC that refer to it still link
(references from new code to definitions built by older GCC do not).

Tests: `g++.dg/reflect/tparm_object_mangle1.C` to `tparm_object_mangle4.C`,
`g++.dg/reflect/mangle1.C`. Notes: `IMPLEMENTATION_NOTES.md`, section
"ABI v22: references to template parameter objects 2026-12-03".

If reported upstream: the version number would be whatever upstream's next
ABI version is (22 may already be taken by then).

## Related differences from Clang, not changed

- A subobject of a template parameter object as a reference argument: GCC
  writes a member access, `X dt L_ZTA...E 1i E`; Clang the subobject form,
  `X so Ki L_ZTA...E E`.
- A reference template argument naming a variable with an ABI tag
  (`template<auto& R> struct B; B<tagged>`): GCC `L_Z6taggedE` (tag dropped),
  Clang `L_Z6taggedB1xE`; GCC's own address-of form `XadL_Z6taggedB1xEE`
  keeps the tag.
- Array element cv-qualification in the object's value (`A3_Kc` vs `A3_c`):
  `recon/clang/gcc-divergences.md`.
