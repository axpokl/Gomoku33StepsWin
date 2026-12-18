@echo off
setlocal

set CC=
where gcc >nul 2>nul
if %errorlevel%==0 set CC=gcc

if "%CC%"=="" (
    where g++ >nul 2>nul
    if %errorlevel%==0 set CC=g++
)

if "%CC%"=="" (
    echo gcc or g++ not found.
    pause
    exit /b 1
)

if exist build.log del build.log

if "%CC%"=="g++" (
    g++ -x c -O2 -std=c99 -Wall -Wextra -Wpedantic verify_carpet.c -o verify_carpet.exe > build.log 2>&1
) else (
    gcc -O2 -std=c99 -Wall -Wextra -Wpedantic verify_carpet.c -o verify_carpet.exe > build.log 2>&1
)
if errorlevel 1 goto build_failed

if "%CC%"=="g++" (
    g++ -x c -O2 -std=c99 -Wall -Wextra -Wpedantic verify_proof_tree.c -o verify_proof_tree.exe >> build.log 2>&1
) else (
    gcc -O2 -std=c99 -Wall -Wextra -Wpedantic verify_proof_tree.c -o verify_proof_tree.exe >> build.log 2>&1
)
if errorlevel 1 goto build_failed

findstr /i "warning:" build.log >nul 2>nul
if %errorlevel%==0 goto build_warning

echo build ok.
exit /b 0

:build_failed
echo build failed.
type build.log
pause
exit /b 1

:build_warning
echo build finished with warning(s).
type build.log
pause
exit /b 1
