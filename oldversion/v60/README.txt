Gomoku33StepsWin task1 v60 - branch-level default compression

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

  proof_def.tree
  proof_def.csv              full node table, including internal connector nodes
  proof_def_lines.csv        readable compressed branch lines
  proof_def_edges.csv
  proof_def_rules.csv / proof_def_rules_edges.csv

  proof_def_pu.tree / proof_def_pu.csv / proof_def_pu_lines.csv / proof_def_pu_edges.csv
  proof_pu_def.tree / proof_pu_def.csv / proof_pu_def_lines.csv / proof_pu_def_edges.csv
  summary_*.txt

Important
=========
- run.bat does not require wl33w_filter.csv.
- run.bat does not require wl33w.tree.
- run.bat does not call verify_carpet.exe.
- run.bat does not generate or overwrite proof.tree.
- proof.tree must already exist in the current folder.

Restated default-rule requirement
=================================
The intended readable compression is branch-level, not a raw-node listing.

Example A:
  H8 G7 F6 H9 G6 F5
  H8 G7 F6 H9 G6 F5 C5
  H8 G7 F6 H7 G6 F5
  H8 G7 F6 H7 G6 F4 D7
  H8 G7 F6 H7 G6 F5 G5
  H8 G7 F6 H7 G6 F5 G5 A5 D5

First compression may produce:
  H8 G7 F6 * G6 F5
  H8 G7 F6 H9 G6 F5 C5
  H8 G7 F6 H7 G6 F4 D7
  H8 G7 F6 H7 G6 F5 G5
  H8 G7 F6 H7 G6 F5 G5 A5 D5

Then the remaining unmatched subset can be compressed again at a later W node:
  H8 G7 F6 H7 G6 F4 G5
  H8 G7 F6 H7 G6 F5 G5
  H8 G7 F6 H7 G6 F5 G5 A5 D5

becomes:
  H8 G7 F6 H7 G6 * G5
  H8 G7 F6 H7 G6 F5 G5 A5 D5

Meaning
=======
- A default rule absorbs only the part that matches that rule.
- Branches that do not match the current default rule are kept as actual exception branches.
- Those exception branches are not final: when they reach another non-leaf W, that later W is analyzed again and can get its own default rule.
- This does not mean a single readable line should contain two stars.  The readable output is in *_lines.csv and is designed so each listed line has at most one *.
- The full node csv still contains internal connector nodes needed by the tree structure.  Use *_lines.csv to judge the readable default谱 lines.

Technical notes
===============
- default grouping is 8-way symmetry/rotation aware;
- proof_def is generated from the non-PU proof graph;
- proof_def_pu is generated from proof_def;
- proof_pu_def is written as the same canonical output as proof_def_pu;
- proof_def.csv is a full node table, while proof_def_lines.csv is the human-readable compressed line table.

Usage
=====
1. Put these files in the folder that already contains proof.tree.
2. Run:
     make.bat
3. Or, if proof_unique.exe already exists:
     run.bat
