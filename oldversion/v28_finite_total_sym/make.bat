@echo off
setlocal

set BUILD_LOG=build.log
set BUILD_TMP=build.tmp
if exist verify_carpet.exe del verify_carpet.exe
if exist build_wproof.exe del build_wproof.exe
if exist "%BUILD_LOG%" del "%BUILD_LOG%"
if exist "%BUILD_TMP%" del "%BUILD_TMP%"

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
%CC% %CFLAGS% -o verify_carpet.exe verify_carpet.c > "%BUILD_TMP%" 2>&1
if errorlevel 1 goto build_failed
%CC% %CFLAGS% -o build_wproof.exe build_wproof.c >> "%BUILD_TMP%" 2>&1
if errorlevel 1 goto build_failed

findstr /I /C:"warning:" "%BUILD_TMP%" >nul
if not errorlevel 1 goto build_warning

if exist "%BUILD_TMP%" del "%BUILD_TMP%"
echo build ok: verify_carpet.exe build_wproof.exe
exit /b 0

:build_warning
copy /Y "%BUILD_TMP%" "%BUILD_LOG%" >nul
del "%BUILD_TMP%"
echo build finished with warning(s). Please check and fix them.
type "%BUILD_LOG%"
pause
exit /b 1

:build_failed
copy /Y "%BUILD_TMP%" "%BUILD_LOG%" >nul
if exist "%BUILD_TMP%" del "%BUILD_TMP%"
echo build failed.
type "%BUILD_LOG%"
pause
exit /b 1
