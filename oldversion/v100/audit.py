from pathlib import Path
import csv,collections,sys
D=Path('map/v100')
def read(tag):
 files=sorted(D.glob(tag+'_*.csv'))
 assert len(files)==20
 for p in files:
  yield from csv.reader(open(p))
A=[list(map(int,r)) for r in read('search')]
assert all(len(r)==16 for r in A) and sorted(r[0] for r in A)==list(range(18020))
a={r[0]:r for r in A}
B=[list(map(int,r[1:])) for r in read('deep') if r[0]=='R']
assert sorted(r[0] for r in B)==sorted(t for t,r in a.items() if not r[11])
b={r[0]:r for r in B}
R=collections.defaultdict(list)
for r in read('rapfi'):
 t=int(r[0])
 assert int(r[2])==a[t][5]-1 and int(r[3])==33
 R[t].append(int(r[7]))
assert set(R)=={t for t,v in a.items() if v[5]>=5 and v[6]>=60}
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
before,after=positions(99),positions(100)
print(before,after)
with open(D/'expansion_cost.csv','w',newline='') as f:
 w=csv.writer(f,lineterminator='\n')
 w.writerow(['ply','v99_pending','v100_pending','v99_white_moves','v100_white_moves'])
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
