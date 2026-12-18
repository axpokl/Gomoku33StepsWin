Gomoku33StepsWin v21 raw tree exporter

Purpose:
  Export tree.g33 directly to CSV so that the stored keys, labels, depths, node links,
  and transpose edges can be inspected without generating proof trees.

Files:
  export_tree.c  standalone exporter source
  make.bat       builds export_tree.exe
  run.bat        exports tree.g33
  README.txt     this file

Run:
  make.bat
  run.bat

Outputs:
  nodes_tree_g33.csv       one row per tree node
  edges_tree_g33.csv       one row per tree edge, including transpose edges
  summary_tree_export.txt  summary, always starts with summary_

No error CSV is generated. If the tree file is invalid, the program prints a fatal error
and exits.

Important columns:
  nodes_tree_g33.csv:
    tree_id,parent,move,move_side,ply,side,path,key,orig_label,orig_value,orig_depth,orig_bound,...

  edges_tree_g33.csv:
    edge_id,parent,child,move,is_transpose,parent_path,edge_path,parent_key,child_key,child_label,...

Use nodes_tree_g33.csv to check exact position keys, for example:
  f-15-15-e8h8-g7-w

Use edges_tree_g33.csv to check whether a branch exists by edge path, especially when
transpose edges are involved.
