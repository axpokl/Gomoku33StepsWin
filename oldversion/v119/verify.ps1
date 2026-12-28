param([switch]$Cross,[switch]$Search,[int]$Parent=-1)
$ErrorActionPreference='Stop'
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
 Add-Type -AssemblyName System.IO.Compression.FileSystem
 $packs=Import-Csv -LiteralPath (Join-Path $root 'map/archive/archives.csv')
 foreach($row in $packs){
  if($row.path -notin @('map/archive/v117/proof.zip','map/archive/v119/policy.zip')){continue}
  $path=Join-Path $root $row.path
  Test-ArchiveDigest $path $row.sha256
  [IO.Compression.ZipFile]::ExtractToDirectory($path,$work)
 }
 Build-LocalChecker 'oldversion/v119/layout.cpp' 'layout.exe'
 .\layout.exe unpack map/v119/policy.bin rows.tmp
 if($LASTEXITCODE){throw 'layout'}
 Build-LocalChecker 'oldversion/v119/policy.cpp' 'codec.exe'
 .\codec.exe decode rows.tmp restored.csv
 if($LASTEXITCODE){throw 'decode'}
 $hash='68631bdf5c95881eceac0dfe237f0256375c4385fad8cb99ed5ff54eb94c423a'
 Test-ArchiveDigest 'restored.csv' $hash
 Move-Item -LiteralPath restored.csv -Destination 'map/v117/play_00.csv'
 $flat=Join-Path $root 'map/v117/play_00.csv'
 if(Test-Path -LiteralPath $flat){Test-ArchiveDigest $flat $hash}
 Write-Host 'Lossless decode OK'
 Build-LocalChecker 'oldversion/v117/verify.cpp' 'checker.exe'
 if($Parent -ge 0){
  Build-LocalChecker 'oldversion/v119/inspect.cpp' 'inspect.exe'
  .\inspect.exe $Parent
 }else{.\checker.exe}
 if($LASTEXITCODE){throw 'proof'}
 if($Cross){
  & (Join-Path (Split-Path -Parent $compiler) 'gcc.exe') -O3 -march=native (Join-Path $root 'oldversion/v118/cross.c') -o cross.exe
  if($LASTEXITCODE){throw 'gcc'}
  .\cross.exe 117
  if($LASTEXITCODE){throw 'cross'}
 }
 if($Search){
  Build-LocalChecker 'oldversion/v117/solve.cpp' 'search.exe'
  Build-LocalChecker 'oldversion/v117/retest.cpp' 'retest.exe'
  .\search.exe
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
