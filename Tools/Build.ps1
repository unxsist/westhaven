param(
    [ValidateSet('Editor','Assets','Cook','Package','Game')]
    [string]$Step = 'Package',
    [string]$Archive = 'Builds',
    [string]$Engine = 'C:\Program Files\Epic Games\UE_5.8',
    # The game has just been compiled (-Step Game): only cook and pack. For when somebody else is compiling at the same time.
    [switch]$Built,
    # Large models that stand still go without their spare copy (Source/Eiland/IslandSpelersSpaar.cpp says which): about 360 MB less on the card for every half of the screen.
    # OFF, because only six models were tried along this road, never a whole package. The first cook with it takes longer: 886 models are made once more.
    [switch]$Thrifty
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
$Project = Join-Path $Root 'Eiland.uproject'
$Batch = Join-Path $Engine 'Engine\Build\BatchFiles'
$Editor = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$Templates = Join-Path $Engine 'Templates\TemplateResources'
Set-Location $Root

function Build-Target([string]$Target) {
    & "$Batch\Build.bat" $Target Win64 Development "-Project=$Project" -WaitMutex -NoHotReloadFromIDE -NoUBA -MaxParallelActions=7 -DisableAdaptiveUnity
    if ($LASTEXITCODE) { throw "$Target failed ($LASTEXITCODE)" }
}
function Copy-Template([string]$Source, [string]$Destination) {
    $Out = Join-Path "$Root\Content" $Destination
    New-Item -ItemType Directory -Force $Out | Out-Null
    & robocopy (Join-Path $Templates $Source) $Out '*.uasset' /S /NFL /NDL /NJH /NJS /NP
    if ($LASTEXITCODE -ge 8) { throw "Copy failed for $Source" }
}
function Prepare-Content {
    # The houses, trees, boats and trains of our other project come ready made with the art. They go where the game looks for them, but never over something newer; whoever has no such folder keeps what stands there.
    $Library = Join-Path $Root 'Art\Library\Content'
    if (Test-Path $Library) {
        & robocopy $Library "$Root\Content" '*.uasset' /S /XO /NFL /NDL /NJH /NJS /NP
        if ($LASTEXITCODE -ge 8) { throw 'Copying the library failed' }
        $global:LASTEXITCODE = 0
    }
    # Only import the vehicle and locomotion resources we use.
    Copy-Template 'Standard\Vehicles\Content\SportsCar' 'Vehicles\SportsCar'
    Copy-Template 'Standard\Vehicles\Content\OffroadCar' 'Vehicles\OffroadCar'
    Copy-Template 'Standard\Vehicles\Content\PhysicsMaterials' 'Vehicles\PhysicsMaterials'
    $Man = 'High\Characters\Content\Mannequins'
    foreach ($Part in @('Meshes','Materials','Textures','Anims\Unarmed\Jog','Anims\Unarmed\Jump')) {
        Copy-Template "$Man\$Part" "Characters\Mannequins\$Part"
    }
    New-Item -ItemType Directory -Force "$Root\Content\Characters\Mannequins\Anims\Unarmed\Walk" | Out-Null
    Copy-Item "$Templates\$Man\Anims\Unarmed\Walk\MF_Unarmed_Walk_Fwd.uasset" "$Root\Content\Characters\Mannequins\Anims\Unarmed\Walk"
    Copy-Item "$Templates\$Man\Anims\Unarmed\MM_Idle.uasset" "$Root\Content\Characters\Mannequins\Anims\Unarmed"
    # The water can only be made on an empty sheet, and the editor can't always clear one that is in use.
    $Stamp = "$Root\Content\Island\Water.stamp"
    $Sheet = (Get-FileHash "$PSScriptRoot\Sea.py" -Algorithm MD5).Hash
    if (!(Test-Path $Stamp) -or (Get-Content $Stamp) -ne $Sheet) {
        Remove-Item "$Root\Content\Island\M_Pool.uasset","$Root\Content\Island\M_Ocean.uasset" -ErrorAction SilentlyContinue
        Set-Content $Stamp $Sheet
    }
    & $Editor $Project -run=pythonscript "-script=$PSScriptRoot\GenerateAssets.py" -nullrhi -unattended -nop4 -nosplash -stdout -FullStdOutLogOutput
    if ($LASTEXITCODE -or !(Test-Path "$Root\Content\Island\M_Land.uasset")) { throw "Asset generation failed" }
    # Surfaces of one model in exactly the same plane fight in the picture: the smaller one goes up a few millimetres. What was looked at before is left alone.
    & $Editor $Project -run=IslandVlak -Do -nullrhi -unattended -nop4 -nosplash -stdout -FullStdOutLogOutput | Select-String 'VLAK_' | ForEach-Object { $_.Line }
    if ($LASTEXITCODE) { throw 'Looking for surfaces in one plane failed' }
}
# The icon of the program and the picture that stands there while Windows starts it (made by Tools/BuildTitle.py).
$Logo = Join-Path $Root 'Art\Interface\logo'
if (Test-Path "$Logo\Westhaven.ico") {
    New-Item -ItemType Directory -Force "$Root\Build\Windows","$Root\Content\Splash" | Out-Null
    $Icon = "$Root\Build\Windows\Application.ico"
    if (!(Test-Path $Icon) -or (Get-FileHash $Icon).Hash -ne (Get-FileHash "$Logo\Westhaven.ico").Hash) { Copy-Item "$Logo\Westhaven.ico" $Icon -Force }
    Copy-Item "$Logo\Splash.bmp" "$Root\Content\Splash\Splash.bmp" -Force
}
if ($Step -eq 'Game') { Build-Target 'Eiland'; exit 0 }
if ($Step -ne 'Assets') { Build-Target 'EilandEditor' }
if ($Step -eq 'Editor') { exit 0 }
Prepare-Content
if ($Step -eq 'Assets') { exit 0 }
$Flags = @('BuildCookRun', "-project=$Project", '-platform=Win64', '-clientconfig=Development',
           '-cook', '-unattended', '-nop4', '-utf8output', '-nocompileeditor', '-map=/Engine/Maps/Entry')
if ($Thrifty) { $Flags += '-additionalcookeroptions=-ini:Engine:[/Script/WindowsTargetPlatform.WindowsTargetSettings]:bGenerateNaniteFallbackMeshes=False' }
if ($Step -eq 'Cook') { Build-Target 'Eiland' }
if ($Step -eq 'Package') {
    $Flags += @('-build','-stage','-pak','-archive',"-archivedirectory=$Root\$Archive")
    if ($Built) { $Flags = $Flags | Where-Object { $_ -ne '-build' } }
}
& "$Batch\RunUAT.bat" @Flags
if ($LASTEXITCODE) { throw "RunUAT failed ($LASTEXITCODE)" }
if ($Step -eq 'Package') {
    # The recorded sounds are plain files the game reads at start. They travel beside the pak.
    $Sounds = Join-Path $Root "$Archive\Windows\Eiland\Content\Sounds"
    New-Item -ItemType Directory -Force $Sounds | Out-Null
    & robocopy (Join-Path $Root 'Art\Sounds') $Sounds '*.wav' /NFL /NDL /NJH /NJS /NP
    if ($LASTEXITCODE -ge 8) { throw 'Copying the sounds failed' }
    & robocopy (Join-Path $Root 'Art\Sounds\en') (Join-Path $Sounds 'en') '*.wav' /NFL /NDL /NJH /NJS /NP      # the spoken lines in English
    if ($LASTEXITCODE -ge 8) { throw 'Copying the English lines failed' }
    $global:LASTEXITCODE = 0
}
