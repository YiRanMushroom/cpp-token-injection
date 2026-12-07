# Qt counter for the MSVC target

The simplest Qt Widgets program: a window with a label and a button. `Counter` is a `QObject` with an
`int` property `value`, a signal `valueChanged(int)` and a slot `increment()`. The button's `clicked`
calls `increment`; `valueChanged` sets the label.

It is compiled by the token-injection Clang for `x86_64-pc-windows-msvc` (Microsoft ABI, Microsoft STL)
and linked against Qt's official MSVC binaries.

- `moc/`: stage A, with Qt's own moc (`moc.exe` from the Qt kit).
- `decorators/`: stage B, no moc: the meta-object comes from decorators (`@qt::object`, ...), with the
  library `include/qt_meta.hpp`.
- `modules/`: stage B with C++ modules: the library is the named module `qt_meta`, the counter a module
  that imports it (CMake only; see "Stage B with modules").

## Stage B: `qt_meta.hpp`

```cpp
@qt::object
class Counter : public QObject {
public:
  explicit Counter(QObject *parent = nullptr);
  @qt::property int m_value = 0;        // value() / setValue(int) / valueChanged(int)
  @qt::property(limit) int m_max = 10;  // an explicit name: limit() / setLimit(int) / limitChanged(int)
  @qt::slot void increment() { setValue(value() + 1); if (value() == limit()) overflowed(); }
  @qt::signal void overflowed();        // the decorator gives the signal its body
};
```

- `@qt::signal`, `@qt::slot`: mark the member function (an annotation). `@qt::signal` also gives the signal
  its body (`set_body`), which calls `QMetaObject::activate` with the signal's index; that index is computed
  by a consteval call when the body is parsed, once the class is complete. The body passes the parameters on
  by their reflections (`\(p)`, spec 10.4), so they may be unnamed: `@qt::signal void stepped(int, int);`.
- `@qt::property`, `@qt::property(name)`: a macro (the call needs no brackets after `@`) that stands for a
  decorator marking the data member. The default name drops a leading `m_`.
- `@qt::object`: at the closing brace of the class it adds what `Q_OBJECT` declares (`staticMetaObject`,
  `metaObject()`, `qt_metacast()`, `qt_metacall()`, `qt_static_metacall()`, the meta-object data templates),
  and for each property a getter, a setter and the notify signal. When the class is complete (`on_finalize`)
  it defines all of them after the class (`define_outside`), as moc would: the meta-object data is built
  with Qt's `QtMocHelpers` exactly as moc 6.12 does, from the class's members found by reflection
  (signals first, then slots, then the properties, each with its types and names).

Nothing in the library is specific to `Counter`. The generated definitions are `inline`; a class using it
in several translation units has not been tried.

## Stage B with modules

- `modules/qt_meta.cppm`: `export module qt_meta;`. The headers `qt_meta.hpp` needs (`<meta>`, the standard
  headers, `QtCore/qobject.h`, `qmetatype.h`, `qtmochelpers.h`) are in the global module fragment; then
  `export { #include "qt_meta.hpp" }` puts the library itself in the module, exported: the decorators, the
  `property!` macro and the helpers in `qt::detail`. The header stays the one source of the library.
- `modules/counter.cppm`: `export module counter; import qt_meta;` and the `Counter` class of `decorators/`
  (`@qt::object` comes before `export`: `@qt::object export class Counter ...`).
- `modules/main.cpp`: the window and the self-test of `decorators/main.cpp`, with `import counter;`.

What is not exported, and why: Qt itself. A header in a global module fragment does not reach an importer, and
what a decorator generates is parsed where the decorated class is, looking names up there. So whoever writes
`@qt::object` after `import qt_meta;` includes the Qt headers the class uses (`QObject`) and the one the generated
meta-object code names (`QtCore/qtmochelpers.h`), as `counter.cppm` does in its own global module fragment. The
helpers in `qt::detail` are exported for the same reason: the generated code calls them by name.

### Qt's preprocessor macros through the module

