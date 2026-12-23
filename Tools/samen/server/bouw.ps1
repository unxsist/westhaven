# Builds the server for Windows: one file, build\samen-server.exe, that runs on any PC without installing anything; and
# build\samen-kind.exe, the simulated children for tests. Uses the compiler of Visual Studio that Unreal needs as well.
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$where=& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath
New-Item -ItemType Directory -Force build | Out-Null
foreach($one in 'samen-server','samen-kind'){
  $line='call "'+$where+'\VC\Auxiliary\Build\vcvars64.bat" >nul && cl /nologo /std:c++20 /O2 /EHsc /MT /W3 /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX '+$one+'.cpp ..\..\..\Source\Eiland\IslandSamen.cpp ..\..\..\Source\Eiland\IslandSamenRonde.cpp /Fobuild\ /Febuild\'+$one+'.exe'
  Set-Content -Encoding ascii build\bouw.cmd $line
  cmd /c build\bouw.cmd
  if($LASTEXITCODE){ exit $LASTEXITCODE }
  "build\$one.exe"
}
Remove-Item build\*.obj,build\bouw.cmd
