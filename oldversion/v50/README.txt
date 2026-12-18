Gomoku33StepsWin task1 v50 - proof post-processing and default-branch trees

Purpose
=======
This v50 step starts from an existing strict proof.tree.
It does NOT rebuild wl33w, wl33w_bw, wl33w_bw_wl, or proof.

Inputs
======
Required:
  proof.tree
  proof_unique.c

Build and run
=============
Run:
  make.bat

make.bat compiles:
  proof_unique.exe

If compilation has no warning/error, make.bat automatically calls run.bat.

run.bat requires existing proof.tree and then runs:
  proof_unique.exe proof.tree

Outputs
=======
1. Symmetry/rotation deduplication from proof:
  proof_pu.tree
  proof_pu.csv
  proof_pu_edges.csv
  proof_pu_map.csv
  summary_proof_pu.txt

2. Default-branch tree from proof:
  proof_def.tree
  proof_def.csv
  proof_def_edges.csv
  summary_proof_def.txt

3. Default-branch tree from proof_pu:
  proof_pu_def.tree
  proof_pu_def.csv
  proof_pu_def_edges.csv
  summary_proof_pu_def.txt

4. Symmetry/rotation deduplication after default-branch compression:
  proof_def_pu.tree
  proof_def_pu.csv
  proof_def_pu_edges.csv
  summary_proof_def_pu.txt

5. Auxiliary strategy statistics:
  proof_def_rules.csv
  proof_def_rules_edges.csv
  summary_proof_def_rules.txt
  proof_pu_def_rules.csv
  proof_pu_def_rules_edges.csv
  summary_proof_pu_def_rules.txt

Default-branch rule
===================
For each W node:
  1. Inspect all existing L children under this W.
  2. For every L, read the selected black W response after that L.
  3. Temporarily omit the white L move, apply only the black response, and compute the 8-way symmetry canonical position.
  4. Group L branches by this canonical default position.
  5. The largest group becomes one default branch.
  6. The default white move is encoded as move = -1 in the .tree file and displayed as * in CSV paths.
  7. Non-default L branches remain as explicit exception branches.

Important notes
===============
proof_def.tree and proof_pu_def.tree are strategy-compression trees.
They are not a replacement for the original strict actual-edge proof.tree.
The * node is a synthetic default-white node, not a legal board move.

This package intentionally does not include verify_carpet.c or build_wproof.c because this step only post-processes proof.tree.


v50 fix
=======
proof_def_pu is now generated from the reachable proof_def output graph, not from the unpruned temporary internal graph. Its source_nodes/source_edges should therefore match the actual proof_def output scale, not the original proof graph plus unreachable nodes.
