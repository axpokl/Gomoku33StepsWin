# Wait for the two running batches before the final audit. Never verify a partial candidate stream.
$ErrorActionPreference='Stop'
Push-Location (Join-Path $PSScriptRoot '../..')
try {
 $dir='map/v135'
 $end=(Get-Date).AddHours(5)
 $lastRefresh=0
 $didAudit=$false
 $ErrorActionPreference="Stop"
 while((Get-Date) -lt $end){
  $second=Get-Content "$dir/fixed2.log" -Tail 1
  $fifth=Get-Content "$dir/hints.log" -Tail 1
  $gate5=Get-Content "$dir/fixed5.log" -Tail 1 -ErrorAction SilentlyContinue
  if($second -match '^complete=' -and $gate5 -match '^complete='){
    & "$PSScriptRoot/checkpoint.ps1" -Finish
    break
  }
  $done=0
  foreach($n in 2,5){
    $line=Get-Content "$dir/fixed$n.log" -Tail 1 -ErrorAction SilentlyContinue
    if($line -match 'checked=(\d+)'){$done+=[int]$Matches[1]}
  }
  if(($fifth -match 'checked=8860' -and !$didAudit) -or ($done-$lastRefresh -ge 100000)){
    & "$PSScriptRoot/checkpoint.ps1"
    $lastRefresh=$done
    if($fifth -match 'checked=8860'){$didAudit=$true}
  }
  Start-Sleep -Seconds 55
 }
 if((Get-Date) -ge $end){throw "Timeout waiting for Rapfi. Check saved batches."}
} finally {Pop-Location}

