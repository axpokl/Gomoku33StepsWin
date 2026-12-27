import csv,re
from collections import Counter,defaultdict
from pathlib import Path
D=Path('map/v106')
def read(n):
 with (D/(n+'.csv')).open(encoding='ascii',newline='') as f:yield from csv.DictReader(f)
def coords(x):return re.findall(r'[a-o]\d+',x)
board={x+str(n) for x in 'abcdefghijklmno' for n in range(1,16)}
O=D/'optimized'
def updated_rows():
 updates={r['slot']:r for r in read('optimized/changes')}
 tasks=list(read('tasks'))
 for r in read('round6'):
  if r['slot'] in updates:
   z=updates.pop(r['slot']);t=tasks[int(z['task'])]
   assert t['slot']==r['slot'] and z['white']==t['w'] and z['parent']==t['parent'] and z['old']==t['old']
   r.update(black=t['black']+z['reply'],white=t['white'],limit=z['new_limit'],default=z['default'],normal=z['normal'],exceptions=z['exceptions'])
  yield r
 assert not updates
links={(int(r['source']),r['white']):int(r['child'])for r in read('links')}
slots={int(r['slot']):int(r['ply'])for r in updated_rows()}
cost={};strict=Counter();data=defaultdict(Counter)
for r in sorted(updated_rows(),key=lambda r:-int(r['ply'])):
 i=int(r['slot']);p=slots[i];c=0
 for col in ['normal','exceptions']:
  for tok in r[col].split():
   w,*_,k=tok.split(':');child=links.get((i,w))
   if child is not None:c+=cost[child]
   elif k=='4':c+=1
 cost[i]=c;strict[p]+=int(c==0)
with (O/'play.csv').open('w',newline='') as f:
 w=csv.writer(f);w.writerow(['slot','ply','limit','black','white','default','exceptions_by_black'])
 for r in updated_rows():
  groups=defaultdict(list);m=r['default'];p=int(r['ply']);i=int(r['slot'])
  for a in r['exceptions'].split():
   x,y,d,k=a.split(':');assert y!=m;groups[y].append(x)
  s=' '.join(y+'='+''.join(xs)for y,xs in groups.items())
  w.writerow([i,p,r['limit'],r['black'],r['white'],m,s])
  c=data[p];c['parents']+=1;c['white']+=225-p;c['default']+=len(r['normal'].split());c['exceptions']+=len(r['exceptions'].split());c['groups']+=len(groups)
  c['only_default']+=not groups;c['almost']+=len(r['exceptions'].split())<=2
for a,b in zip(updated_rows(),read('optimized/play'),strict=True):
 assert all(a[k]==b[k]for k in b if k!='exceptions_by_black')
 empty=board-set(coords(a['black']+a['white']));moves={x:b['default']for x in empty};seen=set()
 for grp in b['exceptions_by_black'].split():
  y,seq=grp.split('=')
  for x in coords(seq):
   assert x in empty and x not in seen;seen.add(x);moves[x]=y
 assert all(y in empty and y!=x for x,y in moves.items())
 expect={z.split(':')[0]:a['default']for z in a['normal'].split()}
 expect.update({z.split(':')[0]:z.split(':')[1]for z in a['exceptions'].split()})
 assert moves==expect
with (O/'coverage.csv').open('w',newline='')as f:
 w=csv.writer(f);w.writerow(['ply','parents','strict','still_AI','white','default','exceptions','exception_groups','at_most_two_exceptions'])
 for p,c in sorted(data.items()):
  row=[p,c['parents'],strict[p],c['parents']-strict[p],c['white'],c['default'],c['exceptions'],c['groups'],c['almost']]
  print(row);w.writerow(row)
print('full round trip',sum(data.values(),Counter()),'local parents',sum(strict.values()))

