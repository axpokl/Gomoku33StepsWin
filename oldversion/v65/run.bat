@echo off
setlocal
cd /d "%~dp0"
call make.bat
if errorlevel 1 exit /b 2
prune.exe
if errorlevel 1 exit /b 2
verify.exe
if errorlevel 1 exit /b 2
fc.exe /b map\original\wl_build.csv map\original\wl_verify.csv
exit /b %errorlevel%
