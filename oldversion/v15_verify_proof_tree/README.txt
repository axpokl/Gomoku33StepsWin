Gomoku33StepsWin task1 v15 proof-tree verifier

Files:
  verify_carpet.c       existing tree generation / pruning tool
  verify_proof_tree.c   independent proof-tree verifier
  make.bat             build script
  run.bat              recommended verification script
  README.txt           this file

Build:
  make.bat

make.bat behavior:
  - Tries gcc first, then g++ -x c.
  - Builds verify_carpet.exe and verify_proof_tree.exe.
  - Enables warnings with -Wall -Wextra -Wpedantic.
  - If build fails, prints build.log and pauses.
  - If warning(s) appear, prints build.log and pauses.
  - If build succeeds without warnings, it does not pause.

Recommended verification:
  Put tree.g33 and tree35_proof.g33 in the same directory, then run:
    run.bat

Manual command:
  verify_proof_tree.exe tree.g33 tree35_proof.g33 proof_verify_nodes.csv proof_verify_errors.csv proof_verify_summary.txt

Strict verification rules:
  1. Every leaf in tree35_proof.g33 must be a black-move leaf:
       side=w, because the previous move was black.
  2. Every proof-tree leaf must exist in the original tree.g33.
  3. Every proof-tree leaf must have original label W in tree.g33.
  4. Internal nodes are recomputed from leaves:
       side=b: black to move, at least one verified child is enough; shortest child is selected.
       side=w: white to move, all existing proof-tree replies must be verified.
  5. If the root verifies, all proof-tree nodes are exported to proof_verify_nodes.csv.

Outputs:
  proof_verify_nodes.csv    all nodes, only full data when verification succeeds
  proof_verify_errors.csv   verification errors
  proof_verify_summary.txt  verification summary

Note:
  This verifier does not trust internal labels. It only uses original-tree W labels on proof-tree leaves, then recomputes all internal W/L proof labels upward to the H8 root.
