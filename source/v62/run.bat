@echo off
setlocal
cd /d "%~dp0"
call make.bat
if errorlevel 1 exit /b 2
prune.exe
if errorlevel 1 exit /b 2
pack.exe
if errorlevel 1 exit /b 2
vct.exe search %*
set rc=%errorlevel%
if not "%rc%"=="0" if not "%rc%"=="3" exit /b 2
vct.exe audit
if errorlevel 1 exit /b 2
vct.exe gaps 20000 200000 10
if not "%errorlevel%"=="0" if not "%errorlevel%"=="3" exit /b 2
if "%rc%"=="3" echo Not proven. See 02_pack\h8_33_pack_search.txt
exit /b %rc%
