@echo off
setlocal

if exist build.log del /q build.log

echo Building verify_carpet.exe...
gcc -O2 -std=c99 -Wall -Wextra -Wpedantic verify_carpet.c -o verify_carpet.exe > build.log 2>&1
if errorlevel 1 goto build_failed
findstr /i /c:"warning:" build.log >nul
if not errorlevel 1 goto build_warning

echo Building build_wproof.exe...
gcc -O2 -std=c99 -Wall -Wextra -Wpedantic build_wproof.c -o build_wproof.exe >> build.log 2>&1
if errorlevel 1 goto build_failed
findstr /i /c:"warning:" build.log >nul
if not errorlevel 1 goto build_warning

echo Build succeeded without warnings.
exit /b 0

:build_failed
echo Build failed. See build.log:
type build.log
pause
exit /b 1

:build_warning
echo Build succeeded with warning(s). See build.log:
type build.log
pause
exit /b 1
