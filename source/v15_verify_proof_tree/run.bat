@echo off
setlocal

if not exist verify_proof_tree.exe (
    call make.bat
    if errorlevel 1 goto end
)

if not exist tree.g33 (
    echo missing tree.g33
    goto end
)

if not exist tree35_proof.g33 (
    echo missing tree35_proof.g33
    goto end
)

echo verifying tree35_proof.g33 against tree.g33 ...
verify_proof_tree.exe tree.g33 tree35_proof.g33 proof_verify_nodes.csv proof_verify_errors.csv proof_verify_summary.txt

:end
pause
