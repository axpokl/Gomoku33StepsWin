from pathlib import Path
import csv,struct,sys
p=Path('map/v140')
def rows(n):
 with (p/(n+'.csv')).open() as f:return list(csv.reader(f))
def index(n):
 t=rows(n);data={}
 with (p/(n+'.tmp')).open('rb') as f:
  for r in t[1:]:
   assert len(r)==12
   k=int(r[0]);count=int(r[8]);off=f.tell();assert k not in data
   if count:
    assert struct.unpack('<ii',f.read(8))==(k,count)
    f.seek(248*count,1)
   data[k]=(r,off,f.tell()-off,n)
  assert f.tell()<=(p/(n+'.tmp')).stat().st_size
 return data
slow=index('round17')
fast=index('quick')
ids={int(r[0]) for r in rows('round17jobs')[1:]}
print('slow fast overlaps union required',len(slow),len(fast),len(set(slow)&set(fast)),len(set(slow)|set(fast)),len(ids))
assert set(slow)|set(fast)==ids
if 'merge' in sys.argv:
 (p/'slow').mkdir(exist_ok=True)
 assert not (p/'slow/round17.csv').exists()
 with open(p/'joined.tmp','xb') as out,open(p/'joined.csv','x',newline='') as f,open(p/'source.csv','x',newline='') as z:
  w=csv.writer(f);w.writerow(rows('round17')[0]);u=csv.writer(z);u.writerow(['task','source'])
  for k in sorted(ids):
   r,off,size,n=min([a[k] for a in (slow,fast) if k in a],key=lambda v:(not v[2],int(v[0][9]),v[3]=='quick'))
   if size:
    with (p/(n+'.tmp')).open('rb') as g:
     g.seek(off);b=g.read(size);assert len(b)==size;out.write(b)
   w.writerow(r);u.writerow([k,n])
 assert len(index('joined'))==1544
 for ext in ('.csv','.tmp'):
  (p/('round17'+ext)).rename(p/'slow'/('round17'+ext))
  (p/('joined'+ext)).rename(p/('round17'+ext))
 assert len(index('round17'))==1544
