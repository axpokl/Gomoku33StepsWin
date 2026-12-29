param([switch]$Recompute,[switch]$ExportBook,[switch]$Smoke,[switch]$Folded,[switch]$Play,[switch]$TestGame,[switch]$Cross,[switch]$Search,[int]$Parent=-1)
$ErrorActionPreference='Stop'
if($Smoke){$Play=$true}
if($Recompute){$Folded=$true}
if($Play -or $TestGame){$Folded=$true}
if($Folded -and ($Parent -ge 0)){throw 'Use verify117.bat for Parent'}
$strategy=if($Folded){'v121'}else{'v120'}
$proof=if($Folded){'v121'}else{'v117'}
Write-Host "Preparing $strategy..."
$root=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
$bin=Get-Command g++.exe -ErrorAction SilentlyContinue
$compiler='G:\Program Files\mingw64\bin\g++.exe'
if(!(Test-Path -LiteralPath $compiler) -and $bin){$compiler=$bin.Source}
if(!(Test-Path -LiteralPath $compiler)){throw '64 bit MinGW g++ required'}
$env:Path=(Split-Path -Parent $compiler)+';'+$env:Path
$work=Join-Path $root ('map\verify_'+[guid]::NewGuid().ToString('N'))
[void](New-Item -ItemType Directory -Path $work)
$work=(Resolve-Path -LiteralPath $work).Path
if(!$work.StartsWith($root+'\map\verify_')){throw 'temporary directory'}
function Build-LocalChecker([string]$src,[string]$name){
 & $compiler -std=c++17 -O3 -march=native -static (Join-Path $root $src) -o $name
 if($LASTEXITCODE){throw $src}
}
function Test-ArchiveDigest([string]$p,[string]$expected){
 $st=[IO.File]::OpenRead((Resolve-Path -LiteralPath $p).Path)
 $alg=[Security.Cryptography.SHA256]::Create()
 try{$actual=[BitConverter]::ToString($alg.ComputeHash($st)).Replace('-','')}finally{$st.Dispose();$alg.Dispose()}
 if($actual -ne $expected){throw "hash mismatch $p"}
}
Push-Location -LiteralPath $work
try {
 if($TestGame){
  Build-LocalChecker 'source/game/test.cpp' 'test.exe'
  $env:GOMOKU_ROOT=$root
  Push-Location -LiteralPath $root
  try{& (Join-Path $work 'test.exe');if($LASTEXITCODE){throw 'games'}}finally{Pop-Location}
  return
 }
 if($Play){
  if($Smoke){& (Join-Path $root 'source/game/build.ps1') -Check}
  else{& (Join-Path $root 'Play.bat')}
  return
 }
 Add-Type -AssemblyName System.IO.Compression.FileSystem
 $packs=Import-Csv -LiteralPath (Join-Path $root 'map/archive/archives.csv')
 foreach($row in $packs){
  if($row.path -ne "map/archive/$strategy/policy.zip" -and ($Play -or $TestGame -or $row.path -ne "map/archive/$proof/proof.zip")){continue}
  $path=Join-Path $root $row.path
  Test-ArchiveDigest $path $row.sha256
  [IO.Compression.ZipFile]::ExtractToDirectory($path,$work)
 }
 Build-LocalChecker 'source/v120/layout.cpp' 'layout.exe'
 .\layout.exe unpack "map/$strategy/group_eval.dat" rows.tmp
 if($LASTEXITCODE){throw 'layout'}
 $flags=@()
 if($Folded){$flags+='-DFOLDED'}
 & $compiler -std=c++17 -O3 -march=native -static @flags (Join-Path $root 'source/v120/policy.cpp') -o codec.exe
 if($LASTEXITCODE){throw 'codec'}
 .\codec.exe decode rows.tmp restored.csv
 if($LASTEXITCODE){throw 'decode'}
 $hash='68631bdf5c95881eceac0dfe237f0256375c4385fad8cb99ed5ff54eb94c423a'
 if($Folded){$hash='872c56d8cb7de52b39a4f8833ebe2075456d3e2ac7ed5d6810962bc3035ff78b'}
 Test-ArchiveDigest 'restored.csv' $hash
 Move-Item -LiteralPath restored.csv -Destination "map/$proof/play_00.csv"
 $flat=Join-Path $root "map/$proof/play_00.csv"
 if(Test-Path -LiteralPath $flat){Test-ArchiveDigest $flat $hash}
 Write-Host 'Lossless decode OK'
 if($ExportBook){
  if(!(Test-Path -LiteralPath $flat)){
   [IO.File]::Copy((Join-Path $work "map/$proof/play_00.csv"),$flat,$false)
  }
  Test-ArchiveDigest $flat $hash
  Write-Host "CSV $flat"
 }
 $env:GOMOKU_ROOT=$root
 if($Recompute){
  foreach($tool in 'shorten','pack','check'){
   Build-LocalChecker "source/game/$tool.cpp" "$tool.exe"
   & ".\$tool.exe"
   if($LASTEXITCODE){throw $tool}
   if($tool -eq 'pack'){Copy-Item -LiteralPath game.book -Destination map/v121/game.book}
  }
  Copy-Item -LiteralPath game.book -Destination (Join-Path $root 'map/v121/recomputed.book')
  Write-Host 'Verified new candidate in map/v121/recomputed.book. The published game.book has not changed.'
  return
 }
 Build-LocalChecker "source/$proof/verify.cpp" 'checker.exe'
 if($Parent -ge 0){
  Build-LocalChecker 'source/v119/inspect.cpp' 'inspect.exe'
  .\inspect.exe $Parent
 }else{.\checker.exe}
 if($LASTEXITCODE){throw 'proof'}
 if($Cross){
  $crossSrc=Get-Content -LiteralPath (Join-Path $root 'source/v118/cross.c') -Raw -Encoding UTF8
  if($Folded){$crossSrc=$crossSrc.Replace('v117/','v121/').Replace('version==117','version==121')}
  $crossSrc | Set-Content -LiteralPath cross.c -Encoding UTF8
  & (Join-Path (Split-Path -Parent $compiler) 'gcc.exe') -O3 -march=native cross.c -o cross.exe
  if($LASTEXITCODE){throw 'gcc'}
  .\cross.exe $proof.Substring(1)
  if($LASTEXITCODE){throw 'cross'}
 }
 if($Search){
  foreach($name in 'solve','retest'){
   $data=Get-Content -LiteralPath (Join-Path $root "source/v117/$name.cpp") -Encoding UTF8 -Raw
   if($Folded){$data=$data.Replace('v117/','v121/').Replace('cap117.bin','cap121.bin').Replace('jobs.size()>539479','jobs.size()==515530')}
   $data|Set-Content -Encoding UTF8 -LiteralPath "$name.cpp"
   & $compiler -std=c++17 -O3 -march=native -static "$name.cpp" -o "$name.exe"
   if($LASTEXITCODE){throw "compile $name"}
  }
  .\solve.exe
  if($LASTEXITCODE){throw 'search'}
  .\retest.exe
  if($LASTEXITCODE){throw 'retest'}
  .\checker.exe
  if($LASTEXITCODE){throw 'new proof'}
 }
} finally {
 Pop-Location
 if((Resolve-Path -LiteralPath $work).Path -eq $work -and $work.StartsWith($root+'\map\verify_') -and (Split-Path -Leaf $work) -match '^verify_[a-f0-9]{32}$'){
  Remove-Item -LiteralPath $work -Recurse -Force
 }
}
