> Copy of the GCC fork notes, section "Symbol names of added members" (branch added-linkage, 9b9ddc53dba, 2026-12-03). Specification for the Clang port (ticket T4-HASH).

## Symbol names of added members

Branch `added-linkage` (user decision of 2026-12-02, milestones 续二十三;
it replaces the internal linkage of 续二十二, whose implementation,
commit d3218a07a2f, is reverted). Tests: `token-injection/added-hash-*.C`,
`modules/added-hash-*`.

### The rule

A member that metaprogramming adds to a class attached to the global
module keeps its ordinary (external) linkage, but its symbol name carries
a hash of the content of the added declaration. The same content in two
translation units is one entity (COMDAT folding, one static data member,
one static local variable, equal `&S::f`); different content gives
different symbols, which neither clash nor violate the ODR.

"Added": the member-declaration comes from injected tokens other than the
ones the class is defined in (`queue_injection` at the closing brace or
into a complete class, `add_members`, a decorator or hook, a macro
expansion in the class body); this is how `-fdump-lang-class-final` tells
added members apart. The members of a class written wholly inside injected
tokens (`define_outside`, replacement text) are ordinary written members.

Carry the tag:

- non-virtual member functions, static and non-static, operators,
  conversion functions; member function templates (and so their
  specializations);
