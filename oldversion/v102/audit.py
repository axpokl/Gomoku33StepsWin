from pathlib import Path
import csv,collections,sys
D=Path('map/v102')
def read(tag):
 files=sorted(D.glob(tag+'_[0-9][0-9].csv'))
 assert len(files)==20
 for p in files:
  yield from csv.reader(open(p))
A=[list(map(int,r)) for r in read('search')]
assert all(len(r)==16 for r in A) and sorted(r[0] for r in A)==list(range(616))
a={r[0]:r for r in A}
B=[list(map(int,r[1:])) for r in read('deep') if r[0]=='R']
assert sorted(r[0] for r in B)==sorted(t for t,r in a.items() if not r[11])
b={r[0]:r for r in B}
R=collections.defaultdict(list)
for r in read('rapfi'):
 t=int(r[0])
 assert int(r[2])==a[t][5]-1 and int(r[3])==33
 R[t].append(int(r[7]))
assert set(R)=={t for t,v in a.items() if v[5]<=7 and v[6]>=200}
assert all(len(z)==2 for z in R.values())
print('coverage',len(A),len(B),'Rapfi',len(R),'changed between budgets',sum(x!=y for x,y in R.values()))
print('candidate types',collections.Counter(v[3] for v in B))
if 'report' not in sys.argv:sys.exit()
def positions(ver):
 dist=collections.Counter()
 with open('map/v%d/pending_unique.csv'%ver) as f:
  for r in csv.DictReader(f):
   dist[sum(m.isalpha() for m in r['black']+r['white'])]+=1
 return dist
before,after=positions(101),positions(102)
print(before,after)
with open(D/'expansion_cost.csv','w',newline='') as f:
 w=csv.writer(f,lineterminator='\n')
 w.writerow(['ply','v101_pending','v102_pending','v101_white_moves','v102_white_moves'])
 for i in sorted(before.keys()|after.keys()):
  w.writerow([i,before[i],after[i],(225-i)*before[i],(225-i)*after[i]])
print('defenses',*(sum((225-k)*n for k,n in dist.items()) for dist in (before,after)))
moves=list(csv.DictReader(open(D/'impact.csv')))
n=0;h=0;prior=0
for m in moves:
 t=int(m['task'])
 if t in R:
  n+=1
  mv=(ord(m['new_move'][0])-97)+15*(int(m['new_move'][1:])-1)
  if m['old_move']!=m['new_move']:
   if mv in R[t]:h+=1
   else:prior+=1
print('rapfi requested / changed and matching / changed other',n,h,prior)
print('layer4',sum(a[int(x['task'])][4]>=710000 for x in moves))
print('limit increases',sum(int(r['new_max'])>int(r['old_max']) for r in csv.DictReader(open(D/'parents.csv'))))
print('additions',sum(1 for _ in csv.DictReader(open(D/'new.csv'))),'removed',sum(1 for _ in csv.DictReader(open(D/'removed.csv'))))
assert (D/'conflict.csv').stat().st_size==0
import itertools
C=[r for r in moves if r['kind']=='6' and b[int(r['task'])][8]>0]
print('active nested',len(C),collections.Counter(r['ply'] for r in C))
print('deep attempts',sum(r[9] for r in B),sum(r[9]>0 for r in B),sum(r[8]>0 for r in B))
print('nested',[(r['task'],r['ply'],r['exclusive_before'])for r in C[:5]])
with open(D/'nested.csv','w',newline='') as f:
 w=csv.DictWriter(f,fieldnames='task,layer,parent,ply,black,white,defense,old_move,new_move,new_bound,kind,distinct_before,exclusive_before'.split(',')+['subtree_rows'],lineterminator='\n')
 w.writeheader()
 for m in C:w.writerow(dict(m,subtree_rows=b[int(m['task'])][8]))
t=list(csv.DictReader(open(D/'tail_replace.csv')))
print('tail',len(t),sum(m['black']!=m['old_black'] for m in t))
print('parents',collections.Counter(int(m['new_max'])-int(m['old_max']) for m in csv.DictReader(open(D/'parents.csv'))))
print('rapfi budgets',collections.Counter(m[4] for m in read('rapfi')))
with open(D/'upstream.csv') as f: rows=sorted(csv.DictReader(f),key=lambda r:-int(r['exclusive']))
with open(D/'upstream.csv','w',newline='') as f:
 w=csv.DictWriter(f,fieldnames=rows[0].keys(),lineterminator='\n')
 w.writeheader();w.writerows(rows)
for ply in ('5','7','9'):
 x=[int(r['exclusive']) for r in rows if r['ply']==ply]
 print(ply,len(x),sum(x),sum(x[:10]),sum(x[:100]),x[:3])


records={}
for tag in ('tail',):
 for r in read(tag):
  key=tuple(r[:2]);assert key not in records
  records[key]=r
print('successes',len(records),'max_us',max([0]+[int(r[7]) for r in records.values()]))
print('last move evidence',collections.Counter(r['kind']for r in t),'longer',sum(int(r['total'])>int(r['old_limit']) for r in t))


sources={}
for passno,(ver,tag) in enumerate(((102,'tail'),(101,'tail'),(101,'extra'),(101,'retry'))):
 for f in Path('map/v%d'%ver).glob(tag+'_[0-9][0-9].csv'):
  part=int(f.stem[-2:])+passno*20
  for r in csv.reader(open(f)):
   sources[part,int(r[0]),int(r[1])]=tuple(map(int,r[4:7]))
def xy(s):return ord(s[0])-97+15*(int(s[1:])-1)
for r in t:
 assert sources[int(r['part']),int(r['source']),xy(r['source_white'])]==(xy(r['source_black']),int(r['total']),int(r['kind']))
print('shared groups',collections.Counter(int(r['entries']) for r in t),'witness sources',collections.Counter(int(r['part'])//20 for r in t))
print('max depth allowed',collections.Counter(r[10]for r in B))
