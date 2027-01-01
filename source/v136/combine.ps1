$ErrorActionPreference='Stop'
Push-Location (Join-Path $PSScriptRoot '../..')
try{
 $dir='map/v136'
 $script:open136=@{};Import-Csv "$dir/opening31.csv" | % {$script:open136[$_.task]=$_}
 $script:deeper136=@{};Import-Csv "$dir/retry_roots.csv" | % {$script:deeper136[$_.task]=$_}
 $u=Import-Csv "$dir/fixed_roots.csv"
 $old=Import-Csv "$dir/Rapfi未过分支.csv"
 $v=Import-Csv "$dir/raw_recheck.csv"
 $q=@{}
 foreach($x in (Import-Csv "$dir/extra_two.csv")){if($x.choices -eq '0'){$q[$x.task]=$x.white}}
 foreach($x in (Import-Csv "$dir/extra_four.csv")){if($x.checked -eq '1'){$q[$x.task]=$x.reply}}
 foreach($x in (Import-Csv "$dir/extra_six.csv")){if($x.refuted -eq '1' -and $x.task -ne '-1'){$q[$x.task]=$x.white16}}
 if($v.Count -ne 118 -or $old.Count -ne 687){throw "bad gate counts"}
 $dup=@{}
 $explicit=@{}
 foreach($x in $old){$explicit[$x.编号]=$x.独立白防反例}
 $jobs=@(foreach($x in @($u)+@($v)){
   $id=$x.task
   if($dup.ContainsKey($id)){throw "duplicate $id"}
   $dup[$id]=$true
   if($x.previous -eq 'recheck'){
    $a=$x;$w=$q[$id]
    $from="局部原限复查"
   }else{
    $a=if($x.previous -eq 'engine_failed'){ $script:open136[$id] }elseif($x.found -eq '0'){$script:deeper136[$id]}else{$x}
    $w=$explicit[$id]
    $from=if($x.previous -eq 'engine_failed'){"上轮待核"}else{"补白旧叶"}
   }
   if($a.path -ne $x.path -or [int]$a.found -gt [int]$a.deadline -or [int]$a.deadline -gt [int]$x.deadline){throw "misaligned $id"}
   $path=$a.path.ToUpperInvariant()
   $c=$path -split ' '
   if($c.Count -ne [int]$a.ply -or $c.Count%2 -ne 1 -or ($c|sort-object -Unique).Count -ne $c.Count){throw "path $id"}
   if($w -and $w -in $c){throw "illegal white $id"}
   $w=([string]$w).ToUpperInvariant()
   $flag=if([int]$a.found -gt 0){'引擎已确认'}elseif($w){'有白防反例'}else{'限内未确认'}
   if($w -and [int]$a.found){throw "engine vs witness $id"}
   [pscustomobject][ordered]@{
    编号=[int]$id;来源=$from;前三手=($c[0..2] -join ' ');已走=[int]$a.ply;总限手=[int]$a.deadline;剩余=([int]$a.deadline-[int]$a.ply)
    白招=$c[-2];黑招=$c[-1];白防反例=$w;结果=$flag;路线=$path;限内总手数=[int]$a.found;末次搜索节点预算=[int]$a.last_budget;末次深度=[int]$a.depth
   }
 })
 $fail=@($jobs|? 限内总手数 -eq 0|Sort-Object 剩余,总限手,编号)
 $proved=@($fail|? 白防反例 -ne '')
 $unknown=@($fail|? 白防反例 -eq '')
 $all=@(Import-Csv "$dir/accepted.csv")
 $wait=@(Import-Csv "$dir/pending.csv")
 if($jobs.Count -ne 5076 -or $fail.Count -ne 712 -or $all.Count+$wait.Count -ne 25167 -or @($fail | ? 编号 -in $all.task).Count){throw "totals"}
 $jobs | Sort-Object 编号 | Export-Csv "$dir/全部复算5076.csv" -Encoding utf8BOM
 $fail | Export-Csv "$dir/Rapfi未过全部.csv" -Encoding utf8BOM
 $proved|Export-Csv "$dir/全部白防反例.csv" -Encoding utf8BOM
 $unknown|Export-Csv "$dir/待深搜入口.csv" -Encoding utf8BOM
 $fail|? 来源 -eq '局部原限复查'|Export-Csv "$dir/原限复查未过.csv" -Encoding utf8BOM
 $jobs|? {$_.限内总手数 -gt 0 -and $_.编号 -notin $all.task} |Export-Csv "$dir/引擎过本地待补.csv" -Encoding utf8BOM
 $lines=[Text.StringBuilder]::new()
 $ok=$jobs.Count-$fail.Count
 $failedIds=Import-Csv "$dir/Rapfi未过全部.csv"
 if($failedIds.Count -ne 712 -or @($failedIds|? 限内总手数 -ne '0').Count -gt 0){throw "readback"}
 $intro=@"
# Rapfi 复算后仍未确认的 712 条原谱路线

按入口编号计数，H8 是黑一，每落一子一手。固定完整原黑招，在手数上限内核对黑胜。每行可从头逐手复盘。旋转、镜像、不同手序和同一上游的各个入口均保留。这张表回答哪些实际路线没有拿到限内结果。

|本轮入口来源|复算数|引擎报出限内黑胜|未获限内结果|
|---|---:|---:|---:|
|上轮固定黑招未通过的开局|8|8|0|
|补白后仍需搜索的原招|4,950|4,263|687|
|原谱层内超限、另按原限重算|118|93|25|
|合计|5,076|4,364|712|

全部 712 条的最后一次固定黑招搜索预算为每局面 200 万节点。节点上限会被引擎提前终止，不能按预算直接看作搜索量。白防栏为独立限手检查构造的具体白招，跟引擎主变化的首招可能不同。已知白防只说明黑棋从指定分支无法保证在所列手数内赢。没有反例的记录只说明此次尚未确认。

[全部 712 条 CSV](Rapfi未过全部.csv) · [只看待深搜的入口](待深搜入口.csv) · [只看有白防反例的路线](全部白防反例.csv) · [5,076 条复算全表](全部复算5076.csv) · [引擎报胜仍待本地证明](引擎过本地待补.csv)

## 先看三处

- **编号 61。** H8 G7 I7 I8 G9 F10 J8 K9 J6 K5 K7 J9 I9 L6 H4 L8 H6 H7 G6。原限 21，白二十 A1 后黑棋最后一手没有成五点。同一入口黑十九所有改招均已穷举。
- **退回白十四 L6。** 在 H8 G7 I7 I8 G9 F10 J8 K9 J6 K5 K7 J9 I9 L6 后，黑十五全部 211 个空点都有白防可以拖过 21 手。若要守住这条路线的 21 手目标，需要退到黑十三 I9 或更早，重新选择黑招并核验其他全部白防。这个结论的适用范围是固定前缀和 21 手上限。[211 个黑十五与对应白十六](black15.csv) · [黑十七的逐点反例](defense_17.csv) · [黑十九的逐点反例](black17.csv)
- **编号 16918 的后代。** H8 H4 G9 F6 H9 I3 E7，入口本身加深时获报 19 手。再加白八 H10、黑九 E8，固定 E8 后查到 1,950 万节点预算仍无 19 手内黑胜结果。这里另列后代，不能把它重复算作一个失败的原入口。[逐点防守](h4_replies.csv) · [未确认的后代和前置局面](另查的父局面与白防.csv) · [历次搜索](followup.csv)

## 分组及证据

[旧叶 687 条详表](Rapfi分支清单.md) · [原限重查新增 25 条](原限复查未过.csv) · [换招或上限不合格的 118 条原招复算](raw_recheck.csv) · [上轮 8 条的复查](opening31.csv)

白防反例按黑落子后还剩多少手作独立检验。余两手逐个白防、最后成五点和当前黑招的替代点。余四手和六手时，白方只需找到一手反例，黑方检查全部必要应手及后续白防。末段只认真实成五，同时检查白棋先胜。黑棋冲四若留有单个成五点，白可占点，出现两个不同成五点时还须排除白方抢先成五。

[余两手](two_ply.csv) · [余六手](six_ply.csv) · [另查两手](extra_two.csv) · [另查四手](extra_four.csv) · [另查六手](extra_six.csv)

"@
 [void]$lines.AppendLine($intro)
 $count=0
 $fail|Group-Object 前三手|Sort-Object Count -Descending | % {
   $list=$_.Group
   [void]$lines.AppendLine("## $($_.Name) · $($list.Count) 条")
   [void]$lines.AppendLine('')
   [void]$lines.AppendLine('|编号|总限手|还剩|实战路线，结尾为固定黑招|独立白防反例|')
   [void]$lines.AppendLine('|---:|---:|---:|---|---|')
   foreach($row in $list){
    $response=if($row.白防反例){$row.白防反例}else{'待查'}
    [void]$lines.AppendLine("|$($row.编号)|$($row.总限手)|$($row.剩余)|$($row.路线)|$response|")
    $count++
   }
   [void]$lines.AppendLine('')
 }
 if($count -ne $fail.Count){throw 'incomplete report'}
 $lines.ToString()| Set-Content "$dir/Rapfi未过全部分支.md" -Encoding utf8
 $fail|Group-Object 前三手 |sort Count -Descending |%{
   [pscustomobject]@{前三手=$_.Name;未确认=$_.Count;有反例=@($_.Group|? 白防反例 -ne '').Count;待深搜=@($_.Group|? 白防反例 -eq '').Count;首个编号=$_.Group[0].编号;代表路径=$_.Group[0].路线}
 }|Export-Csv "$dir/未过全部开局汇总.csv" -Encoding utf8BOM
 "total=$($jobs.Count) engine_ok=$ok engine_unconfirmed=$count refuted=$($proved.Count) unknown=$($unknown.Count) admitted=$($all.Count)"
 $fail | group 结果,来源| ft count,name
}finally{Pop-Location}
