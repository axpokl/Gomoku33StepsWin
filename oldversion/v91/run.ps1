param([int]$Workers = 52)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath (Join-Path $PSScriptRoot '..\..')
$marker = 'map\v91\completed_batches.txt'
$start = 20
if (Test-Path -LiteralPath $marker) {
    foreach ($line in Get-Content -LiteralPath $marker) {
        if ($line -match '^(\d+),(\d+)$') {
            if ([int]$Matches[1] -ne $start) { throw 'Non-contiguous completed batches' }
            $start = [int]$Matches[2]
        }
    }
}
for ($a = $start; $a -lt 315466; $a = $b) {
    $b = [Math]::Min($a + 20000, 315466)
    .\search91_new.exe 2 $a $b $Workers
    if ($LASTEXITCODE) { throw "Expansion failed at $a" }
    .\search91_new.exe 3 $a $b $Workers
    if ($LASTEXITCODE) { throw "Certificate replay failed at $a" }
    Add-Content -LiteralPath $marker -Value "$a,$b"
}
.\report91_new.exe
if ($LASTEXITCODE) { throw 'Report failed' }
if (!(Test-Path -LiteralPath 'map\v91\retry_batches.txt') -and (@(Get-Content -LiteralPath 'map\v91\third_missing.csv')).Count -gt 1) {
    .\retry91_new.exe 315466
    if ($LASTEXITCODE) { throw 'Retry failed' }
    Add-Content -LiteralPath 'map\v91\retry_batches.txt' -Value '315466'
    .\report91_new.exe
    if ($LASTEXITCODE) { throw 'Updated report failed' }
}

