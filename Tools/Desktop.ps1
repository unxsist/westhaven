# Set up a local shortcut to the packaged game. Preserve any unrelated shortcut.
$ErrorActionPreference='Stop'
$Root=Split-Path $PSScriptRoot -Parent
$Game=Join-Path $Root 'Builds\Windows\Eiland.exe'
if (!(Test-Path -LiteralPath $Game)) { throw "Missing $Game" }
$Link=Join-Path ([Environment]::GetFolderPath('Desktop')) 'Westhaven.lnk'
$Shell=New-Object -ComObject WScript.Shell
$Shortcut=$Shell.CreateShortcut($Link)
if ((Test-Path -LiteralPath $Link) -and $Shortcut.TargetPath -ne $Game) {
    throw 'Another Westhaven shortcut already occupies this path.'
}
# The face of the game: the same picture as on the program itself (Tools/BuildTitle.py). It gets a name with its own content in
# it, because Windows keeps an old icon for as long as the name stays the same.
$Drawn=Join-Path $Root 'Art\Interface\logo\Westhaven.ico'
if (!(Test-Path -LiteralPath $Drawn)) { throw "Missing $Drawn" }
$Mark=(Get-FileHash -LiteralPath $Drawn -Algorithm MD5).Hash.Substring(0,8).ToLower()
$Icon=Join-Path $PSScriptRoot "Westhaven-$Mark.ico"
Copy-Item -LiteralPath $Drawn -Destination $Icon -Force
$Shortcut.TargetPath=$Game
$Shortcut.WorkingDirectory=Split-Path $Game -Parent
$Shortcut.IconLocation="$Icon,0"
$Shortcut.Arguments=''
$Shortcut.Description='Westhaven'
$Shortcut.Save()
$Saved=$Shell.CreateShortcut($Link)
if($Saved.TargetPath -ne $Game -or !(Test-Path -LiteralPath $Link)) {throw 'Could not verify shortcut'}
$Saved | Select-Object FullName,TargetPath,Arguments,WorkingDirectory,IconLocation
# And the second one: two halves of one screen, for him and his father (Tools\samen\README.md).
if(Test-Path -LiteralPath "$PSScriptRoot\samen\Klaarzetten.ps1"){ & "$PSScriptRoot\samen\Klaarzetten.ps1" }
