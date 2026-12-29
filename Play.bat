@echo off
setlocal
cd /d "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "source\v120\run.ps1" -Play %*
if errorlevel 1 (pause & exit /b 1)
exit /b 0
