import csv
from pathlib import Path
p=Path('map/v141')
def read(file):
 with open(file,encoding='utf-8-sig') as f:return {int(r[0]):r for r in list(csv.reader(f))[1:] if r}
a=read('map/v140/最终未算定.csv')
b=read(p/'change.csv')
v=read(p/'round20.csv') if (p/'round20.csv').exists() else {}
ok=read(p/'accepted.csv') if (p/'accepted.csv').exists() else {}
ordered=sorted(a,key=lambda k:(len(a[k][22].split()),k))
assert len(ordered)==111 and set(b)<=set(a)
with open(p/'原未定111按已走手数.csv','w',encoding='utf-8-sig',newline='') as f:
 w=csv.writer(f);w.writerow('已走手数 编号 原局部限 继承限 还可走 原招 原招原限内报胜 原招上次搜索深度 原招上次节点预算 同层搜索首选 首选报胜总手 固定后报胜总手 另试点数 验收状态 实战原路线 同层首选路线'.split())
 for k in ordered:
  r=a[k];path=r[22].split();n=len(path);t=b.get(k);m=t[4].upper() if t else ''
  if t:assert t[9].upper()==r[22] and int(t[1])==n
  note='已通过' if k in ok else '尚未完成搜索' if not t else '换招未定' if not int(t[6]) else '待补白' if k not in v or not int(v[k][9]) else '待验收'
  w.writerow([n,k,r[3],r[4],int(r[4])-n,path[-1],r[5],r[21],r[20],m,*([int(t[5]) or '',int(t[6]) or '',t[8]] if t else ['']*3),note,r[22],' '.join(path[:-1]+[m]) if m else ''])
if len(b)==111 and not (p/'round20jobs.csv').exists():
 pend=read('map/v140/pending.csv')
 with open(p/'round20jobs.csv','w',newline='') as f:
  w=csv.writer(f);w.writerow('task deadline path ply parent found moves'.split())
  for k,t in b.items():
   if int(t[6]):w.writerow([k,t[2],t[9],t[1],pend[k][1],t[6],t[4]])
print('search',len(b),'fixed',sum(int(r[6])>0 for r in b.values()))
