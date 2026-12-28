Gomoku33StepsWin v17 rebuild W-leaf proof from tree35_wl.g33

This is a diagnostic/rebuild script. It does NOT reuse tree35_proof.g33/proof_wleaf.g33.
It rebuilds the W-leaf proof from tree35_wl.g33 and validates every final leaf against original tree.g33.

Run:
  python rebuild_wleaf_proof.py tree.g33 tree35_wl.g33 proof_wleaf_v17_nodes.csv proof_wleaf_v17_summary.txt proof_wleaf_v17_errors.csv

Main fixes compared with v16:
  1. Rebuilds from tree35_wl.g33, not from the already-minimized tree35_proof.g33.
  2. Uses edge-based DFS paths in CSV, so transpose edges do not corrupt path display.
  3. At L nodes, black chooses the verified W child with the smallest original_depth first.
  4. L leaves are omitted. Their parent W node can become a final W leaf.
  5. Every final leaf is checked in original tree.g33 and must be label W.
