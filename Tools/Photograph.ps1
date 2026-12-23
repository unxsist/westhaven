# Shoot all six playable vehicle shapes without a HUD for the travel menu.
$ErrorActionPreference='Stop'
$Root=Split-Path $PSScriptRoot -Parent
$Game=Join-Path $Root 'Builds\Windows\Eiland\Binaries\Win64\Eiland.exe'
$Log=Join-Path $Root 'Studio.log'
$Params=@('-IslandStudio','-unattended','-nosplash','-nosound','-windowed','-RenderOffscreen','-ForceRes','-ResX=1536','-ResY=1024',"-abslog=`"$Log`"")
$Run=Start-Process -FilePath $Game -ArgumentList $Params -WorkingDirectory (Split-Path $Game -Parent) -PassThru
if (!$Run.WaitForExit(90000)) { $Run.Kill(); throw "Studio shoot timed out" }
if ($Run.ExitCode -ne 0 -or !(Get-Content $Log | Select-String 'STUDIO_OK')) {throw 'Vehicle photography failed'}
