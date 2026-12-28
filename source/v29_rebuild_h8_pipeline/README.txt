Gomoku33StepsWin task: rebuild H8-only trees from raw rapfi_with_depth.csv

Files
-----
build_h8_pipeline.c    New standalone builder.
make.bat               Build build_h8_pipeline.exe with gcc.
run.bat                Run the complete pipeline.

Input
-----
Put rapfi_with_depth.csv in the same directory as run.bat.
The program reads the raw CSV header:
index,key,label,value,depth,bound,text

Output
------
1) h8.tree / h8.csv / h8_edges.csv
   H8-rooted graph built from the raw CSV.
   No symmetry or rotation is used.
   No value/depth/max-ply pruning is used.
   It starts only from f-15-15-h8--w.
   It expands all child positions that have an exact raw CSV key.
   It keeps transposition/repeated-position edges in h8_edges.csv with is_transpose=1.

2) wl.tree / wl.csv / wl_edges.csv
   Based on h8.tree.
   Target nodes are positions with abs(value) >= 10000.
   W* and L* are included: value=-10000 and value=10000 are kept.
   To keep the tree navigable, the program also keeps root and ancestors of target nodes.
   The CSV column keep_reason tells whether a node is root, target, or ancestor.

3) wl33.tree / wl33.csv / wl33_edges.csv
   Based on h8.tree.
   W* and L* are removed: value=+/-10000 are not target nodes.
   Target nodes must satisfy:
       abs(value) > 10000
       total_ply_before <= 33
   where:
       mate_steps = 30001 - abs(value)
       total_ply_before = (ply - 1) + mate_steps
   depth is not used for the 33-step decision.
   To keep the tree navigable, the program also keeps root and ancestors of target nodes.

Important notes
---------------
- The .tree binary format uses the same G33TREE6 header and TreeNode/TreeEdge structs as the existing code.
- Repeated positions are represented as transposition edges, not as cloned duplicate nodes in the binary tree. This keeps the file compatible and avoids exponential blow-up.
- CSV files include rich fields for editing/checking:
  tree_id, source_index, source_line, parent, move, side, ply, path, key, label, value, depth, bound, terminal, child_count, edge_count, incoming edges, transpose incoming edges, mate_steps, total_ply_before, total_ply_node, keep_reason.
- h8_edges.csv / wl_edges.csv / wl33_edges.csv preserve parent-child links and is_transpose.
- No symmetry/rotation lookup is performed anywhere in this pipeline.

Build
-----
Run:
    make.bat

Run
---
Run:
    run.bat

Or manually:
    build_h8_pipeline.exe rapfi_with_depth.csv

After running, check h8_pipeline_summary.txt.
