@echo off
setlocal
set INPUT=rapfi_with_depth.csv
set EXE=build_h8_pipeline.exe

if not exist "%EXE%" (
    call make.bat
    if errorlevel 1 goto end
)

if not exist "%INPUT%" (
    echo missing input file: %INPUT%
    echo put rapfi_with_depth.csv in this folder first.
    goto end
)

echo running H8 rebuild pipeline...
"%EXE%" "%INPUT%"

echo.
echo output files:
echo   h8.tree h8.csv h8_edges.csv
echo   wl.tree wl.csv wl_edges.csv
echo   wl33.tree wl33.csv wl33_edges.csv
echo   h8_pipeline_summary.txt

:end
pause
