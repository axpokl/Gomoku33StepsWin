@echo off
setlocal
set CC=gcc
set SRC=build_h8_pipeline.c
set EXE=build_h8_pipeline.exe
set TMP=build.tmp
set LOG=build.log

if exist "%TMP%" del "%TMP%"
if exist "%LOG%" del "%LOG%"

%CC% -std=c99 -O2 -Wall -Wextra -pedantic "%SRC%" -o "%EXE%" > "%TMP%" 2>&1
if errorlevel 1 goto build_error

findstr /I /C:"warning:" "%TMP%" >nul
if not errorlevel 1 goto build_warning

if exist "%TMP%" del "%TMP%"
echo build ok: %EXE%
exit /b 0

:build_warning
copy "%TMP%" "%LOG%" >nul
type "%LOG%"
echo.
echo build has warnings. See %LOG%.
exit /b 1

:build_error
copy "%TMP%" "%LOG%" >nul
type "%LOG%"
echo.
echo build failed. See %LOG%.
exit /b 1
