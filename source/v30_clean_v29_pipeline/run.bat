@echo off
setlocal
set CSV=rapfi_with_depth.csv
set MAX_TOTAL_PLY=33

if not exist verify_carpet.exe (
  call make.bat
  if errorlevel 1 goto end
)

if not exist "%CSV%" (
  echo missing %CSV%
  goto end
)

echo rebuilding H8 / WL / WL33 trees from %CSV% ...
verify_carpet.exe "%CSV%" --max-total-ply %MAX_TOTAL_PLY%

echo.
echo done. Check h8_pipeline_summary.txt, h8.csv, wl.csv, wl33.csv.

:end
pause
