Gomoku33StepsWin task1 v9

Files:
  verify_carpet.c    source code
  make.bat          build script
  run.bat           recommended run script
  README.txt        this file

Build:
  make.bat

make.bat behavior:
  - Tries gcc first, then g++ -x c.
  - Enables warnings with -Wall -Wextra -Wpedantic.
  - If build fails, prints build.log and pauses.
  - If warning(s) appear, prints build.log and pauses.
  - If build succeeds without warnings, it does not pause.

Run:
  run.bat

run.bat behavior:
  - Always pauses before exiting.
  - If verify_carpet.exe is missing, runs make.bat.
  - If tree.g33 exists, loads tree.g33 directly.
  - If tree.g33 is missing but rapfi_with_depth.txt exists, builds tree.g33 first.
  - Runs VCF calculation only on W-labeled leaf nodes by default:
    verify_carpet.exe --load-treebin tree.g33 tree_vcf.csv errors_vcf.csv summary_vcf.txt --no-tree --vcf --vcf-target wleaves --vcf-ply 33 --vcf-total-ply 33 --progress-sec 5

Manual commands:

CSV -> relabel + binary tree:
  verify_carpet.exe rapfi_with_depth.txt relabel.csv errors_build.csv summary_build.txt --no-tree --save-treebin tree.g33

Binary tree -> VCF summary, recommended:
  verify_carpet.exe --load-treebin tree.g33 tree_vcf.csv errors_vcf.csv summary_vcf.txt --no-tree --vcf --vcf-target wleaves --vcf-ply 33 --vcf-total-ply 33 --progress-sec 5

Useful VCF options:
  --vcf-target MODE    VCF targets: wleaves, leaves, all; default wleaves
                       wleaves = only W-labeled leaf nodes with no known following tree edge
                       leaves  = all leaf nodes with no known following tree edge
                       all     = all tree nodes, very slow and not recommended
  --vcf-ply N          VCF max ply from a tested leaf, default 33
  --vcf-total-ply N    final total ply limit; W leaves with ply >= N are skipped, default 33
  --vcf-cache-bits N   VCF cache size as 2^N entries, default 20
  --vcf-node-limit N   per-position VCF node limit, default 200000
  --progress-sec N     print VCF progress every N seconds, including during long single-position VCF search, 0 disables, default 5

Other options:
  --radius N           white defenses only required within N rings from black stones, default 3
  --default-ratio N    far default requires N percent majority among near replies, default 60
  --strict-far         explicit far child failure also fails the node
  --no-guide           do not use original depth as tie breaker
  --tree FILE          export generated tree csv, default tree.csv
  --no-tree            do not export extra tree csv
  --save-treebin FILE  export generated tree in binary format
  --load-treebin FILE  load binary tree instead of csv database

Meaning:
  The position database is stored as Node array + hash table + ply chains.
  The generated tree is a unique-position spanning tree rooted at h8.
  Duplicate positions reached by different move orders are not expanded again.
  They are kept as TreeEdge records with is_transpose=1, so the branch coordinate is not lost.
  VCF mode now defaults to W-labeled leaf nodes only. These are positions marked W by the original database but without known following tree steps, so they are the correct first targets for VCF leaf proof.
  VCF also applies --vcf-total-ply 33 by default: a leaf at ply P is searched only with remaining limit 33-P. Leaves already at or beyond 33 ply are skipped.
