Gomoku33StepsWin task1 v52 - proof post-processing and single-star default trees

Purpose
=======
This step starts from an existing strict proof.tree.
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

Default-branch rule in v52
==========================
For each W node:
  1. Inspect all existing L children under this W.
  2. For every L, read the selected black W response after that L.
  3. Temporarily omit the white L move and apply only the selected black response.
  4. Group L branches by that default position.
     - proof_def uses actual-board grouping, so it does not force all symmetric actual moves into one displayed move.
     - proof_pu_def runs after proof_pu, so symmetry/rotation has already been merged.
  5. The largest group becomes one default branch.
  6. The default white move is encoded as move = -1 in the .tree file and displayed as * in CSV paths.
  7. Non-default L branches remain explicit exception branches.
  8. Exception branches continue to be analyzed at later W nodes.
  9. A single output path may contain at most one *.

Important notes
===============
proof_def.tree, proof_pu_def.tree, and proof_def_pu.tree are strategy-compression trees.
They are not a replacement for the original strict actual-edge proof.tree.
The * node is a synthetic default-white node, not a legal board move.

This package intentionally does not include verify_carpet.c or build_wproof.c because this step only post-processes proof.tree.

v52 fixes
=========
- Rebuilds default trees as state graphs so each output path has at most one *.
- proof_def preserves actual default moves from the original proof, so root H8 is not displayed as if every branch were literally G7.
- Exception branches are still analyzed at their later W nodes, so * is not restricted to the second move only.
- proof_pu_def is still produced from proof_pu, where symmetry/rotation has already been merged.


V53 修正：
- proof_def_pu 现在严格表示 proof -> proof_def -> PU。
- 它从非 PU 的 proof_def 实际输出树去除对称/旋转，不再强制复用 proof_pu_def。
- proof_pu_def 仍表示 proof -> proof_pu -> def。
- 两者可以不同；proof_def_pu 应保留 proof_def 中实际默认分支后再做 PU。
