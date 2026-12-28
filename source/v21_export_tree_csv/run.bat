@echo off
setlocal
if not exist export_tree.exe call make.bat
if not exist export_tree.exe exit /b 1
if not exist tree.g33 (
  echo Missing tree.g33
  pause
  exit /b 1
)
export_tree.exe tree.g33 nodes_tree_g33.csv edges_tree_g33.csv summary_tree_export.txt
pause
