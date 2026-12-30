param([switch]$KeepWorkFiles)
$ErrorActionPreference='Stop'
Push-Location (Resolve-Path (Join-Path $PSScriptRoot '../..'))
try{
 $dir='map/v128'
 New-Item -ItemType Directory -Force $dir|Out-Null
 $gcc='G:\Program Files\mingw64\bin\g++.exe'
 if(!(Test-Path -LiteralPath $gcc)){$gcc=(Get-Command g++.exe).Source}
 $env:Path=(Split-Path -Parent $gcc)+';'+$env:Path
 Add-Type -AssemblyName System.IO.Compression.FileSystem
 foreach($zip in 'map/original/wl.zip','map/v127/routes.zip'){
  $file=[IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $zip))
  try{
   foreach($entry in $file.Entries){
    if($entry.Name -in @('wl.csv','routes.dat','long.dat','mix.dat')){
     [IO.Compression.ZipFileExtensions]::ExtractToFile($entry,(Join-Path (Get-Location) ("$dir/"+$entry.Name+'.tmp')),$true)
    }
   }
  }finally{$file.Dispose()}
 }
 foreach($name in 'replay','original','equivalence','defaults','examples'){
  $exe="$dir/build_$name.exe"
  try{
   & $gcc -std=c++17 -O3 -march=native -static "source/v128/$name.cpp" -lcabinet -lwinmm -o $exe
   if($LASTEXITCODE){throw "compile $name"}
   & ".\$exe" | ForEach-Object {Write-Host $_;$_} | Set-Content -Encoding ascii -LiteralPath "$dir/$name.log"
   if($LASTEXITCODE){throw "audit $name"}
  }finally{if(Test-Path -LiteralPath $exe){Remove-Item -LiteralPath $exe}}
 }
 if(Test-Path -LiteralPath '五子棋33步必胜.exe'){
  $proc=Start-Process -FilePath (Join-Path (Get-Location) '五子棋33步必胜.exe') -ArgumentList '--smoke' -WindowStyle Hidden -WorkingDirectory (Get-Location).Path -PassThru
  $proc.WaitForExit()
  "smoke_exit=$($proc.ExitCode)" | Set-Content -Encoding ascii -LiteralPath "$dir/window.log"
  if($proc.ExitCode){throw 'game test'}
 }
 if(!$KeepWorkFiles){
  Remove-Item -LiteralPath 'map/v128/solved.tmp','map/v128/wl.csv.tmp','map/v128/routes.dat.tmp','map/v128/long.dat.tmp','map/v128/mix.dat.tmp'
 }
}finally{Pop-Location}
