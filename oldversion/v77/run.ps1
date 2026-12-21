param([switch]$Rebuild,[switch]$Engine)
$ErrorActionPreference='Stop'
Set-Location (Resolve-Path (Join-Path $PSScriptRoot '../..'))
$env:TEMP=$PWD.Path
$env:TMP=$PWD.Path
foreach($row in (Import-Csv map/h8_v77_inputs.csv)){
    if((Get-FileHash -Algorithm SHA256 -LiteralPath $row.file).Hash -ne $row.sha256){
        throw "Input changed: $($row.file)"
    }
}
function Build-Gomoku77($file,$exe){
    gcc -std=gnu11 -Wall -Wextra -Wno-unused-function -Wno-unused-variable -O3 "oldversion/v77/$file.c" -o "$exe.exe"
    if($LASTEXITCODE){throw "Compile failed: $file"}
}
function Test-Proof77([string[]]$opts){
    & .\verify77.exe @opts
    if($LASTEXITCODE -notin 0,1){throw "Corrupt strategy $opts"}
    if($LASTEXITCODE -eq 1){Write-Host "Valid partial proof. Not a root win."}
}
if($Engine -and !$Rebuild){throw 'Engine requires Rebuild'}
if($Rebuild){
    Build-Gomoku77 build prove77
    Build-Gomoku77 refine refine77
    Build-Gomoku77 extend extend77
    .\prove77.exe
    if($LASTEXITCODE){throw 'build failed'}
    if($Engine){.\refine77.exe engine}else{.\refine77.exe}
    if($LASTEXITCODE){throw 'refine failed'}
    .\extend77.exe
    if($LASTEXITCODE){throw 'expand failed'}
}
Build-Gomoku77 check verify77
.\verify77.exe --test fork
if($LASTEXITCODE){throw 'self-test failed'}
foreach ($case in 'missing','duplicate','occupied','limit','rotation','witness'){
    Write-Host "Expect rejection of $case"
    .\verify77.exe --test $case
    if($LASTEXITCODE -ne 2){throw "failed rejection test $case"}
}
Test-Proof77 @()
Test-Proof77 @('--refined')
Test-Proof77 @('--audit')
$previous=@{}
$stages=foreach($version in 'h8_v77','h8_v77_refined','h8_v77_extended'){
    $rows=Import-Csv "map/$($version)_nodes.csv"
    $stats=ConvertFrom-StringData (Get-Content -Raw "map/$($version)_summary.txt")
    $groups=@{}
    $gaps=0
    $closed=0
    $added=0
    $recovered=0
    $edges=0
    foreach($r in $rows){
        if([int]$r.legal_white + [int]$r.ply -ne 225 -or [int]$r.proven_total -gt [int]$r.cap -or [int]$r.cap -gt 33){throw "Bad budget or coverage $($r.id)"}
        if(([int]$r.proven_total -gt 0) -ne ([int]$r.unresolved_white -eq 0)){throw 'Backpropagation'}
        if($groups.ContainsKey($r.id)){throw 'Duplicate group'}
        $groups[$r.id]=$r
        $gaps+=[int]$r.direct_gaps
        $edges+=[int]$r.legal_white
        if([int]$r.proven_total -gt 0){
            $closed++
            if($previous.Count -and !$previous.ContainsKey($r.id)){$added++}
            elseif($previous.Count -and [int]$previous[$r.id].proven_total -eq 0){$recovered++}
        }
    }
    foreach($id in $previous.Keys){
        if(!$groups.ContainsKey($id) -or [int]$groups[$id].direct_gaps -gt [int]$previous[$id].direct_gaps -or
        ([int]$previous[$id].proven_total -gt 0 -and [int]$groups[$id].proven_total -eq 0)){throw "Regression $id"}
    }
    if($edges -ne [int]$stats.legal_edges -or $gaps -ne [int]$stats.missing_certificates -or $closed -ne [int]$stats.closed_groups){throw 'Totals'}
    $previous=$groups
    [pscustomobject]@{stage=$version;groups=$groups.Count;closed=$closed;new_closed=$added;old_closed_this_pass=$recovered;white_edges=$edges;open=$gaps;root=$stats.proof_root_ok}
}
$stages | Format-Table
$stages | Export-Csv map/h8_v77_progress.csv -NoTypeInformation -Encoding ascii
$legacy=Import-Csv map/h8_v77_legacy.csv
$legacy | Where-Object {$_.within_discarded_total -eq '0'} | Export-Csv map/h8_v77_discarded_limits.csv -NoTypeInformation -Encoding ascii
$previous.Values | Where-Object {[int]$_.direct_gaps -gt 0} | Sort-Object @{Expression={[int]$_.direct_gaps};Descending=$true},@{Expression={[int]$_.id}} | Export-Csv map/h8_v77_priority.csv -NoTypeInformation -Encoding ascii
Write-Host "Done. proof_root_ok=$($stats.proof_root_ok)"
exit ([int]($stats.proof_root_ok -ne '1'))
