Gomoku33StepsWin task1 v56 - proof post-processing and mapped default tree

Purpose
=======
This package is post-proof only. It uses an existing strict proof.tree and generates
post-processing outputs. It does not rebuild proof.

Current stage
=============
Input:
  proof.tree

Generated outputs:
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

Default-tree semantics in v56
=============================
The white default move is encoded as move=-1 and displayed as:
  *

The black move after a default star is symmetry-mapped, not a literal board
coordinate. It is encoded as move=-2 and displayed as:
  @

Example:
  h8 * @

This does NOT mean black always plays one fixed coordinate after every white move.
It means: use the default rule for this W node. The concrete actual reply is listed
in *_rules_edges.csv.

For example, at root h8, proof_def_rules_edges.csv lists cases such as:
  white g7 -> black i7
  white i7 -> black i9
  white i9 -> black g9
  white g9 -> black g7

These are all in the same symmetry-equivalent default group, so they are represented
in the compact tree as h8 * @.

Rules files
===========
proof_def_rules.csv:
  one row per W node default-rule selection.

proof_def_rules_edges.csv:
  one row per actual white branch, showing whether it is default or exception, and
  the concrete black reply for that actual white move.

In other words, proof_def.csv is the compact strategy tree, while
proof_def_rules_edges.csv is the expansion/mapping table needed to play concrete
actual moves from a default star.

Constraints
===========
- default grouping is symmetry/rotation aware;
- symmetry-equivalent branches are merged into the same default branch;
- proof_def_pu is generated from proof_def;
- proof_pu_def is the same canonical default output;
- each output path contains at most one *;
- the black default edge after * is @, and concrete replies are in *_rules_edges.csv.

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
