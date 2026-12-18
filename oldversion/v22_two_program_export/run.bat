@echo off
setlocal

REM Modes:
REM   export_tree : build tree.g33 if missing, then export raw nodes/edges CSV matching tree.g33
REM   build_proof : build W-leaf proof tree from tree.g33
set MODE=export_tree
set FORCE_REBUILD_TREE=0
set MAX_PLY=35

if not exist verify_carpet.exe call make.bat
if errorlevel 1 goto done
if not exist build_wproof.exe call make.bat
if errorlevel 1 goto done

if /I "%MODE%"=="export_tree" goto export_tree
if /I "%MODE%"=="build_proof" goto build_proof

echo Unknown MODE=%MODE%
goto done

:ensure_tree
if "%FORCE_REBUILD_TREE%"=="1" goto rebuild_tree
if exist tree.g33 exit /b 0

:rebuild_tree
if exist rapfi_with_depth.csv (
  echo Building tree.g33 from rapfi_with_depth.csv...
  verify_carpet.exe rapfi_with_depth.csv NUL NUL summary_tree_build.txt --no-tree --no-error --save-treebin tree.g33
  exit /b %errorlevel%
)
if exist rapfi_with_depth.txt (
  echo Building tree.g33 from rapfi_with_depth.txt...
  verify_carpet.exe rapfi_with_depth.txt NUL NUL summary_tree_build.txt --no-tree --no-error --save-treebin tree.g33
  exit /b %errorlevel%
)
echo Missing tree.g33 and missing rapfi_with_depth.csv / rapfi_with_depth.txt.
exit /b 1

:export_tree
call :ensure_tree
if errorlevel 1 goto done

echo Exporting raw tree.g33 to CSV...
verify_carpet.exe --load-treebin tree.g33 nodes_tree_g33.csv NUL summary_tree_export.txt --export-tree-raw --export-tree-edges edges_tree_g33.csv --no-recompute --no-error --no-tree --save-treebin tree_g33_export.g33
if errorlevel 1 goto done

echo Done.
echo   nodes_tree_g33.csv
echo   edges_tree_g33.csv
echo   summary_tree_export.txt
echo   tree_g33_export.g33
goto done

:build_proof
call :ensure_tree
if errorlevel 1 goto done

echo Building W-leaf proof tree from tree.g33...
build_wproof.exe tree.g33 tree_proof_wleaf.g33 nodes_proof_wleaf.csv summary_proof_wleaf.txt --max-ply %MAX_PLY%
if errorlevel 1 goto done

echo Done.
echo   tree_proof_wleaf.g33
echo   nodes_proof_wleaf.csv
echo   summary_proof_wleaf.txt

:done
pause
