Gomoku33StepsWin clean v29 pipeline
====================================

Purpose
-------
This package removes the separate build_h8_pipeline.c file.  The H8 rebuild
pipeline is merged into verify_carpet.c.  build_wproof.c is kept only as a
small compatibility stub, so the project no longer has two large overlapping
programs.

Files
-----
verify_carpet.c   Main program. Reads rapfi_with_depth.csv and writes:
                  h8.tree / h8.csv / h8_edges.csv
                  wl.tree / wl.csv / wl_edges.csv
                  wl33.tree / wl33.csv / wl33_edges.csv
                  h8_pipeline_summary.txt

build_wproof.c    Retired compatibility stub. It prints a message telling you
                  to run verify_carpet.exe for this clean pipeline.

make.bat          Builds verify_carpet.exe and build_wproof.exe.  If there is
                  no warning or error, build.log is not kept.  If there is any
                  warning or error, build.log is kept and printed.

run.bat           Runs the pipeline with --max-total-ply 33 and ends with pause.

Pipeline rules
--------------
1. Read original rapfi_with_depth.csv.
   Duplicate source positions are counted by identical black/white/side masks.

2. Build h8.tree from the H8 root only.
   No symmetry or rotation lookup is used.
   No value pruning is used.
   No depth pruning is used.
   No 33-ply pruning is used.
   Repeated positions are preserved as transposition edges in h8_edges.csv.

3. Build wl.tree from h8.tree.
   Target condition: abs(value) >= 10000.
   This includes W*, L*, finite W, and finite L.
   Root and ancestors leading to target nodes are kept so the tree remains
   connected. Repeated positions remain represented by transposition edges.

4. Build wl33.tree from h8.tree/WL logic.
   Target condition: abs(value) > 10000, so W* and L* are removed.
   Mate steps are calculated from value:
       mate_steps = 30001 - abs(value)
   33-step condition:
       total_ply_before = (ply - 1) + mate_steps <= 33
   depth is not used for the 33-step decision.

Command
-------
make.bat
run.bat

Manual command:
verify_carpet.exe rapfi_with_depth.csv --max-total-ply 33
