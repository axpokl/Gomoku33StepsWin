param([switch]$Rebuild, [switch]$Search, [switch]$Resume)
$ErrorActionPreference='Stop'
Push-Location (Resolve-Path (Join-Path $PSScriptRoot '../..'))
try {
 $gcc='G:\Program Files\mingw64\bin\g++.exe'
 if(!(Test-Path $gcc)){$gcc=(Get-Command g++.exe).Source}
 $env:Path=(Split-Path -Parent $gcc)+';'+$env:Path
 $out='map/v124close'
 function Invoke-LocalProof([string]$name,[string]$file,[string]$flag=''){
   $exe="$out/$name.exe"
   & $gcc -std=c++17 -march=native -O3 -static -Isource/v123 $file -lcabinet -lwinmm -o $exe
   if($LASTEXITCODE){throw "compile $name"}
   $opts=@()
   if($flag){$opts+=$flag}
   & ".\$exe" @opts | ForEach-Object {Write-Host $_; $_} | Set-Content -Encoding ascii -LiteralPath "$out/$name.log"
   if($LASTEXITCODE){throw "$name failed or pending"}
 }
 if($Rebuild){
   if(!$Search){throw 'Use -Rebuild -Search to rerun all checks for new moves.'}
   foreach($stage in 'search','retry','extra'){Invoke-LocalProof $stage "source/v124close/$stage.cpp"}
   Get-Content "$out/extra.csv" | Select-Object -Skip 1 | Add-Content "$out/retry.csv" -Encoding ascii
 }
 # Reuse v123 readers and proof packing. Only include local candidates.
 $code="#define _WIN32_WINNT 0x0A00`n#define OUTER_CHECK`n#include ""../../source/v124close/gains.hpp""`n"
 foreach($stage in 'rapfi','verify','outer_pack'){
   $inputCode=Get-Content "source/v123/$stage.cpp" -Raw -Encoding UTF8
   $inputCode=$inputCode.Replace('#include "gains.cpp"','').Replace('dest+','folder+').Replace('if(t.d==5)root.push_back','if(t.d==g[ix.at(t.id)].d+2)root.push_back').Replace('int nt=18;','int nt=14;')
   if($stage -eq 'outer_pack'){$inputCode=$inputCode.TrimEnd().TrimEnd('}')+"return 0;`n}"}
   $code+="#define main do_$stage`n$inputCode`n#undef main`n"
 }
 $code+='int main(int argc,char**argv){int r=do_rapfi(argc,argv);if(r)return r;r=do_verify();if(r)return r;return do_outer_pack();}'
 Set-Content -LiteralPath "$out/check.cpp" -Value $code -Encoding utf8
 $flag='--check'
 if($Search){$flag=''}
 if($Resume){$flag='--resume'}
 Invoke-LocalProof check "$out/check.cpp" $flag
 }finally{
 foreach($name in 'search.exe','retry.exe','extra.exe','check.exe','check.cpp'){
  if(Test-Path -LiteralPath "map/v124close/$name"){Remove-Item -LiteralPath "map/v124close/$name"}
 }
 Pop-Location
}

