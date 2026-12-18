@echo off
setlocal

if exist build.log del build.log

set CC=gcc

echo building verify_carpet.exe ...
%CC% -O2 -std=c99 -Wall -Wextra -Wpedantic verify_carpet.c -o verify_carpet.exe > build.log 2>&1
if errorlevel 1 goto fail
findstr /i "warning:" build.log >nul
if not errorlevel 1 goto warn

echo building build_wproof.exe ...
%CC% -O2 -std=c99 -Wall -Wextra -Wpedantic build_wproof.c -o build_wproof.exe >> build.log 2>&1
if errorlevel 1 goto fail
findstr /i "warning:" build.log >nul
if not errorlevel 1 goto warn

echo build ok.
goto end

:warn
echo build completed with warning(s):
type build.log
pause
exit /b 1

:fail
echo build failed:
type build.log
pause
exit /b 1

:end
exit /b 0
