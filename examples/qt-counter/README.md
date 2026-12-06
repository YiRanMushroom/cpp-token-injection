# Qt counter for the MSVC target

The simplest Qt Widgets program: a window with a label and a button. `Counter` is a `QObject` with an
`int` property `value`, a signal `valueChanged(int)` and a slot `increment()`. The button's `clicked`
calls `increment`; `valueChanged` sets the label.

It is compiled by the token-injection Clang for `x86_64-pc-windows-msvc` (Microsoft ABI, Microsoft STL)
and linked against Qt's official MSVC binaries.

- `moc/`: stage A, with Qt's own moc (`moc.exe` from the Qt kit).
- `decorators/`: stage B, no moc: the meta-object comes from decorators (`@qt::object`, ...).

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
