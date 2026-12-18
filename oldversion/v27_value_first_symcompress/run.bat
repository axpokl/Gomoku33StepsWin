@echo off
setlocal

rem Modes:
rem   build_proof  - build value-based symmetric W-leaf proof tree from tree.g33
rem   export_tree  - export tree.g33 exactly to CSV for inspection
set MODE=build_proof
set MAX_PLY=35
set PROGRESS_SEC=5
set SOURCE_TREE=tree.g33

set PROOF_TREE=tree_proof_wleaf.g33
set PROOF_NODES=nodes_proof_wleaf.csv
set PROOF_SUMMARY=summary_proof_wleaf.txt
set PROOF_ERRORS=error_proof_wleaf.csv

set TREE_NODES=nodes_tree_g33.csv
set TREE_EDGES=edges_tree_g33.csv
set TREE_SUMMARY=summary_tree_export.txt

if not exist verify_carpet.exe (
    call make.bat
    if errorlevel 1 goto end
)
if not exist build_wproof.exe (
    call make.bat
    if errorlevel 1 goto end
)

if not exist %SOURCE_TREE% (
    echo missing %SOURCE_TREE%.
    echo Please build or copy tree.g33 into this folder first.
    goto end
)

if /I "%MODE%"=="export_tree" goto export_tree
if /I "%MODE%"=="build_proof" goto build_proof

echo unknown MODE=%MODE%
goto end

:export_tree
echo exporting %SOURCE_TREE% exactly as stored ...
verify_carpet.exe --load-treebin %SOURCE_TREE% NUL NUL %TREE_SUMMARY% --export-tree-raw --export-tree-nodes %TREE_NODES% --export-tree-edges %TREE_EDGES% --no-recompute --no-error --no-tree
if errorlevel 1 goto end
echo done.
echo nodes: %TREE_NODES%
echo edges: %TREE_EDGES%
echo summary: %TREE_SUMMARY%
goto end

:build_proof
echo building value-based symmetric W-leaf proof tree from %SOURCE_TREE% ...
if exist %PROOF_ERRORS% del %PROOF_ERRORS%
build_wproof.exe %SOURCE_TREE% %PROOF_TREE% %PROOF_NODES% %PROOF_SUMMARY% --max-ply %MAX_PLY% --errors %PROOF_ERRORS% --progress-sec %PROGRESS_SEC%
if errorlevel 1 goto end
echo done.
echo proof tree: %PROOF_TREE%
echo nodes: %PROOF_NODES%
echo summary: %PROOF_SUMMARY%
if exist %PROOF_ERRORS% echo errors: %PROOF_ERRORS%

:end
pause
