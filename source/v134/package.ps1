param([switch]$Compiled,[switch]$BuildOnly)
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Push-Location $root
$originalWorkers=$env:GOMOKU_REPLAY_WORKERS
try{
 if(!$originalWorkers){$env:GOMOKU_REPLAY_WORKERS='8'}
 $dir="map/v134"
 $gcc='G:\Program Files\mingw64\bin\g++.exe'
 if(!(Test-Path -LiteralPath $gcc)){$gcc=(Get-Command g++.exe).Source}
 $env:Path=(Split-Path -Parent $gcc)+';'+$env:Path
 function Build-Stage134([string[]]$Units){
  $jobs=@()
  foreach($unit in $Units){
   $p=Start-Process -FilePath $gcc -ArgumentList @('-std=c++17','-O3','-march=native','-static',"source/v134/$unit.cpp",'-lcabinet','-lwinmm','-fmax-errors=3','-o',"$dir/$unit.exe") -WindowStyle Hidden -WorkingDirectory $root -RedirectStandardError "$root\$dir\$unit.build.tmp" -PassThru
   $jobs+=@([pscustomobject]@{Compiler=$p;Unit=$unit})
  }
  foreach($job in $jobs){
   $job.Compiler.WaitForExit()
   if($job.Compiler.ExitCode){Get-Content "$dir/$($job.Unit).build.tmp";throw "compile $($job.Unit)"}
  }
 }
 function Invoke-Stage134([string]$unit,[string[]]$Inputs=@()){
  & ".\$dir\$unit.exe" @Inputs | ForEach-Object {Write-Host $_;$_} | Set-Content -Encoding ascii "$dir/$unit.log"
  if($LASTEXITCODE){throw "failed $unit"}
 }
 if(!$Compiled){Build-Stage134 @('join','pack','scan','audit')}
 if($BuildOnly){return}
 Invoke-Stage134 'join' @('waveverified','shortverified')
 Invoke-Stage134 'pack'
 if(!(Test-Path "$dir/fixed.exe")){Build-Stage134 @('fixed')}
 Invoke-Stage134 'audit'
 if((Get-Item "$dir/actual.tmp").Length -gt 0){
  if(Test-Path "$dir/actualfixed.csv"){throw 'Existing actualfixed.csv must correspond to this exact set of positions. Run in a clean project copy.'}
  & ".\$dir\fixed.exe" 'actual' | ForEach-Object {Write-Host $_;$_}|Set-Content -Encoding ascii "$dir/actual_fixed.log"
  if($LASTEXITCODE){throw 'actual verification failed'}
  if((Import-Csv "$dir/actualadmission.csv" | Where-Object admitted -ne 1)){throw 'unconfirmed fixed black response'}
 }
 Build-Stage134 @('index','equivalence','replay')
 Build-Stage134 @('original','progress','playcheck','groups')
 Invoke-Stage134 'equivalence'
 Invoke-Stage134 'scan' @('final')
 Invoke-Stage134 'index'
 Invoke-Stage134 'replay'
 Invoke-Stage134 'original'
 Invoke-Stage134 'progress'
 Invoke-Stage134 'playcheck'
 Invoke-Stage134 'groups'
}finally{$env:GOMOKU_REPLAY_WORKERS=$originalWorkers;Pop-Location}
