@echo off
setlocal
set CSV=wl33w_filter.csv
set MAX_TOTAL_PLY=33

if not exist verify_carpet.exe (
  call make.bat
  if errorlevel 1 goto end
)

if not exist "%CSV%" (
  echo missing %CSV%
  goto end
)

echo v41: rebuild wl33w.tree from wl33w_filter.csv and then proof ...
verify_carpet.exe --rebuild-wl33w-only "%CSV%" --max-total-ply %MAX_TOTAL_PLY% --proof-after

echo.
echo done. Check wl33w.tree, wl33w.csv, wl33w_edges.csv, proof.csv, proof_edges.csv, proof_failures.csv, summary_proof.txt.

:end
pause
