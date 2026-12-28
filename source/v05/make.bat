@echo off
setlocal

if exist verify_carpet.exe del verify_carpet.exe

where gcc >nul 2>nul
if %errorlevel%==0 (
    gcc -O2 -std=c99 -Wall -Wextra -o verify_carpet.exe verify_carpet.c
) else (
    g++ -x c -O2 -std=c99 -Wall -Wextra -o verify_carpet.exe verify_carpet.c
)

if errorlevel 1 (
    echo build failed
    exit /b 1
)

echo build ok: verify_carpet.exe
