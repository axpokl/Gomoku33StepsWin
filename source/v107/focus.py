import csv,collections
from pathlib import Path
D=Path('map/v107/refine')
def rows(n):
 with open('map/v106/optimized/'+n+'.csv') as f:yield from csv.DictReader(f)
def tr(s,t):
 x,y=ord(s[0])-97,int(s[1:])-1
 if t&1:x,y=y,x
 return (14-x if t&2 else x)+15*(14-y if t&4 else y)
def key(seq):return min(tuple(tuple(sorted(tr(p,t)for p in a))for a in (seq[::2],seq[1::2]))for t in range(8))
tasks={};hard=collections.Counter();paths=collections.Counter()
prior=list(csv.DictReader(open('map/v107/tasks.csv')))
for r in csv.DictReader(open('map/v107/paths.csv')):
 p=r['path'].split();cost=int(r['pending']);big=cost>=80
 for n in range(len(p),4,-2):
  if n<7 or (not big and (n!=len(p) or cost<2)):continue
  k=key(p[:n-1]);paths[k]+=cost
  if big:hard[k]+=1
  tasks[k]=p[:n]
with (D/'tasks.csv').open('w',newline='')as f:
 w=csv.writer(f);w.writerow(['weight','ply','old','black','white','focus'])
 for r in prior:w.writerow(r.values())
 for k in sorted(tasks,key=lambda k:(-hard[k],-paths[k])):
  p=tasks[k];n=len(p)
  if n<13 and not hard[k]:continue
  w.writerow([paths[k],n,p[-1],''.join(p[:-1:2]),''.join(p[1::2]),hard[k]])
for n in [13,11,9,7]:
 c=[v for k,v in hard.items() if len(tasks[k])==n]
 print(n,len(c),max(c,default=0),sum(c))

