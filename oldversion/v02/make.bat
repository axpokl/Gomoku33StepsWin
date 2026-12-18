@echo off
setlocal

where gcc >nul 2>nul
if %errorlevel%==0 (
    gcc -O2 -std=c99 -Wall -Wextra -o verify_carpet.exe verify_carpet.c
    goto done
)

where g++ >nul 2>nul
if %errorlevel%==0 (
    g++ -x c -O2 -std=c99 -Wall -Wextra -o verify_carpet.exe verify_carpet.c
    goto done
)

echo gcc or g++ not found.
exit /b 1

:done
if %errorlevel% neq 0 exit /b %errorlevel%
echo build ok: verify_carpet.exe
