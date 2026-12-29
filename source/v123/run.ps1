param([switch]$Search,[switch]$Resume,[switch]$Outer,[switch]$Strict,[switch]$Probe)
$ErrorActionPreference='Stop'
Push-Location (Resolve-Path (Join-Path $PSScriptRoot '../..'))
try {
 $gcc='G:\Program Files\mingw64\bin\g++.exe'
 if(!(Test-Path $gcc)){$gcc=(Get-Command g++.exe).Source}
 $env:Path=(Split-Path -Parent $gcc)+';'+$env:Path
 function Invoke-Stage123([string]$name,[string]$flag,[string]$report){
  $exe="map/v123/run_$report.exe"
  if($report.StartsWith("swap_")){$exe="map/v123/run_swap_$name.exe"}
  $extra=@()
  if($report.StartsWith('outer_') -and $name -in 'rapfi','verify'){$extra+='-DOUTER_CHECK'}
  if($report.StartsWith('swap_')){
   $extra+='-DSWAP_CHECK'
   if($name -in 'rapfi','verify'){$extra+='-DOUTER_CHECK'}
  }
  try{
   & $gcc -std=c++17 -march=native -O3 -static @extra "source/v123/$name.cpp" -lcabinet -lwinmm -o $exe
   if($LASTEXITCODE){throw "compile $name"}
   $opts=@()
   if($flag){$opts+=$flag}
   & ".\$exe" @opts | ForEach-Object {Write-Host $_; $_} | Set-Content -Encoding ascii -LiteralPath "map/v123/$report.log"
   if($LASTEXITCODE){throw "$name failed or pending. See $report.log"}
  }finally{if(Test-Path $exe){Remove-Item -LiteralPath $exe}}
 }
 $hashes=@{
  'map/v121/game.book'='D1E9A254C2C1C504572EF9EF57BFBA74BA9E15D2455DE1DE79F9223A6E40FA97'
  'map/v122/delta.dat'='06F10AC0C6210411CC339FDD0B2AEAED98B71B363D2E1624E74B28420992F463'
  'map/v122/corner_new.csv'='D7B51493EC0FC9184C54197DE9A19356316987790FA2A7394EA7A4A29DFADCF5'
  'map/v122/corner_deep.csv'='B5EF41DD802D491E35062820BBCE287E9E1D9B1501BBC9A4432084F571FC1FAA'
  'map/v122/unified.csv'='63FDB5E965945EAD10FA90EDBEFFC4D2B227BBE68B8F4A767B8AC8446A2E603E'
  'map/audit/v87.csv'='B7BFB718FBC6BAE96FE31BE6FBDB2A0D92A2CB98B4D261FC8A153384597B4B9A'
 }
 foreach($file in $hashes.Keys){if((Get-FileHash $file).Hash -ne $hashes[$file]){throw "Baseline changed. Review $file first."}}
 if($Outer){
  Invoke-Stage123 default '' default
  Invoke-Stage123 outer '' outer
 }
 if($Search -and $Resume){throw 'Choose only one Rapfi mode.'}
 if($Search){Invoke-Stage123 rapfi '' rapfi}
 elseif($Resume){Invoke-Stage123 rapfi '--resume' resume}
 else{Invoke-Stage123 rapfi '--check' audit}
 Invoke-Stage123 verify '' verify
 Invoke-Stage123 pack '' pack
 if($Search){Invoke-Stage123 rapfi '' outer_rapfi}
 elseif($Resume){Invoke-Stage123 rapfi '--resume' outer_resume}
 else{Invoke-Stage123 rapfi '--check' outer_audit}
 Invoke-Stage123 verify '' outer_verify
 Invoke-Stage123 outer_pack '' outer_pack
 if($Probe){
  if(!$Search){throw 'Regenerating probe rows needs -Search to refresh the task index.'}
  Invoke-Stage123 probe '' probe
 }
 if($Search){Invoke-Stage123 rapfi '' swap_rapfi}
 elseif($Resume){Invoke-Stage123 rapfi '--resume' swap_resume}
 else{Invoke-Stage123 rapfi '--check' swap_audit}
 Invoke-Stage123 verify '' swap_verify
 Invoke-Stage123 outer_pack '' swap_pack
 Invoke-Stage123 report '' report
 Invoke-Stage123 overlay_check '' overlay_check
 Invoke-Stage123 recover '--check' routes_audit
 Invoke-Stage123 routes_vct '' routes_vct
 Invoke-Stage123 expansion '' expansion
 $stats=Import-Csv map/v123/white2.csv
 $bad=@($stats|Where-Object {[int]$_.passed -ne 1})
 Write-Host "White2 pending = $($bad.Count) / $($stats.Count)"
 if($Strict -and ($bad.Count -or $stats.Count -ne 224)){throw 'White2 targets incomplete. Keep the trial separate.'}
}finally{Pop-Location}
