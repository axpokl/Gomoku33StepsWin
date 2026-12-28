@echo off
setlocal
cd /d "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "oldversion\v119\verify.ps1" %*
exit /b %errorlevel%
