Gomoku33StepsWin task1 v35 - symmetry-backed H8 rebuild + strict wl33

Purpose
-------
This version fixes two structural issues found in v34:

1. H8 tree construction now performs 8-way symmetry/rotation lookup against
   rapfi_with_depth.csv while expanding actual H8-started positions.

   Example:
       actual child:  h8 e5 i9
       exact key:     f-15-15-h8i9-e5-w
       source key may only exist as:
                     f-15-15-g7h8-k11-w

   v35 finds that symmetric source row and adds the actual H8 path node
   h8 e5 i9. It also adds the symmetric actual branch h8 k11 g7 when reachable.

2. wl33 is now strict. wl33.tree / wl33.csv / wl33_edges.csv contain only
   finite W/L nodes whose total_ply_before <= MAX_TOTAL_PLY. Nodes with total
   > MAX_TOTAL_PLY are not retained as ancestors. If a connection would require
   such an ancestor, that connection is deleted.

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
    H8-rooted actual-position tree.
    For each candidate actual child, the program generates 8 symmetric/rotated
    keys and looks them up in rapfi_with_depth.csv. If any equivalent source row
    exists, the actual child is added to h8.tree.

wl:
    Keeps all W/L nodes where abs(value) >= 10000, including W* and L*.
    Ancestors needed to reach target nodes are kept for context.

wl33:
    Strictly keeps only finite W/L nodes:
        abs(value) > 10000
        total_ply_before <= MAX_TOTAL_PLY

    W*/L* are removed. Nodes with total_ply_before > MAX_TOTAL_PLY are removed.
    No over-limit ancestors are kept.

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
For h8, wl, wl33, wl33p, and wl33w, summaries include exact and symmetry
class counts. Because h8 is now built with symmetry lookup, symmetry duplicate
counts may be greater than zero; this is expected.

Proof rules
-----------
W node:
    Traverse all existing L children, including children found through in-tree
    symmetry classes. Every L child must verify, and every child L must satisfy:

        child_L_total < parent_W_total

L node:
    Select one W child. Candidate W children include direct children and children
    found through in-tree symmetry classes. Selection priority:
        1. smaller total_ply_before
        2. smaller verified proof subtree size
        3. direct/non-symmetry child before symmetry-derived child
        4. smaller node id

    A finite L node passes when:

        selected_W_total <= L_total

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
