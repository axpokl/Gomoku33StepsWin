@echo off
setlocal
set CC=gcc
set CFLAGS=-std=c11 -O2 -Wall -Wextra -pedantic
set BUILD_TMP=build.tmp
set BUILD_LOG=build.log

if exist "%BUILD_TMP%" del "%BUILD_TMP%"
if exist "%BUILD_LOG%" del "%BUILD_LOG%"

echo building verify_carpet.exe ...
%CC% %CFLAGS% verify_carpet.c -o verify_carpet.exe > "%BUILD_TMP%" 2>&1
if errorlevel 1 goto build_fail

echo building build_wproof.exe ...
%CC% %CFLAGS% build_wproof.c -o build_wproof.exe >> "%BUILD_TMP%" 2>&1
if errorlevel 1 goto build_fail

echo building proof_unique.exe ...
%CC% %CFLAGS% proof_unique.c -o proof_unique.exe >> "%BUILD_TMP%" 2>&1
if errorlevel 1 goto build_fail

findstr /I /C:"warning:" /C:"error:" "%BUILD_TMP%" >nul
if not errorlevel 1 goto build_warn

if exist "%BUILD_TMP%" del "%BUILD_TMP%"
echo build ok: verify_carpet.exe build_wproof.exe proof_unique.exe
if /I "%~1"=="--no-run" exit /b 0
echo.
echo running run.bat ...
call run.bat --from-make
exit /b %ERRORLEVEL%

:build_warn
copy "%BUILD_TMP%" "%BUILD_LOG%" >nul
echo build produced warning/error text; see %BUILD_LOG%
type "%BUILD_LOG%"
exit /b 1

:build_fail
copy "%BUILD_TMP%" "%BUILD_LOG%" >nul
echo build failed; see %BUILD_LOG%
type "%BUILD_LOG%"
exit /b 1
