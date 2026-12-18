Gomoku33StepsWin task1 v14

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
  - Step 1 loads tree.g33, keeps only the H8-rooted proof-direction branches within 35 ply, and saves tree35_wl.g33.
  - Step 2 loads tree35_wl.g33, trusts only leaf labels, propagates W/L proof upward, extracts the smallest proof tree, dumps longest failed branches, and saves tree35_proof.g33.

Manual commands:

Step 1: prune from tree.g33:
  verify_carpet.exe --load-treebin tree.g33 NUL errors_prune.csv summary_prune.txt --no-tree --prune-h8-wl --max-total-ply 35 --save-treebin tree35_wl.g33

Step 2: trust leaf labels, prove upward, and extract minimal tree:
  verify_carpet.exe --load-treebin tree35_wl.g33 NUL errors_proof.csv summary_proof.txt --no-tree --trust-leaf-labels --dump-fail-longest fail_longest.csv --extract-proof-tree --max-total-ply 35 --save-treebin tree35_proof.g33

Label direction used in v14:
  - A node stores the side to move next.
  - If side=w, the previous move was black. For black proof, this node must be label W.
  - If side=b, the previous move was white. For black proof, this node must be label L.
  - Therefore the proof-direction labels are: black move -> W, white move -> L.
  - Reverse labels are discarded during pruning.

Important options:
  --prune-h8-wl          keep only H8-rooted, proof-direction W/L branches within max ply
  --max-total-ply N      total ply limit, default 35
  --trust-leaf-labels    trust only W/L labels on leaves, not internal labels
  --extract-proof-tree   save only the minimal verified proof tree if root is proved
  --dump-fail-longest F  output deepest failed nodes; if a failed node has a failed descendant, only the descendant is output
  --save-treebin FILE    export binary tree
  --load-treebin FILE    load binary tree
  --tree FILE            export generated tree csv
  --no-tree              do not export extra tree csv

Meaning:
  The program no longer runs VCT by default.
  It assumes original W/L labels are correct only on leaves.
  Internal nodes are re-proved by minimax propagation.
  At black-to-move nodes, one proven child is enough; the shortest child is selected.
  At white-to-move nodes, all existing children in the pruned tree must be proven.
  The extracted proof tree keeps only black's selected child and all verified white replies.
