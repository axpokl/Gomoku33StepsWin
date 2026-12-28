@echo off
setlocal
cd /d "%~dp0"
call make.bat
if errorlevel 1 exit /b 2
prune.exe
if errorlevel 1 exit /b 2
verify.exe
if errorlevel 1 exit /b 2
fc.exe /b map\wl_build.csv map\wl_verify.csv
exit /b %errorlevel%
