import csv,sys
from pathlib import Path
D=Path('map/v110')
if '25' in sys.argv:D=D/'ms25'
def mapping(row):
 return dict(a.split(':',1) for a in row.split())
def pt(w):return chr(ord('a')+w%15)+str(w//15+1)
def cell(s):return ord(s[0])-97+15*(int(s[1:])-1)
targets={}
for x in list(csv.reader((D/'targets.csv').open()))[1:]:
 targets.setdefault(x[0],{})[x[1]]=x
changed=switched=checked=0
with (D/'changes.csv').open('w',newline='') as f,(D/'play_00.csv').open() as new,open('map/v108/play_00.csv') as old,(D/'cap110.bin').open('rb') as cap,open('map/v109/cap108.bin','rb') as oc:
 out=csv.writer(f)
 out.writerow('row,parent,white,old_black,new_black,old_cap,new_cap,expanded'.split(','))
 next(new);next(old)
 for i,(l,r) in enumerate(zip(old,new)):
  a,b=l.rstrip().split(','),r.rstrip().split(',')
  assert a[:2]==b[:2] and int(a[2])>=int(b[2])
  c,d=oc.read(225),cap.read(225)
  assert len(c)==len(d)==225 and all(x>=y and bool(x)==bool(y) for x,y in zip(c,d))
  ma,mb=mapping(a[6]),mapping(b[6]);h=targets.pop(a[0],{})
  if h:
   links=mapping(b[7])
   for w,x in h.items():
    assert links[w].split(':')[0]==x[4] and ma.get(w,a[5])==x[2]
    checked+=1
  for w in (ma.keys()|mb.keys() if a[5]==b[5] else (pt(j) for j in range(225) if c[j])):
   m,n=ma.get(w,a[5]),mb.get(w,b[5])
   if m==n:continue
   k=cell(w);assert d[k]<=c[k]
   out.writerow([i,a[0],w,m,n,c[k],d[k],int(w in h)])
   changed+=1;switched+=w in h
assert not targets and i==333704
print('target_links',checked,'changes',changed,'switched_targets',switched,'cap_increases',0)

