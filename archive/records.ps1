param([string]$Restore,[switch]$Pack)
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
Add-Type -AssemblyName System.IO.Compression.FileSystem
function Get-EntryHash($entry){
 $stream=$entry.Open()
 try{(Get-FileHash -InputStream $stream -Algorithm SHA256).Hash}finally{$stream.Dispose()}
}
function Save-Group($name,$items){
 $part=1;$size=0;$list=@()
 foreach($item in @($items)+@($null)){
  if($list.Count -and (!$item -or $size+$item.Length -gt 88MB)){
   $file=Join-Path $PSScriptRoot ('{0}_{1:00}.zip' -f $name,$part)
   if(Test-Path $file){throw $file}
   $z=[IO.Compression.ZipFile]::Open($file,'Create')
   try{foreach($src in $list){
    $relative=$src.FullName.Substring($PWD.Path.Length+1).Replace('\','/')
    [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z,$src.FullName,$relative,'Optimal')
   }}finally{$z.Dispose()}
   $z=[IO.Compression.ZipFile]::OpenRead($file)
   try{
    if($z.Entries.Count -ne $list.Count){throw $file}
    foreach($src in $list){
     $entry=$z.GetEntry($src.FullName.Substring($PWD.Path.Length+1).Replace('\','/'))
     if((Get-EntryHash $entry) -ne (Get-FileHash -LiteralPath $src.FullName).Hash){throw $src}
    }
   }finally{$z.Dispose()}
   foreach($src in $list){Remove-Item -LiteralPath $src.FullName}
   "$name $part $size $((Get-Item $file).Length)"
   $size=0;$list=@();$part++
  }
  if($item){$list+=$item;$size+=$item.Length}
 }
}
if($Restore){
 foreach($zip in Get-ChildItem $PSScriptRoot -Filter '*.zip' | Where-Object {$Restore -eq 'all' -or $_.BaseName.StartsWith($Restore+'_')}){
  $z=[IO.Compression.ZipFile]::OpenRead($zip.FullName)
  try{foreach($entry in $z.Entries){
   $path=[IO.Path]::GetFullPath((Join-Path $PWD.Path $entry.FullName))
   if(!$path.StartsWith($PWD.Path+'\') -or $entry.FullName -notmatch '^(map/(original|v65-v68|v74|v85|v87|v88|v89|v90|v91|v92|v93|v94|v96|v97)/[a-zA-Z0-9_./]+|[a-zA-Z0-9_]+\.exe)$'){throw $path}
   if(!(Test-Path -LiteralPath $path)){[IO.Compression.ZipFileExtensions]::ExtractToFile($entry,$path)}
   if((Get-FileHash -LiteralPath $path).Hash -ne (Get-EntryHash $entry)){throw $path}
  }}finally{$z.Dispose()}
 }
}elseif($Pack){
 foreach($ver in 74,85,87,88,89){
  Save-Group "v$ver" (Get-ChildItem "map/v$ver" -File -Recurse | Where-Object {$_.Name -match '^(candidates|evidence|engine|plan|hints|local|strong|extra|leaves(_[0-9]+)?)\.(csv|proof)$' -and $_.Length -gt 1MB})
 }
 Save-Group 'v90' (Get-ChildItem map/v90/current_*.bin,map/v90/variant/leaf_status_*.csv)
 foreach($ver in 91,92){
  Save-Group "v$ver" (Get-ChildItem "map/v$ver" -File|Where-Object {$_.Name -match '^(expand|rapfi)_\d+_\d+\.(csv|proof)$'}|Sort-Object Name)
 }
 Save-Group 'tools' (Get-ChildItem -File *.exe|Where-Object {$_.Name -match '^(audit87|check88|check90|extract91|focus91|history_counts91|leaf88|local87|local90|patch90|positions90|report88|report91|retry91|routes90|search91|variant88|variant_count90|variant_report90|verify89|ai90)\.exe$'})
}else{'Use -Restore v74, v85, v87, v88, v89, v90, v91, v92, comparison, tools or all.'}

