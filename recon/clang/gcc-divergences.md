# Clang port: where Clang deliberately differs from the GCC fork

Rule (user, 2026-12-03): the GCC fork (mainline `token-injection`, /opt/p3294/gcc) is the behavioural reference for
every observable question (results, accepted programs, order of effects, mangled names). Clang differs only where
GCC's behaviour is a logic error; each such case is listed here. Diagnostic wording is not compared.

| Case | GCC behaviour | Why it is wrong | Clang | Reproducer |
|---|---|---|---|---|
| Mangling of a reflection of an alias template specialization (`^^Ignored<int>`, `template<class T> using Ignored = int;`) | drops the template arguments: `Ignored<int>` and `Ignored<float>` get the same name; GCC itself rejects the second with "conflicts with a previous mangle" (also at -fabi-version=0) | colliding symbols; GCC's own grammar `ta [<prefix>] <source-name> [<template-args>] _ <type>` writes them | writes the arguments; plain aliases byte-identical to GCC (main session's decision; GCC fork to be fixed in mangle.cc) | `clang/test/CodeGenCXX/reflection-mangle-itanium.cpp` (AliasTemplates) |
| P3293 base splice `obj.[:base:]` where `obj`'s class is derived from the base-specifier's class | accepts only the exact class; crashes on a derived one | a crash; [expr.ref] allows any class unambiguously derived from the base-specifier's class | accepted when unambiguously derived | `clang/test/Reflection/splices/splice-bases.cpp` |
| Value-dependent annotations on base-specifiers in templates (`struct D : [[=sizeof(Ts)]] Ts...`) | drops value-dependent base annotations; crashes (dependent_type_p) on the pack form | a crash, and annotations silently lost | instantiated per base and per pack element like declaration annotations | `/opt/clang-ti/scratch/w1/r7base/gcc-base-annot.cpp` |
