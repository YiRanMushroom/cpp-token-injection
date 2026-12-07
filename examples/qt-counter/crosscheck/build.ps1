# Builds the cross-check of qt_meta.hpp against Qt (see README.md): the native
# module that runs Qt's QMetaObjectBuilder in the compiler, then the program,
# whose compile fails if qt_meta.hpp and Qt disagree; the program prints what
# differs only in layout.
#
#   powershell -File build.ps1 -Clang <package>\bin -Qt D:\Qt\6.12.1\msvc2022_64
#
# Needs Visual Studio (MSVC tools and a Windows SDK); Clang finds it itself.
param(
  [Parameter(Mandatory = $true)][string]$Clang,
  [string]$Qt = 'D:\Qt\6.12.1\msvc2022_64',
  [string]$Out = "$PSScriptRoot\..\build\crosscheck"
)
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force $Out | Out-Null
$Out = (Resolve-Path $Out).Path
$Ver = (Get-ChildItem "$Qt\include\QtCore" -Directory | Where-Object Name -Match '^\d+\.\d+\.\d+$' | Select-Object -First 1).Name
$Lang = @('-std=c++26', '-freflection', '-ftoken-injection', '-fdecorators')
$Target = @('--target=x86_64-pc-windows-msvc', '-fms-runtime-lib=dll')
$QtDefs = @('-DUNICODE', '-D_UNICODE', '-DQT_NO_DEBUG', '-DNDEBUG', '-DQT_CORE_LIB')

# The native module: Qt's builder (and its private headers), for the MSVC
# target, in a DLL that exports the native function.
$Mod = $Target + $Lang
$Pp = $QtDefs + @("-I$PSScriptRoot", "-isystem$Qt\include", "-isystem$Qt\include\QtCore",
  "-isystem$Qt\include\QtCore\$Ver", "-isystem$Qt\include\QtCore\$Ver\QtCore")
& "$Clang\clang++.exe" @Mod @Pp --precompile "$PSScriptRoot\qtbuilder.cppm" -o "$Out\qtbuilder.pcm"
if ($LASTEXITCODE) { throw "qtbuilder.pcm failed" }
& "$Clang\clang++.exe" @Mod -c "$Out\qtbuilder.pcm" -o "$Out\qtbuilder.obj"
if ($LASTEXITCODE) { throw "qtbuilder.obj failed" }
$Syms = & "$Clang\llvm-nm.exe" --defined-only --extern-only --format=just-symbols "$Out\qtbuilder.obj" |
  Where-Object { $_ -match '^\?[^@]+@qtx@@' }
[IO.File]::WriteAllLines("$Out\qtbuilder.def", @('EXPORTS') + ($Syms | ForEach-Object { "  $_" }))
& "$Clang\clang++.exe" @Target -shared "$Out\qtbuilder.obj" -o "$Out\qtbuilder.dll" `
  "-Wl,/def:$Out\qtbuilder.def" "-L$Qt\lib" -lQt6Core
if ($LASTEXITCODE) { throw "qtbuilder.dll failed" }

# The program: the classes with qt_meta.hpp, checked at compile time. The
# compiler loads qtbuilder.dll, which needs Qt's DLLs.
$env:PATH = "$Qt\bin;$env:PATH"
$Flags = $Target + $Lang + $QtDefs + @('-O1', '-fexceptions', '-fcxx-exceptions',
  '-DQT_GUI_LIB', '-DQT_WIDGETS_LIB',
  "-I$Qt\include", "-I$Qt\include\QtCore", "-I$Qt\include\QtGui", "-I$Qt\include\QtWidgets",
  "-I$PSScriptRoot\..\include", "-I$PSScriptRoot\..\decorators",
  "-fnative-module-file=$Out\qtbuilder.pcm", "-fnative-macro-lib=$Out\qtbuilder.dll",
  "-fnative-cache-path=$Out\cache")
& "$Clang\clang++.exe" @Flags "$PSScriptRoot\main.cpp" `
  -o "$Out\crosscheck.exe" "-L$Qt\lib" -lQt6Core
if ($LASTEXITCODE) { throw "the cross-check failed (qt_meta.hpp and Qt disagree, or a build error)" }
& "$Out\crosscheck.exe"
exit $LASTEXITCODE
