@echo off
setlocal
cd /d "%~dp0"
call make.bat
if errorlevel 1 exit /b 2
g33.exe build
if errorlevel 1 exit /b 2
g33.exe search %*
set rc=%errorlevel%
if not "%rc%"=="0" if not "%rc%"=="3" exit /b 2
g33.exe audit
if errorlevel 1 exit /b 2
if "%rc%"=="3" echo SEARCH INCOMPLETE. See rapfi_with_depth_h8_33_pack_search.txt
exit /b %rc%
