@echo off
setlocal
set MAX_TOTAL_PLY=33

if not exist verify_carpet.exe (
  call make.bat --no-run
  if errorlevel 1 goto end
)

if exist wl33w.tree (
  echo v43: prune existing wl33w.tree, then proof with actual-edge candidates only ...
  verify_carpet.exe --prune-wl33w-tree wl33w.tree --max-total-ply %MAX_TOTAL_PLY% --proof-after
  goto done
)

if exist wl33w_filter.csv (
  echo v43: wl33w.tree missing; rebuild wl33w.tree from wl33w_filter.csv first ...
  verify_carpet.exe --rebuild-wl33w-only wl33w_filter.csv --max-total-ply %MAX_TOTAL_PLY%
  if errorlevel 1 goto end
  echo.
  echo v43: prune rebuilt wl33w.tree, then proof ...
  verify_carpet.exe --prune-wl33w-tree wl33w.tree --max-total-ply %MAX_TOTAL_PLY% --proof-after
  goto done
)

echo missing wl33w.tree or wl33w_filter.csv
echo Put wl33w.tree here to reuse the existing tree, or put wl33w_filter.csv here to rebuild it once.
goto end

:done
echo.
echo done. Check summary_prune_wl33w.txt and summary_proof.txt.
echo Main outputs: wl33w_pruned.tree/csv/edges and proof.tree/csv/edges/failures.

:end
if /I not "%~1"=="--from-make" pause
