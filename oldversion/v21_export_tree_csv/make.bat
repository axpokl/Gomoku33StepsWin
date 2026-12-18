@echo off
setlocal
set SRC=export_tree.c
set EXE=export_tree.exe
if exist build.log del build.log
where gcc >nul 2>nul
if %errorlevel%==0 (
  gcc -O2 -std=c99 -Wall -Wextra -Wpedantic %SRC% -o %EXE% > build.log 2>&1
) else (
  where g++ >nul 2>nul
  if %errorlevel%==0 (
    g++ -x c -O2 -std=c99 -Wall -Wextra -Wpedantic %SRC% -o %EXE% > build.log 2>&1
  ) else (
    echo gcc/g++ not found.
    pause
    exit /b 1
  )
)
if errorlevel 1 (
  type build.log
  pause
  exit /b 1
)
findstr /i "warning:" build.log >nul 2>nul
if %errorlevel%==0 (
  type build.log
  pause
  exit /b 1
)
exit /b 0
