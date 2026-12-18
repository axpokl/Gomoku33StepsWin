@echo off
setlocal
set MAX_TOTAL_PLY=33

if not exist verify_carpet.exe (
  call make.bat --no-run
  if errorlevel 1 goto end
)

if not exist proof_unique.exe (
  call make.bat --no-run
  if errorlevel 1 goto end
)

if exist wl33w.tree (
  echo v48: process existing wl33w.tree with local pair pruning, strict proof, then proof_pu unique-position compression ...
  verify_carpet.exe --process-wl33w-tree wl33w.tree --max-total-ply %MAX_TOTAL_PLY% --proof-after
  if errorlevel 1 goto end
  goto unique
)

if exist wl33w_filter.csv (
  echo v48: wl33w.tree missing; rebuild wl33w.tree from wl33w_filter.csv first ...
  verify_carpet.exe --rebuild-wl33w-only wl33w_filter.csv --max-total-ply %MAX_TOTAL_PLY%
  if errorlevel 1 goto end
  echo.
  echo v48: process rebuilt wl33w.tree with local pair pruning, strict proof, then proof_pu unique-position compression ...
  verify_carpet.exe --process-wl33w-tree wl33w.tree --max-total-ply %MAX_TOTAL_PLY% --proof-after
  if errorlevel 1 goto end
  goto unique
)

echo missing wl33w.tree or wl33w_filter.csv
echo Put wl33w.tree here to reuse the existing tree, or put wl33w_filter.csv here to rebuild it once.
goto end

:unique
if exist proof.tree (
  echo.
  echo v48: building proof_pu from proof.tree ...
  proof_unique.exe proof.tree
  if errorlevel 1 goto end
) else (
  echo proof.tree was not generated; skip proof_pu.
  goto end
)

goto done

:done
echo.
echo done. Check summary_wl33w_bw.txt, summary_wl33w_bw_wl.txt, summary_proof.txt, and summary_proof_pu.txt.
echo Main outputs: wl33w_bw.*, wl33w_bw_wl.*, proof.*, and proof_pu.*.

:end
if /I not "%~1"=="--from-make" pause
