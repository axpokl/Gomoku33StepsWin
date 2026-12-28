from pathlib import Path
from collections import Counter
import csv,re
def rows(p):
 with (Path('map/v107/final')/p).open(encoding='ascii',newline='')as f:yield from csv.DictReader(f)
def cell(s):return ord(s[0])-97+15*(int(s[1:])-1)
def parse(s):return [cell(p)for p in re.findall('[a-o][0-9]+',s)]
def rot(p,t):
 x,y=p%15,p//15
 if t&1:x,y=y,x
 return (14-x if t&2 else x)+15*(14-y if t&4 else y)
ts=[[rot(i,t)for i in range(225)]for t in range(8)]
def key(b,w):
 return min(tuple(tuple(sorted(t[i]for i in a))for a in (b,w))for t in ts)
need={key(parse(r['black']),parse(r['white'])):int(r['limit'])for r in rows('pending_unique.csv')}
actual={};seen=set();hist=Counter();n=0
for r in rows('paths.csv'):
 moves=list(map(cell,r['path'].split()))
 assert moves[0]==112 and len(moves)==len(set(moves))==int(r['ply'])
 assert r['parent']not in seen
 seen.add(r['parent'])
 b,w=moves[::2],moves[1::2]
 ds=set()
 for s in r['defenses'].split():
  x,y,d=s.split(':');x,y,d=cell(x),cell(y),int(d)
  assert x!=y and x not in moves and y not in moves and x not in ds and len(moves)+2<d<=int(r['limit'])<=33 and d%2
  ds.add(x);k=key(b+[y],w+[x]);actual[k]=min(actual.get(k,99),d);n+=1
 assert len(ds)==int(r['pending'])
 hist[len(ds)]+=1
assert actual==need and len(seen)==9384 and n==18001 and len(need)==17913
print('H8 paths',len(seen),'pending responses',n,'distinct leaves including limits',len(actual),'one',hist[1],'100+',sum(k for i,k in hist.items()if i>=100),'largest',max(hist))
print('OK')
