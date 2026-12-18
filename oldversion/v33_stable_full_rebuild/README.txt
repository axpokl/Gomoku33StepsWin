Gomoku33StepsWin task1 v33 - stable rebuild from H8

Purpose
-------
This version fixes the v32 clarification:

1. The program now regenerates the full pipeline from H8 in one run:

       h8.tree      h8.csv      h8_edges.csv
       wl.tree      wl.csv      wl_edges.csv
       wl33.tree    wl33.csv    wl33_edges.csv
       wl33p.tree   wl33p.csv   wl33p_edges.csv
       wl33w.tree   wl33w.csv   wl33w_edges.csv
       wl33ws.tree  wl33ws.csv  wl33ws_edges.csv
       proof.tree   proof.csv   proof_edges.csv
       summary_h8_pipeline.txt
       summary_proof.txt

2. v32's note about "starting from wl33" meant reusing a prebuilt wl33.tree, but because the tree binary fields changed, v33 deliberately rebuilds from the original CSV and outputs all stages again.

3. .tree writing is now stable:
   - It no longer fwrite()s the in-memory Node struct.
   - It writes fixed packed NodeDisk / EdgeDisk records.
   - It stores node_record_size and edge_record_size in the header.
   - Filtered trees remap node ids in the binary tree, while keeping old_id in NodeDisk.

Important tree stages
---------------------
h8:
    H8-rooted exact-key tree from rapfi_with_depth.csv.
    No symmetry/rotation lookup is used at this stage.

wl:
    Keeps all W/L nodes where abs(value) >= 10000, including W* and L*.
    Ancestors needed to reach target nodes are kept.

wl33:
    Removes W*/L* and removes finite W/L nodes with total_ply_before > MAX_TOTAL_PLY.

    mate_steps = 30001 - abs(value)
    total_ply_before = (ply - 1) + mate_steps

    depth is not used for the 33-step rule.

wl33p:
    Removes reverse proof-direction finite nodes.
    For black-win proof direction:
        side=w: black has just moved, so finite W is meaningful.
        side=b: white has just moved, so finite L is meaningful.

    Removed:
        side=w + finite L
        side=b + finite W

wl33w:
    Iteratively removes L leaves from wl33p.

wl33ws:
    Removes duplicate positions from wl33w, including exact duplicates and all 8 symmetry/rotation equivalent positions.
    Representative rule:
        1. smaller total_ply_before
        2. identity orientation before transformed orientation
        3. smaller ply
        4. smaller old node id

proof:
    Starts from H8 on wl33ws.
    Candidate generation considers exact and symmetry/rotation equivalent children.

Proof rules
-----------
W node:
    Traverse all existing L children, including symmetry/rotation equivalent children.
    Every L child must verify.
    Every L child must satisfy:

        child_L_total < parent_W_total

    A W node with no existing L child is accepted only if it is a finite W leaf.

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
- make.bat removes build.log when there are no warnings/errors.
- run.bat ends with pause.
- The proof stage prints progress periodically.
