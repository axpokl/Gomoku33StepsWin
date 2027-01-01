import csv
from pathlib import Path
p=Path("map/v137")
def read(n):
 with Path(n).open(encoding="utf-8-sig",newline="") as f:return {int(r[0]):r for r in list(csv.reader(f))[1:]}
d=read("map/v138/deep.csv")
left=read("map/v138/starting_pending.csv")
with (p/"round13jobs.csv").open("w",newline="") as f:
 w=csv.writer(f);w.writerow("task deadline path ply parent found block reason".split())
 for k,r in d.items():
  if int(r[3]):w.writerow([k,r[1],r[8],len(r[8].split()),left[k][1],r[3],"","search"])
print("new_within",sum(int(r[3])>0 for r in d.values()))

