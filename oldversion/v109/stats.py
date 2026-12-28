import csv,collections,sys
from pathlib import Path
import numpy as np
D=Path("map/v109")
def check(v):
 a=np.fromfile(D/f'time{v}.bin',dtype='<u4').reshape((-1,225))
 cap=np.fromfile(D/f'cap{v}.bin',dtype='u1').reshape(a.shape)
 code=np.fromfile(D/f'final{v}.bin',dtype='u1').reshape(a.shape)
 prior=np.fromfile(D/f'baseline{v}.bin',dtype='u1').reshape(a.shape)
 use=cap>0
 game=Path('map/v108' if v==108 else 'map/v107/extended')
 missing=set()
 slow=[]
 with (game/'play_00.csv').open() as f:
  for i,r in enumerate(csv.DictReader(f)):
   def cell(s):return ord(s[0])-97+15*(int(s[1:])-1)
   for link in r['links'].split():
    j=cell(link.split(':')[0]);assert use[i,j]and not code[i,j];use[i,j]=0
   if a[i].max()>100000 or (code[i][use[i]]==0).any():
    m=dict(t.split(':')for t in r['exceptions'].split())
    for j in np.flatnonzero(use[i]&((a[i]>100000)|(code[i]==0))):
     w=chr(97+j%15)+str(j//15+1);b=m.get(w,r['default'])
     if not code[i,j]:missing.add((r['parent'],w,b,str(cap[i,j])))
     if a[i,j]>100000:slow.append((int(a[i,j]),r['parent'],r['ply'],w,b,cap[i,j],code[i,j]&63,r['black'],r['white']))
 assert i+1==len(a)
 if v==107:
  old={(r['id'],*s.split(':'))for r in csv.DictReader(open(game/'ranked.csv'))for s in r['defenses'].split()}
  assert old==missing
 assert not np.any(code[~use]) and not np.any(a[~use])
 assert np.all((code[use]&63)<=cap[use])
 print(v,'records',int(use.sum()),'gaps',len(missing),'initial gaps',int((prior[use]==0).sum()),'slow',len(slow),'slowest',max(slow))
 with (D/f'slow{v}.csv').open('w',newline='')as f:
  w=csv.writer(f,lineterminator='\n');w.writerow('us parent ply defense reply limit total black white'.split());w.writerows(sorted(slow,reverse=True))
 cuts=[10,100,1000,10000,100000,1000000]
 names=['0-10us','10-100us','100us-1ms','1-10ms','10-100ms','100ms-1s','over1s']
 with (D/f'timing{v}.csv').open('w',newline='')as f:
  w=csv.writer(f,lineterminator='\n');w.writerow('range all five vcf vct unresolved cumulative'.split())
  data=[]
  for k in [use,use&(code>0)&(code<64),use&(code>=64)&(code<128),use&(code>=128),use&(code==0)]:
   data.append(np.bincount(np.searchsorted(cuts,a[k],side='left'),minlength=7))
  cumulative=0
  for name,line in zip(names,zip(*data)):
   assert line[0]==sum(line[1:]);cumulative+=line[0];print(name,*line,cumulative);w.writerow([name,*line,cumulative])
 print('time elapsed microseconds',a[use].sum(),'average',a[use].mean(),'at 100ms',int((a[use]==100000).sum()))
check(108)
check(107)
