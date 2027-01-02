import csv,collections
from pathlib import Path
p=Path('map/v142')
def read(f):
 with open(f,encoding='utf-8-sig') as inp:return list(csv.reader(inp))[1:]
def save(f,h,rows):
 with (p/f).open('w',encoding='utf-8-sig',newline='') as out:
  w=csv.writer(out);w.writerow(h.split());w.writerows(rows)
pages=read('map/audit/v90_variant_wl_v88_reselected_v90_base.csv')
strict={(int(r[0]),r[1]):int(r[6]) for r in read('map/v141/source_limits.csv')}
def transform(s,t):
 x=ord(s[0])-97;y=int(s[1:])-1
 if t&1:x,y=y,x
 return chr(97+(14-x if t&2 else x))+str(1+(14-y if t&4 else y))
def trace(path):
 node=0;tr=[];cap=33;out=[]
 for n in range(1,len(path),2):
  a,b=path[n:n+2]
  for t in tr:a,b=transform(a,t),transform(b,t)
  r=pages[node];limit=0;actual=r[9]
  for token in r[10].split():
   if '=' in token:value,token=token.split('=')
   if token==a:limit=int(value)
  for token in r[11].split():
   w,m,c=token.split(':')
   if w==a:limit=int(c);actual=m
  assert limit and b==actual,(node,a,b,actual)
  eff=strict.get((node,a),limit)
  cap=min(cap,eff,int(r[5]))
  out.append([n+2,node,path[n].upper(),path[n+1].upper(),a,b,limit,eff,cap])
  if n+2<len(path):
   _,i,t=next(v.split(':') for v in r[12].split() if v.startswith(a+':'))
   tr.append(int(t));node=int(i)
 return out
rows=[]
tests={v[0]:v for v in read(p/'compare111.csv')}
for r in read('map/v141/原未定111按已走手数.csv'):
 seq=r[17].lower().split();v=trace(seq);k=r[1];a=tests[k];assert int(r[4])<=v[-1][-1]
 rows.append([k,r[0],r[2],r[3],v[-1][-1],r[4],a[4],a[5],a[6],a[7],a[8],a[9],r[17]])
 if k=='24659':save('24659逐层限手.csv','黑手数 父编号 实战白 实战黑 内部白 内部黑 原局部限 加入wl后限 仅本路线累计限',v);print(v)
save('111个入口对照.csv','编号 已走 上轮状态 原局部限 仅本路线累计限 合并继承限 原招原限短杀 原招继承限短杀 换招原限候选上界 候选 换招继承限候选上界 候选 当前路线',rows)
print(collections.Counter((r[2],r[4]>int(r[5]),int(r[6])>0) for r in rows))
print('same as local',sum(r[4]==int(r[3]) for r in rows))
print('matched',sum(0<int(r[6])<=r[4] for r in rows))
print('37 matched',sum(0<int(r[6])<=r[4] and r[2]=='同层仍未定' for r in rows))
