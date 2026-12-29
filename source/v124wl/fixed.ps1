$ErrorActionPreference='Stop'
Push-Location (Resolve-Path (Join-Path $PSScriptRoot '../..'))
try{
 $gcc='G:\Program Files\mingw64\bin\g++.exe'
 if(!(Test-Path -LiteralPath $gcc)){$gcc=(Get-Command g++.exe).Source}
 $env:Path=(Split-Path -Parent $gcc)+';'+$env:Path
 $exe='map/v125/check_fixed.exe'
 try{
  & $gcc -std=c++17 -O3 -march=native -static source/v124wl/fixed.cpp -lcabinet -lwinmm -o $exe
  if($LASTEXITCODE){throw 'compile failed'}
  & ".\$exe" --check | Tee-Object -FilePath map/v125/fixed_audit.log
  if($LASTEXITCODE -notin 0,3){throw 'fixed check failed'}
 }finally{if(Test-Path -LiteralPath $exe){Remove-Item -LiteralPath $exe}}
 $audit=Import-Csv map/v125/fixed_rapfi.csv
 $paths=Import-Csv map/v125/fixed_paths.csv
 $index=@{}
 foreach($r in $audit){
  if($index.ContainsKey($r.task) -or $r.white2_limit -ne '31' -or $r.within -notin '0','1'){throw 'invalid task'}
  $index[$r.task]=$r
 }
 $pending=foreach($p in $paths){
  $r=$index[$p.task]
  if(!$r -or $r.ply -ne $p.ply){throw 'missing result'}
  if($r.within -eq '0'){
   [pscustomobject]@{task=$p.task;ply=$p.ply;white4=$p.white4;white6=$p.white6;route=$p.route;game_limit=$p.game_limit;target=$r.white2_limit;ev=$r.ev;depth=$r.depth}
  }
 }
 $pending | Sort-Object {[int]$_.ply},white4,white6 | Export-Csv -Encoding utf8 -NoTypeInformation map/v125/fixed_pending_paths.csv
 $groups=foreach($g in ($audit|Group-Object ply|Sort-Object {[int]$_.Name})){
  $n=@($g.Group|Where-Object within -eq 1).Count
  [pscustomobject]@{ply=$g.Name;distinct=$g.Count;rapfi_within_31=$n;pending=$g.Count-$n;routes=@($paths|Where-Object ply -eq $g.Name).Count}
 }
 $groups|Export-Csv -Encoding utf8 -NoTypeInformation map/v125/fixed_review.csv
 $groups|Format-Table
}finally{Pop-Location}
