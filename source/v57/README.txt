Gomoku33StepsWin task1 v57 - prefix-safe default compression

Purpose
=======
This package is post-proof only. It uses an existing strict proof.tree and generates
post-processing outputs. It does not rebuild proof.

Input
=====
  proof.tree

Generated outputs
=================
  proof_pu.tree / proof_pu.csv / proof_pu_edges.csv / proof_pu_map.csv
  proof_def.tree / proof_def.csv / proof_def_edges.csv
  proof_def_rules.csv / proof_def_rules_edges.csv
  proof_def_pu.tree / proof_def_pu.csv / proof_def_pu_edges.csv
  proof_pu_def.tree / proof_pu_def.csv / proof_pu_def_edges.csv
  summary_*.txt

Important
=========
- run.bat does not require wl33w_filter.csv.
- run.bat does not require wl33w.tree.
- run.bat does not call verify_carpet.exe.
- run.bat does not generate or overwrite proof.tree.
- proof.tree must already exist in the current folder.

Default-tree semantics in v57
=============================
The white default move is encoded as move=-1 and displayed as:
  *

The black edge after * is a representative actual coordinate, not @.

The key v57 rule is conservative:
  A white defense branch is merged into * only if:
    1) it is in the selected symmetry/canonical default group; and
    2) after omitting that white move from all descendant positions, its continuation
       subtree signature is exactly the same as the chosen default representative.

If a branch only shares the default prefix but later has extra/different children,
it is kept as an explicit exception.  This implements the intended behavior:
  H8 G7 F6 * G6 F5
  H8 G7 F6 H9 G6 F5 C5
  H8 G7 F6 H7 G6 F5 G5
  ...
where only branches fully matching the default continuation are removed.

Rules files
===========
proof_def_rules.csv:
  one row per W node default-rule selection.

proof_def_rules_edges.csv:
  one row per actual white branch. branch_kind can be:
    default                  fully matches the default continuation and is merged;
    shared_prefix_exception  shares the default first reply but later diverges, so it is kept;
    exception                not in the selected default group;
    no_w_child               no selected W child exists.

Constraints
===========
- default grouping is symmetry/rotation aware;
- only fully matching default continuations are removed;
- shared-prefix-but-diverged branches are retained;
- proof_def_pu is generated from proof_def;
- proof_pu_def is the same canonical default output;
- each output path contains at most one *;
- the black default edge after * uses a representative actual coordinate.

Usage
=====
1. Put these files in the folder that already contains:
     proof.tree
     proof_unique.c

2. Compile and run:
     make.bat

3. Or run post-processing only after proof_unique.exe already exists:
     run.bat

4. To use a different input tree:
     run.bat some_proof.tree
