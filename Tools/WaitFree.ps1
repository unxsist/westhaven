for($i=0; $i -lt 60; $i++){ if(!(Get-Process Eiland*,Cold* -ErrorAction SilentlyContinue)){ break }; Start-Sleep 10 }
if($i){ "waited $($i*10) s for another game" }
