param([switch]$Rebuild,[switch]$Engine)
$ErrorActionPreference='Stop'
Set-Location (Resolve-Path (Join-Path $PSScriptRoot '../..'))
$env:TEMP=$PWD.Path
$env:TMP=$PWD.Path
if($Engine -and !$Rebuild){throw 'Engine requires Rebuild'}
function Compile-Gomoku78([string]$name){
    gcc -std=gnu11 -O3 -Wall -Wextra -Wno-unused-function -Wno-unused-variable "oldversion/v78/$name.c" -o "$($name)78.exe"
    if($LASTEXITCODE){throw "Build failed $name"}
}
function Run-Gomoku78([string]$name,[string[]]$arguments){
    & ".\$($name)78.exe" @arguments
    if($LASTEXITCODE){throw "Run failed $name"}
}
function Test-Gomoku78([int]$round){
    .\verify78.exe $round
    if($LASTEXITCODE -notin 0,1){throw "Invalid proof $round"}
}
Compile-Gomoku78 verify
if($Rebuild){
    foreach($p in 'direct','hint','grow','suggest','rescue','limits','tight'){Compile-Gomoku78 $p}
    Run-Gomoku78 direct
    if($Engine){Run-Gomoku78 hint}
}
Test-Gomoku78 1
foreach($i in 2,3,4){
    if($Rebuild){Run-Gomoku78 grow @("$i")}
    Test-Gomoku78 $i
}
if($Rebuild){
    if($Engine){Run-Gomoku78 suggest}
    Run-Gomoku78 rescue
}
Test-Gomoku78 5
if($Rebuild){
    if($Engine){Run-Gomoku78 limits @('engine')}
    Run-Gomoku78 limits
}
Test-Gomoku78 6
if($Rebuild){Run-Gomoku78 tight}
Test-Gomoku78 7
node oldversion/v78/report.cjs
if($LASTEXITCODE){throw 'Statistics failed'}
$summary=ConvertFrom-StringData (Get-Content -Raw map/h8_v78_r7_summary.txt)
exit ([int]($summary.proof_root_ok -ne '1'))
