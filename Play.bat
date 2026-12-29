@echo off
setlocal
chcp 65001 >nul
cd /d "%~dp0"
if not exist "五子棋33步必胜.exe" (
 powershell.exe -NoProfile -ExecutionPolicy Bypass -File "source\game\build.ps1"
 if errorlevel 1 (pause & exit /b 1)
)
start "" "%~dp0五子棋33步必胜.exe"
