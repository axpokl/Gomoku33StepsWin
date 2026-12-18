Gomoku33StepsWin task1 v46 - strict total-budget proof

Purpose
=======
This version keeps the staged workflow, but makes total_ply_before a hard proof budget.
The previous "over-budget repaired" cases are no longer accepted as proof success.

Main changes from v45
=====================
1. Strict total monotonicity is required.
   - For every W -> L edge in proof: child_L_total must be <= parent_W_total.
   - For every selected L -> W edge in proof: selected_W_total must be <= L_total.
   - If either condition is violated, proof fails. It is no longer counted as repaired.

2. wl33w_bw_wl now performs strict total-budget pruning after bw.
   - L is invalid if its selected/best W is missing or W_total > L_total.
   - Any W that allows an invalid L defense is invalid.
   - Any W that has an existing L child with L_total > W_total is invalid.
   - Invalid W nodes are removed and the process repeats until stable.
   - The root is not silently removed; if the root remains invalid, strict proof will fail.

3. Soft ignored L defenses are disabled.
   - proof_ignore_bad_leaf_w=0.
   - L nodes with no W child are hard failures.
   - best_W_total > L_total is a hard failure.

4. make.bat still calls run.bat automatically after a clean build.
   - make.bat fails if gcc reports warnings or errors.
   - run.bat reuses wl33w.tree if it already exists.

Normal workflow
===============
verify_carpet.exe --process-wl33w-tree wl33w.tree --max-total-ply 33 --proof-after

Stage 1 creates wl33w_bw:
  For every L node, keep only one actual W child: the W with the smallest total_ply_before.
  Ties are resolved by symmetry canonical key, then node id.

Stage 2 creates wl33w_bw_wl:
  Strict total-budget pruning after bw, repeated until stable.

Stage 3 creates proof:
  Proof runs on wl33w_bw_wl.tree with actual parent -> actual child edges only.

Outputs
=======
Stage 1 outputs:
  wl33w_bw.tree
  wl33w_bw.csv
  wl33w_bw_edges.csv
  summary_wl33w_bw.txt

Stage 2 outputs:
  wl33w_bw_wl_round_000.tree/csv/edges
  wl33w_bw_wl_round_001.tree/csv/edges
  ...
  wl33w_bw_wl.tree
  wl33w_bw_wl.csv
  wl33w_bw_wl_edges.csv
  summary_wl33w_bw_wl.txt

Proof outputs:
  proof.tree
  proof.csv
  proof_edges.csv
  proof_failures.csv
  summary_proof.txt

Recommended usage
=================
A. Normal use:
   make.bat

B. Run without rebuilding if verify_carpet.exe already exists:
   run.bat

C. Manual staged processing + proof:
   verify_carpet.exe --process-wl33w-tree wl33w.tree --max-total-ply 33 --proof-after

D. Proof only on a processed tree:
   verify_carpet.exe --proof-only wl33w_bw_wl.tree --max-total-ply 33

Strict proof conditions
=======================
The proof logic uses:
  total_ply_before = (ply - 1) + (30001 - abs(value))
Depth is not used for the 33-step proof condition.

Proof follows actual parent -> actual child edges only:
  proof_candidate_mode=actual_edges_only_no_symmetry_class_mixing
  proof_sym_candidate_edges=0

For a strict pass, summary_proof.txt should show:
  proof_root_ok=1
  proof_failures=0
  proof_ignored_l_defenses=0
  proof_child_l_total_gt_parent_w_total=0
  proof_l_min_w_total_gt_l_total=0
  proof_over_parent_l_repaired=0
  proof_over_l_w_repaired=0

If any over-budget count is nonzero, the result is not a strict 33-step proof.
