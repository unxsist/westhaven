# Puts "Samen spelen" beside the packaged game and on the desktop: one thing to click, and father and child play in two halves of one screen.
# Called by Tools\Desktop.ps1 after every new package; by hand: Klaarzetten.ps1 [-Game <folder with Eiland.exe>] [-NoLink]
param([string]$Game='',[switch]$NoLink)
$ErrorActionPreference='Stop'
$Root=(Resolve-Path "$PSScriptRoot\..\..").Path
if(!$Game){ $Game=Join-Path $Root 'Builds\Windows' }
if(!(Test-Path -LiteralPath "$Game\Eiland.exe")){ throw "Missing $Game\Eiland.exe" }
$Made="$PSScriptRoot\starter\build\Samen spelen.exe"
# Always built anew, ten seconds: its server must speak the same packets as the game (Version in IslandSamen.h). An older one lets nobody in, and then
# father and child each stand alone on their island. The dates of the files say nothing: a copied or fetched tree has dates of its own.
Remove-Item -LiteralPath $Made -Force -ErrorAction SilentlyContinue
& powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot\starter\bouw.ps1"; if($LASTEXITCODE -or !(Test-Path -LiteralPath $Made)){ throw 'the starter does not build' }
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
