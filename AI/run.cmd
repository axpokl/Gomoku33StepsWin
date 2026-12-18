@echo off
setlocal
set "nodepath=%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\node\bin\node.exe"
if not exist "%nodepath%" set "nodepath=node"
"%nodepath%" "%~dp0probe.cjs" %*
exit /b %errorlevel%
