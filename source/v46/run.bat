@echo off
setlocal
set MAX_TOTAL_PLY=33

if not exist verify_carpet.exe (
  call make.bat --no-run
  if errorlevel 1 goto end
)

if exist wl33w.tree (
  echo v46: process existing wl33w.tree with strict total-budget pruning, then proof ...
  verify_carpet.exe --process-wl33w-tree wl33w.tree --max-total-ply %MAX_TOTAL_PLY% --proof-after
  goto done
)

if exist wl33w_filter.csv (
  echo v46: wl33w.tree missing; rebuild wl33w.tree from wl33w_filter.csv first ...
  verify_carpet.exe --rebuild-wl33w-only wl33w_filter.csv --max-total-ply %MAX_TOTAL_PLY%
  if errorlevel 1 goto end
  echo.
  echo v46: process rebuilt wl33w.tree with strict total-budget pruning, then proof ...
  verify_carpet.exe --process-wl33w-tree wl33w.tree --max-total-ply %MAX_TOTAL_PLY% --proof-after
  goto done
)

echo missing wl33w.tree or wl33w_filter.csv
echo Put wl33w.tree here to reuse the existing tree, or put wl33w_filter.csv here to rebuild it once.
goto end

:done
echo.
echo done. Check summary_wl33w_bw.txt, summary_wl33w_bw_wl.txt, and summary_proof.txt.
echo Main outputs: wl33w_bw.*, wl33w_bw_wl.*, and proof.tree/csv/edges/failures.

:end
if /I not "%~1"=="--from-make" pause
