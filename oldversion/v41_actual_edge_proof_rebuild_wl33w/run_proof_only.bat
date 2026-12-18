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
  goto end
)

echo v41 proof-only: actual-edge candidates only, no symmetry-class child mixing ...
verify_carpet.exe --proof-only "%TREE%" --max-total-ply %MAX_TOTAL_PLY%

echo.
echo done. Check proof.csv, proof_edges.csv, proof_failures.csv, proof.tree, summary_proof.txt.

:end
pause
