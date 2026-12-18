@echo off
setlocal

set MAX_PLY=35
set SOURCE_TREE=tree.g33
set PRUNED_TREE=tree35_wl.g33
set PROOF_TREE=tree35_proof.g33
set FAIL_LONGEST=fail_longest.csv

if not exist verify_carpet.exe (
    call make.bat
    if errorlevel 1 goto end
)

if not exist %SOURCE_TREE% (
    if exist rapfi_with_depth.txt (
        echo building %SOURCE_TREE% from rapfi_with_depth.txt ...
        verify_carpet.exe rapfi_with_depth.txt NUL errors_build.csv summary_build.txt --no-tree --save-treebin %SOURCE_TREE%
        if errorlevel 1 goto end
    ) else (
        echo missing %SOURCE_TREE% and rapfi_with_depth.txt.
        goto end
    )
)

echo step 1: pruning to H8-rooted proof-direction W/L branches, max %MAX_PLY% ply ...
verify_carpet.exe --load-treebin %SOURCE_TREE% NUL errors_prune.csv summary_prune.txt --no-tree --prune-h8-wl --max-total-ply %MAX_PLY% --save-treebin %PRUNED_TREE%
if errorlevel 1 goto end

echo step 2: trusting W/L leaf labels, propagating proof, extracting minimal tree ...
verify_carpet.exe --load-treebin %PRUNED_TREE% NUL errors_proof.csv summary_proof.txt --no-tree --trust-leaf-labels --dump-fail-longest %FAIL_LONGEST% --extract-proof-tree --max-total-ply %MAX_PLY% --save-treebin %PROOF_TREE%
if errorlevel 1 goto end

echo done.
echo pruned tree: %PRUNED_TREE%
echo proof tree: %PROOF_TREE%
echo summaries: summary_prune.txt, summary_proof.txt
echo longest unproved branches: %FAIL_LONGEST%

:end
pause
