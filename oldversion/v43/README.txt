Gomoku33StepsWin task1 v43 - iterative wl33w pruning before proof

Purpose
=======
This version continues from v42.

v42 fixed the earlier proof-side problem where a W node failed immediately when an L child had a larger total_ply_before. That allowed the proof to enter the L child and select a valid W response such as:
  h8 e5 i9 f3 i8 c5 f8

v43 adds a separate pruning stage before proof. The goal is to process wl33w.tree in visible rounds instead of jumping directly from wl33w.tree to proof.tree.

Main changes
============
1. make.bat now calls run.bat automatically after a clean build.
   - make.bat still fails if gcc reports warnings or errors.
   - run.bat uses make.bat --no-run only when verify_carpet.exe is missing, so it does not recurse.

2. run.bat now reuses wl33w.tree if it already exists.
   - If wl33w.tree exists, v43 does NOT rebuild it from wl33w_filter.csv.
   - If wl33w.tree is missing but wl33w_filter.csv exists, it rebuilds wl33w.tree once, then prunes.

3. New pruning mode:
   verify_carpet.exe --prune-wl33w-tree wl33w.tree --max-total-ply 33 --proof-after

   The pruning rule is conservative:
   - For an L node, find the current fastest W child.
   - If that W child is a W leaf and W_total > L_total, remove that W leaf and the L node.
   - Repeat until stable.
   - If the W leaf is also used by another active L parent not removed in the same round, keep the W node to avoid over-pruning transposed positions.

Outputs
=======
Pruning outputs:
  wl33w_pruned_round_000.tree/csv/edges
  wl33w_pruned_round_001.tree/csv/edges
  ...
  wl33w_pruned.tree
  wl33w_pruned.csv
  wl33w_pruned_edges.csv
  summary_prune_wl33w.txt

Proof outputs after pruning:
  proof.tree
  proof.csv
  proof_edges.csv
  proof_failures.csv
  summary_proof.txt

Recommended usage
=================
A. Normal use:
   make.bat

   After a clean build, make.bat automatically runs run.bat.

B. Run without rebuilding if verify_carpet.exe already exists:
   run.bat

C. Manual pruning + proof:
   verify_carpet.exe --prune-wl33w-tree wl33w.tree --max-total-ply 33 --proof-after

D. Proof only on a tree:
   verify_carpet.exe --proof-only wl33w_pruned.tree --max-total-ply 33

Notes
=====
The proof logic still uses:
  total_ply_before = (ply - 1) + (30001 - abs(value))
Depth is not used for the 33-step proof condition.

Proof still follows actual parent -> actual child edges only:
  proof_candidate_mode=actual_edges_only_no_symmetry_class_mixing
  proof_sym_candidate_edges=0

v43 is intended to make manual verification easier. The intermediate wl33w_pruned_round_*.tree files show what is deleted before the final proof tree is generated.
