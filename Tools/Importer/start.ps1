# Finds a Python and starts the importer with it, without a black window. Unreal brings one along, and so does Blender: nobody has to install Python.
$ErrorActionPreference = 'Stop'
$Here = $PSScriptRoot
$Try = @()
$Listed = Join-Path $env:ProgramData 'Epic\UnrealEngineLauncher\LauncherInstalled.dat'
if (Test-Path -LiteralPath $Listed) {
    try { $Try += (Get-Content -LiteralPath $Listed -Raw | ConvertFrom-Json).InstallationList | Where-Object { $_.AppName -like 'UE_5.*' } | Sort-Object AppName -Descending | ForEach-Object { Join-Path $_.InstallLocation 'Engine\Binaries\ThirdParty\Python3\Win64' } } catch { }
}
foreach ($Drive in (Get-PSDrive -PSProvider FileSystem).Root) {
    $Try += Join-Path $Drive 'Program Files\Epic Games\UE_5.8\Engine\Binaries\ThirdParty\Python3\Win64'
    $Try += Join-Path $Drive 'Epic Games\UE_5.8\Engine\Binaries\ThirdParty\Python3\Win64'
}
foreach ($Base in @((Join-Path $Here '..\..\Saved\Importer\helpers'), (Join-Path $env:ProgramFiles 'Blender Foundation'))) {
    if (Test-Path -LiteralPath $Base) { $Try += Get-ChildItem -LiteralPath $Base -Directory -Filter 'blender*' | ForEach-Object { Get-ChildItem -LiteralPath $_.FullName -Directory | ForEach-Object { Join-Path $_.FullName 'python\bin' } } }
}
$Python = $null
foreach ($Folder in $Try) {
    foreach ($Name in 'pythonw.exe', 'python.exe') {
        $File = Join-Path $Folder $Name
        if (!$Python -and (Test-Path -LiteralPath $File)) { $Python = $File }
    }
}
if (!$Python) {
    # Python of its own. The one in WindowsApps is only a sign that points to the shop.
    $Own = Get-Command pythonw.exe, python.exe -ErrorAction SilentlyContinue | Where-Object { $_.Source -notlike '*WindowsApps*' } | Select-Object -First 1
    if ($Own) { $Python = $Own.Source }
}
if (!$Python) { Start-Process (Join-Path $Here 'web\first.html'); exit 0 }
if ($env:WESTHAVEN_RUN) {
    # Something else than the importer, to be seen in this window (Tools\GetArt.ps1).
    & ($Python -replace 'pythonw\.exe$', 'python.exe') -X utf8 (Join-Path $Here $env:WESTHAVEN_RUN)
    exit $LASTEXITCODE
}
Start-Process -FilePath $Python -ArgumentList @('-X', 'utf8', "`"$(Join-Path $Here 'importer.py')`"") -WorkingDirectory (Join-Path $Here '..\..') -WindowStyle Hidden
