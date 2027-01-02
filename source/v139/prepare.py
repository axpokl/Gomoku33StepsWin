import csv
from pathlib import Path
def read(p):
 with Path(p).open(encoding="utf-8-sig",newline="") as f:return {int(r[0]):r for r in list(csv.reader(f))[1:] if r}
left=read("map/v138/pending.csv")
status=read("map/v138/本轮逐节点结果.csv")
with Path("map/v137/round14jobs.csv").open("w",newline="") as f:
 w=csv.writer(f);w.writerow("task deadline path ply parent found block reason".split())
 for k,r in left.items():
  v=status[k]
  if int(v[4]):w.writerow([k,r[4],r[6],len(r[6].split()),r[1],v[4],"",r[5]])
with Path("map/v139/searchjobs.csv").open("w",newline="") as f:
 w=csv.writer(f);w.writerow("task strict original path".split())
 for k,r in left.items():
  v=status[k]
  if v[1]=="较紧目标搜索未定":w.writerow([k,r[4],v[2],r[6]])
print("pending",len(left))