A named module exports no preprocessor macros, so `Q_DISABLE_COPY`, `qDebug()` and the rest are gone after
`import qt_meta;`. `qt_meta.cppm` keeps the macro definitions it saw after the Qt headers (spec 3.9:
`export constexpr auto qt_macros = macro_definitions_of(current_preprocessor_context());`) and exports C++
macros that forward to them through `std::meta::preprocess`. The forwarding macro takes the macros from
`qt_macros` and the translation unit and the place from its own call, so the result is what the Qt macro would
give written at the call: `__FILE__` and `__LINE__` are the importer's, `#x` and `x##y` work on the importer's
argument. `qt_meta.cppm` defines `QT_MESSAGELOGCONTEXT` before the Qt headers, so `qDebug()` records the file and
line of its call.

| Group | Qt | Through `qt_meta` |
|---|---|---|
| (a) moc markers | `Q_OBJECT`, `Q_PROPERTY`, `signals:`, `slots:`, `Q_INVOKABLE` | the decorators: `@qt::object`, `@qt::property`, `@qt::signal`, `@qt::slot` (no preprocessor macro involved) |
| (b) code-generating, function-like | `Q_DISABLE_COPY(Tally)` | `qt::disable_copy!(Tally)` (`gtl::import_macro`) |
| | `Q_DECLARE_METATYPE(Step)` | `qt::declare_metatype!(Step)`: the argument comes from the importer (`counter.cppm`); `#TYPE` gives `"Step"` |
| | `Q_ASSERT(cond)` | `qt::check!(cond)`: `#cond`, `__FILE__`, `__LINE__` of the call |
| | `qDebug() << x` (object-like, names a function) | `qt::debug!(x)`: a hand-written forwarding macro, `qDebug()` preprocessed and `<< x` appended |
| (c) cannot be wrapped | `#ifdef QT_DEBUG`, `#if QT_VERSION >= ...`, `QT_CONFIG(x)` in `#if` | conditional compilation happens before any code runs: the importer includes the Qt header (e.g. `QtCore/qglobal.h`) and tests the macro itself, or the library exports a `constexpr` value (`qt_macros` can be queried with `preprocessor_definitions`) |
| | keyword-like object macros: `Q_SIGNALS:`/`Q_SLOTS:`, `emit` | a C++ macro call cannot stand where a keyword does (`Q_SIGNALS:` is followed by `:`): spelled out, `public:` and a plain call (`emit` is empty) |

Keeping the definitions costs little: with `windows.h`, `QtCore` and `QtWidgets` in the global module fragment
(36,405 macros), the module file grew from 64.6 MB to 67.5 MB (+4.4%).

`main.cpp --selftest` checks them: the message handler sees `qDebug()`'s message with `counter.cppm` and the
line of the `qt::debug!` call, `QMetaType::fromType<Step>().name()` is `"Step"` and a `QVariant` round-trips a
`Step`, and `Tally` is not copyable.

The program is the CMake target `counter_modules` (test `counter_modules_selftest`). CMake builds the modules
with its `FILE_SET CXX_MODULES` support, which needs CMake 3.28 and `clang-scan-deps` next to `clang++` (in the
package from ti-t154). clangd builds the module files for the editor itself (modules support is on by default
in packages after ti-t154; with ti-t154 or older add `--experimental-modules-support` to `clangd.arguments`).

## Requirements

- Windows with Visual Studio (MSVC tools and a Windows SDK). Clang finds it itself.
- Qt for MSVC, for example `D:\Qt\6.12.1\msvc2022_64`.
- The Windows package of the token-injection Clang (`clang-token-injection-win64-ucrt`).

## Build and run the self-test

    powershell -File build.ps1 -Clang <package>\bin -Qt D:\Qt\6.12.1\msvc2022_64 -Stage moc
    powershell -File build.ps1 -Clang <package>\bin -Qt D:\Qt\6.12.1\msvc2022_64 -Stage decorators

`build.ps1` compiles with `clang++ --target=x86_64-pc-windows-msvc -fms-runtime-lib=dll` (Qt's
release DLLs use the DLL runtime, /MD) and links `Qt6Widgets.lib`, `Qt6Gui.lib` and `Qt6Core.lib`. Then it
runs `counter.exe --selftest` with Qt's `bin` on the PATH and its `plugins` directory as `QT_PLUGIN_PATH`.
The self-test uses the offscreen platform plugin and clicks the button three times. It prints
`OK (label "3")` and exits 0 when the label reads `3`. Output goes to `build\<stage>` (`-Out` changes it).

To see the window, run `build\<stage>\counter.exe` without `--selftest`, with the same `PATH` and
`QT_PLUGIN_PATH`.

