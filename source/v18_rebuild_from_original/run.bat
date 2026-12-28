@echo off
setlocal

set MAX_PLY=35
set FORCE_REBUILD_TREE=0
set CSV=rapfi_with_depth.txt
set SOURCE_TREE=tree.g33
set PROOF_TREE=proof_wleaf_from_original.g33
set PROOF_CSV=proof_wleaf_from_original_nodes.csv
set PROOF_SUMMARY=proof_wleaf_from_original_summary.txt
set PROOF_ERRORS=proof_wleaf_from_original_errors.csv

if not exist build_wproof.exe (
    call make.bat
    if errorlevel 1 goto end
)

if "%FORCE_REBUILD_TREE%"=="1" (
    if exist %SOURCE_TREE% del %SOURCE_TREE%
)

if not exist %SOURCE_TREE% (
    if exist %CSV% (
        echo rebuilding full %SOURCE_TREE% from %CSV% ...
        verify_carpet.exe %CSV% NUL errors_build.csv summary_build.txt --no-tree --save-treebin %SOURCE_TREE%
        if errorlevel 1 goto end
    ) else (
        echo missing %SOURCE_TREE% and %CSV%.
        goto end
    )
)

echo rebuilding W-leaf proof directly from full %SOURCE_TREE%, max ply %MAX_PLY% ...
build_wproof.exe %SOURCE_TREE% %PROOF_TREE% %PROOF_CSV% %PROOF_SUMMARY% %PROOF_ERRORS% --max-ply %MAX_PLY%
if errorlevel 1 goto end

echo done.
echo proof tree: %PROOF_TREE%
echo nodes csv: %PROOF_CSV%
echo summary: %PROOF_SUMMARY%
echo errors: %PROOF_ERRORS%

:end
pause
