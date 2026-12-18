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

echo rebuilding H8 / WL / WL33 / WL33W / WL33WS / proof trees from %CSV% ...
verify_carpet.exe "%CSV%" --max-total-ply %MAX_TOTAL_PLY%

echo.
echo done. Check summary_h8_pipeline.txt, summary_proof.txt, proof.csv and proof_edges.csv.

:end
pause
