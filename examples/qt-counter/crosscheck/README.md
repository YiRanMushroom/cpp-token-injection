# Cross-check: qt_meta.hpp against Qt itself

`include/qt_meta.hpp` writes, by reflection, the meta-object tables that moc
would write. This stage checks them, at compile time, against the tables
Qt's own `QMetaObjectBuilder` builds for the same class:

1. `qtx::describe(^^C)` reads the class as moc reads a declaration: class
   name, superclass, signals and slots in the meta-object's order, their
   return types, parameter types and names, access and constness, and each
   property with its type, accessors (READ, WRITE, `set<Name>`) and notify
   signal.
2. `qtx::build` (native code, `qtbuilder.cppm`, linked with Qt6Core and run
   by the compiler) hands the description to `QMetaObjectBuilder` and
   returns its tables.
3. `qtx::generated<C>()` reads the tables qt_meta.hpp generated (the class's
   constexpr meta-object content).
4. Both are decoded and compared: the header (revision, counts, flags, signal
   count), every method (name, return type, parameter types, parameter
   names, tag, flags), every property (name, type, flags, notify index,
   revision) and every enumerator (name, alias, flags, keys, values).

`main.cpp` checks `Counter` (the decorators stage) and the classes in
`samples.h` (reference and class-type parameters, return values, const and
non-public slots, unnamed parameters, a class derived from another
`@qt::object` class and a third level of that chain, a scoped enum and a
flag enum with enum properties, and the specializations `Box<int>` and
`Box<QString>` of a class template):

    static_assert(qtx::diffs<Counter>.empty(), qtx::diffs<Counter>);

A disagreement fails the compile and the message lists each difference. At
run time, `qtx::chain_diffs<C>()` checks each meta-object in its chain: the
superclass link, the method and property offsets (the base's counts), and
each signature as Qt normalizes it.

    powershell -File build.ps1 -Clang <package>\bin -Qt D:\Qt\6.12.1\msvc2022_64

## Checking other classes

Nothing in `crosscheck.hpp` is specific to a class. To check a class of
another program: build `qtbuilder.cppm` as `build.ps1` does (it needs Qt's
private headers and is compiled for the MSVC target), compile the program
with `-fnative-module-file=qtbuilder.pcm -fnative-macro-lib=qtbuilder.dll`,
include `crosscheck.hpp` after the class, and add one `static_assert` per
class. `qtx::notes<C>` holds the layout-only differences (see below), for
printing.

`qtx::describe` reads the same annotations qt_meta.hpp reads: the class
name (`meta_class_name`: the identifier, or the specialization as written,
`Box<int>`), the methods, the properties and the enums (`enums_of`,
`@qt::enumeration` / `@qt::flags`; an enum is its own name and alias, scoped
for an `enum class`). A property whose type is an enum of the class itself is
`EnumOrFlag` and its type is written `Class::Enum`. When qt_meta.hpp learns
something new (other property attributes, class info), `describe` must say
the same thing about the class.

Not checked yet, because qt_meta.hpp does not build them yet: an enum declared
in a class template, a class derived from a specialization, and a
specialization first named inside the check itself (`samples.h` names
`Box<int>` and `Box<QString>` as members first).

## Differences that are only layout

These differ between qt_meta.hpp and Qt's builder without changing what the
meta-object says; the check does not fail on them (the program prints them):

- Section order and offsets. QtMocHelpers (moc's and qt_meta.hpp's) writes
  the properties before the methods; the builder writes the methods first.
  The builder also gives an empty section an offset, QtMocHelpers 0.
- The order of the string table.
- `AllocatedMetaObject` (flag 0x08): set by the builder because its
  meta-object is allocated; a static meta-object never has it.
- The superclass: the builder's meta-object is given `QObject` as its
  superclass; the tables do not hold the superclass (only the meta-object's
  `superdata` pointer does).

## Differences found

- Type names were not normalized: `Derived *` where moc writes `Derived*`,
  so lookups by signature failed (`samples.h`'s `Derived` showed it).
  Fixed in qt_meta.hpp: it writes names as `QMetaObject::normalizedType`
  does.
