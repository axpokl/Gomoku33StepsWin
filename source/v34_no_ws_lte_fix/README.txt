Gomoku33StepsWin task1 v34 - no ws output, L<=W fix

Purpose
-------
This version fixes two issues after v33:

1. wl33ws output is disabled. The program does not write wl33ws.tree/csv/edges anymore.
   Instead, it audits exact and symmetry/rotation duplicate classes for each stage, and builds
   in-memory symmetry classes for proof candidate generation.

2. The L-node proof rule was relaxed from equality to budget containment:

       selected_W_total <= L_total

   A smaller W is valid because it still kills within the L branch budget.

Pipeline
--------
The program rebuilds the full pipeline from H8:

       h8.tree      h8.csv      h8_edges.csv
       wl.tree      wl.csv      wl_edges.csv
       wl33.tree    wl33.csv    wl33_edges.csv
       wl33p.tree   wl33p.csv   wl33p_edges.csv
       wl33w.tree   wl33w.csv   wl33w_edges.csv
       proof.tree   proof.csv   proof_edges.csv
       summary_h8_pipeline.txt
       summary_proof.txt

No wl33ws files are written.

Tree stages
-----------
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

Symmetry audit
--------------
For h8, wl, wl33, wl33p, and wl33w, the summaries include:

    audit_<stage>_nodes
    audit_<stage>_exact_classes
    audit_<stage>_exact_duplicates
    audit_<stage>_symmetry_classes
    audit_<stage>_symmetry_duplicates

This checks whether each tree stage contains exact duplicate positions or 8-way symmetry/rotation equivalent positions.
It does not prune those nodes into a wl33ws tree.

Proof rules
-----------
W node:
    Traverse all existing L children, including children found through in-tree symmetry classes.
    Every L child must verify.
    Every L child must satisfy:

        child_L_total < parent_W_total

    A W node with no existing L child is accepted only if it is a finite W leaf.

L node:
    Select one W child.
    Candidate W children include direct children and children found through in-tree symmetry classes.
    Selection priority:
        1. smaller total_ply_before
        2. smaller verified proof subtree size
        3. direct/non-symmetry child before symmetry-derived child
        4. smaller node id

    A finite L node must satisfy:

        selected_W_total <= L_total

Important limitation
--------------------
Symmetry candidate generation is in-tree only. If an equivalent child exists in rapfi_with_depth.csv
but never entered the H8 exact-key tree, this version will not create it as a new virtual CSV-backed node.
A later version can add CSV-backed virtual symmetry lookup if needed.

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
