Gomoku33StepsWin task1 v16 W-leaf proof tree

Purpose:
  Normalize and independently re-verify tree35_proof.g33 using the rule:
    - Only black-move W nodes are meaningful proof leaves.
    - White-move L leaf nodes are removed.
    - If an L leaf is removed, its parent W node becomes the proof leaf.
    - Every final leaf must be side=w and must be label W in original tree.g33.
    - Internal nodes are recomputed upward: side=b needs one W child; side=w needs all L children.

Files:
  proof_wleaf.c      independent verifier/normalizer source
  verify_carpet.c    previous main source, kept for project continuity
  make.bat           builds proof_wleaf.exe
  run.bat            verifies tree35_proof.g33 against tree.g33
  README.txt         this file

Run:
  1. Put tree.g33 and tree35_proof.g33 in the same folder.
  2. Run make.bat.
  3. Run run.bat.

Manual command:
  proof_wleaf.exe tree.g33 tree35_proof.g33 proof_wleaf.g33 proof_wleaf_nodes.csv proof_wleaf_errors.csv proof_wleaf_summary.txt

Outputs:
  proof_wleaf.g33          normalized proof tree with no L leaves
  proof_wleaf_nodes.csv    all nodes in the verified normalized tree
  proof_wleaf_errors.csv   verification errors; should contain only header if successful
  proof_wleaf_summary.txt  summary result

Expected result on the current uploaded files:
  removed_l_leaf_nodes=278
  normalized_tree_nodes=762
  normalized_tree_edges=779
  normalized_l_leaf_nodes=0
  leaf_count=332
  leaf_w_count=332
  root_verified=yes
  root_verified_label=w
  root_verified_depth=8
  verification_errors=0
  verification_result=ok
