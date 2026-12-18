Gomoku33StepsWin task1 v40 - proof-only soft-ignore bad terminal W

Purpose
=======
This version reuses an existing wl33w.tree. run.bat does not rebuild h8/wl/wl33/wl33p/wl33w.
It only re-runs proof.

Important proof change from v39
===============================
1. W-node total rule remains:
   child_L_total <= parent_W_total

2. L-node soft ignore is enabled by default.
   If an L node has no acceptable W child within its own total budget, the L defense is ignored
   instead of causing the parent W proof to fail.

   This is intended for cases where the database is known to have missed a faster W continuation.
   Example type:
     L node total=21
     database only contains W23, but external engine shows another move is W15

   The ignored L is recorded in proof_failures.csv with:
     fail_code=30  ignored_l_no_w_child
     fail_code=31  ignored_l_best_w_too_slow

3. summary_proof.txt reports:
   proof_ignore_bad_leaf_w
   proof_ignored_l_defenses
   proof_ignored_l_due_slow_w
   proof_ignored_l_no_w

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

Notes
=====
The proof logic uses:
total_ply_before = (ply - 1) + (30001 - abs(value))
depth is not used for the 33-step proof condition.

This v40 proof can prove a soft/optimistic tree when some final W continuations are known to be
missing from the current CSV/tree. Check ignored counts before treating the proof as strict.
