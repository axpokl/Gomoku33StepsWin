Gomoku33StepsWin task1 v10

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
  - Step 1: prunes tree.g33 to max 35 ply and two opening-3 branches.
  - Step 2: loads tree35.g33, computes VCF only on W-labeled leaves, records shortest VCF proof branches, and saves tree35_vcf.g33.

Default opening-3 branches:
  h8g8f7,h8g8g7

If your database uses different canonical coordinates for Huayue/Puyue, edit this line in run.bat:
  set OPENING3=h8g8f7,h8g8g7

Manual commands:

Build tree from CSV if needed:
  verify_carpet.exe rapfi_with_depth.txt NUL errors_build.csv summary_build.txt --no-tree --save-treebin tree.g33

Step 1: prune to two openings and 35 ply:
  verify_carpet.exe --load-treebin tree.g33 NUL errors_prune.csv summary_prune.txt --no-tree --prune-openings --opening3 h8g8f7,h8g8g7 --max-total-ply 35 --save-treebin tree35.g33

Step 2: compute VCF leaves and record shortest proof branches:
  verify_carpet.exe --load-treebin tree35.g33 NUL errors_vcf.csv summary_vcf.txt --no-tree --vcf --vcf-target wleaves --vcf-ply 35 --vcf-total-ply 35 --record-vcf --save-treebin tree35_vcf.g33 --progress-sec 5

Important options:
  --max-total-ply N    prune/search total ply limit, default 35
  --prune-openings     keep only <=N ply and the two opening-3 prefixes
  --opening3 LIST      two 3-move openings, e.g. h8g8f7,h8g8g7
  --record-vcf         append shortest VCF proof branches into the tree
  --vcf-target MODE    VCF targets: wleaves, leaves, all; default wleaves
  --vcf-ply N          VCF max ply from a tested leaf, default 35
  --vcf-total-ply N    final total ply limit; leaves with no remaining room are skipped, default 35
  --vcf-cache-bits N   VCF cache size as 2^N entries, default 20
  --vcf-node-limit N   per-position VCF node limit, default 200000
  --progress-sec N     print VCF progress every N seconds, including during long single-position VCF search, 0 disables, default 5
  --save-treebin FILE  export generated tree in binary format
  --load-treebin FILE  load binary tree instead of csv database
  --tree FILE          export generated tree csv
  --no-tree            do not export extra tree csv

Meaning:
  The position database is stored as Node array + hash table + ply chains.
  The generated tree is a unique-position spanning tree rooted at h8.
  Duplicate positions reached by different move orders are not expanded again.
  They are kept as TreeEdge records with is_transpose=1, so the branch coordinate is not lost.
  Pruning removes all nodes with ply > 35 and removes all branches whose first three moves are not one of the two configured opening-3 prefixes.
  VCF mode defaults to W-labeled leaf nodes only. These are positions marked W by the original database but without known following tree steps, so they are the correct first targets for VCF leaf proof.
  With --record-vcf, if a VCF is found, the shortest proof branch is appended to the tree and saved into the new tree file.
