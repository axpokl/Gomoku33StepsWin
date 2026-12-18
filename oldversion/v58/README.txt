Gomoku33StepsWin task1 v58 - grouped default compression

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

Default-tree semantics in v58
=============================
The white default move is encoded as move=-1 and displayed as:
  *

The black edge after * is a representative actual coordinate.

Core rule
=========
At a W node, all actual white defenses are first grouped by the 8-way symmetry
canonical position after:
  1) omitting that white defense; and
  2) playing the selected black reply.

The largest canonical group becomes one default branch:
  W -> * -> representative black reply.

All actual L defenses in that selected canonical group are removed at this layer.
For example, if h8 * g7 is selected, same-layer paths such as:
  h8 h12 g7
  h8 k11 g7
are not kept as separate actual branches.

Their later descendants are not discarded.  The black node after * represents the
whole selected source group, and later defenses from all covered source branches are
expanded below that default node.  This is the intended meaning of examples like:
  H8 G7 F6 H9 G6 F5
  H8 G7 F6 H9 G6 F5 C5
  H8 G7 F6 H7 G6 F5
  H8 G7 F6 H7 G6 F5 G5
  H8 G7 F6 H7 G6 F5 G5 A5 D5
becoming:
  H8 G7 F6 * G6 F5
  H8 G7 F6 H9 G6 F5 C5
  H8 G7 F6 H7 G6 F5 G5
  H8 G7 F6 H7 G6 F5 G5 A5 D5

Meaning:
- the part fully covered by the default prefix is merged;
- later nonmatching descendants are still preserved;
- the program does not delete descendant variations just because the same-layer
  white defense belongs to the default group.

Constraints
===========
- default grouping is symmetry/rotation aware;
- same-layer default-prefix branches are merged into the single * branch;
- descendants of covered default sources are union-expanded below the default black node;
- proof_def_pu is generated from proof_def;
- proof_pu_def is written as the same canonical output as proof_def_pu;
- each output path contains at most one *.

Usage
=====
1. Put these files in the folder that already contains:
     proof.tree
     proof_unique.c

2. Compile and run:
     make.bat

3. Or, if proof_unique.exe already exists:
     run.bat
