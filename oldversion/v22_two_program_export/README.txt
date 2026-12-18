Gomoku33StepsWin task1 v22 two-program clean version

Files:
  verify_carpet.c   Build/load/export full tree. Also supports old analysis options.
  build_wproof.c    Build W-leaf proof tree from full tree.g33.
  make.bat          Builds verify_carpet.exe and build_wproof.exe.
  run.bat           Default mode exports tree.g33 to raw CSV.
  README.txt        This file.

Main cleanup rule:
  No error CSV is created by default. If a program aborts, it prints a fatal message.
  build_wproof.exe still supports --errors FILE, but run.bat does not use it unless needed later.

Recommended first step: verify tree.g33 content
  1. Put tree.g33 in this folder.
  2. Run make.bat.
  3. Run run.bat with MODE=export_tree.

Output files in export_tree mode:
  nodes_tree_g33.csv      Raw node table from tree.g33.
  edges_tree_g33.csv      Raw edge table from tree.g33.
  summary_tree_export.txt Summary; name starts with summary_.
  tree_g33_export.g33     Re-saved copy of loaded tree.g33. It should match the loaded tree content.

Important: raw export does not recompute proof marks.
  The CSV fields are taken from the binary tree as loaded.
  It uses --export-tree-raw and --no-recompute.
  Therefore side=w is output only as side, and orig_label is the real original label.

Manual export command:
  verify_carpet.exe --load-treebin tree.g33 nodes_tree_g33.csv NUL summary_tree_export.txt --export-tree-raw --export-tree-edges edges_tree_g33.csv --no-recompute --no-error --no-tree --save-treebin tree_g33_export.g33

Useful checks:
  Search nodes_tree_g33.csv for:
    f-15-15-e8h8-g7-w
  It should show the real orig_label/orig_value/orig_depth stored in tree.g33.

  Search edges_tree_g33.csv for:
    f-15-15-e8h8-g7-w
  Inspect rows where it appears as parent_key. This tells you whether h8 g7 e8 has child branches in tree.g33.

Build proof tree later:
  Edit run.bat:
    set MODE=build_proof
  Then run run.bat.

Output files in build_proof mode:
  tree_proof_wleaf.g33
  nodes_proof_wleaf.csv
  summary_proof_wleaf.txt

If tree.g33 is missing:
  run.bat can build it from rapfi_with_depth.csv or rapfi_with_depth.txt.
  Set FORCE_REBUILD_TREE=1 to force rebuild.