- hidden friends defined in the added tokens (a friend function that was
  declared before the class keeps that declaration's name);
- static data members and static data member templates;
- nested classes and enumerations, so also their members, virtual tables,
  type information, and every function or variable that has them in its
  signature or (through the ordinary abi_tag inheritance) in its return or
  variable type.

Keep their names: virtual functions (also an overrider that does not say
`virtual`), constructors, destructors, copy and move assignment
operators, non-static data members, bases (all part of the class
definition, which must agree across translation units), member aliases
(no linkage), the members of an added nested class (the class carries the
tag), everything in a class in the purview of a named module (defined
once; attached to the module, an importer calls the added members), and
the members of classes without external linkage (local classes, classes
in unnamed namespaces, unnamed classes).

### The tag

An ABI tag (the `abi_tag` attribute, mangled `B <length> <tag>` after the
unqualified name, Itanium ABI; demangled `f[abi:inj...]`), so demanglers
and debuggers need nothing new:

    tag = "inj" + 16 lower-case hex digits of H        (19 characters)

`H` is the FNV-1a 64-bit hash of the bytes below. 64 bits: two different
contents of one member name of one class collide with probability about
k^2 / 2^65 for k contents (k = 10^4: 3e-12); a collision makes the two an
ODR violation as without the tag. FNV-1a is not collision-resistant
against deliberately constructed input; that is accepted (the result of a
collision is an ODR violation, not a security issue).

### Specification of the hash (for another compiler)

1. **Tokens.** The tokens of the added member-declaration as the parser
   sees them, after interpolation (`\(...)` replaced by the tokens or the
   entity or value token it produced) and after macro expansion (the C
   preprocessor's, and `name!(...)` calls replaced by their expansion),
   from its first token (an attribute, a decorator `@d`, `template`, a
   decl-specifier) up to its last, including the function body or the
   initializer written in the class. One member-declaration gives one tag
   to everything it declares (`static int a, b;`). Two exceptions at the
   end:
   - a `;` that directly follows the closing `}` of the member-declaration
     is dropped (the empty declaration after a function body, and the `;`
     after a class or enumeration body);
   - for a nested class or enumeration, the tokens end with the closing
     `}` of its body (declarators and GNU attributes after it are not
     hashed): its tag is needed before the class is complete, when its
     virtual table is named.
2. **Canonical spelling of each token.**
   - identifier, keyword: as spelled, UTF-8 (a universal-character-name
     is its character in UTF-8);
   - operator, punctuator: its primary spelling: digraphs (`<%` `%>`
     `<:` `:>` `%:`) and the alternative tokens (`and` `or` `not` `bitand`
     `bitor` `xor` `compl` `and_eq` `or_eq` `xor_eq` `not_eq`) become `{`
     `}` `[` `]` `#` `&&` `||` `!` `&` `|` `^` `~` `&=` `|=` `^=` `!=`;
   - string literal: as written, with its encoding prefix, quotes and
     escapes, raw strings with their delimiters; adjacent string literals
     are separate tokens; a user-defined string literal: the literal as
     written followed by its ud-suffix;
   - numeric literal, character literal: `#` followed by the Itanium
     `<expr-primary>` of its value as a template argument (`42` ->
     `#Li42E`, `42u` -> `#Lj42E`, `0x2a` -> `#Li42E`, `'a'` -> `#Lc97E`,
     `u8'a'` -> `#LDu97E`, `1.5f` -> `#Lf3fc00000E`, `1.5` ->
     `#Ld3ff8000000000000E`): GCC's lexer keeps the value and type of
     these literals, not their spelling (see the exceptions below); a
     user-defined numeric literal: its spelling as written including the
     ud-suffix (`12_km`); a user-defined character literal: the
     `#<expr-primary>` of the character followed by the ud-suffix;
   - entity token (an interpolated reflection `\(r)`, a splice of a
     reflection value; no spelling): `^^` followed by the Itanium
     `<reflection>` of the entity (the operand of `L Dm ... E`, as for a
     reflection template argument: `ty <type>`, `fn <encoding>`,
     `vr <name>`, `ns <prefix> <unqualified-name>`, ...); a type is
     `^^ty` and its `<type>` (`^^tyl` for `long`); substitutions start
     afresh for each token;
   - value token (an interpolated constant, `\(42)`): `#` followed by the
     `<template-arg>` of the value (`#Li42E`; a class-type value `#tl...E`
     as for a class-type template argument).
   - floating values, literal or interpolated, are never printed in
     decimal: the Itanium `<float>` is the bit pattern of the value in the
     target's format as lower-case hex digits, most significant first
     (`float` `#Lf` + 8 digits, `double` `#Ld` + 16 digits; `long double`
     on x86-64 is the 80-bit format, `#Le` + 20 digits; `0.1` interpolated
     is `#Ld3fb999999999999aE`), so the hash depends on the exact value,
     and a target with another format gives another tag.
   `#` and `^^` followed directly by a letter are not the spelling of any
   token, so these forms cannot be confused with spelled tokens.
3. **Bytes.** The spellings joined by one space (0x20), no space before
   the first or after the last; no comments, no other whitespace. File
   names, lines, columns, the class, the order of other additions and the
   spacing of the source play no part.
4. **Hash.** FNV-1a 64: `h = 0xcbf29ce484222325`; for each byte `b`:
   `h = (h ^ b) * 0x100000001b3 mod 2^64`. The tag is `inj` followed by
   `h` as 16 lower-case hex digits, most significant first.

Test vectors (`token-injection/added-hash-vectors.C` pins them with
scan-assembler; `added-hash-node.C`, `added-hash-node-b.C`,
`added-hash-dump.C` pin three more):

1. `int f () const { return x + 1; }` (added to `struct V`)

       bytes: int f ( ) const { return x + #Li1E ; }
       hex:   69 6e 74 20 66 20 28 20 29 20 63 6f 6e 73 74 20 7b 20 72 65
              74 75 72 6e 20 78 20 2b 20 23 4c 69 31 45 20 3b 20 7d
       tag:   inj2f47f25a6c8ab8c2   (_ZNK1V1fB19inj2f47f25a6c8ab8c2Ev)

   The same tokens added to another class `W` as
   `int f () const { return x+1; };` give the same tag.

2. `static inline int counter = 0;`

       bytes: static inline int counter = #Li0E ;
       tag:   inj81b0559f14bc37b6   (_ZN1V7counterB19inj81b0559f14bc37b6E)

3. `\(t) h (bool a, bool b) const <% return a and b ? 'a' : 1.5f; %>`
   with `t` = `^^long`

       bytes: ^^tyl h ( bool a , bool b ) const { return a && b ? #Lc97E : #Lf3fc00000E ; }
       tag:   inj7d9180c260564f81   (_ZNK1V1hB19inj7d9180c260564f81Ebb)

4. (nested class, up to its closing brace)
   `struct Node { int a; virtual int get () const { return a + 1; } };`

       bytes: struct Node { int a ; virtual int get ( ) const { return a + #Li1E ; } }
       tag:   inja25f043d2220f0ae   (_ZTVN1S4NodeB19inja25f043d2220f0aeE)

5. `double k () const { return \(tenth); }` with `constexpr double
   tenth = 0.1;` (a value token)

       bytes: double k ( ) const { return #Ld3fb999999999999aE ; }
       hex:   64 6f 75 62 6c 65 20 6b 20 28 20 29 20 63 6f 6e 73 74 20 7b
              20 72 65 74 75 72 6e 20 23 4c 64 33 66 62 39 39 39 39 39 39
              39 39 39 39 39 39 61 45 20 3b 20 7d
       tag:   inj77075afb0949d4f4   (_ZNK1V1kB19inj77075afb0949d4f4Ev)

What is not compiler-independent (GCC hashes something, but another
compiler cannot be expected to produce the same bytes; KNOWN_ISSUES 461):

- numeric and character literals are hashed by value and type, not by
  spelling: `0x2a` and `42` give the same tag (both compilers can do
  this, but it is a canonical form, not the spelling); the value of a
  multicharacter literal (`'ab'`) is implementation-defined;
- literals of GNU extensions: imaginary literals (`2i`, hashed in GCC's
  printing), `__float128` literals (`1.0q`, `1.0w`, mangled `g`/`e` as
  GCC chooses);
- GNU alternative keyword spellings (`__const__`, `__inline`,
  `__signed__`) are hashed as written; GCC-only keywords and attributes
  are tokens like any other, but only GCC accepts them;
- entity tokens whose `<reflection>` form is not settled across
  compilers: annotations (`an <index> _`: the index counts annotations in
  the translation unit, so it is not even stable between translation
  units), token sequences (`tk`, a project extension), data member
  specifications (`ds`), structured bindings (`sb`), and whatever the
  Itanium reflection proposal ends up changing in the forms
  `write_reflection` (mangle.cc) uses today;
- value tokens other than integers, floating values, class-type values
  and reflections (pointers, strings, arrays): hashed in GCC's printing;
- tokens of a parse cache marker or an element token (project internals)
  are hashed as their tokens, which another compiler would have to
  reproduce in the same form.

### Decisions (the brief left them to the implementation)

| Point | Choice |
|---|---|
| Enclosing class in the hash | no: the mangled name contains the class already; the tag depends on the declaration alone (test vector 1 in two classes) |
| Width | 64 bits (16 hex digits), prefix `inj` |
| Member templates | the tag is an attribute of the template; its specializations are copies (tsubst keeps `DECL_ATTRIBUTES`) |
| Members of class templates | a consteval block of a class template injects while each specialization is instantiated: hashed there, from the tokens injected (an interpolated `\(^^T)` gives a tag per specialization, the identifier `T` does not) |
| Added declaration that redeclares an existing member | a nested class declared in the written class and defined by added tokens: no tag (its name belongs to the class as written); a friend function definition for a function declared before the class: no tag; the out-of-class definition of a declared-only added function: the declaration's tag (declaration merging) |
| Written `[[gnu::abi_tag]]` on an added member | both tags (sorted, as the ABI wants) |
| Overrider without `virtual` | tagged when parsed, the tag removed when `finish_struct_1` finds it overrides (before anything is mangled) |
| `-Wabi-tag` | off by default (unchanged), nothing new is warned by default; with `-Wabi-tag` its existing warning names the hole below ("'Holder' does not have the "inj..." ABI tag that 'S::Node' ... has") |
| Debug information | `DW_AT_name` is the plain name (`f`, `Node`), `DW_AT_linkage_name` the tagged symbol; GDB finds members by name |
| `-fdump-lang-class-final` | `; tag inj...` after `// added by ...` for each tagged member |
| Header units | their classes are attached to the global module: tagged; the CMI keeps the attribute (`modules/added-hash-2_*`) |
| A discarded added member | internal linkage wins: its symbol carries `discardedN` only, `get_abi_tags` (mangle.cc) leaves the content tag out (`cp_added_content_tag_p`); `token-injection/added-hash-discard.C` |

### What remains an ODR violation (no diagnostic required)

- the same tokens whose names denote different entities in two
  translation units (exactly as for a handwritten inline function): the
  tag is the same, the definitions differ; also an external inline
  function that calls an added member with different content (its own
  name carries no tag; `added-hash-tu.C` shows one copy surviving);
- a declared-only added function (`int g ();` added, `int S::g () {...}`
  written) with different out-of-class definitions: the tag is computed
  from the declaration;
- a tagged nested type used as a non-static data member (or base) of
  another class whose name does not carry the tag, when the nested types
  differ (the ABI-tag hole; `-Wabi-tag` warns; KNOWN_ISSUES 460);
- differing added virtual functions, non-static data members and bases
  (they are part of the class definition).

### How it works (parser.cc, "Symbol names of added members")

- `cp_parser_member_declaration` brackets each member-declaration
  (`cp_added_frame_push` / `cp_added_frame_end`, with `-ftoken-injection`):
  the frame is active when its first token is in an injected buffer other
  than the class's (location discriminators, `cp_injected_buffer_of`) and
  the class qualifies (`cp_added_tagged_class_p`: named, external linkage,
  not attached to a named module).
- `finish_member_declaration` (semantics.cc) and
  `cp_parser_save_member_function_body` (for friends) note the
  declarations made (`cp_added_note_decl`); at the end of the frame
  `cp_added_tag_target` picks what gets a tag and `cp_added_tag_for`
  computes it from the pristine tokens (`cp_added_decl_tokens` follows
  `CPP_SPLICE_JUMP`s through expansions; injected buffers now always keep
  a pristine copy with `-ftoken-injection`); `cp_added_attach` adds it to
  the `abi_tag` attribute (`DECL_ATTRIBUTES`, or `TYPE_ATTRIBUTES` of every
  variant of a class or enumeration). A nested class or enumeration gets
  its tag at its closing brace (`cp_added_type_defined`, from
  `cp_parser_class_specifier` before `finish_struct` and from
  `cp_parser_enum_specifier`).
- `finish_struct_1` (class.cc) calls `cp_added_tags_check_virtual`.
- mangle.cc: `mangle_reflection_string`, `mangle_template_arg_string`
  (the spellings of entity and value tokens); everything else is the
  existing ABI-tag mangling.

KNOWN_ISSUES 460-466.
