$ErrorActionPreference='Stop'
Push-Location (Join-Path $PSScriptRoot '../..')
try{
 $d='map/v136'
 function Lookup136($file){
  $tab=@{}
  foreach($row in Import-Csv "$d/$file"){
   if($tab.ContainsKey($row.task)){throw "duplicate $file $($row.task)"}
   $tab[$row.task]=$row
  }
  return $tab
 }
 $roots=Lookup136 'fixed_roots.csv'
 $deep=Lookup136 'retry_roots.csv'
 $two=Lookup136 'two_ply.csv'
 $six=Lookup136 'six_ply.csv'
 $approved=Lookup136 'accepted.csv'
 $pending=Lookup136 'pending.csv'
 $corner=Lookup136 'opening31.csv'
 if($roots.Count -ne 4958 -or $deep.Count -ne 1104 -or $corner.Count -ne 8 -or $approved.Count+$pending.Count -ne 25167){throw 'incomplete trial'}
 $results=@(foreach($id in $roots.Keys){
  $start=$roots[$id]
  $row=$start
  if($start.previous -eq 'engine_failed'){
   if(!$corner.ContainsKey($id) -or $corner[$id].path -ne $start.path -or [int]$corner[$id].found -gt 31){throw "opening $id"}
   $row=$corner[$id]
  }elseif(!$start.found -or $start.found -eq '0'){
   $row=$deep[$id]
   if(!$row -or $row.deadline -ne $start.deadline -or $row.path -ne $start.path -or $row.last_budget -notin '850000','2000000'){throw "retry $id"}
  }
  $coords=$row.path.ToUpperInvariant().Split(' ')
  if([int]$row.ply -ne $coords.Count -or [int]$row.found -gt [int]$row.deadline){throw "path $id"}
  $note='已报限内黑胜'
  $defense=''
  $flag=$pending[$id].reason
  if($approved.ContainsKey($id)){$flag='accepted'}
  if(!$flag){throw "missing status $id"}
  if($row.found -eq '0'){
   if($flag -ne 'search'){throw "cross-check $id"}
   $note='搜索未确认，尚无穷举反例'
   if($two.ContainsKey($id)){
    $a=$two[$id];if($a.path -ne $row.path -or $a.choices -ne '0'){throw "two $id"}
    $defense=$a.white.ToUpperInvariant()
    $note='余两手，已穷举，须退回前层'
   }elseif($six[$id].refuted -eq '1'){
    $a=$six[$id];if($a.path -ne $row.path){throw "six $id"}
    $defense=$a.white16.ToUpperInvariant()
    $note='余六手，已有可复查的白防反例'
   }
  }
  [pscustomobject][ordered]@{
    编号=[int]$id;白二=$coords[1];当前手=[int]$row.ply;原总限手=[int]$start.deadline;黑落后剩余=([int]$start.deadline-[int]$row.ply)
    最后白招=$coords[-2];固定黑招=$coords[-1];完整实战路线=($coords -join ' ')
    引擎限内总手数=[int]$row.found;首次节点预算=[int]$start.last_budget;末次节点预算=[int]$row.last_budget
    末次深度=[int]$row.depth;独立白防反例=$defense;判定=$note;本地状态=$flag
  }
 })
 $failed=@($results | Where-Object 引擎限内总手数 -eq 0 | Sort-Object 黑落后剩余,原总限手,编号)
 $failed | Export-Csv "$d/Rapfi未过分支.csv" -NoTypeInformation -Encoding utf8BOM
 $results|Sort-Object 编号|Export-Csv "$d/固定黑招复核全表.csv" -NoTypeInformation -Encoding utf8BOM
 $results|Where-Object { $corner.ContainsKey([string]$_.编号) }|Sort-Object 编号|Export-Csv "$d/上轮八个入口.csv" -NoTypeInformation -Encoding utf8BOM
 $results|Where-Object { $_.引擎限内总手数 -gt 0 -and $_.本地状态 -eq 'search' }|Sort-Object 编号|Export-Csv "$d/引擎报胜仍缺全防.csv" -NoTypeInformation -Encoding utf8BOM
 $last=Import-Csv "$d/Rapfi未过分支.csv"
 if($last.Count -ne $failed.Count -or $last.Count -ne 687 -or @($last | where 引擎限内总手数 -ne '0').Count){throw 'failed-list invariant'}
 $clusters=$last|Group-Object {($_.完整实战路线 -split ' ')[1..2] -join ' '}| Sort-Object Count -Descending
 $clusters|ForEach-Object{
   $c=$_.Group
   [pscustomobject]@{开局="H8 "+$_.Name;条数=$c.Count;已找到反例=@($c|where 独立白防反例 -ne '').Count;未定=@($c|where 独立白防反例 -eq '').Count;代表编号=$c[0].编号;代表路径=$c[0].完整实战路线}
 } | Export-Csv "$d/未过开局汇总.csv" -NoTypeInformation -Encoding utf8BOM
 $last | group 判定 | ft Name,Count
 $last | group 本地状态 | ft Name,Count
 $results | Group-Object 本地状态 | ft Name,Count
}finally{Pop-Location}

