param([switch]$Check,[switch]$IfNeeded)
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Push-Location $root
try{
 $target=Join-Path $root '五子棋33步必胜.exe'
 if($IfNeeded -and !$Check -and (Test-Path -LiteralPath $target)){
  $program=Get-Item -LiteralPath $target
  $deps=@(Get-Item -LiteralPath 'source/game/main.cpp','source/v134/shortcuts.hpp','map/v134/release.hpp')
  $deps+=Get-ChildItem -LiteralPath 'source/game' -Filter '*.hpp' -File
  if(!($deps | Where-Object LastWriteTimeUtc -gt $program.LastWriteTimeUtc)){
   # Old binaries can survive a source checkout or have a newer timestamp.
   if([Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($target)).Contains('map/v134/game.g33p')){return}
  }
 }
 $gcc='G:\Program Files\mingw64\bin\g++.exe'
 if(!(Test-Path -LiteralPath $gcc)){$gcc=(Get-Command g++.exe).Source}
 $env:Path=(Split-Path -Parent $gcc)+';'+$env:Path
 foreach($file in 'map/v134/game.g33p','map/v134/search.g33h','map/v134/view.g33f','map/v134/release.hpp'){
  if(!(Test-Path -LiteralPath $file)){throw "Missing $file"}
 }
 & $gcc -std=c++17 -O3 -march=native -static -mwindows -municode source/game/main.cpp -lgdiplus -lole32 -lcomdlg32 -lwinmm -lcabinet -o 五子棋33步必胜.exe
 if($LASTEXITCODE){throw 'game compile'}
 if($Check){
  foreach($flag in '--smoke','--preview','--preview-black','--preview-duel','--preview-duel-white','--preview-main','--preview-e5','--preview-g7','--preview-filter','--preview-short','--preview-h7','--preview-outer','--preview-outer-main','--bench','--bench','--bench'){
   $watch=[Diagnostics.Stopwatch]::StartNew()
   $app=Start-Process -FilePath (Join-Path $root '五子棋33步必胜.exe') -ArgumentList $flag -WindowStyle Hidden -WorkingDirectory $root -PassThru
   $app.WaitForExit()
   "$flag exit=$($app.ExitCode) ms=$($watch.ElapsedMilliseconds)"
   if($app.ExitCode){throw 'game test'}
  }
 }
}finally{Pop-Location}
