@echo off
setlocal

if exist verify_carpet.exe del verify_carpet.exe

where gcc >nul 2>nul
if errorlevel 1 goto use_gpp

gcc -std=c99 -O2 -Wall -Wextra -o verify_carpet.exe verify_carpet.c
if errorlevel 1 goto fail
goto ok

:use_gpp
g++ -x c -O2 -Wall -Wextra -o verify_carpet.exe verify_carpet.c
if errorlevel 1 goto fail
goto ok

:ok
echo build ok: verify_carpet.exe
echo run example:
echo verify_carpet.exe rapfi_with_depth.txt relabel.csv errors.csv summary.txt
exit /b 0

:fail
echo build failed
exit /b 1
