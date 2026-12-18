Gomoku33StepsWin task1 v48 - strict proof + proof_pu unique-position compression

Purpose
=======
This version keeps the v47 strict proof logic and adds a separate proof_unique.exe tool.

v47 status kept in v48
======================
The strict proof still uses:
  W -> L: every child L total must be <= parent W total.
  L -> W: the selected W total must be <= parent L total.
  L nodes choose only the minimum-total W.
  W nodes must verify all existing L defenses.
  Proof uses actual parent -> actual child edges only.

For a strict pass, summary_proof.txt should show:
  proof_root_ok=1
  proof_failures=0
  proof_ignored_l_defenses=0
  proof_child_l_total_gt_parent_w_total=0
  proof_l_min_w_total_gt_l_total=0
  proof_over_parent_l_repaired=0
  proof_over_l_w_repaired=0

New in v48: proof_pu
====================
After proof.tree is generated, run.bat calls:
  proof_unique.exe proof.tree

proof_unique.exe checks and merges:
  1. exact duplicate positions: same black stones, same white stones, same side-to-move marker;
  2. symmetry duplicate positions: same position after one of the 8 board symmetries.

It keeps one representative for each symmetry-canonical position and writes:
  proof_pu.tree
  proof_pu.csv
  proof_pu_edges.csv
  proof_pu_map.csv
  summary_proof_pu.txt

proof_pu_map.csv maps every original proof node to its proof_pu representative.
summary_proof_pu.txt reports exact duplicate count, symmetry duplicate count, and final proof_pu size.

Normal workflow
===============
A. Normal use:
   make.bat

B. Run without rebuilding if executables already exist:
   run.bat

C. Manual proof_pu only, after proof.tree exists:
   proof_unique.exe proof.tree

Output interpretation
=====================
summary_proof.txt tells whether proof and wl33w_bw_wl have the same node/edge count.
For v47/v48 strict pass, the expected result was:
  graph_nodes_total=61267
  graph_edges_total=63396
  proof_nodes=61267
  proof_edges=63396

If proof_nodes equals graph_nodes_total and proof_edges equals graph_edges_total, proof.tree covers all nodes and edges in wl33w_bw_wl.tree.

proof_pu is a compressed proof graph/tree file by unique board position. It is not intended to replace the original actual-edge proof when checking every original branch; it is for removing repeated exact/symmetric positions after strict proof has passed.
