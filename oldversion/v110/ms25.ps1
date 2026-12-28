$ErrorActionPreference='Stop'
New-Item -ItemType Directory -Force map/v110/ms25|Out-Null
$src='oldversion/v110'
(Get-Content "$src/plan.h" -Raw).Replace('map/v110/','map/v110/ms25/').Replace('DEST "retest.csv"','"map/v110/retest.csv"').Replace('u<7;','u<3;')|Set-Content -Encoding ascii "$src/plan25.h"
(Get-Content "$src/expand.c" -Raw).Replace('plan.h','plan25.h')|Set-Content -Encoding ascii "$src/expand25.c"
foreach($exe in 'judge','audit'){
 (Get-Content "$src/$exe.c" -Raw).Replace('map/v110/','map/v110/ms25/')|Set-Content -Encoding ascii "$src/$($exe)25.c"
}
gcc -O3 -march=native -ffunction-sections -fdata-sections oldversion/v110/judge25.c '-Wl,--gc-sections,--large-address-aware' -lwinmm -o judge25110.exe;if($LASTEXITCODE){throw 'gcc'};gcc -O3 -march=native -ffunction-sections -fdata-sections oldversion/v110/audit25.c '-Wl,--gc-sections,--large-address-aware' -lwinmm -o audit25110.exe;if($LASTEXITCODE){throw 'gcc'};gcc -O3 -march=native -ffunction-sections -fdata-sections oldversion/v110/expand25.c '-Wl,--gc-sections,--large-address-aware' -lwinmm -o expand25110.exe;if($LASTEXITCODE){throw 'gcc'};
.\expand25110.exe |Tee-Object -FilePath map/v110/ms25/build.log
if($LASTEXITCODE){throw 'build25'}
.\judge25110.exe 110 | Tee-Object -FilePath map/v110/ms25/judge.log
if($LASTEXITCODE){throw 'judge25'}
.\audit25110.exe | Tee-Object -FilePath map/v110/ms25/audit.log
if($LASTEXITCODE){throw 'audit25'}
