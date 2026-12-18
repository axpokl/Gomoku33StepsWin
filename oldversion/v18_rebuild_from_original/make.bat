@echo off
setlocal

set BUILD_LOG=build.log
if exist verify_carpet.exe del verify_carpet.exe
if exist build_wproof.exe del build_wproof.exe
if exist "%BUILD_LOG%" del "%BUILD_LOG%"

where gcc >nul 2>nul
if not errorlevel 1 (
    set CC=gcc
    set CFLAGS=-O2 -std=c99 -Wall -Wextra -Wpedantic
    goto compile
)

where g++ >nul 2>nul
if not errorlevel 1 (
    set CC=g++
    set CFLAGS=-x c -O2 -std=c99 -Wall -Wextra -Wpedantic
    goto compile
)

echo build failed: gcc/g++ not found.
pause
exit /b 1

:compile
echo building with %CC% ...
%CC% %CFLAGS% -o verify_carpet.exe verify_carpet.c > "%BUILD_LOG%" 2>&1
if errorlevel 1 goto build_failed
%CC% %CFLAGS% -o build_wproof.exe build_wproof_from_original.c >> "%BUILD_LOG%" 2>&1
if errorlevel 1 goto build_failed

findstr /I /C:"warning:" "%BUILD_LOG%" >nul
if not errorlevel 1 goto build_warning

echo build ok: verify_carpet.exe and build_wproof.exe
exit /b 0

:build_warning
echo build finished with warning(s). Please check and fix them.
type "%BUILD_LOG%"
pause
exit /b 0

:build_failed
echo build failed.
type "%BUILD_LOG%"
pause
exit /b 1
