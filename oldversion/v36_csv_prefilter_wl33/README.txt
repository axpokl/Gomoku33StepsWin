Gomoku33StepsWin task1 v36 - CSV prefilter, then build strict wl33 graph

Purpose
- v35 built a full symmetry-backed H8 graph first, which can be slow.
- v36 changes the pipeline: read rapfi_with_depth.csv, filter finite W/L records whose total budget is <= MAX_TOTAL_PLY, expand those records through 8 symmetries, then build the graph only at wl33.
- This avoids constructing the huge H8/WL trees before wl33.

Outputs
- wl33.tree / wl33.csv / wl33_edges.csv
- wl33p.tree / wl33p.csv / wl33p_edges.csv
- wl33w.tree / wl33w.csv / wl33w_edges.csv
- proof.tree / proof.csv / proof_edges.csv
- summary_h8_pipeline.txt / summary_proof.txt

Skipped intentionally
- h8.tree / h8.csv / h8_edges.csv are not generated in v36.
- wl.tree / wl.csv / wl_edges.csv are not generated in v36.

wl33 rule
- A source row is eligible only if abs(value) > 10000 and total_ply_before <= MAX_TOTAL_PLY.
- W* and L* are removed.
- total_ply_before = (ply - 1) + (30001 - abs(value)).
- depth is not used for the 33-ply rule.
- No ancestor node with total > MAX_TOTAL_PLY is allowed in wl33.

Symmetry handling
- For every eligible source row whose black stones contain H8, v36 generates all 8 board symmetries as actual H8-oriented positions.
- This means a row such as f-15-15-g7h8-k11-w can enter the graph as actual h8 e5 i9, h8 k11 g7, and equivalent symmetric forms.
- Parent linkage is then built inside the strict wl33 node set. Parent lookup no longer fails simply because the exact-orientation parent was not in the source CSV.

Post-wl33 stages
- wl33p removes reverse proof-direction nodes:
  side=w keeps finite W; side=b keeps finite L.
- wl33w iteratively removes L leaves.
- proof is run from H8 on wl33w.

Build and run
1. Put these files next to rapfi_with_depth.csv.
2. Run make.bat.
3. Run run.bat.

Notes
- make.bat deletes build.tmp on clean builds and keeps build.log only if warnings/errors are produced.
- run.bat ends with pause.
