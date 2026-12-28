Gomoku33StepsWin task1 v45 - staged trees + L-proof no early ignore

Purpose
=======
This version keeps the staged tree-processing workflow from v44 and fixes the proof logic for L nodes.
It does not jump directly from wl33w.tree to proof.tree.

Main changes
============
1. Proof L-node fix.
   - L nodes still choose only the best W branch: smallest total_ply_before.
   - If the best W total is larger than the L total, v45 no longer marks the L as ignored immediately.
   - It first proves that selected W subtree.
   - This matters because every W branch must still verify all existing L defenses.
   - If the over-budget selected W proves, the case is counted as proof_over_l_w_repaired.
   - If the selected W fails, proof still does not fall back to a slower W.

2. make.bat still calls run.bat automatically after a clean build.
   - make.bat fails if gcc reports warnings or errors.
   - run.bat uses make.bat --no-run only when verify_carpet.exe is missing, so it does not recurse.

3. run.bat reuses wl33w.tree if it already exists.
   - If wl33w.tree exists, v44 does NOT rebuild it from wl33w_filter.csv.
   - If wl33w.tree is missing but wl33w_filter.csv exists, it rebuilds wl33w.tree once, then processes it.

4. Staged mode:
   verify_carpet.exe --process-wl33w-tree wl33w.tree --max-total-ply 33 --proof-after

   Stage 1 creates wl33w_bw:
   - Traverse the whole wl33w tree.
   - For every active L node, examine its actual W children.
   - Keep only one W branch: the W child with the smallest total_ply_before.
   - If totals tie, use the symmetry canonical key as a stable tie-break, then node id.
   - Remove all other W edges from that L node.
   - This is edge-level pruning, so a transposed W node can still remain for another L parent that selected it.

   Stage 2 creates wl33w_bw_wl:
   - On wl33w_bw, repeatedly find W leaf nodes selected by an L parent.
   - If W_total > L_total, remove that L node.
   - Remove the W leaf only when no remaining active L parent still uses it.
   - Recompute reachability and primary paths after each round.

   Stage 3 proofs the final wl33w_bw_wl.tree when --proof-after is used.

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

   After a clean build, make.bat automatically runs run.bat.

B. Run without rebuilding if verify_carpet.exe already exists:
   run.bat

C. Manual staged processing + proof:
   verify_carpet.exe --process-wl33w-tree wl33w.tree --max-total-ply 33 --proof-after

D. Proof only on a processed tree:
   verify_carpet.exe --proof-only wl33w_bw_wl.tree --max-total-ply 33

Notes
=====
The proof logic still uses:
  total_ply_before = (ply - 1) + (30001 - abs(value))
Depth is not used for the 33-step proof condition.

Proof still follows actual parent -> actual child edges only:
  proof_candidate_mode=actual_edges_only_no_symmetry_class_mixing
  proof_sym_candidate_edges=0

v45 is intended for manual verification. The explicit wl33w_bw and wl33w_bw_wl trees make it easier to inspect where black's fastest W branch is selected and where over-budget leaf branches are removed. The proof stage now avoids early soft-ignore on L nodes whose selected W is over the L budget; it proves the selected W subtree first.


New summary field in v45
========================
summary_proof.txt now includes:
  proof_over_l_w_repaired

This counts L nodes where the selected fastest W had W_total > L_total, but the selected W subtree was still proved through actual edges.
