@echo off
setlocal

set MAX_PLY=35
set FORCE_REBUILD_TREE=0
set SOURCE_TREE=tree.g33
set PROOF_TREE=tree_proof_wleaf.g33
set PROOF_CSV=nodes_proof_wleaf.csv
set PROOF_SUMMARY=summary_proof_wleaf.txt
set BUILD_SUMMARY=summary_tree_build.txt

if not exist build_wproof.exe (
    call make.bat
    if errorlevel 1 goto end
)

if "%FORCE_REBUILD_TREE%"=="1" (
    if exist %SOURCE_TREE% del %SOURCE_TREE%
)

if not exist %SOURCE_TREE% (
    set CSV=
    if exist rapfi_with_depth.csv set CSV=rapfi_with_depth.csv
    if exist rapfi_with_depth.txt set CSV=rapfi_with_depth.txt
    if "%CSV%"=="" (
        echo missing %SOURCE_TREE%, and no rapfi_with_depth.csv/txt found.
        goto end
    )
    echo rebuilding full %SOURCE_TREE% from %CSV% ...
    verify_carpet.exe %CSV% NUL NUL %BUILD_SUMMARY% --no-tree --save-treebin %SOURCE_TREE%
    if errorlevel 1 goto end
)

echo rebuilding W-leaf proof tree from full %SOURCE_TREE%, max ply %MAX_PLY% ...
build_wproof.exe %SOURCE_TREE% %PROOF_TREE% %PROOF_CSV% %PROOF_SUMMARY% --max-ply %MAX_PLY%
if errorlevel 1 goto end

echo done.
echo proof tree: %PROOF_TREE%
echo nodes csv: %PROOF_CSV%
echo summary: %PROOF_SUMMARY%
echo note: error_proof_wleaf.csv is created only if validation errors occur.

:end
pause
