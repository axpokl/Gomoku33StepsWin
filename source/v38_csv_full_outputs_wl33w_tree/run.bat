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

echo v38 csv-filter pipeline: h8/wl/wl33/wl33p/wl33w/wl33ws CSV first, then build wl33w tree ...
verify_carpet.exe "%CSV%" --max-total-ply %MAX_TOTAL_PLY%

echo.
echo done. Check summary_h8_pipeline.txt, summary_proof.txt, h8.csv, wl.csv, wl33.csv, wl33p.csv, wl33w_filter.csv, wl33ws.csv, wl33w.csv, proof.csv and proof_edges.csv.

:end
pause
