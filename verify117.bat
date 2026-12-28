@echo off
setlocal
cd /d "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "map\archive\records.ps1" -Restore v117
if errorlevel 1 exit /b 1
verify117.exe
exit /b %errorlevel%
