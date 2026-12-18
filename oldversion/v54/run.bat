@echo off
setlocal
set MAX_TOTAL_PLY=33

if not exist verify_carpet.exe (
  call make.bat
  if errorlevel 1 goto end
)

if exist wl33w_filter.csv (
  echo v41: rebuild wl33w.tree from wl33w_filter.csv, then proof with actual-edge candidates only ...
  verify_carpet.exe --rebuild-wl33w-only wl33w_filter.csv --max-total-ply %MAX_TOTAL_PLY% --proof-after
  goto done
)

if exist wl33w.tree (
  echo v41: proof-only using existing wl33w.tree with actual-edge candidates only ...
  verify_carpet.exe --proof-only wl33w.tree --max-total-ply %MAX_TOTAL_PLY%
  goto done
)

echo missing wl33w_filter.csv or wl33w.tree
echo Put wl33w_filter.csv here to rebuild wl33w tree, or put wl33w.tree here for proof-only.
goto end

:done
echo.
echo done. Check wl33w.csv/wl33w_edges.csv if rebuilt, and proof.csv/proof_edges.csv/proof_failures.csv/summary_proof.txt.

:end
pause
