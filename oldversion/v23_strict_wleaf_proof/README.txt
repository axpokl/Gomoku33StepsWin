Gomoku33StepsWin task1 v23 strict W-leaf proof

Files:
  verify_carpet.c    full tree builder / raw tree exporter
  build_wproof.c     strict proof-tree builder from tree.g33
  make.bat           builds verify_carpet.exe and build_wproof.exe
  run.bat            runs either build_proof or export_tree mode
  README.txt         this file

Build:
  make.bat

Default run:
  run.bat

Default MODE in run.bat:
  MODE=build_proof

Outputs in build_proof mode:
  tree_proof_wleaf.g33
  nodes_proof_wleaf.csv
  summary_proof_wleaf.txt
  error_proof_wleaf.csv  only if real validation errors occur

Optional raw tree export:
  Edit run.bat:
    set MODE=export_tree
  Then run.bat outputs:
    nodes_tree_g33.csv
    edges_tree_g33.csv
    summary_tree_export.txt

Strict proof rules in v23:
  1. The source is the complete original tree.g33.
  2. Meaningful proof nodes only:
       - W node: side=w and original label=w. This means black just moved and this node is an original W node.
       - L node: side=b and original label=l. This means white just moved and this node is an original L node.
  3. Nodes with label (none), (null), or reverse direction labels are ignored completely.
       They cannot be final leaves and cannot be internal proof nodes.
  4. Final proof leaves must all be W nodes: side=w,label=w.
  5. L leaves are not output. If an L child has no direct W continuation in the source tree, it is ignored and the upper W node may become a final W leaf.
  6. At a W node, all direct L children that have direct W continuations are required and must be proven.
  7. At an L node, black chooses exactly one direct W child. Non-W children are not candidates.
  8. Black's choice is globally optimized by opt_score:
       opt_score = max original depth among all final W leaves in that selected proof subtree, including the selected W child itself.
     Tie breakers:
       a. smaller direct W original depth
       b. shorter reconstructed proof depth
       c. smaller coordinate order
  9. After extraction, the proof tree is recomputed from final W leaves back to the root.
 10. Success requires:
       root_verified=yes
       final_bad_leaf_count=0
       proof_recalc_fail_count=0
       selection_audit_errors=0
       errors=0
       result=ok
