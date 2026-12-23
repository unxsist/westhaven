# Builds "Samen spelen.exe" (build\), one file with its pictures inside. Uses the compiler of Visual Studio that Unreal needs as well.
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$where=& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath
New-Item -ItemType Directory -Force build | Out-Null
$line='call "'+$where+'\VC\Auxiliary\Build\vcvars64.bat" >nul && rc /nologo /fo build\starter.res starter.rc && cl /nologo /std:c++20 /utf-8 /O2 /EHsc /MT /W3 /DUNICODE /D_UNICODE /D_CRT_SECURE_NO_WARNINGS starter.cpp ..\..\..\Source\Eiland\IslandSamen.cpp ..\..\..\Source\Eiland\IslandSamenRonde.cpp build\starter.res /Fobuild\ "/Febuild\Samen spelen.exe" /link /SUBSYSTEM:WINDOWS /MANIFEST:NO shell32.lib'
Set-Content -Encoding ascii build\bouw.cmd $line
cmd /c build\bouw.cmd
if($LASTEXITCODE){ exit $LASTEXITCODE }
Remove-Item build\*.obj,build\*.res,build\bouw.cmd
Get-ChildItem build\*.exe | % { "$($_.Name) $([int]($_.Length/1KB)) kB" }
