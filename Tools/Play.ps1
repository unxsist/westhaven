# An ordinary game played by the machine (IslandSession.cpp), measured frame by frame (IslandPace.cpp).
#   Play.ps1 -Name base [-Cold] [-Rounds 5] [-More '<extra arguments>'] [-Keep]
# -Cold gives the exe a name the driver has never seen, so that it has no shaders ready for it: the first start after an update.
# The save in this package is put away while it runs, so that the game starts with the film, and put back afterwards.
param([string]$Name='run',[switch]$Cold,[int]$Rounds=1,[string]$More='',[int]$Width=3440,[int]$Height=1440,[string]$Archive='Quality',[switch]$Keep,[int]$Minutes=14,[string]$From='')
$ErrorActionPreference='Stop'
$Root=Split-Path $PSScriptRoot -Parent
$Bin=Join-Path $Root "$Archive\Windows\Eiland\Binaries\Win64"
$Saved=Join-Path $Root "$Archive\Windows\Eiland\Saved"
$Out=Join-Path $Root "Pace\$Name"
New-Item -ItemType Directory -Force $Out,$Saved | Out-Null
$Game=Join-Path $Bin 'Eiland.exe'
# And a driver that keeps its shaders under the local folder finds that one empty too.
$Local=$env:LOCALAPPDATA
if($Cold) { $env:LOCALAPPDATA=Join-Path $Root 'Cold'; Remove-Item -Recurse -Force $env:LOCALAPPDATA -ErrorAction SilentlyContinue; New-Item -ItemType Directory -Force "$env:LOCALAPPDATA\AMD","$env:LOCALAPPDATA\Temp" | Out-Null; $Fresh=Join-Path $Bin ('Cold{0}.exe' -f (Get-Date -Format 'HHmmss')); Copy-Item $Game $Fresh; $Game=$Fresh }
$Save=Join-Path $Saved 'Westhaven.sav'
if(Test-Path $Save) { Move-Item -Force $Save "$Save.away" }
# -From <file>: play on with a copy of somebody's save; what the game makes of it is left next to the measurements.
if($From) { Copy-Item $From $Save; Copy-Item $From "$Out\Before.sav" }
Remove-Item "$Saved\Screenshots\*.png" -ErrorAction SilentlyContinue
try {
    $Params=@('-IslandPlay',"-IslandRounds=$Rounds",'-RenderOffscreen','-unattended','-nosplash','-ForceRes',"-ResX=$Width","-ResY=$Height","-abslog=`"$Out\Play.log`"")
    if($More) { $Params+=$More }
    $Run=Start-Process -FilePath $Game -ArgumentList $Params -WorkingDirectory $Bin -PassThru
    if(!$Run.WaitForExit($Minutes*60000)) { $Run.Kill(); 'PLAY_TIMEOUT' }
    "exit $($Run.ExitCode)"
    if(Test-Path "$Saved\Pace.csv") { Move-Item -Force "$Saved\Pace.csv" "$Out\Pace.csv" }
} finally {
    $env:LOCALAPPDATA=$Local
    Copy-Item $Save "$Out\After.sav" -ErrorAction SilentlyContinue
    Get-Item "$Save*" | % { "$($_.Name) $($_.Length) bytes, written $($_.LastWriteTime)" }
    Remove-Item $Save -ErrorAction SilentlyContinue
    if(Test-Path "$Save.away") { Move-Item -Force "$Save.away" $Save }
    if($Cold -and !$Keep) { Start-Sleep 1; Remove-Item $Game -ErrorAction SilentlyContinue }
}
