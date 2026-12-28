Gomoku33StepsWin task1 v13

Files:
  verify_carpet.c    source code
  make.bat          build script
  run.bat           recommended two-step run script
  README.txt        this file

Build:
  make.bat

make.bat behavior:
  - Tries gcc first, then g++ -x c.
  - Enables warnings with -Wall -Wextra -Wpedantic.
  - If build fails, prints build.log and pauses.
  - If warning(s) appear, prints build.log and pauses.
  - If build succeeds without warnings, it does not pause.

Recommended run:
  run.bat

run.bat behavior:
  - Always pauses before exiting.
  - If verify_carpet.exe is missing, runs make.bat.
  - If tree.g33 exists, loads tree.g33 directly.
  - If tree.g33 is missing but rapfi_with_depth.txt exists, builds tree.g33 first.
  - Step 1: prunes tree.g33 to H8-rooted, W/L-labeled branches with ply <= 35.
  - Step 2: trusts only W/L-labeled leaves, propagates proof upward, dumps deepest unproved branches, and extracts a minimal proof tree if the root is proven.

Manual commands:

Build tree from CSV if needed:
  verify_carpet.exe rapfi_with_depth.txt NUL errors_build.csv summary_build.txt --no-tree --save-treebin tree.g33

Step 1: prune to H8, W/L labels, and 35 ply:
  verify_carpet.exe --load-treebin tree.g33 NUL errors_prune.csv summary_prune.txt --no-tree --prune-h8-wl --max-total-ply 35 --save-treebin tree35_wl.g33

Step 2: trust W/L leaf labels, propagate, dump longest unproved branches, and save minimal proof tree if proven:
  verify_carpet.exe --load-treebin tree35_wl.g33 NUL errors_proof.csv summary_proof.txt --no-tree --trust-leaf-labels --dump-fail-longest fail_longest.csv --extract-proof-tree --max-total-ply 35 --save-treebin tree35_proof.g33

Important options:
  --prune-h8-wl        keep H8-rooted W/L-labeled branches only, and <=N ply
  --max-total-ply N    prune/search total ply limit, default 35
  --trust-leaf-labels  trust only W/L labels on leaves, then propagate proof upward
  --extract-proof-tree keep only the minimal verified proof tree after propagation
  --dump-fail-longest FILE
                        dump deepest unproved nodes after propagation. If two failed nodes are ancestor/descendant, only the descendant is output.
  --save-treebin FILE  export generated tree in binary format
  --load-treebin FILE  load binary tree instead of csv database
  --tree FILE          export generated tree csv
  --no-tree            do not export extra tree csv

Root meaning:
  - tree_root is the single H8 position, i.e. black has already played H8.
  - side=w on the root only means the next move to verify is White response. It does not mean there are multiple roots.

Trusted-leaf proof rule:
  - Only leaf labels are treated as axioms.
  - Internal branch labels are ignored for proof and must be verified by children.
  - Leaf result is interpreted from the original value and side-to-move:
      value > 0: side-to-move is winning.
      value < 0: side-to-move is losing.
    Therefore black is winning if:
      side=black and value>0, or side=white and value<0.
  - At a black-to-move node, one winning child is enough. The shortest child is selected.
  - At a white-to-move node, all existing tree edges must be winning for black.
    The program does not enumerate all board legal moves here; it checks only moves already present in the tree.
  - If the root is proven, --extract-proof-tree saves only the verified proof graph:
      black nodes keep one selected shortest branch;
      white nodes keep all verified existing replies.
  - If the root is not proven, extraction is not performed and the saved tree remains the propagated tree.
  - --dump-fail-longest writes fail_longest.csv before extraction, so it can diagnose why the root is not proven.

Summary fields to check:
  trust_leaf_labels
  trusted_w_leaf_count
  trusted_l_leaf_count
  trusted_black_win_leaf_count
  trusted_black_loss_leaf_count
  proof_root_win
  proof_extracted
  proof_tree_nodes
  proof_tree_edges
  dump_fail_longest
  fail_longest_dump_count
  tree_root_calc
  tree_root_depth
