param([switch]$BuildOverlay, [switch]$Search)
$ErrorActionPreference='Stop'
Push-Location (Resolve-Path (Join-Path $PSScriptRoot '../..'))
try {
 $out='map/v124close'
 $gcc='G:\Program Files\mingw64\bin\g++.exe'
 if(!(Test-Path $gcc)){$gcc=(Get-Command g++.exe).Source}
 $env:Path=(Split-Path -Parent $gcc)+';'+$env:Path
 function Build-LocalStage([string]$name){
  & $gcc -std=c++17 -march=native -O3 -static "source/v124close/$name.cpp" -lcabinet -lwinmm -o "$out/$name.exe"
  if($LASTEXITCODE){throw "compile $name"}
 }
 function Invoke-LocalStage([string]$name,[string]$flag=''){
  $opts=@()
  if($flag){$opts+=$flag}
  & ".\$out\$name.exe" @opts | ForEach-Object {Write-Host $_; $_} | Set-Content -LiteralPath "$out/$name.log" -Encoding ascii
  if($LASTEXITCODE){throw "failed $name"}
 }
 if($Search -and !$BuildOverlay){throw 'Use -Search with -BuildOverlay.'}
 if($BuildOverlay){
  Build-LocalStage release
  Invoke-LocalStage release '--prepare'
  Build-LocalStage extra_ai
  if($Search){Invoke-LocalStage extra_ai}
  else{Invoke-LocalStage extra_ai '--check'}
  Invoke-LocalStage release
 }
 Build-LocalStage verify
 Invoke-LocalStage verify
}finally{
 foreach($name in 'verify.exe','release.exe','extra_ai.exe'){
  if(Test-Path -LiteralPath "map/v124close/$name"){Remove-Item -LiteralPath "map/v124close/$name"}
 }
 Pop-Location
}
