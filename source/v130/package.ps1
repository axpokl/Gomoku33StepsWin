param([switch]$Compiled)
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Push-Location $root
$originalWorkers=$env:GOMOKU_REPLAY_WORKERS
try{
 if(!$originalWorkers){$env:GOMOKU_REPLAY_WORKERS='8'}
 $dir="map/v130"
 $gcc='G:\Program Files\mingw64\bin\g++.exe'
 if(!(Test-Path -LiteralPath $gcc)){$gcc=(Get-Command g++.exe).Source}
 $env:Path=(Split-Path -Parent $gcc)+';'+$env:Path
 function Build-Stage130([string[]]$Units){
  $jobs=@()
  foreach($unit in $Units){
   $p=Start-Process -FilePath $gcc -ArgumentList @('-std=c++17','-O3','-march=native','-static',"source/v130/$unit.cpp",'-lcabinet','-lwinmm','-fmax-errors=3','-o',"$dir/$unit.exe") -WindowStyle Hidden -WorkingDirectory $root -RedirectStandardError "$root\$dir\$unit.build.tmp" -PassThru
   $jobs+=@([pscustomobject]@{Compiler=$p;Unit=$unit})
  }
  foreach($job in $jobs){
   $job.Compiler.WaitForExit()
   if($job.Compiler.ExitCode){Get-Content "$dir/$($job.Unit).build.tmp";throw "compile $($job.Unit)"}
  }
 }
 function Invoke-Stage130([string]$unit,[string[]]$Inputs=@()){
  & ".\$dir\$unit.exe" @Inputs | ForEach-Object {Write-Host $_;$_} | Set-Content -Encoding ascii "$dir/$unit.log"
  if($LASTEXITCODE){throw "failed $unit"}
 }
 if(!$Compiled){Build-Stage130 @('join','pack','scan')}
 Invoke-Stage130 'join' @('verified','upperverified','liteverified','retryverified')
 Invoke-Stage130 'pack'
 Build-Stage130 @('audit','fixed')
 Invoke-Stage130 'audit'
 if((Get-Item "$dir/actual.tmp").Length -gt 0){
  & ".\$dir\fixed.exe" 'actual' | ForEach-Object {Write-Host $_;$_}|Set-Content -Encoding ascii "$dir/actual_fixed.log"
  if($LASTEXITCODE){throw 'actual verification failed'}
  if((Import-Csv "$dir/actualadmission.csv" | Where-Object admitted -ne 1)){throw 'unconfirmed fixed black response'}
 }
 Build-Stage130 @('index','equivalence','replay')
 Build-Stage130 @('original','progress','playcheck')
 Invoke-Stage130 'equivalence'
 Invoke-Stage130 'scan' @('final')
 Invoke-Stage130 'index'
 Invoke-Stage130 'replay'
 Invoke-Stage130 'original'
 Invoke-Stage130 'progress'
 Invoke-Stage130 'playcheck'
}finally{$env:GOMOKU_REPLAY_WORKERS=$originalWorkers;Pop-Location}
