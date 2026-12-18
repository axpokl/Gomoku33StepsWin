Gomoku33StepsWin task1 v28 - finite-value symmetric proof builder

Main changes
------------
1. W* and L* are not used as proof nodes.
   Only finite value-derived W/L records are considered.

2. Finite W is accepted only when it fits the total-ply limit:
      total_ply_score = (current W-node ply - 1) + displayed_mate_steps
      displayed_mate_steps = 30001 - abs(value)
   Example: a W43 at ply 3 has total_ply_score = 2 + 43 = 45, so it cannot prove a 33-ply target.

3. Candidate generation now collects all symmetric and rotated black-kill candidates first,
   then filters by finite W and total_ply_score. It no longer deduplicates by actual move before selection,
   which could hide a stronger symmetric candidate.

4. Symmetric white replies in the proof extraction are compressed by canonical board key,
   not merely by source_tree_id. This removes duplicated rotated/reflected subproofs.

5. make.bat no longer leaves build.log when compilation is clean. It writes build.log only on warnings/errors.

6. run.bat ends with pause. Default MAX_PLY is 33. Change it to 35 if you intentionally want a 35-ply target.

Files
-----
verify_carpet.c
build_wproof.c
make.bat
run.bat
README.txt

Run
---
1. Put tree.g33 in the same folder.
2. Run make.bat.
3. Run run.bat.

Outputs
-------
tree_proof_wleaf.g33
nodes_proof_wleaf.csv
summary_proof_wleaf.txt
error_proof_wleaf.csv   only if errors exist

Important columns
-----------------
value_display       W31, W37, etc. derived from value. W* is no longer accepted as a proof node.
mate_steps          30001 - abs(value) for finite W/L.
total_ply_score     For W nodes: (ply - 1) + mate_steps. Must be <= MAX_PLY.
actual_key          The actual proof-tree board key after applying symmetry mapping.
source_key          The matched source key inside tree.g33.

Summary checks
--------------
result=ok
final_bad_leaf_count=0
proof_recalc_fail_count=0
selected_wstar_count=0
wstar_selection_violation_count=0
