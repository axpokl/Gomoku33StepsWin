Gomoku33StepsWin task1 v27 - value-first symmetric-compressed proof builder

Files
-----
verify_carpet.c
  Existing tree builder/exporter. It can export tree.g33 exactly to:
    nodes_tree_g33.csv
    edges_tree_g33.csv
    summary_tree_export.txt

build_wproof.c
  Builds a W-leaf proof tree from tree.g33 using value-based W/L rules,
  symmetry-aware child lookup, and symmetry-compressed proof extraction.

make.bat
  Builds verify_carpet.exe and build_wproof.exe. The script fails if gcc emits
  warnings.

run.bat
  MODE=build_proof by default.
  Change MODE=export_tree to export tree.g33 to CSV.

Value rules
-----------
The proof builder does not use depth as the W/L step count.

For side=w nodes, black has just moved. A black win W node is:
  value <= -10000

For side=b nodes, white has just moved. A black loss / white defense L node is:
  value >= 10000

Finite mate step count:
  mate_steps = 30001 - abs(value)

W* / L*:
  value == -10000 -> W*; treated as a valid W but with infinite score.
  value ==  10000 -> L*.

Selection rule changed in v27
-----------------------------
Black choice among W continuations now uses DIRECT value-derived mate first:
  1. smaller direct W mate_steps
  2. smaller subtree opt_mate_score
  3. smaller proof calc_depth
  4. stable coordinate order

This fixes cases like choosing W43 while a direct W31 continuation exists.
W* has infinite direct mate_steps, so it is selected only if no finite proven W
candidate exists. The summary reports:
  selected_finite_w_count
  selected_wstar_count
  wstar_selection_violation_count

wstar_selection_violation_count must be 0.

Symmetry compression changed in v27
-----------------------------------
The builder still tries all 8 board symmetries for lookup: identity, rotations,
and reflections. During proof extraction, W-node white replies that map to the
same source-tree child are emitted only once. This removes duplicated symmetric
branches such as h8 g7 ... and h8 i7 ... when they are the same proof modulo
symmetry.

The summary reports:
  symmetry_compressed_l_children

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
opt_score: subtree worst finite/infinite mate score used after direct mate tie.
actual_key: key of the transformed actual proof-tree position.
source_key: matched source key inside tree.g33.

Recommended flow
----------------
1. Keep existing rapfi_with_depth.csv and tree.g33.
2. Run make.bat.
3. Run run.bat with MODE=build_proof.
4. Check summary_proof_wleaf.txt and nodes_proof_wleaf.csv.
