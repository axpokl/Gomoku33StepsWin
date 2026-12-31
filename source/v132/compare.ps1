$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Push-Location $root
try{
 $dir='map/v132'
 function Import-GomokuRows([string]$path,[int]$count,[string]$column){
  $data=@{}
  foreach($item in Import-Csv $path){
   $key=$item.white2
   if($column){$key+=' '+$item.$column}
   $data.Add($key,$item)
  }
  if($data.Count -ne $count){throw "Row count $path"}
  $data
 }
 $past=Import-GomokuRows 'map/v131/game_compare.csv' 224 ''
 $last=Import-GomokuRows "$dir/game_compare.csv" 224 ''
 $rows=foreach($point in ($past.Keys|Sort-Object)){
  $a=$past[$point];$b=$last[$point]
  if($a.v131 -ne $b.v131 -or $a.black3 -ne $b.black3 -or $a.wl -ne $b.wl -or [int]$b.v132 -gt [int]$a.v131){throw $point}
  [pscustomobject]@{white2=$point;black3=$b.black3;wl=$b.wl;v130=$a.v130;v131=$a.v131;v132=$b.v132;remaining=$b.remaining;gain=[int]$a.v130-[int]$b.v132;over_wl=$(if($b.wl){[int]$b.v132-[int]$b.wl})}
 }
 $rows|Export-Csv -NoTypeInformation -Encoding UTF8 "$dir/white2_history.csv"
 $prior=Import-GomokuRows 'map/v131/defenses.csv' 7770 'white4'
 $next=Import-GomokuRows "$dir/defenses.csv" 7770 'white4'
 $entries=foreach($key in ($prior.Keys|Sort-Object)){
  $a=$prior[$key];$b=$next[$key]
  if($a.black5 -ne $b.old_black5 -or $a.v131 -ne $b.v131 -or $a.wl4 -ne $b.wl4 -or [int]$b.v132 -gt [int]$a.v131){throw "mismatch $key"}
  [pscustomobject]@{white2=$a.white2;black3=$a.black3;white4=$a.white4;wl=$a.wl4;v130=$a.v130;v131=$a.v131;v132=$b.v132;old_move=$a.old_black5;new_move=$b.black5;gain=[int]$a.v130-[int]$b.v132;shared=$b.shared}
 }
 $entries|Export-Csv -NoTypeInformation -Encoding UTF8 "$dir/white4_history.csv"
 $old=Import-GomokuRows 'map/v131/openings.csv' 35 ''
 $now=Import-GomokuRows "$dir/openings.csv" 35 ''
 $groups=foreach($w in (Import-Csv "$dir/openings.csv").white2){
  $a=$old[$w];$b=$now[$w];$group=@($entries|Where-Object white2 -eq $w)
  if($group.Count -ne 222 -or $a.v131 -ne $b.v131 -or ($group|Measure-Object -Property v132 -Maximum).Maximum -ne [int]$b.v132){throw "group $w"}
  [pscustomobject]@{white2=$w;black3=$b.black3;points=$a.points;wl=$b.wl;v130=$a.v130;v131=$a.v131;v132=$b.v132;gain=[int]$a.v130-[int]$b.v132;over_wl2=$b.over_wl2;at_max=$b.at_maximum4;main=$b.main4;shared=$b.default4;shorter4=@($group|Where-Object gain -gt 0).Count}
 }
 $groups|Export-Csv -NoTypeInformation -Encoding UTF8 "$dir/opening_history.csv"
 $faster=@($rows|Where-Object gain -gt 0)
 $better=@($entries|Where-Object gain -gt 0)
 "white2=$($rows.Count) faster=$($faster.Count) wl_faster=$(@($faster|Where-Object wl).Count) wl_met=$(@($rows|Where-Object {$_.wl -and $_.over_wl -le 0}).Count) regressions=0"
 "white4=$($entries.Count) faster=$($better.Count) no_wl_faster=$(@($better|Where-Object {!$_.wl}).Count) replaced_black=$(@($entries|Where-Object {$_.old_move -ne $_.new_move}).Count) regressions=0"
}finally{Pop-Location}
