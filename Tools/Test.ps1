param([switch]$NoGraphics, [switch]$Reel, [switch]$Launch, [switch]$Skies, [switch]$Tour, [switch]$Tape, [switch]$Crash, [switch]$Rail, [string]$Shots='', [int]$Width=1280, [int]$Height=720,[ValidateRange(0,20000)][int]$ResumeFrame=0,[string]$Archive='Builds',[string]$Audit='',[string]$More='')
$ErrorActionPreference='Stop'
$Root=Split-Path $PSScriptRoot -Parent
$Build=Join-Path $Root $Archive
$Game=Join-Path $Build 'Windows\Eiland\Binaries\Win64\Eiland.exe'
if ($Launch) { $Game=Join-Path $Build 'Windows\Eiland.exe' }
$Log=Join-Path $Root 'Playtest.log'
if (!(Test-Path $Game)) { throw "Missing $Game" }
$Params=@('-IslandTest','-unattended','-nosplash','-nosound','-windowed','-ForceRes',"-ResX=$Width","-ResY=$Height","-abslog=`"$Log`"")
if($Audit) {
    if(!$Shots) {throw 'Use -Audit only with staged quality shots'}
    $Params+="-IslandAudit=`"$Audit`""
}
if($ResumeFrame -and !$Reel) {throw 'Use -ResumeFrame only with -Reel'}
if ($Reel) {
    $Folder=Join-Path $Build 'Windows\Eiland\Saved\Screenshots\Replay'
    $Params+='-IslandReel'
    if($ResumeFrame) {
        Add-Type -AssemblyName System.Drawing
        for($i=0;$i -lt $ResumeFrame;$i++) {
            $Path=Join-Path $Folder ('View{0:d5}.png' -f $i)
            if(!(Test-Path -LiteralPath $Path)) {throw "Missing replay frame $i"}
        }
        $Existing=[System.Drawing.Image]::FromFile($Path)
        try {
            if ($Existing.Width -ne $Width -or $Existing.Height -ne $Height) {throw 'Resume dimensions differ'}
        } finally { $Existing.Dispose() }
        $Params+="-IslandResumeAt=$ResumeFrame"
    }
}
# -Skies photographs the weather and the times of day instead of driving the route.
# -Tour photographs the far corners of the map the same way.
if ($Tour) { $Skies=$true; $Params+='-IslandTour' }
if ($Shots) { $Skies=$true; $Params+="-IslandShots=$Shots" }
if ($Skies) { $Params+='-IslandSkies' }
# -Tape keeps what was heard during the test in Saved\Screenshots\Tape.raw (stereo, 24 kHz, 16 bit).
if ($Tape) { $Params+='-IslandTape' }
# -Crash plays only the collisions and explosions at the end of the route.
if ($Crash) { $Params+='-IslandCrash' }
# -Rail plays the railway and the launch centre through the real keys instead of the route (IslandRailTest.cpp).
if ($Rail) { $Params+='-IslandRail' }
if ($Rail -and ($Skies -or $Reel -or $Crash)) {throw 'Use -Rail alone'}
if ($Reel -and $NoGraphics) {throw 'Capture needs a GPU'}
if ($NoGraphics) { $Params+='-nullrhi' } else { $Params+='-RenderOffscreen' }
# -More passes extra arguments on. With '-dpcvars=gc.TimeBetweenPurgingPendingKillObjects=3' the engine cleans up every three
# seconds instead of every minute: whatever nobody holds on to then shows itself as a crash at once.
if ($More) { $Params+=$More }
if(Test-Path $Log) { Move-Item -Force $Log "$Log.previous" }
$Run=Start-Process -FilePath $Game -ArgumentList $Params -WorkingDirectory (Split-Path $Game -Parent) -PassThru
$Seconds=if ($Reel) {1800} elseif ($Rail) {1600} else {1500}
if (!$Run.WaitForExit($Seconds*1000)) {
    if (!$Launch) { $Run.Kill() }
    throw "Playtest timed out after $Seconds seconds"
}
$Results=Get-Content $Log
$Results | Select-String 'WESTHAVEN_READY|ISLAND_|Car [0-9] bounds|Kit [0-9]|Error:|Fatal|Failed to load /Game/' | ForEach-Object {$_.Line}
$Done=if ($Rail) { 'ISLAND_RAIL_PASS' } elseif ($Shots) { 'ISLAND_SHOTS' } elseif ($Tour) { 'ISLAND_TOUR 54' } elseif ($Skies) { 'ISLAND_SKIES 20' } else { 'ISLAND_ROUTE_PASS 84' }
if ($Audit -and (!($Results -match 'ISLAND_SAVE_CHECKED') -or @($Results -match 'ISLAND_AUDIT_END').Count -ne 3)) {
    throw 'Incomplete save or voice audit'
}
if ($Run.ExitCode -ne 0 -or ($Results -match 'missing usage flag|Failed to load /Game/|LogTemp: Error') -or !($Results -match $Done) -or ($Results -match 'ISLAND_\w+_FAIL') -or !($Skies -or $Rail -or ($Results -match 'ISLAND_INPUT_CHECKED'))) {
    $Results | Select-Object -Last 25
    throw "Playtest failed, exit code $($Run.ExitCode)"
}
# The railway and the launch centre must be complete: 42 carriages, two barriers at each of the 3 crossings (round six: the other roads go over or under it).
if (!($Results -match 'ISLAND_RAIL cars 42 booms 6 ') -or !($Results -match 'ISLAND_SPACE ready')) {
    $Results | Select-String 'ISLAND_RAIL|ISLAND_SPACE|MISSING_MESH' | ForEach-Object {$_.Line}
    throw 'Railway or launch centre incomplete'
}
if ($Reel) {
    $Count=[int]([regex]::Match(($Results -join "`n"),'ISLAND_REEL (\d+)').Groups[1].Value)
    if ($Count -lt 100 -or $ResumeFrame -gt $Count -or (Get-Item "$Folder\Audio.raw").Length -ne $Count*1600) {throw 'Incomplete reel audio'}
    $Movie=Join-Path $Root 'Westhaven.mp4'
    # FFmpeg reports on stderr. With output redirected, PowerShell would take its first remark for a failure.
    $ErrorActionPreference='Continue'
    & ffmpeg.exe -hide_banner -loglevel error -nostdin -y -framerate 60 -i "$Folder\View%05d.png" -f s16le -ar 48000 -ac 2 -i "$Folder\Audio.raw" -c:v libx264 -preset fast -crf 17 -pix_fmt yuv420p -frames:v $Count -c:a aac -b:a 128k -movflags +faststart $Movie 2>&1 | ForEach-Object { "$_" }
    $Encoded=$LASTEXITCODE
    $ErrorActionPreference='Stop'
    if($Encoded) {throw 'Reel encoding failed'}
    Get-Item $Movie | Select-Object Name,Length
}
if (!$NoGraphics -and !$Shots) {
    $Probe=if ($Reel) { 'Replay\View00000.png' } elseif ($Tour) { 'tour-11-kermis.png' } elseif ($Skies) { 'sky-01-ochtend.png' } elseif ($Crash) { '64-vaten-b.png' } elseif ($Rail) { 'rail-28-geland-na-de-sprong.png' } else { '40-exit.png' }
    Add-Type -AssemblyName System.Drawing
    $Screen=[System.Drawing.Image]::FromFile((Join-Path $Build "Windows\Eiland\Saved\Screenshots\$Probe"))
    try {
        Write-Output "Rendered $($Screen.Width) x $($Screen.Height)"
        if ($Screen.Width -ne $Width -or $Screen.Height -ne $Height) {throw 'Unexpected viewport dimensions'}
    } finally { $Screen.Dispose() }
}
