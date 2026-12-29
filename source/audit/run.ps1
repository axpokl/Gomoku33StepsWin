param([switch]$Search,[switch]$Strict,[switch]$RebuildOld)
$ErrorActionPreference='Stop'
Push-Location (Resolve-Path (Join-Path $PSScriptRoot '../..'))
function Get-OpeningClass([string]$cell) {
 $x=[Math]::Abs([int][char]$cell[0]-104)
 $y=[Math]::Abs([int]$cell.Substring(1)-8)
 return "$([Math]::Min($x,$y))-$([Math]::Max($x,$y))"
}
function Invoke-LocalCheck($name,$report,[string[]]$flags=@()) {
 $out="map/audit/check_$name.exe"
 try {
  & $gcc -std=c++17 -O3 -march=native -static "source/audit/$name.cpp" -o $out
  if($LASTEXITCODE){throw "compile $name"}
  & ".\$out" @flags | ForEach-Object { Write-Host $_; $_ } | Set-Content -LiteralPath $report -Encoding ascii
  if($LASTEXITCODE){throw "$name exit $LASTEXITCODE"}
 } finally {if(Test-Path -LiteralPath $out){Remove-Item -LiteralPath $out}}
}
try {
 $gcc='G:\Program Files\mingw64\bin\g++.exe'
 if(!(Test-Path -LiteralPath $gcc)){$gcc=(Get-Command g++.exe).Source}
 $env:Path=(Split-Path -Parent $gcc)+';'+$env:Path
 if((Get-FileHash map/v121/game.book).Hash -ne 'D1E9A254C2C1C504572EF9EF57BFBA74BA9E15D2455DE1DE79F9223A6E40FA97'){throw 'Different game.book. Revalidate baseline first.'}
 if((Get-FileHash map/audit/v87.csv).Hash -ne 'B7BFB718FBC6BAE96FE31BE6FBDB2A0D92A2CB98B4D261FC8A153384597B4B9A'){throw 'v87 input changed'}
 Add-Type -AssemblyName System.IO.Compression.FileSystem
 $zip=[IO.Compression.ZipFile]::OpenRead((Resolve-Path map/original/wl.zip))
 try {
  $r=[IO.StreamReader]::new($zip.GetEntry('map/original/wl.csv').Open())
  $raw=@{}
  while($null -ne ($line=$r.ReadLine())){
   $row=$line.Split(',')
   if($row[7] -eq '3'){break}
   if($row[7] -ne '2'){continue}
   if($row[6] -ne 'exact'){throw 'unconfirmed wl'}
   $key=Get-OpeningClass ($row[2].Split('-')[4])
   $raw.Add($key,[int]$row[10])
  }
 } finally {$r.Dispose();$zip.Dispose()}
 if($raw.Count -ne 10){throw 'wl opening count'}
 Invoke-LocalCheck trace map/audit/check.log
 $all=@{};$cells=@{};$known=0
 foreach($row in (Import-Csv map/audit/openings.csv)){
  if($row.old_parent -ne '0'){continue}
  $cell=$row.white;$key=Get-OpeningClass $cell;$limit=[int]$row.v87
  if($raw.ContainsKey($key)){
   if($raw[$key] -ne $limit -or [int]$row.v86 -ne $limit){throw "wl mismatch $cell"}
   $known++
  }
  if($all.ContainsKey($key) -and $all[$key] -ne $limit){throw "symmetry $cell"}
  $all[$key]=$limit;$cells.Add($cell,$limit)
 }
 if($known -ne 52 -or $all.Count -ne 35 -or $cells.Count -ne 224){throw 'opening coverage'}
 Write-Host 'wl=52 v87_added=172 classes=35'
 if($RebuildOld){
  Invoke-LocalCheck restore map/v122/restore.log
  Invoke-LocalCheck merge map/v122/merge.log
 }
 if($Search){
  Invoke-LocalCheck white2 map/v122/white2.log @('--search')
  Invoke-LocalCheck apply map/v122/apply.log
 }
 Invoke-LocalCheck routes map/v122/routes.log
 if($Search){
  Invoke-LocalCheck focus map/v122/focus.log
  Invoke-LocalCheck corner map/v122/corner.log
  Invoke-LocalCheck deep map/v122/deep.log
 }
 Invoke-LocalCheck replay map/v122/replay.log
 $stats=Import-Csv map/v122/final_limits.csv
 $passed=0
 foreach($row in $stats){
  if($cells[$row.white2] -ne [int]$row.deadline){throw 'target mismatch'}
  $cells.Remove($row.white2)
  if([int]$row.trial_total -gt 0 -and [int]$row.trial_total -le [int]$row.deadline){$passed++}
 }
 if($cells.Count){throw 'incomplete report'}
 $summary=Get-Content map/v122/replay.log -Tail 1
 if(!$summary.EndsWith("white2_ok=$passed/224")){throw 'replay summary mismatch'}
 if(@(Import-Csv map/v122/final_white4.csv).Count -ne ($stats|Measure-Object -Property white4_after -Sum).Sum){throw 'defense count mismatch'}
 $extra=@(Import-Csv map/v122/over2.csv).Count
 Write-Host "white2_ok=$passed/224 deeper_over2=$extra"
 if($Strict -and ($passed -ne 224 -or $extra)){throw 'Unresolved deadlines. Keep v121.'}
}finally{Pop-Location}
