@echo off
setlocal
cd /d "%~dp0"
vct.exe %*
if errorlevel 1 exit /b 2
vct.exe audit %*
exit /b %errorlevel%
