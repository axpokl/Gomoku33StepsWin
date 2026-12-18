Gomoku33StepsWin task1 v11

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
  - Step 1: prunes tree.g33 to H8-rooted W/L-labeled branches only, max 35 ply.
  - Step 2: loads tree35_wl.g33, computes VCT on all leaf nodes, marks VCT-win leaves, recomputes upward, and saves tree35_vct.g33.

Manual commands:

Build tree from CSV if needed:
  verify_carpet.exe rapfi_with_depth.txt NUL errors_build.csv summary_build.txt --no-tree --save-treebin tree.g33

Step 1: prune to H8-rooted W/L branches and 35 ply:
  verify_carpet.exe --load-treebin tree.g33 NUL errors_prune.csv summary_prune.txt --no-tree --prune-h8-wl --max-total-ply 35 --save-treebin tree35_wl.g33

Step 2: compute VCT on all leaves and save marked tree:
  verify_carpet.exe --load-treebin tree35_wl.g33 NUL errors_vct.csv summary_vct.txt --no-tree --vct --vct-ply 35 --vct-total-ply 35 --save-treebin tree35_vct.g33 --progress-sec 5

Important options:
  --max-total-ply N       prune/search total ply limit, default 35
  --prune-h8-wl           keep only H8-rooted W/L-labeled branches and <=N ply
  --vct                   enable VCT solver on tree leaves
  --vct-ply N             maximum VCT proof length from a tested leaf, default 35
  --vct-total-ply N       final total ply limit; leaves with no remaining room are skipped, default 35
  --vct-cache-bits N      VCT memo table size as 2^N entries, default 20
  --vct-node-limit N      per-leaf VCT recursive node limit, default 200000
  --vct-defense-limit N   maximum defense points for a VCT threat, default 16
  --vct-attack-limit N    maximum black attack candidates per node, default 64
  --progress-sec N        print VCT/VCF progress every N seconds, 0 disables, default 5
  --save-treebin FILE     export tree in binary format
  --load-treebin FILE     load binary tree instead of csv database
  --tree FILE             export tree csv
  --no-tree               do not export extra tree csv

VCT implementation note:
  This VCT solver is conservative. It allows black forcing moves that create direct five threats or open-three-to-open-four threats. White defenses are generated only from the finite set of immediate five points and open-three extension points. If the proof exceeds the configured ply limit, the branch returns fail.

Meaning:
  The generated tree is a unique-position spanning tree rooted at H8.
  Pruning removes nodes above the total ply limit and any branch whose path contains a node not labeled W or L.
  VCT mode tests all leaves in the pruned tree. If a leaf has a VCT, that leaf is marked as black-win with the VCT depth. Then the normal tree recursion is recomputed upward and the resulting marked tree is saved.
