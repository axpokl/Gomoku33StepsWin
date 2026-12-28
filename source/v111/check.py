from pathlib import Path
import csv
from collections import Counter,defaultdict
D=Path("map/v111")
def read(p):
 with p.open()as f:yield from csv.DictReader(f)
def ids(p):return {(x['parent'],x['white']) for x in read(p)}
a=ids(Path('map/v110/slow.csv'));b=ids(D/'scan.csv')
print('old',len(a),'scan',len(b),'common',len(a&b),'union',len(a|b))
s=defaultdict(list)
for x in read(D/'repeat.csv'):s[x['parent'],x['white']].append(int(x['us']))
print('example',next((k,v)for k,v in s.items()if min(v)<10000<max(v)))
print('spread',sorted(max(v)/min(v) for v in s.values() if min(v)>0)[len(s)//2])
groups=defaultdict(dict)
for x in read(D/'targets.csv'):
 groups[x['parent']][x['white']]=x
counts=Counter()
limits=0
with (D/'play_00.csv').open() as p, (D/'cap111.bin').open('rb') as new,open('map/v110/cap110.bin','rb') as old:
 for j,x in enumerate(csv.DictReader(p)):
  c=new.read(225)
  if j<389499:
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

