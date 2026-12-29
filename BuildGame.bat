@echo off
cd /d "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "source\game\build.ps1" %*
if errorlevel 1 pause
