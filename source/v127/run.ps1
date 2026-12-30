param([switch]$Search,[switch]$OnlyReports)
$ErrorActionPreference='Stop'
Push-Location (Resolve-Path (Join-Path $PSScriptRoot '../..'))
try{
 $gcc='G:\Program Files\mingw64\bin\g++.exe'
 if(!(Test-Path -LiteralPath $gcc)){$gcc=(Get-Command g++.exe).Source}
 $env:Path=(Split-Path -Parent $gcc)+';'+$env:Path
 $dir='map/v127'
 New-Item -ItemType Directory -Force $dir | Out-Null
 function Invoke-Gomoku127([string]$source,[string]$name,[string]$flag=''){
  $exe="$dir/build_$source.exe"
  try{
   & $gcc -std=c++17 -O3 -march=native -static "source/v127/$source.cpp" -lcabinet -lwinmm -o $exe
   if($LASTEXITCODE){throw "compile $source"}
   $params=@()
   if($flag){$params+=$flag}
   & ".\$exe" @params | ForEach-Object {Write-Host $_;$_} | Set-Content -LiteralPath "$dir/$name.log" -Encoding ascii
   if($LASTEXITCODE -and !($source -in @('tight','limits') -and $LASTEXITCODE -eq 3)){throw "failed $name"}
  }finally{if(Test-Path -LiteralPath $exe){Remove-Item -LiteralPath $exe}}
 }
 if(!$OnlyReports){
  Invoke-Gomoku127 parents run
  Invoke-Gomoku127 long long
  Invoke-Gomoku127 check check
  Invoke-Gomoku127 index index
 }
 if($Search){
  Copy-Item -LiteralPath map/v126/rapfi.csv -Destination "$dir/rapfi.csv"
  Invoke-Gomoku127 roots roots
  Invoke-Gomoku127 limits local
  Invoke-Gomoku127 limits local_retry '--resume'
  Invoke-Gomoku127 tight tight
  Invoke-Gomoku127 tight tight_retry --resume
 }
 Invoke-Gomoku127 limits local_check '--check'
 Invoke-Gomoku127 roots roots_check --check
 Invoke-Gomoku127 tight tight_check --check
 Invoke-Gomoku127 report report
 & (Join-Path $PSScriptRoot 'summary.ps1')
}finally{Pop-Location}