## Building with CMake

    copy .env.example .env        (then edit the two paths in .env)
    cmake --preset ti-msvc
    cmake --build build
    ctest --test-dir build

How the configuration is divided:

| File | Holds |
|---|---|
| `.env` (not committed; `.env.example` is the template) | the two paths of the machine: `TI_CLANG_BIN`, `QT_ROOT` |
| `cmake/toolchain.cmake` | the compiler: reads `.env`, sets `clang++` for the MSVC target, `llvm-rc`, and Qt's prefix |
| `CMakePresets.json` | the one preset: Ninja, `build/`, the toolchain file |
| `CMakeLists.txt` | the project only: `find_package(Qt6)`, the three programs, the language flags, `windeployqt` |
| `.clangd` | clangd settings for the folder |

`CMakeLists.txt` names no path outside the project. An environment variable or `-DTI_CLANG_BIN=...` /
`-DQT_ROOT=...` takes precedence over `.env`.

Three programs are built (`counter`: decorators; `counter_moc`: Qt's moc through `AUTOMOC`;
`counter_modules`: decorators with modules). The language flags
(`-std=c++26 -freflection -ftoken-injection -fdecorators`) are the interface target `token_injection`; CMake has
no `CMAKE_CXX_STANDARD 26` for this compiler yet. After linking, Qt's `windeployqt` copies Qt's DLLs and plugins
next to the programs, so `build\counter.exe` runs without anything on the `PATH`.

For editors: `build\compile_commands.json` is where clangd looks by itself, and configuring writes
`.vscode\settings.json` (not committed) with the path of the package's `clangd.exe` from the same `.env`. In
VS Code, install the clangd and CMake Tools extensions (`.vscode\extensions.json` recommends them), choose the
preset `ti-msvc`, and answer "no" if the clangd extension offers to download a clangd.

Debugging: the preset `ti-msvc` is a Debug build (`-O0 -g`, CodeView, a `.pdb` next to each program, Qt's debug
DLLs); `ti-msvc-release` builds into `build-release`. The programs are MSVC-ABI, so the debugger is Visual
Studio's: `.vscode\launch.json` starts the target chosen in CMake Tools with `cppvsdbg` (part of the Microsoft
C++ extension) on F5. No gdb or lldb extension is needed.

## Editing with clangd (VS Code, CLion)

The package's `bin\clangd.exe` understands token injection (stock clangd and the IDEs' bundled ones do not).

1. Write `compile_commands.json` next to `build.ps1`, with the flags of the build (both stages):

       powershell -File build.ps1 -Clang <package>\bin -Qt D:\Qt\6.12.1\msvc2022_64 -CompileCommands

   It holds absolute paths of this machine and is not committed.
2. **VS Code**: install the extension "clangd" (`llvm-vs-code-extensions.vscode-clangd`), open the folder
   `examples\qt-counter`, and set in the workspace settings:

       "clangd.path": "<package>\\bin\\clangd.exe",
       "C_Cpp.intelliSenseEngine": "disabled"

   The second line turns off the Microsoft C++ extension's IntelliSense if that extension is installed.
3. **CLion**: open `compile_commands.json` as a project (File > Open). CLion runs its own bundled clangd. Where
   your version lets you choose the clangd binary (Settings > Languages & Frameworks > C/C++ > Clangd), point it
   at the package's `clangd.exe`. This has not been tried here.

What to expect: hover and go-to-definition work on members added by decorators, on decorator names (`@qt::slot`)
and on macro names (`@qt::property`). Calls of native compile-time code (chapter 4) run in the editor too:
clangd's `--native-calls=isolated|in-process|none` chooses how. The default `isolated` runs them in
`clang-native-helper` (next to `clangd.exe` in the package), so native code that crashes or never returns does
not take clangd down. With `none`, or by default when the helper is missing, they are not run: one information
note says so and errors that depend on their results are left out (`--native-calls=isolated` given explicitly
makes a missing helper an error). A native call that runs on is stopped when you close the file, when you edit it
and the old build has run more than 2 seconds, and when clangd shuts down (background index builds too).

## Cross-check against Qt

`crosscheck/` checks at compile time that the meta-object `include/qt_meta.hpp` generates agrees with the one
Qt's `QMetaObjectBuilder` builds for the same class (run as native code in the compiler). See
`crosscheck/README.md`.
