param([Parameter(Mandatory=$true)][ValidatePattern('^(all|original|wl|raw|history|comparison|legacy|proof108|proof107|v[0-9]+)$')][string]$Restore)
$ErrorActionPreference='Stop'
function Read-ArchiveSha256([string]$Path) {
 $stream=[IO.File]::OpenRead($Path)
 $algorithm=[Security.Cryptography.SHA256]::Create()
 try { return [BitConverter]::ToString($algorithm.ComputeHash($stream)).Replace('-','') }
 finally { $stream.Dispose(); $algorithm.Dispose() }
}
Add-Type -AssemblyName System.IO.Compression.FileSystem
$base=(Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$files=Import-Csv -LiteralPath (Join-Path $PSScriptRoot 'archives.csv')
$members=@{}
foreach($r in Import-Csv -LiteralPath (Join-Path $PSScriptRoot 'entries.csv')){
 $members[$r.member]=$r
}
$count=0
foreach($item in $files){
 $tag=$item.path.Split('/')[2]
 if($Restore -in @('proof108','proof107') -and $item.path -eq "map/archive/v109/$Restore.zip"){$tag=$Restore}
 if($item.path -match '^map/original/(wl|rapfi_raw)\.zip$'){
  $tag=if($Matches[1] -eq 'wl'){'wl'}else{'raw'}
  if($Restore -eq 'original'){$tag='original'}
 }
 if($Restore -ne 'all' -and $tag -ne $Restore){continue}
 if($item.path -notmatch '^map/(archive/[a-z0-9_]+/|original/)[a-z0-9_]+\.zip$'){throw $item.path}
 $pack=Join-Path $base $item.path
 if((Read-ArchiveSha256 $pack) -ne $item.sha256){throw "ZIP mismatch $pack"}
 $z=[IO.Compression.ZipFile]::OpenRead($pack)
 try {
  if($z.Entries.Count -ne [int]$item.files){throw $pack}
  foreach($entry in $z.Entries){
   $name=$entry.FullName
   $r=$members[$name]
   if(!$r -or $r.archive -ne $item.path -or $name -notmatch '^map/[a-zA-Z0-9_./-]+$' -or $name.Contains('..')){throw $name}
   $path=[IO.Path]::GetFullPath((Join-Path $base $name))
   if(!$path.StartsWith((Join-Path $base 'map')+'\')){throw $name}
   $folder=$base
   foreach($component in $name.Split('/')){
    $folder=Join-Path $folder $component
    if((Test-Path -LiteralPath $folder) -and ((Get-Item -LiteralPath $folder -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw $folder}
   }
   if(!(Test-Path -LiteralPath $path)){
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($path))
    $staging=$path+'.unpacking'
    [IO.Compression.ZipFileExtensions]::ExtractToFile($entry,$staging)
    if((Read-ArchiveSha256 $staging) -ne $r.sha256){throw $staging}
    [IO.File]::Move($staging,$path)
   }elseif((Read-ArchiveSha256 $path) -ne $r.sha256){throw "Existing file differs $path"}
   $count++
  }
 }finally{$z.Dispose()}
}
if(!$count){throw "Unknown set $Restore"}
"Verified $count files."
