import csv,collections
from pathlib import Path
p=Path('map/v143')
def rows(s):
 with open('map/'+s+'.csv',encoding='utf-8-sig') as f:return list(csv.reader(f))[1:]
def save(s,h,rr):
 with open(p/(s+'.csv'),'w',newline='',encoding='utf8') as f:
  w=csv.writer(f);w.writerow(h.split());w.writerows(rr)
source=rows('audit/v90_variant_wl_v88_reselected_v90_base')
limits={(int(v[0]),v[1]):int(v[6]) for v in rows('v141/source_limits')}
def decode(r):
 m={};l={}
 for z in r[10].split():
  if z=='|':continue
  if '=' in z:d,z=z.split('=')
  m[z]=int(d)
 for z in r[11].split():
  w,b,d=z.split(':');m[w]=int(d)
 for z in r[12].split():
  w,i,t=z.split(':');l[w]=(int(i),int(t))
 return m,l
def tr(w,t):
 x=ord(w[0])-97;y=int(w[1:])-1
 if t&1:x,y=y,x
 return chr(97+(14-x if t&2 else x))+str(1+(14-y if t&4 else y))
pages=[decode(r) for r in source]
contexts=collections.defaultdict(set);contexts[0].add(33)
def bound(i,w,c):return min(c,limits.get((i,w),pages[i][0][w]),int(source[i][5]))
for i in sorted(range(len(source)),key=lambda i:int(source[i][2])):
 assert contexts[i]
 for c in contexts[i]:
  for w,(k,t) in pages[i][1].items():contexts[k].add(bound(i,w,c))
save('contexts','parent cap',[(i,c) for i in contexts for c in sorted(contexts[i])])
pending={int(r[0]) for r in rows('v141/pending')}
history={int(r[0]) for r in rows('v137/unconfirmed')}
failed={int(r[0]) for r in rows('v141/audit') if r[12]!='1'}
failed.update(int(r[0]) for r in rows('v136/opening31') if r[1]=='engine_failed')
jobs=[]
for v in rows('v140/补证总表'):
 k=int(v[0]);path=v[12].lower().split();i=0;cap=33;ts=[]
 for j in range(1,len(path),2):
  w=path[j]
  for t in ts:w=tr(w,t)
  cap=bound(i,w,cap)
  if j+2<len(path):
   i,t=pages[i][1][w];ts.append(t)
 caps=sorted({bound(i,w,c) for c in contexts[i]})
 assert min(caps)==int(v[3]) and cap in caps and pages[i][0][w]==int(v[2])
 jobs.append([k,i,w,v[2],cap,min(caps),max(caps),' '.join(map(str,caps)),int(k in history),int(k in pending),int(k in failed),' '.join(path)])
save('all','task parent white original route tight widest caps historical pending failed path',jobs)
todo=[r for r in jobs if any(r[8:11]) or r[5]!=r[6]]
print(len(history),len(failed),len(todo),len(contexts),sum(map(len,contexts.values())))
save('jobs','task parent white original route tight widest caps historical pending failed path',todo)
