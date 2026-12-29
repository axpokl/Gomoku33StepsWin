param([switch]$Search)
$ErrorActionPreference='Stop'
Push-Location (Resolve-Path (Join-Path $PSScriptRoot '../..'))
try {
 $gcc='G:\Program Files\mingw64\bin\g++.exe'
 if(!(Test-Path -LiteralPath $gcc)){$gcc=(Get-Command g++.exe).Source}
 $env:Path=(Split-Path -Parent $gcc)+';'+$env:Path
 foreach($name in 'rapfi','verify'){
  $exe="map/v124sym/$name.exe"
  try{
   & $gcc -std=c++17 -O3 -march=native -static "source/v124sym/$name.cpp" -lcabinet -lwinmm -o $exe
   if($LASTEXITCODE){throw "Compilation failed for $name"}
   $opts=@()
   if($name -eq 'rapfi' -and !$Search){$opts+='--check'}
   & ".\$exe" @opts | Tee-Object -Variable lines
   if($LASTEXITCODE){throw "Verification failed for $name"}
   if($Search -or $name -eq 'verify'){$lines | Set-Content -Encoding ascii "map/v124sym/$name.log"}
  }finally{
   if(Test-Path -LiteralPath $exe){Remove-Item -LiteralPath $exe}
  }
 }
}finally{Pop-Location}
