param([switch]$AgainstWl,[switch]$Game)
$ErrorActionPreference='Stop'
$originalWorkers=$env:GOMOKU_REPLAY_WORKERS
$root=(Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$gcc='G:\Program Files\mingw64\bin\g++.exe'
if(!(Test-Path -LiteralPath $gcc)){$gcc=(Get-Command g++.exe).Source}
$env:Path=(Split-Path -Parent $gcc)+';'+$env:Path
$check=Join-Path $root 'map/v132/check'
$results=Join-Path $check 'map/v132'
New-Item -ItemType Directory -Force -Path $results | Out-Null
foreach($name in 'game.g33p','search.g33h','view.g33f'){
 Copy-Item -LiteralPath (Join-Path $root "map/v132/$name") -Destination $results -Force
}
Push-Location $check
try{
 if(!$originalWorkers){$env:GOMOKU_REPLAY_WORKERS='8'}
 $targets=@('equivalence','replay')
 if($AgainstWl -or $Game){
  New-Item -ItemType Directory -Force -Path 'map/v131'|Out-Null
  Copy-Item -LiteralPath (Join-Path $root 'map/v131/matched_positions.csv') -Destination 'map/v131' -Force
  Add-Type -AssemblyName System.IO.Compression.FileSystem
  $archive=[IO.Compression.ZipFile]::OpenRead((Join-Path $root 'map/original/wl.zip'))
  try{
   $member=$archive.Entries | Where-Object Name -EQ 'wl.csv'
   [IO.Compression.ZipFileExtensions]::ExtractToFile($member,(Join-Path $results 'wl.csv.tmp'),$true)
  }finally{$archive.Dispose()}
  $targets+=@('original','progress')
 }
 if($Game){
  Copy-Item -LiteralPath (Join-Path $root 'map/v131/game.g33p') -Destination 'map/v131' -Force
  $targets+=@('playcheck','groups')
 }
 $late=$false
 foreach($name in $targets){
  $exe=".\$name.exe"
  & $gcc -std=c++17 -O3 -march=native -static "../../../source/v132/$name.cpp" -lcabinet -lwinmm -o $exe
  if($LASTEXITCODE){throw "compile $name"}
  try{
   & $exe | ForEach-Object {Write-Host $_;$_} | Set-Content -Encoding ascii -LiteralPath "$results/$name.log"
   if($LASTEXITCODE -eq 4 -and $name -eq 'replay'){$late=$true}
   elseif($LASTEXITCODE){throw "check $name"}
  }finally{Remove-Item -LiteralPath $exe -ErrorAction SilentlyContinue}
 }
 Write-Host "Reports in $results"
 if($late){throw "Budget exceeded. See $results/timing.csv"}
}finally{
 foreach($file in 'wl.csv.tmp','solved.tmp','game.g33p','search.g33h','view.g33f'){
  Remove-Item -LiteralPath (Join-Path $results $file) -ErrorAction SilentlyContinue
 }
 Remove-Item -LiteralPath 'map/v131/matched_positions.csv','map/v131/game.g33p' -ErrorAction SilentlyContinue
 $env:GOMOKU_REPLAY_WORKERS=$originalWorkers
 Pop-Location
}
