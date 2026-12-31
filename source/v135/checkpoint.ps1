param([switch]$Finish)
# Rerun audit from the project root; do not touch a published book.
$ErrorActionPreference='Stop'
Push-Location (Join-Path $PSScriptRoot '../..')
try {
  $dir='map/v135'
  function Check-Local([string]$tool,[string]$log,[string[]]$options=@()){
    & "$dir/$tool.exe" @options | Tee-Object "$dir/$log.log" | Out-Host
    if($LASTEXITCODE){throw "$tool failed, exit $LASTEXITCODE"}
  }
  function Snapshot135 {
    Check-Local audit audit
    $pass=@(Import-Csv "$dir/audit.csv" | Where-Object { $_.local_pass -eq '1' -and $_.wl_pass -eq '1' -and $_.rapfi -eq '1' })
    $pending=@(Import-Csv "$dir/pending.csv")
    if(($pass.Count+$pending.Count) -ne 25167){throw "leaf accounting mismatch"}
    $ready=@(Import-Csv "$dir/parents.csv" | Where-Object { $_.admitted_pending -eq '0' })
    $openings=@(Import-Csv "$dir/root.csv" | Where-Object { [int]$_.admitted_bound -gt 0 })
    $result=[ordered]@{
      time=(Get-Date -Format 's')
      tasks=25167
      admitted=$pass.Count
      unchanged_black=@($pass|Where-Object round -ne '3').Count
      changed_black=@($pass|Where-Object round -eq '3').Count
      remaining=$pending.Count
      search=@($pending|Where-Object reason -eq 'search').Count
      recheck=@($pending|Where-Object reason -eq 'recheck').Count
      engine_wait=@($pending|Where-Object reason -eq 'engine').Count
      engine_unconfirmed=@($pending|Where-Object reason -eq 'engine_failed').Count
      complete_parents=$ready.Count
      white2_bound_count=$openings.Count
      root_closed=($openings.Count -eq 224)
    }
    $result | ConvertTo-Json | Set-Content "$dir/checkpoint.json" -Encoding ascii
    $result | ConvertTo-Json | Write-Output
    $pass | Sort-Object {[int]$_.task} | Export-Csv "$dir/accepted.csv" -NoTypeInformation -Encoding ascii
    $pending | Group-Object {($_.path -split ' ')[1]},reason | ForEach-Object {
      $group=$_.Group
      [pscustomobject]@{
        representative=($group[0].path -split ' ')[1]
        reason=$group[0].reason
        open_tasks=$group.Count
        tightest=($group|Measure-Object deadline -Minimum).Minimum
        example=($group|Sort-Object {[int]$_.deadline}|Select-Object -First 1).path
      }
    } | Sort-Object representative,reason | Export-Csv "$dir/by_opening.csv" -NoTypeInformation -Encoding ascii
  }
  if($Finish){
    foreach($n in 1,2,3,4,5){
      if(!(Test-Path "$dir/round$n.tmp")){throw "missing round $n"}
      if(!(Test-Path "$dir/round${n}admission.csv")){Check-Local fixed "fixed$n" @("round$n")}
      if(!(Test-Path "$dir/round${n}deeper.csv")){Check-Local retry "retry$n" @("round$n")}
    }
  }
  Snapshot135
} finally {Pop-Location}
