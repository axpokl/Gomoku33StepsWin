Gomoku33StepsWin task1 v3

Build:
  make.bat

Run:
  verify_carpet.exe rapfi_with_depth.txt relabel.csv errors.csv summary.txt

Options:
  --radius N           white defenses only required within N rings from black stones, default 3
  --default-ratio N    far default requires N percent majority among near replies, default 60
  --strict-far         explicit far child failure also fails the node
  --no-guide           do not use original depth as tie breaker

Meaning:
  This version verifies near carpet coverage. White moves within the radius from black stones must exist in the database and be black-win after relabeling. Far white moves may be handled by a default black reply if most near branches choose the same next black move.
