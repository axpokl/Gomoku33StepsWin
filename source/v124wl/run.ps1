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
  $env:GOMOKU_ROOT=(Get-Location).Path
  foreach($batch in '','focus','pair','tail'){
   $out="map/v125$batch"
   $flags=@('-DSWAP_CHECK','-DWL_CHECK','-DFLOWER_CHECK','-DDEEP_CHECK','-DH7_CHECK')
   if($batch){$flags+='-DFOCUS_CHECK'}
   if($batch -in 'pair','tail'){$flags+='-DPAIR_CHECK'}
   if($batch -eq 'tail'){$flags+='-DTAIL_CHECK'}
   if($Rebuild){
    if($batch -in 'pair','tail'){
     Invoke-Gomoku124 'source/v124wl/pair.cpp' $out $batch $flags
    }elseif($batch){
     Invoke-Gomoku124 'source/v124wl/focus.cpp' $out 'focus' $flags
     Invoke-Gomoku124 'source/v124wl/guided.cpp' $out 'guided' $flags
    }
    else{
     Invoke-Gomoku124 'source/v124wl/search.cpp' $out 'search' $flags
     Invoke-Gomoku124 'source/v124wl/guide.cpp' $out 'guide' $flags
    }
   }
   $summary=if($batch -in 'pair','tail'){"$out/$batch.log"}else{"$out/guided.log"}
   if($batch -and $batch -ne 'tail' -and (Select-String -LiteralPath $summary -Pattern '^restored=0/')){continue}
   $argument=if($Search){''}else{'--check'}
   Invoke-Gomoku124 'source/v123/rapfi.cpp' $out 'rapfi' ($flags+'-DOUTER_CHECK') $argument
   Invoke-Gomoku124 'source/v123/verify.cpp' $out 'verify' ($flags+'-DOUTER_CHECK')
   Invoke-Gomoku124 'source/v123/outer_pack.cpp' $out 'outer_pack' $flags
  }
 }
 Invoke-Gomoku124 'source/v124/report.cpp' 'map/v125' 'report' @('-DH7_REPORT')
}finally{Pop-Location}
