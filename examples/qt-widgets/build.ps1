# Builds Shapes (no moc: the meta-objects come from ../qt-counter/include/qt_meta.hpp)
# and runs its self-test.
#
#   powershell -File build.ps1 -Clang <package>\bin -Qt D:\Qt\6.12.1\msvc2022_64 [-CompileCommands]
#
# -CompileCommands writes compile_commands.json next to this script for clangd
# instead of building. Needs Visual Studio (MSVC tools and a Windows SDK);
# Clang finds it itself.
param(
  [Parameter(Mandatory = $true)][string]$Clang,
  [string]$Qt = 'D:\Qt\6.12.1\msvc2022_64',
  [string]$Out = "$PSScriptRoot\build",
  [switch]$CompileCommands
)
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force $Out | Out-Null

$Flags = @('--target=x86_64-pc-windows-msvc', '-std=c++26', '-O1',
  '-fms-runtime-lib=dll', '-fexceptions', '-fcxx-exceptions',
  '-freflection', '-ftoken-injection', '-fdecorators',
  '-DUNICODE', '-D_UNICODE', '-DQT_NO_DEBUG', '-DNDEBUG',
  '-DQT_CORE_LIB', '-DQT_GUI_LIB', '-DQT_WIDGETS_LIB',
  "-I$Qt\include", "-I$Qt\include\QtCore", "-I$Qt\include\QtGui",
  "-I$Qt\include\QtWidgets", "-I$PSScriptRoot", "-I$PSScriptRoot\..\qt-counter\include")
$Sources = @(Get-ChildItem "$PSScriptRoot\*.cpp" | ForEach-Object { $_.FullName })

if ($CompileCommands) {
  $Entries = foreach ($S in $Sources) {
    [ordered]@{
      directory = $PSScriptRoot
      file      = $S
      arguments = @("$Clang\clang++.exe") + $Flags + @('-c', $S)
    }
  }
  $Json = ConvertTo-Json -InputObject @($Entries) -Depth 4
  [IO.File]::WriteAllText("$PSScriptRoot\compile_commands.json", $Json)
  Write-Output "wrote $PSScriptRoot\compile_commands.json"
  exit 0
}

# One object file per translation unit, then the link.
$Objects = foreach ($S in $Sources) {
  $O = Join-Path $Out ([IO.Path]::GetFileNameWithoutExtension($S) + '.obj')
  & "$Clang\clang++.exe" @Flags -c $S -o $O
  if ($LASTEXITCODE) { throw "compiling $S failed" }
  $O
}
& "$Clang\clang++.exe" --target=x86_64-pc-windows-msvc -fms-runtime-lib=dll @Objects `
  -o "$Out\shapes.exe" "-L$Qt\lib" -lQt6Widgets -lQt6Gui -lQt6Core
if ($LASTEXITCODE) { throw "link failed" }

$env:PATH = "$Qt\bin;$env:PATH"
$env:QT_PLUGIN_PATH = "$Qt\plugins"
& "$Out\shapes.exe" --selftest
exit $LASTEXITCODE
