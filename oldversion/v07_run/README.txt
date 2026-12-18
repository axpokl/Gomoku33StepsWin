Gomoku33StepsWin task1 v7

Files:
  verify_carpet.c   source code
  make.bat          build script for MinGW gcc/g++
  run.bat           recommended run script
  README.txt        this file

Build:
  make.bat

Recommended run:
  run.bat

What run.bat does:
  1. builds verify_carpet.exe if it does not exist;
  2. uses tree.g33 if it exists;
  3. if tree.g33 is missing but rapfi_with_depth.txt exists, builds tree.g33 first;
  4. loads tree.g33 and computes VCF proof leaves:

     verify_carpet.exe --load-treebin tree.g33 tree_vcf.csv errors_vcf.csv summary_vcf.txt --no-tree --vcf --vcf-ply 33

Manual commands:

  Build:
    make.bat

  Build binary tree from CSV, without exporting readable tree.csv:
    verify_carpet.exe rapfi_with_depth.txt NUL errors_build.csv summary_build.txt --no-tree --save-treebin tree.g33

  Load binary tree and compute VCF:
    verify_carpet.exe --load-treebin tree.g33 tree_vcf.csv errors_vcf.csv summary_vcf.txt --no-tree --vcf --vcf-ply 33

  If VCF is slow, reduce per-root search limit:
    verify_carpet.exe --load-treebin tree.g33 tree_vcf.csv errors_vcf.csv summary_vcf.txt --no-tree --vcf --vcf-ply 33 --vcf-node-limit 50000

  If more memo memory is acceptable:
    verify_carpet.exe --load-treebin tree.g33 tree_vcf.csv errors_vcf.csv summary_vcf.txt --no-tree --vcf --vcf-ply 33 --vcf-cache-bits 22

Options:
  --vcf                use VCF solver as proof leaves before tree recursion
  --vcf-ply N          maximum VCF proof length in plies, default 33
  --vcf-cache-bits N   VCF memo table size as 2^N entries, default 20
  --vcf-node-limit N   maximum recursive nodes per VCF root, default 200000
  --radius N           white defenses only required within N rings from black stones, default 3
  --default-ratio N    far default requires N percent majority among near replies, default 60
  --strict-far         explicit far child failure also fails the node
  --tree FILE          export generated tree csv, default tree.csv
  --no-tree            do not export extra tree csv
  --save-treebin FILE  export generated tree in binary format
  --load-treebin FILE  load binary tree instead of csv database

Meaning:
  VCF here means Black can force a win using only continuous four threats.
  A black move must create at least one immediate five point. White is only
  allowed to defend those immediate five points. If White to move and Black
  has no immediate five threat, the position is not counted as VCF.

  The existing tree.g33 is enough for VCF computation because every TreeNode
  stores black bitboard, white bitboard, side to move, ply, labels, and all
  generated edges. VCF does not need the original CSV.
