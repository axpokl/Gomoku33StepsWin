Gomoku33StepsWin task1 v31 - H8/WL/WL33W/WL33WS/proof pipeline

Purpose
-------
This version keeps the cleaned two-C-file layout:
  verify_carpet.c  - main pipeline
  build_wproof.c   - compatibility stub only

Input
-----
Place rapfi_with_depth.csv in the same folder. Expected header:
  index,key,label,value,depth,bound,text

Run
---
  make.bat
  run.bat

Or manually:
  verify_carpet.exe rapfi_with_depth.csv --max-total-ply 33

Outputs
-------
Base H8 tree:
  h8.tree
  h8.csv
  h8_edges.csv

WL tree, preserving W*, L*, finite W, finite L:
  wl.tree
  wl.csv
  wl_edges.csv

WL33 tree, removing W*/L* and finite W/L whose total_ply_before > 33:
  wl33.tree
  wl33.csv
  wl33_edges.csv

WL33W tree, removing L leaves from wl33.tree:
  wl33w.tree
  wl33w.csv
  wl33w_edges.csv

WL33WS tree, removing duplicate positions under exact equality and 8 board symmetries:
  wl33ws.tree
  wl33ws.csv
  wl33ws_edges.csv

Proof output from wl33ws:
  proof.tree
  proof.csv
  proof_edges.csv

Summaries:
  summary_h8_pipeline.txt
  summary_proof.txt

Important rules
---------------
1. No depth is used to decide 33 steps.
2. finite mate steps are calculated from value:
     mate_steps = 30001 - abs(value)
3. total ply is calculated as:
     total_ply_before = (ply - 1) + mate_steps
4. W*/L* are exactly value = -10000 / +10000 and are removed from wl33.
5. wl33w removes L leaves iteratively.
6. wl33ws compresses duplicate positions by canonicalizing over all 8 rotations/reflections.
7. Proof candidate generation uses symmetry classes: when a representative node is proved, outgoing children of all exact/symmetric members of that class are considered.

Proof rules implemented
-----------------------
W-like node:
  - Check all existing L children in the symmetry class.
  - Each L child must be proved.
  - Each L child total_ply_before must be <= parent W total_ply_before.
  - A W node with no existing L children is treated as an initially proved W leaf.

L-like node:
  - Consider all existing W children in the symmetry class.
  - Select the W with smallest total_ply_before.
  - If multiple W have the same total, choose the one with smaller proved subtree size.
  - If still tied, choose the direct non-symmetry branch before a symmetry-derived branch.
  - For finite L, selected W total must equal L total.

Notes
-----
The user text had one contradictory inequality for W-vs-L totals. This code implements the earlier explicit rule and the game-distance-consistent rule:
  child L total <= parent W total
The summary reports any violation as proof_child_l_total_gt_parent_w_total.

Progress
--------
The program prints stage progress and proof progress to stderr/console during execution.
