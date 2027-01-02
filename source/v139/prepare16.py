import csv
from pathlib import Path
def read(n):
 with Path(n).open(encoding="utf-8-sig",newline="") as f:return {int(r[0]):r for r in list(csv.reader(f))[1:] if r}
a=read("map/v139/audit.csv")
left=read("map/v139/pending.csv")
with Path("map/v137/round16jobs.csv").open("w",newline="") as f:
 w=csv.writer(f);w.writerow("task deadline path ply parent found block reason".split())
 for k,r in left.items():
  if k in a and a[k][10]=="1" and a[k][11]=="0" and a[k][12]=="1":
   w.writerow([k,r[4],r[6],len(r[6].split()),r[1],a[k][6],"","recheck"])
