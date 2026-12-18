@echo off
setlocal

rem Gomoku33StepsWin task1 v10 run script.
rem Put tree.g33 in this folder first. If tree.g33 is missing,
rem the script will try to build it from rapfi_with_depth.txt.

set EXIT_CODE=0
set OPENING3=h8g8f7,h8g8g7
set MAX_PLY=35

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

echo step 1: pruning to max %MAX_PLY% ply and two opening-3 branches: %OPENING3%
verify_carpet.exe --load-treebin tree.g33 NUL errors_prune.csv summary_prune.txt --no-tree --prune-openings --opening3 %OPENING3% --max-total-ply %MAX_PLY% --save-treebin tree35.g33
if errorlevel 1 (
    set EXIT_CODE=1
    goto end
)

echo step 2: loading tree35.g33, calculating VCF leaves, recording shortest VCF proof branches.
verify_carpet.exe --load-treebin tree35.g33 NUL errors_vcf.csv summary_vcf.txt --no-tree --vcf --vcf-target wleaves --vcf-ply %MAX_PLY% --vcf-total-ply %MAX_PLY% --record-vcf --save-treebin tree35_vcf.g33 --progress-sec 5
if errorlevel 1 (
    set EXIT_CODE=1
    goto end
)

echo done.
echo Check summary_prune.txt and summary_vcf.txt first.
echo Generated: tree35.g33 and tree35_vcf.g33

:end
pause
exit /b %EXIT_CODE%
