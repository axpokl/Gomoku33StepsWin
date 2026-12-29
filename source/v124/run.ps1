param([switch]$Proofs,[switch]$Search,[switch]$Rebuild)
$ErrorActionPreference='Stop'
Push-Location (Resolve-Path (Join-Path $PSScriptRoot '../..'))
try {
 $gcc='G:\Program Files\mingw64\bin\g++.exe'
 if(!(Test-Path -LiteralPath $gcc)){$gcc=(Get-Command g++.exe).Source}
 $env:Path=(Split-Path -Parent $gcc)+';'+$env:Path
 function Invoke-Gomoku124([string]$file,[string]$path,[string]$stage,[string[]]$defines=@(),[string]$option=''){
  $exe="$path/build_$stage.exe"
  try{
   & $gcc -std=c++17 -O3 -march=native -static @defines $file -lcabinet -lwinmm -o $exe
   if($LASTEXITCODE){throw "compile failed: $file"}
   $opt=@()
   if($option){$opt+=$option}
   $log=if($option){"$path/audit.log"}else{"$path/$stage.log"}
   & ".\$exe" @opt | ForEach-Object {Write-Host $_; $_} | Set-Content -Encoding ascii -LiteralPath $log
   if($LASTEXITCODE){throw "failed: $stage ($path)"}
  }finally{if(Test-Path -LiteralPath $exe){Remove-Item -LiteralPath $exe}}
 }
 if($Rebuild -and !$Search){throw 'Rebuilding timed searches changes the task list. Use -Rebuild -Search together.'}
 if($Proofs -or $Search){
  & .\source\v124sym\run.ps1
  & .\source\v124close\publish.ps1
  foreach($batch in '','wl','flower','deep'){
   $out="map/v124$batch"
   $flags=@('-DSWAP_CHECK')
   if(!$batch){
    $flags+='-DADAPT_CHECK'
    if($Rebuild){Invoke-Gomoku124 'source/v124/adapt.cpp' $out 'probe'}
   }else{
    $flags+='-DWL_CHECK'
    if($batch -ne 'wl'){$flags+='-DFLOWER_CHECK'}
    if($batch -eq 'deep'){$flags+='-DDEEP_CHECK'}
    if($Rebuild){
     $file=if($batch -eq 'deep'){'deep'}else{'search'}
     Invoke-Gomoku124 "source/v124wl/$file.cpp" $out 'search' $flags
    }
    if($batch -eq 'deep' -and (Select-String -LiteralPath "$out/search.log" -Pattern '^ply=3 opened=\d+ complete=0 ')){continue}
   }
   $argument=if($Search){''}else{'--check'}
   Invoke-Gomoku124 'source/v123/rapfi.cpp' $out 'rapfi' ($flags+'-DOUTER_CHECK') $argument
   Invoke-Gomoku124 'source/v123/verify.cpp' $out 'verify' ($flags+'-DOUTER_CHECK')
   Invoke-Gomoku124 'source/v123/outer_pack.cpp' $out 'outer_pack' $flags
  }
 }
 Invoke-Gomoku124 'source/v123/symmetry_audit.cpp' 'map/v124' 'symmetry' @('-DPUBLISHED_124')
 Invoke-Gomoku124 'source/v124/report.cpp' 'map/v124' 'report'
}finally{Pop-Location}
