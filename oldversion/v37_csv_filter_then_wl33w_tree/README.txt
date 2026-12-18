Gomoku33StepsWin task1 v37 - CSV filter first, build only wl33w tree

Purpose
- v36 still built a wl33 graph before deriving wl33p/wl33w.
- v37 changes the pipeline again for speed:
  1) Read rapfi_with_depth.csv.
  2) Filter wl33.csv directly from CSV rows, expanding every retained row through 8 board symmetries.
  3) Filter wl33p.csv directly from wl33.csv logic by removing reverse proof-direction nodes.
  4) Filter wl33w_filter.csv directly by removing L nodes that have no valid finite-W child in wl33p.
  5) Only then build wl33w.tree / wl33w.csv / wl33w_edges.csv from the wl33w_filter set.

Outputs
- wl33.csv              CSV-only filtered finite W/L, total <= MAX_TOTAL_PLY, symmetry-expanded.
- wl33p.csv             CSV-only black-proof-direction subset.
- wl33w_filter.csv      CSV-only subset after L-leaf removal, before tree reachability.
- wl33w.tree            Final tree built only from wl33w_filter nodes.
- wl33w.csv             Reachable nodes from H8 inside wl33w.tree.
- wl33w_edges.csv       Reachable edges inside wl33w.tree.
- proof.tree / proof.csv / proof_edges.csv
- summary_h8_pipeline.txt / summary_proof.txt

Skipped intentionally
- h8.tree / h8.csv / h8_edges.csv are not generated.
- wl.tree / wl.csv / wl_edges.csv are not generated.
- wl33.tree and wl33p.tree are not generated; only their CSV filter outputs are generated.

wl33 rule
- A row is eligible only if abs(value) > 10000 and total_ply_before <= MAX_TOTAL_PLY.
- W* and L* are removed.
- total_ply_before = (ply - 1) + (30001 - abs(value)).
- depth is not used for the 33-ply rule.
- No ancestor node with total > MAX_TOTAL_PLY is allowed.

Symmetry handling
- For every eligible source row whose black stones contain H8, v37 generates all 8 board symmetries.
- This lets a source row such as f-15-15-g7h8-k11-w appear as actual H8-oriented nodes such as h8 e5 i9.

Proof-direction filtering
- side=w keeps finite W, because black just moved.
- side=b keeps finite L, because white just moved.
- Reverse finite nodes are removed before L-leaf filtering.

L-leaf filtering
- An L node survives only if it has at least one valid finite W child in the wl33p set.
- This is done by hash lookup over CSV-filtered nodes, before any tree edges are built.

Proof rules
- W node: all existing L children must verify, and child_L_total < parent_W_total.
- L node: choose the W child with the smallest total; require chosen_W_total <= L_total.
- Ties: smaller proof_size first, then direct orientation before symmetry.

Build and run
1. Put these files next to rapfi_with_depth.csv.
2. Run make.bat.
3. Run run.bat.

Notes
- make.bat deletes build.tmp on clean builds and keeps build.log only if warnings/errors are produced.
- run.bat ends with pause.
