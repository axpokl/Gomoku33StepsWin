from prepare import *
import struct
from collections import Counter,defaultdict
def read(n):return rows('v143/'+n)
def cn(n,h,data):
 with (p/(n+'.csv')).open('w',newline='',encoding='utf-8-sig') as f:
  w=csv.writer(f);w.writerow(h.split());w.writerows(data)
tasks={int(r[0]):r for r in read('all')};jobs={int(r[0]):r for r in read('jobs')}
old={int(r[0]):r for r in rows('v141/accepted')};left={int(r[0]):r for r in rows('v141/剩余入口')}
prior={int(r[1]):r for r in rows('v141/原未定111按已走手数')}
first={int(r[0]):r for r in read('rapfi')};fix={(int(r[0]),r[1]):int(r[2]) for r in read('fixed')}
assert len(read('long'))==65 and {v[0] for v in read('long') if v[3]=='0'}=={v[0] for v in read('deep')}
for r in read('long')+read('deep'):
 key=int(r[0]),r[1];fix[key]=int(r[3])
assert set(first)==set(jobs) and len(read("fixed"))==len(read("retry"))
assert set(old).isdisjoint(left) and len(old)+len(left)==25167
assert set(prior)<=history<=set(jobs) and set(left)<=set(jobs)
def combine(*a):return min([int(t) for t in a if int(t)] or [0])
def rap(k,m):
 r=first[k];return combine(fix.get((k,m),0),r[5] if m==jobs[k][11].split()[-1] else 0,r[7] if m==r[6] else 0)
def original(k):return jobs[k][11].split()[-1]
proofs=defaultdict(list)
for r in read('replayed'):
 k=int(r[0]);t=int(r[4]);m=r[1];found=rap(k,m)
 if r[7]=='1' and (not int(r[6]) or t<=int(r[6])) and 0<found<=t:
  proofs[k].append((t,m!=original(k),m,r))
certs={};idmap={(int(v[1]),v[2]):k for k,v in tasks.items()}
assert len(idmap)==25167
for k in left:
 if proofs[k]:
  v=min(proofs[k]);certs[k]=v[3]
base=(Path('map/v141/bound.dat')).read_bytes();assert len(base)==6554*225
keys=sorted((i,c) for i in contexts for c in contexts[i]);idx={r:n for n,r in enumerate(keys)}
results={};stats=[];roots=[];moves=[];links=[];adopt=set()
with open(p/'policy.dat','wb') as f:
 for i,c in sorted(keys,key=lambda v:-int(source[v[0]][2])):
  totals=bytearray(225);missing=0
  for w in pages[i][0]:
   b=ord(w[0])-97+15*(int(w[1:])-1);lim=bound(i,w,c)
   if w in pages[i][1]:
    j,t=pages[i][1][w];v=results[j,lim]
    links.append([idx[i,c],w,idx[j,lim],t,lim,v])
   else:
    v=base[i*225+b];k=idmap.get((i,w))
    if k in left:
     assert not v
     if k in certs and int(certs[k][4])<=lim:
      r=certs[k];v=int(r[4]);adopt.add(k);moves.append([idx[i,c],i,c,w,r[2],k,v,r[1],r[5],r[8]])
    if k in old:assert v==int(old[k][6])
   assert 0<=v<=lim,(i,w,v,lim)
   missing+=v==0;totals[b]=v
   if i==0:roots.append([w,lim,v])
  results[i,c]=0 if missing else max(totals)
  stats.append([idx[i,c],i,c,int(source[i][2]),len(pages[i][0]),missing,results[i,c]])
  f.seek(idx[i,c]*225);f.write(totals)
save('parents','page source cap ply legal missing bound',sorted(stats))
save('links','page white child transform limit bound',links)
save('root','white limit bound',roots);save('moves','page parent inherited white local_black task total display_black kind order',moves)
save('certificates','task black local ply total kind wlBlack withinTime order proof',[certs[k] for k in sorted(adopt)])
assert len(roots)==224 and (p/'policy.dat').stat().st_size==225*len(keys)
assert all(not int(r[5]) or results[0,33]==0 for r in stats)
D={}
for k,r in jobs.items():
 m=original(k);orig=rap(k,m);cap=int(r[4]);tight=int(r[5]);wide=int(r[6]);rec=certs.get(k)
 v=int(rec[4]) if rec else 0
 status='原有已过' if k in old else '全部限手通过' if 0<v<=tight else '展示路线通过，严限待解' if 0<v<=cap else '仅部分其他路线通过' if 0<v<=wide else '未新增通过'
 D[k]=[k,len(r[11].split()),left[k][3] if k in left else '原有已过',status,r[3],cap,tight,r[7],m.upper(),orig or '',first[k][1] if int(first[k][1]) else '',rec[1].upper() if rec else '',v or '',r[11].upper(),r[8],r[10]]
h='编号 已走 原状态 重算结论 原局部限 展示路线限 最严限 全部限手 原黑招 原招限内报胜上界 不限手初搜 新候选 新证明上界 原路线 历史712 历史复核失败'
for name,group in [('全部复算1127',jobs),('历史712',history),('原111',prior),('原37',set(prior)&set(left)),('原808',left),('尚未全部通过',[k for k in left if D[k][3]!='全部限手通过']),('展示路线待解决',[k for k in left if D[k][3] in ('未新增通过','仅部分其他路线通过')])]:
 cn(name,h,[D[k] for k in sorted(group,key=lambda k:(D[k][1],k))])
for name,g in [('old',left),('712',history),('111',prior),('37',set(prior)&set(left))]:
 print(name,Counter(D[k][3] for k in g),sum(bool(D[k][9]) for k in g))
print('replayed',sum(map(len,proofs.values())),len(adopt),'pages',len(keys),'complete',sum(bool(v) for v in results.values()),'roots',[(r[0],r[2]) for r in roots if r[2]])
print('groups',Counter((D[k][2],D[k][3]) for k in left))
print('24659',D[24659])
print('rapfi',sum(bool(r[9]) for r in D.values()),'left',sum(bool(D[k][9]) for k in left))
print('new by move',Counter(certs[k][1]==original(k) for k in adopt))

