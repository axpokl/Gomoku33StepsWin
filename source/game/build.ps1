param([switch]$Check)
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Push-Location $root
try{
 $gcc='G:\Program Files\mingw64\bin\g++.exe'
 if(!(Test-Path -LiteralPath $gcc)){$gcc=(Get-Command g++.exe).Source}
 $env:Path=(Split-Path -Parent $gcc)+';'+$env:Path
 if(!(Test-Path map/v124close/close.g33c)){throw 'Missing map/v124close/close.g33c'}
 if(!(Test-Path map/v123/corners.g33c)){throw 'Missing map/v123/corners.g33c'}
 if(!(Test-Path map/v121/game.g33p)){throw 'Missing map/v121/game.g33p'}
 & $gcc -std=c++17 -O3 -march=native -static -mwindows -municode source/game/main.cpp -lgdiplus -lole32 -lcomdlg32 -lwinmm -lcabinet -o 五子棋33步必胜.exe
 if($LASTEXITCODE){throw 'game compile'}
 if($Check){
  foreach($flag in '--smoke','--preview','--preview-black','--preview-duel','--preview-duel-white','--preview-symmetry','--bench','--bench','--bench'){
   $watch=[Diagnostics.Stopwatch]::StartNew()
   $app=Start-Process -FilePath (Join-Path $root '五子棋33步必胜.exe') -ArgumentList $flag -WindowStyle Hidden -WorkingDirectory $root -PassThru
   $app.WaitForExit()
   "$flag exit=$($app.ExitCode) ms=$($watch.ElapsedMilliseconds)"
   if($app.ExitCode){throw 'game test'}
  }
 }
}finally{Pop-Location}
