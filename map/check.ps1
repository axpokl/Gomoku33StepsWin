param([switch]$CheckArchives)
$ErrorActionPreference='Stop'
$base=(Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$all=@(Get-ChildItem -LiteralPath $base -Force | Where-Object Name -ne '.git' | ForEach-Object {
 if($_.PSIsContainer){Get-ChildItem -LiteralPath $_.FullName -Recurse -Force -File}else{$_}
})
$large=@($all|Where-Object Length -ge 100000000)
$largest=$all|Sort-Object Length -Descending|Select-Object -First 1
"Working files: $($all.Count) / largest: $($largest.FullName), $($largest.Length) bytes / >=100 MB: $($large.Count)"
if($large.Count){$large|Select-Object FullName,Length;throw 'File exceeds local limit'}
if($CheckArchives){
 $index=Import-Csv -LiteralPath (Join-Path $PSScriptRoot 'archive/archives.csv')
 $zips=@(Get-ChildItem -LiteralPath $PSScriptRoot -Recurse -File -Filter '*.zip')
 if($index.Count -ne $zips.Count){throw 'Archive inventory changed'}
 foreach($row in $index){
  $p=Join-Path $base $row.path
  if((Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash -ne $row.sha256){throw $p}
 }
 "Verified $($index.Count) archives."
}
