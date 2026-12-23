# Puts "Samen spelen" beside the packaged game and on the desktop: one thing to click, and father and child play in two halves of one screen.
# Called by Tools\Desktop.ps1 after every new package; by hand: Klaarzetten.ps1 [-Game <folder with Eiland.exe>] [-NoLink]
param([string]$Game='',[switch]$NoLink)
$ErrorActionPreference='Stop'
$Root=(Resolve-Path "$PSScriptRoot\..\..").Path
if(!$Game){ $Game=Join-Path $Root 'Builds\Windows' }
if(!(Test-Path -LiteralPath "$Game\Eiland.exe")){ throw "Missing $Game\Eiland.exe" }
$Made="$PSScriptRoot\starter\build\Samen spelen.exe"
$Newest=(Get-ChildItem "$PSScriptRoot\starter\*","$PSScriptRoot\server\dienst.h","$Root\Source\Eiland\IslandSamen.h","$Root\Source\Eiland\IslandSamen.cpp","$Root\Source\Eiland\IslandSamenHelft.h" -File | Sort-Object LastWriteTime | Select-Object -Last 1).LastWriteTime
if(!(Test-Path -LiteralPath $Made) -or (Get-Item -LiteralPath $Made).LastWriteTime -lt $Newest){
  & powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot\starter\bouw.ps1"; if($LASTEXITCODE){ throw 'the starter does not build' }
}
$There=Join-Path $Game 'Samen spelen.exe'
Copy-Item -LiteralPath $Made -Destination $There -Force
if((Get-FileHash -LiteralPath $Made).Hash -ne (Get-FileHash -LiteralPath $There).Hash){ throw 'the starter was not copied whole' }
if($NoLink){ "beside the game: $There"; return }
# A shortcut of the same name that points somewhere else belongs to somebody else and stays.
$Link=Join-Path ([Environment]::GetFolderPath('Desktop')) 'Samen spelen.lnk'
$Shell=New-Object -ComObject WScript.Shell; $Shortcut=$Shell.CreateShortcut($Link)
if((Test-Path -LiteralPath $Link) -and $Shortcut.TargetPath -ne $There){ throw 'Another "Samen spelen" shortcut already occupies this path.' }
$Shortcut.TargetPath=$There; $Shortcut.WorkingDirectory=$Game; $Shortcut.IconLocation="$There,0"; $Shortcut.Arguments=''; $Shortcut.Description='Westhaven met zijn tweeen'
$Shortcut.Save()
$Saved=$Shell.CreateShortcut($Link); if($Saved.TargetPath -ne $There){ throw 'Could not verify shortcut' }
$Saved | Select-Object FullName,TargetPath,WorkingDirectory,IconLocation
