Gomoku33StepsWin task1 v47 - local pair prune + strict proof check

Purpose
=======
This version fixes the v46 over-pruning problem.

v46 incorrectly treated an over-budget L defense as making the parent W invalid.
That caused invalid_L_makes_all_parent_W_invalid cascading and removed most of the tree.

v47 uses local pair pruning instead:
  - L nodes still have only one selected W after wl33w_bw.
  - If L -> selected W violates total budget, remove that L and that selected W.
  - If W -> L violates total budget, remove the bad W -> L edge; if the L has no remaining active W parent, remove that L and its selected W.
  - Do not invalidate the parent W merely because one L child was over budget.

Important earlier step
======================
L leaves are already removed before wl33w.tree is built:
  source CSV -> wl33.csv -> wl33p.csv -> wl33w_filter.csv -> wl33w.tree

The L-leaf removal happens in the wl33w_filter.csv stage.
The summary fields are:
  wl33w_l_leaf_removed=...
  wl33w_l_leaf_prune_rounds=...

Normal workflow
===============
verify_carpet.exe --process-wl33w-tree wl33w.tree --max-total-ply 33 --proof-after

Stage 1 creates wl33w_bw:
  For every L node, keep only one actual W child: the W with the smallest total_ply_before.
  Ties are resolved by symmetry canonical key, then node id.

Stage 2 creates wl33w_bw_wl:
  Repeated local pair pruning after bw.
  It removes bad L + selected W pairs and bad over-budget W -> L edges.
  It does not remove parent W because of a bad child L.

Stage 3 creates proof:
  Proof runs on wl33w_bw_wl.tree with actual parent -> actual child edges only.
  Strict total budget is still enforced during proof.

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
