@echo off
setlocal
cd /d "%~dp0"
if "%~1"=="" goto check
if /i "%~1"=="check" goto check
if /i "%~1"=="prove" goto prove
if /i "%~1"=="focus" goto once
if /i "%~1"=="test" goto once
if /i "%~1"=="audit" goto once
vct.exe %*
if errorlevel 1 exit /b 2
vct.exe audit %*
exit /b %errorlevel%
:prove
vct.exe prove
if errorlevel 1 exit /b 2
:check
vct.exe check
exit /b %errorlevel%
:once
vct.exe %*
exit /b %errorlevel%
