@echo off
setlocal

rem Gomoku33StepsWin task1 v9 run script.
rem Put tree.g33 in this folder first. If tree.g33 is missing,
rem the script will try to build it from rapfi_with_depth.txt.

set EXIT_CODE=0

if not exist verify_carpet.exe (
    call make.bat
    if errorlevel 1 (
        set EXIT_CODE=1
        goto end
    )
)

if not exist tree.g33 (
    if exist rapfi_with_depth.txt (
        echo tree.g33 not found. building tree.g33 from rapfi_with_depth.txt ...
        verify_carpet.exe rapfi_with_depth.txt NUL errors_build.csv summary_build.txt --no-tree --save-treebin tree.g33
        if errorlevel 1 (
            set EXIT_CODE=1
            goto end
        )
    ) else (
        echo tree.g33 not found, and rapfi_with_depth.txt not found.
        echo Please put tree.g33 or rapfi_with_depth.txt in this folder.
        set EXIT_CODE=1
        goto end
    )
)

echo running VCF calculation from tree.g33 ...
echo target: W-labeled leaf nodes only
verify_carpet.exe --load-treebin tree.g33 tree_vcf.csv errors_vcf.csv summary_vcf.txt --no-tree --vcf --vcf-target wleaves --vcf-ply 33 --vcf-total-ply 33 --progress-sec 5
if errorlevel 1 (
    set EXIT_CODE=1
    goto end
)

echo done.
echo Check summary_vcf.txt first.

:end
pause
exit /b %EXIT_CODE%
