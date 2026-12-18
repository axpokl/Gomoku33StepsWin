Gomoku33StepsWin task1 v6

Build:
  make.bat

CSV -> relabel + tree csv + binary tree:
  verify_carpet.exe rapfi_with_depth.csv relabel.csv errors.csv summary.txt --tree tree.csv --save-treebin tree.g33

Binary tree -> tree csv + summary:
  verify_carpet.exe --load-treebin tree.g33 tree_relabel.csv errors2.csv summary2.txt --no-tree

Options:
  --radius N           white defenses only required within N rings from black stones, default 3
  --default-ratio N    far default requires N percent majority among near replies, default 60
  --strict-far         explicit far child failure also fails the node
  --no-guide           do not use original depth as tie breaker
  --tree FILE          export generated tree csv, default tree.csv
  --no-tree            do not export extra tree csv
  --save-treebin FILE  export generated tree in binary format
  --load-treebin FILE  load binary tree instead of csv database

Meaning:
  The position database is stored as Node array + hash table + ply chains. The generated tree is a unique-position spanning tree rooted at h8. Duplicate positions reached by different move orders are not expanded again. They are kept as TreeEdge records with is_transpose=1, so the branch coordinate is not lost.
