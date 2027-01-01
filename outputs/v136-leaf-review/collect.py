from pathlib import Path
import csv, json, re, collections as C
home=Path.cwd()
out=Path("outputs/v136-leaf-review")
def req(condition,message):
 if not condition: raise ValueError(message)
def table(name):
 with open("map/"+name+".csv",encoding='utf-8-sig',newline='') as f:
  rows=csv.reader(f);next(rows)
  return [r for r in rows if len(r)>1]
def index(rows):
 q={int(r[0]):r for r in rows}
 req(len(q)==len(rows),'duplicate ID')
 return q
def log(name):
 s=Path("map/"+name+".log").read_text(encoding='utf-8-sig')
 return {k:int(v) for k,v in re.findall(r'([a-zA-Z_][a-zA-Z_0-9]*)=(\d+)',s)}
old=log('v135/baseline');trial=log('v136/audit7');pub=log('v134/replay')
initial=len(table('v135/missing'));limits=table('v135/inherited'); raw=table('v136/source_limits')
ver=index(table('v136/accepted'));audit=index(table('v136/audit'));pend=index(table('v136/pending'));prev=index(table('v135/pending'))
rap=index(table('v136/全部复算5076'));hard=index(table('v136/Rapfi未过全部'))
added=index(table('v136/新通过的叶子'));extra=index(table('v136/raw_recheck'))
req(initial==old['missing'] and old['verified']+initial==old['leaves'],'v90 baseline')
req(not ver.keys() & pend.keys() and set(ver)|set(pend)==set(range(1,25168)), 'id space')
req(set(rap)==set(prev) and set(rap)-set(ver)==set(pend),'coverage')
req(set(hard)=={k for k,t in rap.items() if int(t[11])==0},'engine')
req(not set(added)&set(hard) and set(added)=={k for k,v in ver.items() if int(v[1])>=6},'accepted')
req(set(added)=={k for k in rap if k in ver and prev[k][5]=='search'},'pass ids')
req(len(extra)==118 and set(extra)=={k for k in pend if pend[k][5]=='recheck'},'cap tags')
req(len([r for r in limits if not int(r[8]) and not int(r[7]) and int(r[5]) and not int(r[6])])==len(ver)+len(pend)-initial,'inherited')
defense={int(r[0]):r[3].upper() for r in table('v136/six_ply')+table('v136/extra_six')+table('v136/extra_four') if r[-1]=='1' and int(r[0])>0}
for row in table('v136/two_ply')+table('v136/extra_two'):
 if row[7]=='0':defense[int(row[0])]=row[4].upper()
req({t:r[8] for t,r in rap.items() if r[8]}==defense,'witness mismatch')
req(not set(hard)&set(ver),'lost admitted')
gate=sum(1 for e in audit.values() if e[11]=='0')
req(set(audit)==set(ver)|set(extra),'recheck alignment')
req(all(v[10:14]==['1','1','1','0'] and int(v[5])>=int(v[6]) for v in ver.values()),'gate passed')
req(all(int(v[2])>=int(v[3]) for v in added.values()),'added cap')
prov={'search':'补白旧叶','recheck':'局部原限复查','engine_failed':'上轮待核开局'}
details=[];mix=C.Counter();over=C.Counter();hand=C.Counter();origin=C.Counter();opening=C.Counter()
for id,v in rap.items():
 originKey=prev[id][5]
 d,l,rem,win=map(int,[v[3],v[4],v[5],v[11]])
 req(d+rem==l and win<=l and (win==0)==(id in hard),'budget')
 path=v[10].upper(); pathpts=path.split()
 req(len(pathpts)==len(set(pathpts))==d and d%2 and pathpts[0]=='H8' and (int(prev[id][4])==l or originKey=='engine_failed' and int(prev[id][4])==33 and l==31) and path==prev[id][6].upper(),'route')
 status=0 if id in ver else 1 if win else 2 if v[8] else 3
 req((id in pend)==bool(status),'overlap')
 mix[originKey,status]+=1;hand[rem,status]+=1;origin[l,status]+=1;opening[v[2],status]+=1
 if status>0:
  edge=audit.get(id)
  diff=int(edge[6])-int(edge[5]) if edge and not int(edge[11]) else None
  if diff!=None:over[diff]+=1
  details.append([id,['','引擎过，待本地补证','有反例','限内未确认'][status],prov[originKey],v[2],d,l,rem,win or None,v[8] or None,diff,int(v[12]),path])
def group(counter):
 return [[v]+[counter[v,j] for j in range(4)] for v in sorted(set(x for x,_ in counter))]
byop=sorted(group(opening),key=lambda x:(-x[3]-x[4],-x[2],x[0]))
depth=group(hand)
cap=group(origin)
groups=[[prov[v]]+[mix[v,j] for j in range(4)] for v in prov]
openings=table('v136/root')
parents=table('v136/parents')
original=table('v135/parents')
req(len(original)==len(parents)==old['parents'] and len(openings)==224,'rollup')
parentsDone=sum(int(r[6])==0 for r in parents)
starts=[[r[0].upper(),r[1].upper(),int(r[2]),int(r[5]) or None] for r in openings]
roll=[]
for d in sorted(set(int(x[1]) for x in parents)):
 arr=[r for r in parents if int(r[1])==d]
 roll.append([d,len(arr),sum(int(r[6])==0 for r in arr),sum(int(r[6]) for r in arr),sum(int(r[3]) for r in arr)])
rounds=[]
for i in range(1,8):
 g=[r for r in audit.values() if int(r[1])==i]
 passed=[r for r in ver.values() if int(r[1])==i]
 rounds.append([i,len(g),len(passed)]+[sum(int(r[j]) for r in passed) for j in (7,8,9)])
def nx(n):return int(n)
ref=[len(t) for t in [table('v136/round6jobs'),table('v136/round7jobs')]]
oldbefore=sum(int(r[6])==0 for r in original)
bydef=sorted(C.Counter(int(r[3]) for r in hard.values()).items())
req(sum(int(x[5]) for x in hard.values() if x[8] and int(x[5])==2)==420,'remaining')
req(sum(1 for r in hard.values() if r[8])==444 and len(hard)==712 and len(rap)==5076,'input size')
req(sum(r[1] for r in roll)==6554 and len(details)==4968 and len(set(x[0] for x in details))==4968,'counts')
data=dict(old=old,trial=trial,pub=pub,add=len(limits),known=len(raw),N=initial,
          extra=len(ver)+len(pend)-initial,parentsDone=parentsDone,entered=ref,
          groups=groups,details=sorted(details,key=lambda r:(-r[1].startswith('有'),r[6],r[0])),
          depth=depth,cap=cap,byop=byop,over=sorted(over.items()),rounds=rounds,roll=roll,
          starts=starts,new=sorted([[int(r[j]) for j in range(7)]+[r[7]] for r in added.values()]),
          refs=[len(table('v136/black15')),len(table('v136/black17')),len(table('v136/defense_17'))])
print('OK',groups,roll[:2],rounds[-2:],sorted(over.items()),byop[:2],depth[:3],cap[:2],oldbefore,parentsDone,data['refs'])
print('totals',old['leaves']-len(details),100*(old['leaves']-len(details))/old['leaves'],len(ver)*100/25167)
print('root',len([x for x in starts if x[3]]),[x for x in starts if x[3]][:2], 'public',pub['leaves'])
(out/'inputs.json').write_text(json.dumps(data,ensure_ascii=False),encoding='utf8')
