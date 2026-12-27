import csv,re
from collections import Counter,defaultdict
def read(p):
 with open('map/'+p,encoding='utf-8-sig')as f:yield from csv.reader(f)
def key(moves):
 def tr(p,t):
  x,y=ord(p[0])-97,int(p[1:])-1
  if t&1:x,y=y,x
  return (14-x if t&2 else x)+15*(14-y if t&4 else y)
 return min(tuple(tuple(sorted(tr(p,t)for p in a))for a in (moves[::2],moves[1::2]))for t in range(8))
base={r[0]:r for r in list(read('v87/first.csv'))[1:]}

import zipfile,glob
src={}
for tag in ['wl','rapfi_raw']:
 with zipfile.ZipFile('map/original/'+tag+'.zip') as z:
  s=src[tag]=set();exact=set()
  for line in z.open(z.namelist()[0]):
   if b'f-15-15-h8-' not in line:continue
   m=re.search(rb'f-15-15-h8-([a-o]\d+)-b',line)
   if m:
    k=key(['h8',m[1].decode()]);s.add(k)
    if b',l,' in line:exact.add(k)
  print(tag,len(s),len(exact))
nodes={};npaths={}
with open(glob.glob('map/v86/*_rapfi.csv')[0],encoding='utf-8-sig')as f:
 for r in list(csv.reader(f))[1:]:
  b,w=[re.findall('[a-o][0-9]+',x)for x in r[3:5]]
  p=[s for pair in zip(b,w)for s in pair]+[b[-1]]
  nodes[key(p)]=r;npaths[int(r[0])]=p
def gap(p):
 for i in range(1,len(p),2):
  r=nodes.get(key(p[:i]))
  if r is None:return 'other'
  if not int(r[7]):return 'leaf'+str(i)
  if i==3:
   whitekeys={key(npaths[int(r[0])]+[x])for x in re.findall('([a-o][0-9]+):[0-9]+:[0-9]+',r[9])}
   if key(p[:4]) not in whitekeys:return 'missing4'
  children=[nodes0[int(x)]for x in re.findall(r':(\d+):\d+',r[9])]
  if key(p[:i+2]) not in children:return 'exit'+str(i+1)
 return 'inside'
nodes0={int(r[0]):k for k,r in nodes.items()}
print('root classes',len({key(['h8',i])for i in base if base[i][3]}))
fout=open('map/v105/lineage.csv','w',newline='')
writer=csv.writer(fout);writer.writerow(['version','unique13','missing_white2','missing_white4','different_black5','original_leaf5'])
for name in ['v104','v105']:
 try:rows=list(read(name+'/paths.csv'))[1:]
 except FileNotFoundError:continue
 d=defaultdict(set);opening=defaultdict(set);obs=Counter()
 for r in rows:
  if r[1]!='11':continue
  p=r[4].split();a=p[1];g=gap(p)
  for s in r[6].split():
   k=key(p+s.split(':')[:2]);d[k].add(g);opening[k].add(bool(base[a][3]))
   if not base[a][3]:obs[key(p[:2]) in src['wl'],key(p[:2]) in src['rapfi_raw']]+=1
 expected=set()
 for r in list(read(name+'/pending_unique.csv'))[1:]:
  b,w=[re.findall('[a-o][0-9]+',x)for x in r[1:3]]
  if len(b)==7:expected.add(key([s for pair in zip(b,w)for s in pair]+[b[-1]]))
 assert set(d)==expected
 assert all(len(x)==1 for x in d.values())
 c=Counter(next(iter(x))for x in d.values())
 assert sum(c[x]for x in ['exit2','missing4','exit4','leaf5'])==len(d)
 writer.writerow([name,len(d),c['exit2'],c['missing4'],c['exit4'],c['leaf5']])
 print(name,len(d),Counter(tuple(sorted(x)) for x in opening.values()),Counter(tuple(sorted(x))for x in d.values()),obs)

fout.close()

