@echo off
setlocal
cd /d "%~dp0"
set "TEMP=%CD%"
set "TMP=%CD%"
if not exist 01_prune mkdir 01_prune
if not exist 02_pack mkdir 02_pack
for %%P in (prune pack vct) do (
 gcc -O3 -std=c11 -Wall -Wextra -Wno-unused-function -Wno-unused-variable oldversion\v62\%%P.c -o %%P.exe
 if errorlevel 1 exit /b 2
)
vct.exe test
exit /b %errorlevel%
