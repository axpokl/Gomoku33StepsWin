Gomoku33StepsWin task1 v5

Build:
  make.bat

Run:
  verify_carpet.exe rapfi_with_depth.txt relabel.csv errors.csv summary.txt

Tree export:
  verify_carpet.exe rapfi_with_depth.txt relabel.csv errors.csv summary.txt --tree tree.csv
  verify_carpet.exe rapfi_with_depth.txt relabel.csv errors.csv summary.txt --no-tree

Options:
  --tree FILE          export generated tree csv, default tree.csv
  --no-tree            do not export tree csv
  --radius N           white defenses only required within N rings from black stones, default 3
  --default-ratio N    far default requires N percent majority among near replies, default 60
  --strict-far         explicit far child failure also fails the node
  --no-guide           do not use original depth as tie breaker

Tree meaning:
  The original database is still stored as a position array + hash table + ply linked lists.
  The new tree is a rooted spanning tree generated from the center black move h8.
  Each TreeNode has parent, first_child, last_child, left, right, move_pos, ply, calc_depth, original labels and copied proof marks.
  Transposition edges are counted but not duplicated, to avoid exponential tree growth.

Conversion functions:
  build_tree_from_positions()
  export_tree_to_positions()

Output:
  relabel.csv  position-array relabel result
  tree.csv     generated rooted tree, fast CSV export
  summary.txt  includes tree_nodes, tree_found_edges and tree_transpose_edges_skipped
