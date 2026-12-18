@echo off
setlocal

set INPUT_TREE=proof.tree
if not "%~1"=="" if /I not "%~1"=="--no-build" set INPUT_TREE=%~1
if not "%~2"=="" set INPUT_TREE=%~2

if not exist "%INPUT_TREE%" (
  echo missing %INPUT_TREE%
  echo This v60 script is post-proof only. It does NOT rebuild proof and does NOT use wl33w_filter.csv or wl33w.tree.
  echo Put the existing strict proof.tree in this folder, then run run.bat again.
  goto end
)

if not exist proof_unique.exe (
  if /I "%~1"=="--no-build" (
    echo missing proof_unique.exe
    echo Run make.bat first.
    goto end
  )
  call make.bat --no-run
  if errorlevel 1 goto end
)

echo v60: proof post-processing only, input=%INPUT_TREE%
echo Generating proof_pu / proof_def / proof_def_pu / proof_pu_def ...
proof_unique.exe "%INPUT_TREE%"
if errorlevel 1 goto end

echo.
echo done. Outputs:
echo   proof_pu.tree proof_pu.csv proof_pu_edges.csv proof_pu_map.csv summary_proof_pu.txt
echo   proof_def.tree proof_def.csv proof_def_lines.csv proof_def_edges.csv proof_def_rules.csv proof_def_rules_edges.csv summary_proof_def.txt
echo   proof_def_pu.tree proof_def_pu.csv proof_def_pu_lines.csv proof_def_pu_edges.csv summary_proof_def_pu.txt
echo   proof_pu_def.tree proof_pu_def.csv proof_pu_def_lines.csv proof_pu_def_edges.csv summary_proof_pu_def.txt

:end
pause
