@echo off
setlocal
set TREE=wl33w.tree
set MAX_TOTAL_PLY=33

if not exist verify_carpet.exe (
  call make.bat
  if errorlevel 1 goto end
)

if not exist "%TREE%" (
  echo missing %TREE%
  echo Please put the existing wl33w.tree in this folder, or run the full pipeline manually.
  goto end
)

echo v39 proof-only: reuse existing wl33w.tree; W rule is child_L_total ^<= parent_W_total ...
verify_carpet.exe --proof-only "%TREE%" --max-total-ply %MAX_TOTAL_PLY%

echo.
echo done. Check proof.csv, proof_edges.csv, proof_failures.csv, proof.tree, summary_proof.txt.

:end
pause
