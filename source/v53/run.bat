@echo off
setlocal

if not exist proof_unique.exe (
  echo missing proof_unique.exe. Run make.bat first.
  goto end
)

if not exist proof.tree (
  echo missing proof.tree.
  echo This v53 post-processing step starts from existing proof.tree and does not rebuild wl33w.
  goto end
)

echo v53: generating proof_pu, proof_def, proof_pu_def, proof_def_pu from proof.tree ...
proof_unique.exe proof.tree
if errorlevel 1 goto fail

echo.
echo done. Generated:
echo   proof_pu.tree / proof_pu.csv / proof_pu_edges.csv / proof_pu_map.csv / summary_proof_pu.txt
echo   proof_def.tree / proof_def.csv / proof_def_edges.csv / summary_proof_def.txt
echo   proof_pu_def.tree / proof_pu_def.csv / proof_pu_def_edges.csv / summary_proof_pu_def.txt
echo   proof_def_pu.tree / proof_def_pu.csv / proof_def_pu_edges.csv / summary_proof_def_pu.txt
echo   proof_def_rules.csv / proof_def_rules_edges.csv / summary_proof_def_rules.txt
echo   proof_pu_def_rules.csv / proof_pu_def_rules_edges.csv / summary_proof_pu_def_rules.txt
goto end

:fail
echo proof_unique failed.

:end
pause
