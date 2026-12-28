"""Compare v115 and v117. No solver calls. Run from the project root."""
import csv
from pathlib import Path
root=Path("map")
def rows(p):
 with (root/p).open(encoding="utf-8-sig",newline="") as f:yield from csv.DictReader(f)
def positions(v):
 with (root/f'v{v}/cap{v}.bin').open('rb') as f:
  for row in rows(f'v{v}/play_00.csv'):
   cap=f.read(225)
   assert len(cap)==225
   yield row,cap
  assert not f.read()
def key(r):return r['parent'],r['white']
data=[*rows('v116/before.csv'),*rows('v116/final/limits.csv')]
goals={key(r):r['black'] for r in data}
targets={key(r):r for r in rows('v117/targets.csv')}
assert goals.keys()==targets.keys() and len(goals)==1063
links={};unreachable={r['parent'] for r in rows('v117/removed.csv')}
for p,w in targets:links.setdefault(p,[]).append(w)
current=positions(117)
matched=0
changed=0
for a,old in positions(115):
 p=a['parent']
 if p in unreachable:
  assert p not in links
  continue
 b,new=next(current)
 assert all(a[k]==b[k] for k in ('parent','black','white','ply'))
 assert int(b["limit"])<=int(a["limit"])
 if new!=old:
  changed+=1
  assert all(i<=j for i,j in zip(new,old))
 if p in links:
  lm=dict(x.split(':',1) for x in b['links'].split())
  ex=dict(x.split(':') for x in b['exceptions'].split())
  for w in links[p]:
   t=targets[p,w]
   assert ex.get(w,b['default'])==goals[p,w] and lm[w]==t['child']+':'+t['t']
   matched+=1
added={r['parent'] for r,_ in current}
assert added=={r['child'] for r in targets.values()}
print('expanded',matched,'added',len(added),'removed',len(unreachable),'tightened_rows',changed,'loosened=0')
assert matched==len(goals)

