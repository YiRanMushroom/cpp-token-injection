# Builds the Qt counter with the token-injection Clang for the MSVC target
# (x86_64-pc-windows-msvc) against Qt's MSVC binaries, and runs its self-test.
#
#   powershell -File build.ps1 -Clang <package>\bin -Qt D:\Qt\6.12.1\msvc2022_64 [-Stage moc|decorators]
#
# Needs Visual Studio (MSVC tools and a Windows SDK); Clang finds it itself.
param(
  [Parameter(Mandatory = $true)][string]$Clang,
  [string]$Qt = 'D:\Qt\6.12.1\msvc2022_64',
  [ValidateSet('moc', 'decorators')][string]$Stage = 'moc',
  [string]$Out = "$PSScriptRoot\build",
  # Only write compile_commands.json next to this script (for clangd in an
  # editor), with the flags of the build; nothing is built.
  [switch]$CompileCommands
)
$ErrorActionPreference = 'Stop'
$Src = Join-Path $PSScriptRoot $Stage
$Bld = Join-Path $Out $Stage
New-Item -ItemType Directory -Force $Bld | Out-Null

$Flags = @('--target=x86_64-pc-windows-msvc', '-std=c++26', '-O1',
  '-fms-runtime-lib=dll', '-fexceptions', '-fcxx-exceptions',
  '-DUNICODE', '-D_UNICODE', '-DQT_NO_DEBUG', '-DNDEBUG',
  '-DQT_CORE_LIB', '-DQT_GUI_LIB', '-DQT_WIDGETS_LIB',
  "-I$Qt\include", "-I$Qt\include\QtCore", "-I$Qt\include\QtGui",
  "-I$Qt\include\QtWidgets", "-I$Src", "-I$PSScriptRoot\include")
$Sources = @(Get-ChildItem "$Src\*.cpp" | ForEach-Object { $_.FullName })
if ($Stage -eq 'moc') {
  & "$Qt\bin\moc.exe" "$Src\counter.h" -o "$Bld\moc_counter.cpp"
  if ($LASTEXITCODE) { throw "moc failed" }
  $Sources += "$Bld\moc_counter.cpp"
} else {
  $Flags += @('-freflection', '-ftoken-injection', '-fdecorators')
}
if ($CompileCommands) {
  # One entry per source of both stages (the headers are found through them).
  $Entries = foreach ($S in 'moc', 'decorators') {
    $StageFlags = $Flags | Where-Object { $_ -notlike "-I$Src" -and
      $_ -notin @('-freflection', '-ftoken-injection', '-fdecorators') }
    $StageFlags += "-I$PSScriptRoot\$S"
    if ($S -eq 'decorators') {
      $StageFlags += @('-freflection', '-ftoken-injection', '-fdecorators')
    }
    foreach ($F in Get-ChildItem "$PSScriptRoot\$S\*.cpp") {
      [ordered]@{
        directory = $PSScriptRoot
        file      = $F.FullName
        arguments = @("$Clang\clang++.exe") + $StageFlags + @('-c', $F.FullName)
      }
    }
  }
  $Json = ConvertTo-Json -InputObject @($Entries) -Depth 4
  [IO.File]::WriteAllText("$PSScriptRoot\compile_commands.json", $Json)
  Write-Output "wrote $PSScriptRoot\compile_commands.json"
  exit 0
}
& "$Clang\clang++.exe" @Flags @Sources -o "$Bld\counter.exe" `
  "-L$Qt\lib" -lQt6Widgets -lQt6Gui -lQt6Core
if ($LASTEXITCODE) { throw "build failed" }

$env:PATH = "$Qt\bin;$env:PATH"
$env:QT_PLUGIN_PATH = "$Qt\plugins"
& "$Bld\counter.exe" --selftest
exit $LASTEXITCODE
