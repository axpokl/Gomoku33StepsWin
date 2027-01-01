import csv
from pathlib import Path
p=Path("map/v137")
def read(n):
 with (p/n).open(encoding="utf-8-sig",newline="") as f:return {int(r[0]):r for r in list(csv.reader(f))[1:]}
left=read("pending.csv")
j=read("round8jobs.csv")
d=read("deep.csv")
proof=read("proof_bounds.csv")
hist=read("v94_trace.csv")
with (p/"round12jobs.csv").open("w",newline="") as f:
 w=csv.writer(f);w.writerow("task deadline path ply parent found block reason".split())
 for k,r in left.items():
  found=int(j[k][5]) if k in j else int(d[k][4]) if k in d else 0
  if found:w.writerow([k,r[4],r[6],len(r[6].split()),r[1],found,"",r[5]])
with Path("map/v138/searchjobs.csv").open("w",newline="") as f:
 w=csv.writer(f);w.writerow("task strict original path reason".split())
 for k,r in left.items():
  found=int(j[k][5]) if k in j else int(d[k][4]) if k in d else 0
  if not found:w.writerow([k,r[4],hist[k][4],r[6],r[5]])
print("prepared",len(left))
