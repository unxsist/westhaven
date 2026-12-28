# Tests the starter with a game that is no game (nepspel.cpp): both ready and stop; one falls over and comes back; one is closed; the starter is
# killed; it is started twice. After each of them nothing may be left. About a minute; --blind, so nothing shows on the screen.
$ErrorActionPreference='Stop'; Set-Location $PSScriptRoot; $T="$PSScriptRoot\build\toets"; Remove-Item -Recurse -Force $T -ErrorAction SilentlyContinue
$B="$T\Eiland\Binaries\Win64"; New-Item -ItemType Directory -Force $B | Out-Null
$where=& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath
Set-Content -Encoding ascii build\n.cmd ('@call "'+$where+'\VC\Auxiliary\Build\vcvars64.bat" >nul && cl /nologo /std:c++20 /O2 /EHsc /MT /W3 /DUNICODE /D_UNICODE /D_CRT_SECURE_NO_WARNINGS nepspel.cpp /Fobuild\ "/Fe'+$B+'\Eiland.exe" /link /SUBSYSTEM:WINDOWS user32.lib'); cmd /c build\n.cmd | Out-Null
Copy-Item 'build\Samen spelen.exe' $T; $S="$T\Samen spelen.exe"; $mark="$env:TEMP\nepspel.gevallen"; $bad=0
function Left { @(Get-Process -ErrorAction SilentlyContinue | ? { $_.Path -like "$T\*" }).Count }
function Log { ((Get-Content "$T\Eiland\Saved\Logs\Samen.log" -ErrorAction SilentlyContinue) -replace '^\s*[\d.]+ ','') -join ' | ' }
function Say($name,$ok,$more){ if(!$ok){ $script:bad++ }; "{0,-34} {1} {2}" -f $name,$(if($ok){'ok'}else{'FAIL'}),$more }
function Go($left,$right,$wait){ Remove-Item $mark -ErrorAction SilentlyContinue; $p=Start-Process $S -ArgumentList "--blind --server 127.0.0.1 --links `"$left`" --rechts `"$right`"" -PassThru; $null=$p.Handle; $done=$p.WaitForExit($wait*1000); if(!$done){ $p.Kill() }; Start-Sleep -Milliseconds 400; [pscustomobject]@{done=$done;code=$p.ExitCode;left=Left} }
$r=Go '--klaar 1 --stop 3' '--klaar 1.5' 12; Say 'one is done, both go' ($r.done -and $r.code -eq 0 -and $r.left -eq 0) (Log)
$r=Go '--klaar 1 --stop 12' '--klaar 1 --val 7' 25; $l=Log; Say 'the right one falls and comes back' ($r.done -and $r.left -eq 0 -and $l -match 'right started, time 2' -and $l -notmatch 'left started, time 2') $l
$r=Go '--klaar 1 --stop 15' '--klaar 1 --hol 7' 28; $l=Log; Say 'it falls, but Windows keeps it' ($r.done -and $r.left -eq 0 -and $l -match 'right started, time 2' -and $l -notmatch 'left started, time 2') $l
$r=Go '--klaar 1 --stop 10' '--klaar 1 --ander 3' 20; $l=Log; Say 'somebody else on the right' ($r.done -and $r.code -eq 0 -and $r.left -eq 0 -and [regex]::Matches($l,'right started').Count -eq 2 -and [regex]::Matches($l,'left started').Count -eq 1) $l
$r=Go '--klaar 1' '--klaar 1 --dicht 3' 12; Say 'the right one is closed' ($r.done -and $r.left -eq 0) (Log)
$p=Start-Process $S -ArgumentList '--blind --links "--klaar 1" --rechts "--klaar 1"' -PassThru; Start-Sleep 5; $n=Left; $u=@(Get-NetUDPEndpoint -LocalPort 47716 -ErrorAction SilentlyContinue | % { $_.LocalAddress }) -join ','
$q=Start-Process $S -ArgumentList '--blind' -PassThru; $twice=$q.WaitForExit(3000); Say 'started twice: the second one goes' ($twice -and (Left) -eq $n) "$n processes"
Say 'its own server: this PC only' ($u -eq '127.0.0.1' -or (Log) -match 'house') "listens on [$u]; $(Log)"
$p.Kill(); Start-Sleep 1; $a=Start-Process "$B\Eiland.exe" -ArgumentList '--alleen' -PassThru; $null=$a.Handle; Start-Sleep 1; $on=!$a.HasExited
$r=Go '--klaar 1 --stop 3' '--klaar 1.5' 14; Say 'he plays by himself: that one goes first' ($on -and $a.HasExited -and $a.ExitCode -eq 0 -and $r.done -and $r.left -eq 0) (Log)
$p=Start-Process $S -ArgumentList '--blind --links "--klaar 1" --rechts "--klaar 1"' -PassThru; Start-Sleep 4; $p.Kill(); Start-Sleep 1; Say 'the starter is killed' ((Left) -eq 0) "$(Left) left"
if($bad){ "$bad FAILED"; exit 1 }; 'starter: ALL PASS'
