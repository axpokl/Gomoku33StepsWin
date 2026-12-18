@echo off
setlocal
set CC=
where gcc >nul 2>nul
if %ERRORLEVEL%==0 set CC=gcc
if "%CC%"=="" (
  where g++ >nul 2>nul
  if %ERRORLEVEL%==0 set CC=g++
)
if "%CC%"=="" (
  echo fatal: gcc or g++ not found.
  pause
  exit /b 1
)

if exist build.log del build.log
if "%CC%"=="g++" (
  g++ -x c -O2 -std=c99 -Wall -Wextra -Wpedantic proof_wleaf.c -o proof_wleaf.exe >build.log 2>&1
) else (
  gcc -O2 -std=c99 -Wall -Wextra -Wpedantic proof_wleaf.c -o proof_wleaf.exe >build.log 2>&1
)
if not %ERRORLEVEL%==0 (
  type build.log
  pause
  exit /b 1
)
findstr /I /C:"warning:" build.log >nul 2>nul
if %ERRORLEVEL%==0 (
  type build.log
  echo build has warnings.
  pause
  exit /b 1
)
exit /b 0
