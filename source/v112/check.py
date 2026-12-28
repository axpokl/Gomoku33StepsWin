from pathlib import Path
import csv
from collections import Counter,defaultdict
D=Path("map/v112")
def read(p):
 with p.open()as f:yield from csv.DictReader(f)
def ids(p):return {(x['parent'],x['white']) for x in read(p)}
a=ids(Path('map/v111/residual.csv'));b=set()
groups=defaultdict(dict)
for x in read(D/'targets.csv'):
 groups[x['parent']][x['white']]=x
counts=Counter()
limits=0
with (D/'play_00.csv').open() as p, (D/'cap112.bin').open('rb') as new,open('map/v111/cap111.bin','rb') as old:
 for j,x in enumerate(csv.DictReader(p)):
  c=new.read(225)
  if j<396526:
   orig=old.read(225);assert len(c)==len(orig)==225 and all(u<=v and bool(u)==bool(v) for u,v in zip(c,orig))
   limits+=1
  if x['parent'] not in groups:continue
  l=dict(item.split(':',1)for item in x['links'].split())
  for w,y in groups.pop(x['parent']).items():
   assert l[w]==y['child']+':'+y['t']
   counts[y['round']]+=1
   if y['round']=='1':(a_union:= (y['parent'],w));assert a_union in a or a_union in b
assert not groups and counts['1']==len(a|b)
print('verified',counts,'limits',limits)

