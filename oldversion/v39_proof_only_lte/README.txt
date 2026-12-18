Gomoku33StepsWin task1 v39 - proof-only rule fix

Purpose
=======
This version is intended to reuse an already generated wl33w.tree.
It does not regenerate h8/wl/wl33/wl33p/wl33w CSVs or trees when run.bat is used.

What changed from v38
=====================
1. Proof W-node rule changed from:
   child_L_total < parent_W_total
   to:
   child_L_total <= parent_W_total

   This matches the total_ply_before interpretation: if the parent W and child L
   both prove within the same absolute total move budget, the branch is acceptable.

2. Added proof-only mode:
   verify_carpet.exe --proof-only wl33w.tree --max-total-ply 33

3. Added proof_failures.csv for debugging failed proof nodes.
   It records the failed node, fail_code, and selected/offending child when available.

4. summary_proof.txt now separates:
   proof_child_l_total_eq_parent_w_total
   proof_child_l_total_gt_parent_w_total

Outputs in proof-only mode
==========================
proof.tree
proof.csv
proof_edges.csv
proof_failures.csv
summary_proof.txt

How to run
==========
Place these files in the same directory as your existing wl33w.tree.
Then run:

make.bat
run.bat

run.bat executes:
verify_carpet.exe --proof-only wl33w.tree --max-total-ply 33

Full pipeline remains available manually
========================================
If needed, the full CSV pipeline can still be run manually:
verify_carpet.exe rapfi_with_depth.csv --max-total-ply 33

Notes
=====
The proof logic still uses:
total_ply_before = (ply - 1) + (30001 - abs(value))
depth is not used for the 33-step proof condition.
