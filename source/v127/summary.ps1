$ErrorActionPreference='Stop'
Push-Location (Resolve-Path (Join-Path $PSScriptRoot '../..'))
try{
 $dir='map/v127'
 $virt=@{}
 $extra=@{}
 foreach($t in (Import-Csv "$dir/long_depth.csv")){$virt[$t.white_ply]=$t}
 foreach($t in (Import-Csv "$dir/mix_depth.csv")){$extra[$t.white_ply]=$t}
 $rows=foreach($f in (Import-Csv "$dir/depth.csv")){
  $d=$f.white_ply
  $v=$virt[$d]
  $e=$extra[$d]
  $n=[int]$f.real
  $c=$n-[int]$e.remaining
  if($n -ne [int]$v.proved_base -or [int]$v.missing_base -or $c -ne ([int]$f.total+[int]$v.extra_same+[int]$v.extra_changed+[int]$e.added) -or $c -lt [int]$e.any_same){throw "count mismatch $d"}
  [pscustomobject]@{
   white_ply=$d
   parents=[int]$f.parents
   defenses=$n
   single=[int]$f.first
   other_original=[int]$f.all_book-[int]$f.first
   new_black=[int]$f.extra_only
   virtual=[int]$v.extra_same+[int]$v.extra_changed
   mixed=[int]$e.added
   any_default=$c
   percent=[Math]::Round(100.0*$c/$n,5)
   same_black=[int]$e.any_same
   different_only=$c-[int]$e.any_same
   ordinary=[int]$e.remaining
   fully_covered_parents=[int]$e.all_covered
   base_verified=[int]$v.proved_base
  }
 }
 $rows|Export-Csv -NoTypeInformation -Encoding utf8 "$dir/summary.csv"
 if(Test-Path "$dir/tight_rapfi.csv"){
  $retry=Import-Csv "$dir/tight_rapfi.csv"
  $details=foreach($t in (Import-Csv "$dir/tight_mapping.csv")){
   $best=[int]$t.previous_total
   if($t.retry -ne ''){
    $a=$retry[[int]$t.retry]
    if([int]$a.limit -gt [int]$t.limit -or [int]$a.task -ne [int]$t.retry){throw 'wrong deadline'}
    if($a.within -eq '1'){
     $k=[int]$a.rapfi_total
     if($k -gt [int]$a.limit -or $k -le 5 -or $a.ev -ne ("-M"+($k-5))){throw 'wrong score'}
     $best=[Math]::Min($best,$k)
    }
   }
   $t|Select-Object *,@{n='best_total';e={$best}},@{n='met';e={[int]($best -le [int]$t.limit)}}
  }
  if($details.Count -ne 444){throw 'expected 444 real white 4'}
  $details|Export-Csv -NoTypeInformation -Encoding utf8 "$dir/anchor_white4.csv"
  foreach($p in ($details|Group-Object white2)){
   $ok=($p.Group|Where-Object {$_.met -eq 1}).Count
   "$($p.Name) fixed_black5=$ok/$($p.Count) pending=$($p.Count-$ok)"
  }
 }

 if(Test-Path "$dir/local_rapfi.csv"){
  $earlier=Import-Csv "$dir/rapfi.csv"
  $tasks=Import-Csv "$dir/local_rapfi.csv"
  $matchesByWhite=@{}
  foreach($item in (Import-Csv "$dir/local_mapping.csv")){
   $w=$item.white2
   if(!$matchesByWhite.ContainsKey($w)){$matchesByWhite[$w]=@{}}
   $result=$null
   if($item.first_task -ne ''){
    $result=$earlier[[int]$item.first_task]
    if([int]$result.rapfi_total -ne [int]$item.first_total){throw "early mismatch $w"}
   }elseif($item.local_task -ne ''){
    $result=$tasks[[int]$item.local_task]
    if($result.within -ne '1'){continue}
    if([int]$result.limit -gt [int]$item.limit){throw 'invalid ceiling'}
   }
   if($null -eq $result){continue}
   $total=[int]$result.rapfi_total
   if($total -gt [int]$item.limit -or $total -le 3 -or $total%2 -ne 1 -or $result.ev -ne ("-M"+($total-3))){throw "invalid score $w"}
   $matchesByWhite[$w][$item.black3]=$total
  }
  $white=foreach($w in (Import-Csv "$dir/white2.csv")){
   $plans=$matchesByWhite[$w.white2]
   $best=0
   $m=''
   foreach($p in @('g7','i7','g9','i9')){
    if(!$plans.ContainsKey($p)){continue}
    $n=$plans[$p]
    if(!$best -or $n -lt $best -or ($n -eq $best -and $w.game_black3 -eq $p)){$m=$p;$best=$n}
   }
   if($best -gt [int]$w.reference_total -or ([int]$w.rapfi_total -and !$best)){throw $w.white2}
   [pscustomobject]@{
    white2=$w.white2
    source=$w.source
    reference_total=$w.reference_total
    game_black3=$w.game_black3
    game_total=$w.game_total
    rapfi_black3=$m
    rapfi_total=$best
    meets_reference=[int]($best -gt 0)
    at_most_21=[int]($best -gt 0 -and $best -le 21)
    same_move_available=[int]$plans.ContainsKey($w.game_black3)
    g7=$plans['g7']
    i7=$plans['i7']
    g9=$plans['g9']
    i9=$plans['i9']
   }
  }
  if($white.Count -ne 224){throw 'white2 count'}
  $white|Export-Csv -NoTypeInformation -Encoding utf8 "$dir/white2_limits.csv"
  foreach($set in ($white|Group-Object source)){
   $ok=@($set.Group | Where-Object {$_.meets_reference}).Count
   $same=@($set.Group | Where-Object {$_.same_move_available}).Count
   "$($set.Name) meets_reference=$ok/$($set.Count) same_black3=$same"
  }
 }
}finally{Pop-Location}
