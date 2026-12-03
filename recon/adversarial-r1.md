# Adversarial tests of the decorator rules, round 1 (2026-12-02)

Compiler: GCC fork, `token-injection` @ 7df893906eb (decorators still nearest-first). Tests and logs:
WSL `/opt/p3294/scratch/adversarial/` (`NN-name.C`, `run.sh`, `out/`; link with `g++ -no-pie`). Written by an agent
that saw only the rule text, not the implementation. 34 tests + 12 follow-ups: 12 reasonable, 3 misleading or
missing diagnostics, 4 silently wrong, 2 ICE, 13 design holes.

Prelude of the reproducers: `#include <meta>`, `using namespace std::meta;`,
`consteval decorator_result dis(info) { return discard(); }`.

## Implementation bugs

1. ICE, discarded entity's mangled name reused (tests 09, 10): `symtab_node::verify failed`, two `_Z2ihv` / `_ZTV1K`
   in one comdat group.
   ```cpp
   consteval decorator_result caller(info) { return define_outside(^^{ int call_old() { return ih(); } }); }
   @dis @caller inline int ih() { return 1; }
   inline long ih() { return 2; }
   int main() { return call_old() + ih(); }
   ```
2. Two definitions of one symbol reach the assembler (10b, 19):
   `int h(int); int r = h(5); @dis int h(int x) { return x; } int h(int x) { return x + 1; }`.
3. Generated code silently binds to a new same-name variable (11b); without one, undefined reference (11); same for
   variables of a discarded namespace (13b).
   ```cpp
   consteval decorator_result reader(info) { return define_outside(^^{ int read_gv() { return gv; } }); }
   @dis @reader int gv = 1;
   long gv = 2;                         // read_gv() returns 2
   ```
4. Access-specifier in member replacement tokens leaks (05):
   `replace(^^{ int \id(identifier_of(m)); private: })` on member `a` makes the next member private.
5. `@si extern int v2; int v2 = 2;` with `si` calling `set_initializer(v, ^^{ = 42 })`: v2 == 42, the written
   initializer is dropped silently (06b); the function analogue is rejected.
6. `discard` of a member anonymous union is a silent no-op (12b).
7. Discarded virtual override: late error "'virtual int D::f()' was removed from 'D'" when the vtable is needed (30b).
8. Misleading "a decorator must be followed by a declaration" for replacement tokens that are a using-declaration
   (31), for `@d using M::f;` and `@d template struct X<int>;` (13).
9. No termination check for chains of `define_outside` that generate new decorated declarations (03).
10. `at_runtime` registered by members of a replaced class still runs (27).
11. `M{1}` initializes a discarded non-static data member (30b).

## Design questions raised (agent's suggestion in brackets)

1. Linkage and mangled name of a discarded entity that is still referred to [internal linkage, unique name].
2. Is a discarded variable emitted when generated code uses it [yes].
3. What "same kind" means for replace; accepted today: struct->union, function->function template, variable->variable
   template, member function->static, class->class template, variable->reference [fixed list of kinds; static-ness
   kept].
4. Access-specifiers in replacement tokens [access restored after the tokens].
5. Decorators on redeclarations and forward/extern declarations [only the first, defining declaration may change;
   discard limited to the first declaration].
6. set_body over a written body, and twice [both ill-formed].
7. on_finalize adding an overload after code used the class (15, 17b) [only names not yet declared; define_outside
   after on_finalize].
8. Rule on additions to a complete class versus the implementation, which also rejects constructors, destructors,
   first conversion function [allow-list].
9. replace after discard loses the discard (21) [discard transfers to the replacement].
10. discard of unscoped enums, anonymous unions, namespaces, concepts, non-static data members, virtual functions
    [ill-formed for data members, virtual functions, anonymous unions, namespaces, specializations].
11. Limit on chains of injection that are not replace [depth limit].
12. annotate on other entities (26) [same ownership rule as remove].
13. at_runtime of members of a replaced class [dropped].
14. define_outside / on_finalize from block scope (08): today define_outside from a local class lands at namespace
    scope [enclosing block].
15. Queries on reflections of replaced or discarded entities: splices are errors, `nonstatic_data_members_of` works
    [equality and display_string_of only].
16. define_outside from per-specialization decorators of function templates appears only from the point of
    instantiation [forbid, or specify].
