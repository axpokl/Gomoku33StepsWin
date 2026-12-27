from pathlib import Path
import csv,collections
d=Path('map/v102')
def pending(ver):
 with open('map/v%d/pending_unique.csv'%ver) as f:
  next(f)
  return {s.strip():int(v) for v,s in (l.split(',',1) for l in f)}
a,b=pending(101),pending(102)
assert b.keys()<=a.keys() and len(a)==100678
print('delta',len(a)-len(b),100*(1-len(b)/len(a)))
print('limits',collections.Counter((a[k],v) for k,v in b.items() if v!=a[k]))
with open(d/'impact.csv') as f:
 rows=sorted(csv.DictReader(f),key=lambda r:-int(r['exclusive_before']))
print(rows[:1],collections.Counter(r['kind'] for r in rows),sum(r['old_move']!=r['new_move'] for r in rows))
print('ply',collections.Counter(r['ply'] for r in rows))
print('deep',collections.Counter(r[4] for p in d.glob('deep_*.csv') for r in csv.reader(open(p)) if r[0]=='R'))
print('aligned',sum(1 for r in csv.DictReader(open(d/'aligned.csv'))))
print((d/'unique.csv').read_text())
if 'save' in __import__('sys').argv:
 with open(d/'limits_changed.csv','w') as f:
  f.write('old_limit,new_limit,black,white\n')
  for k,v in b.items():
   if v!=a[k]:f.write(f'{a[k]},{v},{k}\n')
 with open(d/'impact.csv','w',newline='') as f:
  w=csv.DictWriter(f,fieldnames='task,layer,parent,ply,black,white,defense,old_move,new_move,new_bound,kind,distinct_before,exclusive_before'.split(','),lineterminator='\n')
  w.writeheader()
  w.writerows(rows)
