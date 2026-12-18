@echo off
setlocal

set MAX_PLY=35
set SOURCE_TREE=tree.g33
set PRUNED_TREE=tree35_wl.g33
set VCT_TREE=tree35_vct.g33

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

echo step 1: pruning H8-rooted W/L branches, max %MAX_PLY% ply ...
verify_carpet.exe --load-treebin %SOURCE_TREE% NUL errors_prune.csv summary_prune.txt --no-tree --prune-h8-wl --max-total-ply %MAX_PLY% --save-treebin %PRUNED_TREE%
if errorlevel 1 goto end

echo step 2: computing VCT on leaves of %PRUNED_TREE% ...
verify_carpet.exe --load-treebin %PRUNED_TREE% NUL errors_vct.csv summary_vct.txt --no-tree --vct --vct-ply %MAX_PLY% --vct-total-ply %MAX_PLY% --save-treebin %VCT_TREE% --progress-sec 5
if errorlevel 1 goto end

echo done.
echo pruned tree: %PRUNED_TREE%
echo VCT tree: %VCT_TREE%
echo summaries: summary_prune.txt, summary_vct.txt

:end
pause
