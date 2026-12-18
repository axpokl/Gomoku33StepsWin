Gomoku33StepsWin task1 v32 - wl33p / wl33w / wl33ws / proof pipeline

Purpose
-------
This version fixes v31 according to the latest requirements:

1. Start from the wl33 set, then first remove reverse proof-direction nodes:
   - side=w means black has just moved; finite W is meaningful.
   - side=b means white has just moved; finite L is meaningful.
   - Remove reverse finite nodes:
       side=w + finite L
       side=b + finite W
   Output:
       wl33p.tree
       wl33p.csv
       wl33p_edges.csv

2. Then remove L leaves from wl33p iteratively.
   Output:
       wl33w.tree
       wl33w.csv
       wl33w_edges.csv

3. Then remove duplicate positions from wl33w, including exact duplicate positions and all 8 symmetry/rotation equivalent positions.
   When duplicates exist, keep the representative with smaller total_ply_before.
   If tied, prefer identity orientation; if still tied, prefer smaller node id.
   Output:
       wl33ws.tree
       wl33ws.csv
       wl33ws_edges.csv

4. Then prove from H8 on wl33ws, considering exact and symmetry-equivalent children during candidate selection.
   Output:
       proof.tree
       proof.csv
       proof_edges.csv
       summary_proof.txt
       summary_h8_pipeline.txt

Important rule
--------------
33-step filtering is based on value, not depth:

    mate_steps = 30001 - abs(value)
    total_ply_before = (ply - 1) + mate_steps

W*/L* are excluded before wl33:

    W* = value -10000
    L* = value  10000

Proof rules
-----------
W node:
    Traverse all existing L children, including symmetry/rotation equivalent children.
    Every L child must verify.
    Every L child must satisfy:

        child_L_total < parent_W_total

    If a W node has no existing L child, it is accepted only if it is a finite W leaf from the original wl33 set.

L node:
    Select one W child.
    Candidate W children include symmetry/rotation equivalent children.
    Selection priority:
        1. smaller total_ply_before
        2. smaller verified proof subtree size
        3. direct/non-symmetry child before symmetry-derived child
        4. smaller node id

    A finite L node must satisfy:

        selected_W_total == L_total

Files
-----
verify_carpet.c    main pipeline
build_wproof.c     compatibility stub
make.bat           builds verify_carpet.exe and build_wproof.exe
run.bat            runs verify_carpet.exe on rapfi_with_depth.csv

Usage
-----
Place these files with rapfi_with_depth.csv, then run:

    make.bat
    run.bat

Manual command:

    verify_carpet.exe rapfi_with_depth.csv --max-total-ply 33

Notes
-----
The program still builds H8/wl/wl33 in memory from the original CSV, because the filtered tree file format keeps original ids and is not used as a reloadable canonical interchange format. However, v32 outputs only the new stage files starting from wl33p, plus proof outputs and summaries.

Progress
--------
The proof stage prints progress every few seconds.
