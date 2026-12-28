@echo off
setlocal
cd /d "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "map\archive\records.ps1" -Restore proof108
if errorlevel 1 exit /b 1
judge109.exe 108
if errorlevel 1 exit /b 1
echo Verified H8 within 33 moves.

