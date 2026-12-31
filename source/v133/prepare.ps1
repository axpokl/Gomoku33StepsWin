$ErrorActionPreference='Stop'
Set-Location (Resolve-Path (Join-Path $PSScriptRoot '../..'))
Add-Type -AssemblyName System.IO.Compression.FileSystem
foreach($file in @(@('map/original/wl.zip','wl.csv','map/v133/wl.csv.tmp'),@('map/v132/training.zip','final_order.csv','map/v133/prior_order.csv'))){
 $zip=[IO.Compression.ZipFile]::OpenRead((Resolve-Path $file[0]))
 try{
  $entry=$zip.Entries|Where-Object Name -eq $file[1]
  [IO.Compression.ZipFileExtensions]::ExtractToFile($entry,(Join-Path $pwd $file[2]),$true)
 }finally{$zip.Dispose()}
}
