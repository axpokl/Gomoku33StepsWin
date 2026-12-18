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

echo v37 csv-filter pipeline: generating wl33/wl33p/wl33w CSV first, then building wl33w tree ...
verify_carpet.exe "%CSV%" --max-total-ply %MAX_TOTAL_PLY%

echo.
echo done. Check summary_h8_pipeline.txt, summary_proof.txt, wl33.csv, wl33p.csv, wl33w_filter.csv, wl33w.csv, proof.csv and proof_edges.csv.

:end
pause
