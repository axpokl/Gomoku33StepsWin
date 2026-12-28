from pathlib import Path
import csv
from collections import Counter
D=Path("map/v115");B=Path("map/v114")
def rows(p):
 with p.open() as f:yield from csv.DictReader(f)
def load(p):
 return {(r['parent'],r['white']):r for r in rows(p)}
old={k:x for k,x in load(B/'exceptions.csv').items()if x['reason']=='changed'}
scan=load(B/'over.csv')
cost={k for k,x in scan.items() if int(x['work'])>5000}
slow={k for k,x in scan.items() if int(x['us'])>10000}
print("previous swaps",len(old),"scan time",len(slow),"work",len(cost),"overlap old/work",len(old.keys()&cost),"union",len(old.keys()|scan.keys()))
target={(x['parent'],x['white']):x for x in rows(D/'targets.csv') if x['round']=='1'}
assert set(target)==set(old)|set(scan)
gone={x['parent']for x in rows(D/'removed.csv') if int(x['old'])}
def loc(w):return ord(w[0])-97+15*(int(w[1:])-1)
def moves(s):return dict(x.split(':',1)for x in s.split())
cnt=Counter(); hist=Counter()
byid={}
for k,x in target.items():byid.setdefault(k[0],{})[k[1]]=x
with (B/'cap114.bin').open('rb')as a,(D/'cap115.bin').open('rb')as b,(D/'exceptions.csv').open('w',newline='')as f:
 out=csv.writer(f);out.writerow(['parent','white','old','new','reason'])
 it=rows(D/'play_00.csv')
 for x in rows(B/'play_00.csv'):
  oldcap=a.read(225)
  i=x['parent']
  if i in gone:
   cnt['orphan']+=len(byid.get(i,{}));continue
  y=next(it);cap=b.read(225)
  assert y['parent']==i and len(cap)==225 and int(y['limit'])<=int(x['limit']) and all(v<=u and bool(u)==bool(v)for u,v in zip(oldcap,cap))
  cnt['oldchecked']+=1
  if i not in byid:continue
  links=moves(y['links']);ms=moves(y['exceptions'])
  for w,r in byid[i].items():
   z=ms.get(w,y['default'])
   if w in links:cnt['expanded']+=1
   else:
    reason='terminal' if cap[loc(w)]==int(y['ply'])+2 else 'changed'
    cnt[reason]+=1;out.writerow([i,w,r['black'],z,reason])
    if reason!='terminal':assert z!=r['black']
 assert not a.read(1)
print(cnt)
with (D/'cap115.bin').open('rb') as b:
 for x in rows(D/'play_00.csv'):
  cap=b.read(225);ply=int(x['ply']);links={loc(w) for w in moves(x['links'])}
  hist.update(d-ply-2 for w,d in enumerate(cap)if d and w not in links)
 assert not b.read(1)
print("remaining",sorted(hist.items()),"leaves",sum(hist.values()))
assert min(hist)>=0 and max(hist)<=12


