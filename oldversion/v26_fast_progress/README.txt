Gomoku33StepsWin task1 v26 - value-based symmetric proof builder

Files
-----
verify_carpet.c
  Existing tree builder/exporter. It can export tree.g33 exactly to:
    nodes_tree_g33.csv
    edges_tree_g33.csv
    summary_tree_export.txt

build_wproof.c
  Builds a W-leaf proof tree from tree.g33 using value-based W/L rules and
  symmetry-aware child lookup. v26 keeps the value-based rules and fixes the previous slow symmetric lookup.
  It generates symmetric children by reusing existing tree.g33 edges from
  symmetric parent positions, instead of trying 225 empty points times 8 full
  transforms for every node. It also prints progress during key-map building,
  direct-W scanning, proof DP, extraction, recomputation, and output writing.

make.bat
  Builds verify_carpet.exe and build_wproof.exe. The script fails if gcc emits
  warnings.

run.bat
  MODE=build_proof by default.
  Change MODE=export_tree to export tree.g33 to CSV.

Value rules
-----------
The proof builder no longer uses depth as the W/L step count.

For side=w nodes, black has just moved. A black win W node is:
  value <= -10000

For side=b nodes, white has just moved. A black loss / white defense L node is:
  value >= 10000

Finite mate step count:
  mate_steps = 30001 - abs(value)

W* / L*:
  value == -10000 -> W*; treated as a valid W but with infinite score.
  value ==  10000 -> L*.

Selection rule
--------------
All W nodes count, including W*. When black chooses among W continuations,
finite W wins are always preferred over W*. W* is chosen only if no finite W
candidate exists.

Tie order:
  1. smaller subtree opt_mate_score
  2. smaller direct W mate_steps
  3. smaller proof calc_depth
  4. stable coordinate order

Symmetry
--------
The proof builder builds a key map for all nodes in tree.g33. For each source
node, it finds all symmetric parent positions that already exist in tree.g33,
then maps their stored edges back to the current orientation. This uses all 8
board symmetries: identity, 3 rotations, and 4 reflections. It covers the
single-axis case such as G7-H8-I9 and also later rotated/reflected positions.

Outputs in build_proof mode
---------------------------
tree_proof_wleaf.g33
nodes_proof_wleaf.csv
summary_proof_wleaf.txt
error_proof_wleaf.csv   only if errors exist

Important CSV columns
---------------------
value_display: W43, W*, L66, etc. derived from value.
mate_steps: finite mate steps; -1 means W* / L* / infinite.
opt_score: subtree worst finite/infinite mate score used for selection.
actual_key: key of the transformed actual proof-tree position.
source_key: matched source key inside tree.g33.

Recommended flow
----------------
1. Keep existing rapfi_with_depth.csv and tree.g33. They do not need rebuild merely
   because depth was misunderstood; tree.g33 already stores value.
2. Run make.bat.
3. Run run.bat with MODE=build_proof.
   PROGRESS_SEC controls console progress interval; default is 5 seconds.
4. Check summary_proof_wleaf.txt and nodes_proof_wleaf.csv.
