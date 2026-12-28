Gomoku33StepsWin task1 v22 fixed two-program version

Files:
  verify_carpet.c   Build/load/export full tree. Raw export is now built into this program.
  build_wproof.c    Build W-leaf proof tree from full tree.g33.
  make.bat          Builds verify_carpet.exe and build_wproof.exe.
  run.bat           Default mode exports tree.g33 to raw CSV.
  README.txt        This file.

No third export_tree.c is needed.

Default mode: export tree.g33
  run.bat has:
    set MODE=export_tree

Outputs:
  nodes_tree_g33.csv
  edges_tree_g33.csv
  summary_tree_export.txt

The raw export is intended to match tree.g33 content exactly:
  - no proof recompute
  - no pruning
  - no VCF/VCT
  - no relabeling
  - no error CSV by default
  - orig_label/orig_value/orig_depth/orig_bound are copied from TreeNode fields in tree.g33

Manual raw export command:
  verify_carpet.exe --load-treebin tree.g33 nodes_tree_g33.csv NUL summary_tree_export.txt --export-tree-raw --export-tree-edges edges_tree_g33.csv --no-recompute --no-error --no-tree

What to check now:
  Search nodes_tree_g33.csv for:
    f-15-15-e8h8-g7-w
  It should show the label/value/depth actually stored in tree.g33, e.g. orig_label=(none) if tree.g33 is correct.

  Search edges_tree_g33.csv for rows where parent_key is:
    f-15-15-e8h8-g7-w
  This shows whether h8 g7 e8 has child branches in tree.g33.

Proof mode:
  Edit run.bat:
    set MODE=build_proof
  Then run run.bat.

Outputs in proof mode:
  tree_proof_wleaf.g33
  nodes_proof_wleaf.csv
  summary_proof_wleaf.txt

If tree.g33 is missing:
  run.bat can build it from rapfi_with_depth.csv or rapfi_with_depth.txt.
  Set FORCE_REBUILD_TREE=1 to force rebuild.
