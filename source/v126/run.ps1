param([switch]$Search,[switch]$Trees)
$ErrorActionPreference='Stop'
Push-Location (Resolve-Path (Join-Path $PSScriptRoot '../..'))
try {
 $gcc='G:\Program Files\mingw64\bin\g++.exe'
 if(!(Test-Path -LiteralPath $gcc)){$gcc=(Get-Command g++.exe).Source}
 $env:Path=(Split-Path -Parent $gcc)+';'+$env:Path
 $out='map/v126'
 New-Item -ItemType Directory -Force $out | Out-Null
 function Invoke-Gomoku126([string]$name,[string]$src,[string[]]$flags,[bool]$engine){
  $exe="$out/build_$name.exe"
  try{
   & $gcc -std=c++17 -O3 -march=native -static @flags "source/v126/$src.cpp" -lcabinet -lwinmm -o $exe
   if($LASTEXITCODE){throw "compile $src"}
   $stages=@('build')
   if($engine){
    $stages=@('check')
    if($Search){
     $stages=@('build')
     $stages+='resume'
     $stages+='check'
    }
   }
   foreach($stage in $stages){
    $param=@()
    $log=$name
    if($stage -ne 'build'){$param+="--$stage";$log+="_$stage"}
    if($stage -eq 'resume'){$log=if($name -eq 'real'){'deep'}else{"$($name)_retry"}}
    & ".\$exe" @param | ForEach-Object {Write-Host $_;$_} | Set-Content -LiteralPath "$out/$log.log" -Encoding ascii
    if($LASTEXITCODE -and !($engine -and $LASTEXITCODE -eq 3)){throw "$name $stage failed"}
   }
  }finally{if(Test-Path -LiteralPath $exe){Remove-Item -LiteralPath $exe}}
 }
 Invoke-Gomoku126 'real' 'real' @() $true
 Invoke-Gomoku126 'h4' 'anchors' @('-DH4_ONLY') $true
 Invoke-Gomoku126 'fifth' 'anchors' @() $true
 Invoke-Gomoku126 'report' 'report' @() $false
 if($Trees){
  Invoke-Gomoku126 'parents' 'parents' @() $false
  Invoke-Gomoku126 'templates' 'templates' @() $false
 }
}finally{Pop-Location}
