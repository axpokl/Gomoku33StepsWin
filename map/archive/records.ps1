param([Parameter(Mandatory=$true)][ValidatePattern('^(all|original|wl|raw|history|comparison|v[0-9]+)$')][string]$Restore)
$ErrorActionPreference='Stop'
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
 if($item.path -match '^map/original/(wl|rapfi_raw)\.zip$'){
  $tag=if($Matches[1] -eq 'wl'){'wl'}else{'raw'}
  if($Restore -eq 'original'){$tag='original'}
 }
 if($Restore -ne 'all' -and $tag -ne $Restore){continue}
 if($item.path -notmatch '^map/(archive/[a-z0-9_]+/|original/)[a-z0-9_]+\.zip$'){throw $item.path}
 $pack=Join-Path $base $item.path
 if((Get-FileHash -LiteralPath $pack -Algorithm SHA256).Hash -ne $item.sha256){throw "ZIP mismatch $pack"}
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
    if((Get-FileHash -LiteralPath $staging -Algorithm SHA256).Hash -ne $r.sha256){throw $staging}
    [IO.File]::Move($staging,$path)
   }elseif((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $r.sha256){throw "Existing file differs $path"}
   $count++
  }
 }finally{$z.Dispose()}
}
if(!$count){throw "Unknown set $Restore"}
"Verified $count files."
