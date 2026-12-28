from pathlib import Path
import csv, re
from collections import Counter
D=Path('map/v113')
base=Path('map/v112')
gone={x['parent'] for x in csv.DictReader((D/'removed.csv').open()) if x['old']=='1'}
same=diff=links=leaves=verified=tighter=0
hist=Counter()
def moves(s):
 return dict(x.split(':',1)for x in s.split())
def loc(w):
 return ord(w[0])-97+15*(int(w[1:])-1)
def vals(q):
 return (x.rstrip().split(',') for x in q)
with (base/'cap112.bin').open('rb')as a,(D/'cap113.bin').open('rb')as b,(base/'play_00.csv').open()as p,(D/'play_00.csv').open()as q,(D/'swaps.csv').open('w',newline='')as f:
 out=csv.writer(f);out.writerow('parent white old new old_cap cap'.split())
 next(p);next(q);rows=vals(q)
 for x in vals(p):
  old=a.read(225)
  if x[0]in gone:continue
  y=next(rows);new=b.read(225)
  assert len(new)==225 and x[:2]==y[:2] and int(y[2])<=int(x[2])
  assert all(v<=u and bool(u)==bool(v) for u,v in zip(old,new))
  verified+=1;tighter+=int(y[2])<int(x[2])
  m,n=moves(x[6]),moves(y[6])
  for w in (m.keys()|n.keys() if x[5]==y[5] else (chr(97+j%15)+str(j//15+1)for j in range(225)if old[j])):
   v=m.get(w,x[5]);z=n.get(w,y[5])
   if v!=z:
    out.writerow((x[0],w,v,z,old[loc(w)],new[loc(w)]));diff+=1
 assert verified+len(gone)==396985 and not a.read(1)
print('old_parents_checked',verified,'removed',len(gone),'tighter',tighter,'black_swaps',diff)
with (D/'cap113.bin').open('rb')as b,(D/'play_00.csv').open()as p:
 next(p)
 for x in vals(p):
  ds=b.read(225);ply=int(x[1]);z={loc(w) for w in moves(x[7])}
  links+=len(z)
  hist.update(v-ply-2 for j,v in enumerate(ds) if v and j not in z)
 assert not b.read(1)
print('links',links,'leaves',sum(hist.values()),'remaining',sorted(hist.items()))
assert min(hist)>=0 and max(hist)<=12

