@echo off
setlocal
set EXIT_CODE=0
if not exist proof_wleaf.exe call make.bat
if not exist proof_wleaf.exe (
  echo fatal: proof_wleaf.exe not found.
  pause
  exit /b 1
)
if not exist tree.g33 (
  echo fatal: tree.g33 not found.
  set EXIT_CODE=1
  goto END
)
if not exist tree35_proof.g33 (
  echo fatal: tree35_proof.g33 not found.
  set EXIT_CODE=1
  goto END
)
proof_wleaf.exe tree.g33 tree35_proof.g33 proof_wleaf.g33 proof_wleaf_nodes.csv proof_wleaf_errors.csv proof_wleaf_summary.txt
if not %ERRORLEVEL%==0 set EXIT_CODE=%ERRORLEVEL%
:END
pause
exit /b %EXIT_CODE%
