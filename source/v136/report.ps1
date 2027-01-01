$ErrorActionPreference='Stop'
Push-Location (Join-Path $PSScriptRoot '../..')
try{
 $folder='map/v136'
 $data=@(Import-Csv "$folder/Rapfi未过分支.csv")
 $all=@(Import-Csv "$folder/固定黑招复核全表.csv")
 $groups=@(Import-Csv "$folder/未过开局汇总.csv")
 $passed=@(Import-Csv "$folder/accepted.csv" | ? { [int]$_.round -in 6,7 })
 $seen=@{}
 foreach($r in $data){
  $id=$r.编号
  if($seen.ContainsKey($id) -or [int]$r.引擎限内总手数 -ne 0){throw "invalid task $id"}
  $seen[$id]=$true
  $n=[int]$r.当前手
  $cells=$r.完整实战路线 -split ' '
  if($n -ne $cells.Count -or $n%2 -ne 1 -or $cells[0] -ne "H8" -or ($cells | sort -Unique).Count -ne $n){throw "bad path $id"}
  if([int]$r.黑落后剩余+$n -ne [int]$r.原总限手){throw "limit $id"}
  if($r.独立白防反例 -and $r.独立白防反例 -in $cells){throw "occupied point $id"}
 }
 if($seen.Count -ne 687 -or $passed.Count -ne 100 -or $all.Count -ne 4958){throw "unexpected checkpoint"}
 $hard=@($data|? 独立白防反例 -ne '')
 $undecided=@($data|? 独立白防反例 -eq '')
 $undecided|Export-Csv "$folder/未确认且没有反例.csv" -Encoding utf8BOM 
 $hard|Export-Csv "$folder/限手反例.csv" -Encoding utf8BOM 
 $summary=@(Import-Csv "$folder/followup.csv"| group position | % { $_.Group|select -Last 1 }| ? confirmed -eq 0 | sort ply,position)
 $summary|Export-Csv "$folder/另查的父局面与白防.csv" -Encoding utf8BOM 
 $g=@{}
 foreach($x in $groups){$g[$x.开局]=$x}
 $finished=@{}
 foreach($i in 6,7){Import-Csv "$folder/round${i}jobs.csv" | % { $finished[$_.task]=$_.path.ToUpper() }}
 $passed | % {
  if(!$finished[$_.task] -or [int]$_.total -gt [int]$_.deadline -or $_.wl_pass -ne '1' -or $_.rapfi -ne '1' -or $_.local_pass -ne '1' -or $_.conflict -ne '0'){throw 'bad entry'}
  [pscustomobject]@{编号=$_.task;轮次=$_.round;原总限手=$_.deadline;验证总上限=$_.total;展开父局面=$_.pages;短杀回放=$_.tactics;旧证明入口=$_.book_refs;原招路线=$finished[$_.task]}
 }|Export-Csv "$folder/新通过的叶子.csv"  -Encoding utf8BOM
 $notes=@"
# Rapfi 固定黑招后未确认限内黑胜的分支

**687 条，均有原限手和可复盘坐标。** 只列 v135 留下的待搜索旧叶，另查的后续白防和更早局面在文末说明的独立表中。统计单位为入口编号。不同入口即便属于同一个对称类也各列一行。

- 从 H8 开始，按从左到右顺序黑白交替，最后一手是固定的原黑招。手数按黑白合计，含 H8。最后一次搜索预算每个入口 2,000,000 节点，坐标来自真实入谱方向的一条可达路径。预算是引擎参数，实际可能提前结束。
- 原招固定后，4,950 个入口先用 5,000、45,000、185,000 节点分档搜索。1,104 个没有得到限内黑胜，再用 850,000 和 2,000,000 节点换方向复算，417 个补出限内结果。687 个仍未确认。表中 0 只代表没有获得符合要求的结果。
- 439 条另有白防反例。209 条在黑招之后只剩白黑各一手，已经枚举白招和所有合法黑招。230 条还剩六手，找到了一手白防，逐一核对黑棋的所有应手后，黑棋无法在目标内保证成五。248 条只有搜索未确认。前两类的反例只否定给定路线和该处上限。
- 先看原招能否守住当前局部目标。整个白二和 H8 的手数由最慢的真实白防回推，某一处 21 手失败不能推出整个白二超过 33 手。表内不同记录可能汇入同一个早期局面。

## 优先复盘

1. 以编号 61 和 24661 为例的 209 条。共同走到 **H8 G7 I7 I8 G9 F10 J8 K9 J6 K5 K7 J9 I9 L6**。黑十五下 H4，白十六下 L8，黑十七下 H6，白十八下 H7，黑十九下 G6。白二十即使选 A1，黑二十一也无成五点。白十八改 A1 时，原黑十九 F4 只剩一个成五点，白二十 G5 正好封住。
2. 退回白十四 L6 后，已逐个检查 211 个黑十五，每一个都存在至少一个白十六使黑棋无法在总第 21 手取胜。需要退到黑十三 I9 或更早。白十四 L6 之前的局面和接下来换线的可能性另行验证。详见 [黑十五全部 211 点](black15.csv)、[H4 L8 后 209 个黑十七的白防](defense_17.csv)、[两处黑十七汇总](retreat.csv)、[白十八反例](black17.csv)。
3. 编号 24870。**H8 G7 I7 I8 G9 F10 J8 K9 J6 K5 K7 L7 H6 A1 F4**，目标第 21 手，白十六 G5 后原招无法守住。另见 [六手内反例](six_ply.csv) 与 [只剩两手的反例](two_ply.csv)。
4. 先从 [248 条尚无反例的入口](未确认且没有反例.csv) 里选招加深。对 [439 条已有白防反例](限手反例.csv) 应退到最后一个能改的黑招前，复验更早的选择和随后的全部白防。

## 单独查的后续白防

H8 H4 G9 F6 H9 I3 E7 的目标是总 19 手。加深后引擎在黑七入口报了 19 手。白八 H10、试黑九 E8，再固定这手 E8 重算时，仍未获得 19 手内黑胜。此处属于编号 16918 的后代，单列在下表。另有四处 H4 分支一起扫描，共对 5 × 218 个合法白防分配复核。236 个需做引擎测试的白防中有 235 个报出限内结果。

[白防清单](h4_replies.csv) · [各层加深记录](followup.csv) · [单列未过的白防和上游试算](另查的父局面与白防.csv)

## 上轮未过、这次已确认

上轮的 8 个都是 H8 C2 G6 的对称入口。本轮逐点核对，33 手内均获黑胜结果。再按本地上限总 31 手复查，8 点均通过。Rapfi 的更短报告手数只供检索，回推仍取本地证据能支持的手数。

[八个旧入口](上轮八个入口.csv) · [4958 条固定黑招记录](固定黑招复核全表.csv) · [引擎已报胜但本地还缺完整证明的 4163 条](引擎报胜仍缺全防.csv)

## 全部分支按开局查找

[687 条明细 CSV](Rapfi未过分支.csv) · [按开局汇总](未过开局汇总.csv) · [本轮新增通过的 100 条](新通过的叶子.csv)

"@
 $out=[System.Text.StringBuilder]::new()
 [void]$out.AppendLine($notes)
 $ix=0
 foreach($x in $groups){
  $rows=@($data|? { (($_.完整实战路线 -split ' ')[0..2] -join ' ') -eq $x.开局 } )
  if($rows.Count -ne [int]$x.条数){throw 'group'}
  [void]$out.AppendLine("## $($x.开局) · $($rows.Count) 条")
  [void]$out.AppendLine("")
  [void]$out.AppendLine('|编号|总限手|剩余|从黑一走到固定黑招|可复查的下一手白防|')
  [void]$out.AppendLine('|---:|---:|---:|---|---|')
  foreach($a in $rows){
   $w=if($a.独立白防反例){$a.独立白防反例}else{'待查'}
   [void]$out.AppendLine("|$($a.编号)|$($a.原总限手)|$($a.黑落后剩余)|$($a.完整实战路线)|$w|")
   $ix++
  }
  [void]$out.AppendLine("")
 }
 if($ix -ne 687){throw "bad item count $ix"}
 $out.ToString()|Set-Content "$folder/Rapfi分支清单.md" -Encoding utf8
 "reported=$ix counterexample=$($hard.Count) undecided=$($undecided.Count) accepted=$($passed.Count)"
 $summary | ft ply,goal,confirmed,budget,position
}finally{Pop-Location}
