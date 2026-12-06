# Builds the native module qtmeta for the MSVC target (it links Qt6Core), then
# compiles main.cpp, whose compile-time code calls it, and runs the program.
#
#   powershell -File build.ps1 -Clang <package>\bin -Qt D:\Qt\6.12.1\msvc2022_64
#     [-Runtime release|debug] [-ProgramTarget <triple>]
#
# -Runtime debug: /MDd and Qt's debug library (Qt6Cored). -ProgramTarget: the
# target of main.cpp (default: the compiler's own); the native code's target
# comes from its module file. Needs Visual Studio (MSVC tools and a Windows
# SDK); Clang finds it itself.
param(
  [Parameter(Mandatory = $true)][string]$Clang,
  [string]$Qt = 'D:\Qt\6.12.1\msvc2022_64',
  [ValidateSet('release', 'debug')][string]$Runtime = 'release',
  [string]$ProgramTarget = '',
  [string]$Out = "$PSScriptRoot\build"
)
$ErrorActionPreference = 'Stop'
$Bld = Join-Path $Out $Runtime
New-Item -ItemType Directory -Force $Bld | Out-Null
$Debug = $Runtime -eq 'debug'
$Rt = if ($Debug) { 'dll_dbg' } else { 'dll' }
$QtLib = if ($Debug) { 'Qt6Cored' } else { 'Qt6Core' }
$Ver = (Get-ChildItem "$Qt\include\QtCore" -Directory | Where-Object Name -Match '^\d+\.\d+\.\d+$' | Select-Object -First 1).Name
$Lang = @('-std=c++26', '-freflection', '-ftoken-injection', '-fdecorators')

# The native module: compiled for the MSVC target with Qt's headers (its
# private ones too, for QMetaObjectBuilder).
$Mod = @('--target=x86_64-pc-windows-msvc', "-fms-runtime-lib=$Rt") + $Lang
$Pp = @('-DUNICODE', '-D_UNICODE', '-DQT_CORE_LIB', "-I$PSScriptRoot",
  "-isystem$Qt\include", "-isystem$Qt\include\QtCore",
  "-isystem$Qt\include\QtCore\$Ver", "-isystem$Qt\include\QtCore\$Ver\QtCore")
if (-not $Debug) { $Pp += '-DQT_NO_DEBUG' }
& "$Clang\clang++.exe" @Mod @Pp --precompile "$PSScriptRoot\qtmeta.cppm" -o "$Bld\qtmeta.pcm"
if ($LASTEXITCODE) { throw "qtmeta.pcm failed" }
# The object file comes from the .pcm: no preprocessor options here.
& "$Clang\clang++.exe" @Mod -c "$Bld\qtmeta.pcm" -o "$Bld\qtmeta.obj"
if ($LASTEXITCODE) { throw "qtmeta.obj failed" }

# An MSVC DLL exports only what it names: here the native functions, those of
# namespace qtmeta.
$Syms = & "$Clang\llvm-nm.exe" --defined-only --extern-only --format=just-symbols "$Bld\qtmeta.obj" |
  Where-Object { $_ -match '^\?[^@]+@qtmeta@@' }
[IO.File]::WriteAllLines("$Bld\qtmeta.def", @('EXPORTS') + ($Syms | ForEach-Object { "  $_" }))
& "$Clang\clang++.exe" --target=x86_64-pc-windows-msvc "-fms-runtime-lib=$Rt" -shared `
  "$Bld\qtmeta.obj" -o "$Bld\qtmeta.dll" "-Wl,/def:$Bld\qtmeta.def" "-L$Qt\lib" "-l$QtLib"
if ($LASTEXITCODE) { throw "qtmeta.dll failed" }

# The program. The compiler loads qtmeta.dll, which needs Qt's DLLs.
$env:PATH = "$Qt\bin;$env:PATH"
$Prog = $Lang + @("-I$PSScriptRoot", "-fnative-module-file=$Bld\qtmeta.pcm",
  "-fnative-macro-lib=$Bld\qtmeta.dll", "-fnative-cache-path=$Bld\cache")
if ($ProgramTarget) { $Prog += "--target=$ProgramTarget" }
& "$Clang\clang++.exe" @Prog "$PSScriptRoot\main.cpp" -o "$Bld\main.exe"
if ($LASTEXITCODE) { throw "main.cpp failed" }
& "$Bld\main.exe"
exit $LASTEXITCODE
