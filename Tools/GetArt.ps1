# Fetches the art of the game (islands, houses, people, animals, sounds) from the releases of this repository into Art\. Stop whenever you like: the next time it goes on.
$ErrorActionPreference = 'Stop'
$env:WESTHAVEN_RUN = 'getart.py'
& (Join-Path $PSScriptRoot 'Importer\start.ps1')
