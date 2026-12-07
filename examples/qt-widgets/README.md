# Shapes: a Qt Widgets program without moc

Every meta-object in this program comes from `../qt-counter/include/qt_meta.hpp`: decorators and reflection
generate what moc would, in the compiler. There is no moc step and there are no `Q_OBJECT` macros.

| File | What it shows |
|---|---|
| `shapes.h`, `shapes.cpp` | `Shape <- Circle <- Ring`, three `QWidget` classes, each with its own meta-object; the superclass of each is its first base. `Shape` has an enum property (`@qt::enumeration enum class Style`, Q_ENUM by reflection) and a flag enum (`@qt::flags enum Edge`, Q_FLAG). |
| `history.h` | `@qt::object template <class T> class History`: a class template that is a QObject. Each specialization has its own meta-object, named `History<int>`, `History<QString>`. |
| `window.h`, `window.cpp` | The window, also a `@qt::object` class: queued connections to a slot and to a lambda on a template's signal; the style chooser filled from the enum's keys. |
| `helpers.h` | Reusable helpers: the meta-object chain of an object, the keys of a Q_ENUM, self-test bookkeeping. |
| `main.cpp` | The program and its self-test. |

## Build and run

Needs a Clang package from ti-t151 or later (earlier ones do not run the member decorators of a class template
for each specialization, and before ti-t149 a body given by `set_body` is not inline, so the signals link twice),
Qt 6 for MSVC and Visual Studio:

    powershell -File build.ps1 -Clang <package>\bin -Qt D:\Qt\6.12.1\msvc2022_64

It compiles the three translation units, links `build\shapes.exe` and runs its self-test, which prints
`OK (Ring Circle Shape QWidget QObject)`. The self-test checks the meta-object chain and `qobject_cast`
(including a cast to the wrong specialization of the template), properties of every level through the most
derived meta-object, the enum property set by key name (`setProperty("style", "Hatched")`),
`QMetaEnum::fromType`, the flag enum, queued connections and a queued call with an argument, and the
template's slots, signals and properties by name.

To see the window, run `build\shapes.exe` with Qt's `bin` on `PATH` and `QT_PLUGIN_PATH` set to Qt's `plugins`.
Click a shape: the window counts the click through a queued connection.

## Editing with clangd

`build.ps1 -CompileCommands` writes `compile_commands.json`; then use the package's `clangd.exe` as described
in `../qt-counter/README.md`. `clangd --check` reports no errors on any file of this program.
