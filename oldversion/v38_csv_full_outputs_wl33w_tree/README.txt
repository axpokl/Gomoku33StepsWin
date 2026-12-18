Gomoku33StepsWin task1 v38 - CSV filters from H8, build only final wl33w tree

Purpose
- v37 only produced wl33.csv and wl33p.csv before the heavier filtering/tree stage.
- v38 keeps the speed-oriented pipeline but restores the full logical output chain from H8:
  1) Read rapfi_with_depth.csv.
  2) Export h8.csv and wl.csv by CSV-only filtering, no tree construction.
  3) Build wl33.csv by strict finite <= MAX_TOTAL_PLY filtering plus 8-way symmetry expansion.
  4) Build wl33p.csv by removing reverse proof-direction nodes.
  5) Build wl33w_filter.csv by removing L nodes with no valid W child, using child-to-parent hash lookup.
  6) Build wl33ws.csv as a CSV-only exact/symmetry representative set.
  7) Only then build wl33w.tree / wl33w.csv / wl33w_edges.csv.
  8) Run proof on the reachable wl33w tree.

Outputs
- h8.csv                CSV-only source rows whose black stones contain H8.
- wl.csv                CSV-only H8 source rows with abs(value) >= 10000.
- wl33.csv              CSV-only finite W/L, total <= MAX_TOTAL_PLY, symmetry-expanded.
- wl33p.csv             CSV-only black-proof-direction subset.
- wl33w_filter.csv      CSV-only subset after L-leaf removal, before tree reachability.
- wl33ws.csv            CSV-only exact/symmetry representatives from wl33w_filter; no tree is written for this stage.
- wl33w.tree            Final tree built only from wl33w_filter nodes.
- wl33w.csv             Reachable nodes from H8 inside wl33w.tree.
- wl33w_edges.csv       Reachable edges inside wl33w.tree.
- proof.tree / proof.csv / proof_edges.csv
- summary_h8_pipeline.txt / summary_proof.txt

Skipped intentionally
- h8.tree / wl.tree / wl33.tree / wl33p.tree / wl33ws.tree are not generated.
- h8.csv and wl.csv are CSV filter outputs, not tree exports.

wl33 rule
- A row is eligible only if abs(value) > 10000 and total_ply_before <= MAX_TOTAL_PLY.
- W* and L* are removed.
- total_ply_before = (ply - 1) + (30001 - abs(value)).
- depth is not used for the 33-ply rule.
- No ancestor node with total > MAX_TOTAL_PLY is allowed.

Symmetry handling
- h8.csv and wl.csv are direct source-row filters.
- wl33.csv expands every eligible source row through all 8 board symmetries.
- This lets a source row such as f-15-15-g7h8-k11-w appear as actual H8-oriented nodes such as h8 e5 i9.
- wl33ws.csv is a CSV-only representative set after exact/symmetry canonical grouping.

Proof-direction filtering
- side=w keeps finite W, because black just moved.
- side=b keeps finite L, because white just moved.
- Reverse finite nodes are removed before L-leaf filtering.

L-leaf filtering
- An L node survives only if it has at least one valid finite W child in the wl33p set.
- This is done by child-to-parent hash lookup over CSV-filtered nodes, before any tree edges are built.

Tree build
- Only wl33w.tree is built.
- Edges are generated child-to-parent by removing the last stone, not by enumerating all 225 possible moves from every node.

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
