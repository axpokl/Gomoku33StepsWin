@echo off
setlocal
cd /d "%~dp0"
set "TMP=%CD%"
set "TEMP=%CD%"
if not exist map\original mkdir map\original
if not exist map\v65-v68 mkdir map\v65-v68
if not exist map\original\wl.csv copy /b "history\v47_h8_wl.csv" "map\original\wl.csv" >nul
if not exist map\original\wl.csv exit /b 2
gcc -O3 -Wall -Wextra -std=c11 oldversion\v65\prune.c -o prune.exe
if errorlevel 1 exit /b 2
gcc -O3 -Wall -Wextra -std=c11 -DVERIFY oldversion\v65\prune.c -o verify.exe
if errorlevel 1 exit /b 2
gcc -O3 -Wall -Wextra -Wno-unused-function -std=c11 oldversion\v68\leaf.c -o vct.exe
if errorlevel 1 exit /b 2
vct.exe test
exit /b %errorlevel%
