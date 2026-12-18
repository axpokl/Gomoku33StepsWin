@echo off
setlocal
cd /d "%~dp0"
if not exist oldversion\v61\book.c exit /b 2
set "TEMP=%CD%"
set "TMP=%CD%"
gcc -std=c11 -O3 -Wall -Wextra oldversion\v61\book.c -o g33.exe
if errorlevel 1 exit /b 2
g33.exe test
exit /b %errorlevel%
