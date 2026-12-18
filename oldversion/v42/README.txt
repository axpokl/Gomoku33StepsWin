Gomoku33StepsWin task1 v42 - repair over-parent L proof cutoff

Purpose
=======
This version keeps the v41 actual-edge proof fix and repairs an additional proof cutoff.

Main fixes
==========
1. Proof no longer mixes children from symmetry classes.
   v40 could use a child belonging to a symmetric representative of another actual parent,
   which produced impossible chains such as positions that were not one-move continuations.

   v41 proof follows actual parent -> actual child edges only.
   Symmetry/rotation is still allowed in the earlier CSV expansion stage, but after wl33w.tree
   is built, proof never attaches a child to the wrong actual parent through a symmetry class.

2. L-node attack choice is fixed as:
   choose the W child with the smallest total_ply_before.
   If the fastest W cannot be verified, the L node fails/gets ignored according to the leaf-ignore rule;
   proof does NOT fall back to a slower W attack.

3. The soft leaf-ignore rule from v40 is kept:
   if an L node has no acceptable W child within its own total budget, it is marked as ignored
   instead of immediately failing the parent W. This is for cases where the database missed a faster W.
   These are reported in proof_failures.csv with fail_code 30 or 31.

4. v42 repair: W-node proof no longer fails immediately only because an L child has
   child_L_total > parent_W_total.
   The old v41 logic stopped before visiting that L child, so a valid W response such as
   h8 e5 i9 f3 i8 c5 f8 could be missed even when it existed in wl33w.csv and was
   connected by an actual edge.

   v42 records these cases as:
     proof_child_l_total_gt_parent_w_total
     proof_over_parent_l_repaired
     proof_strict_parent_total_budget=0

   If the over-parent L child is actually not provable, the W node still fails.

Modes
=====
A. Recommended if you have wl33w_filter.csv:
   verify_carpet.exe --rebuild-wl33w-only wl33w_filter.csv --max-total-ply 33 --proof-after

   This rebuilds only the wl33w series:
     wl33w.tree
     wl33w.csv
     wl33w_edges.csv
   Then it runs proof and writes:
     proof.tree
     proof.csv
     proof_edges.csv
     proof_failures.csv
     summary_proof.txt

B. If you only have wl33w.tree:
   verify_carpet.exe --proof-only wl33w.tree --max-total-ply 33

Batch files
===========
run.bat:
  If wl33w_filter.csv exists, rebuilds wl33w.tree and proofs.
  Otherwise, if wl33w.tree exists, runs proof-only.

run_rebuild_wl33w.bat:
  Always rebuilds from wl33w_filter.csv and then proofs.

run_proof_only.bat:
  Always reuses existing wl33w.tree and only proofs.

Notes
=====
The proof logic uses:
  total_ply_before = (ply - 1) + (30001 - abs(value))
Depth is not used for the 33-step proof condition.

summary_proof.txt should show:
  proof_candidate_mode=actual_edges_only_no_symmetry_class_mixing
  proof_sym_candidate_edges=0
  proof_strict_parent_total_budget=0

This is expected in v42.
