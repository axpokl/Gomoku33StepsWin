from pathlib import Path
import csv,collections
p=Path('map/v141')
def read(path):
 with open(path,encoding='utf-8-sig') as f:return {int(r[0]):r for r in list(csv.reader(f))[1:]}
a=read('map/v140/最终未算定.csv')
b=read(p/'change.csv')
prior=read(p/'final/audit.csv')
assert set(a)==set(b) and len(b)==111
def save(n,h,r):
 with open(p/(n+'.csv'),'w',encoding='utf-8-sig',newline='') as f:
  w=csv.writer(f);w.writerow(h.split());w.writerows(r)
rows=[]
for k in sorted(a,key=lambda k:(len(a[k][22].split()),k)):
 r=a[k];q=b[k];v=prior.get(k);path=r[22].split();m=q[4].upper()
 assert len(path)==int(q[1]) and path[-1]==q[3].upper() and r[22]==q[9].upper()
 verified=int(q[6])>0
 if verified:assert m!=path[-1] and v[1]=='20' and v[10:14]==['1','1','1','0'] and int(v[6])<=int(r[4])
 rows.append([len(path),k,'换招已通过' if verified else '同层仍未定',r[3],r[4],int(r[4])-len(path),path[-1],r[5],r[21],r[20],m,q[5] if int(q[5]) else '',q[6] if verified else '',v[6] if verified else '',int(v[6])-int(r[3]) if verified else '',q[7],q[8],r[22],' '.join(path[:-1]+[m]) if m!=path[-1] else ''])
h='已走手数 编号 结论 原局部限 继承限 剩余可走手数 原黑招 原招原限内报胜 原招上次深度 原招上次节点预算 同层搜索首选 首选报胜总手 固定复核总手 已验总手上界 已验减原限 同层首选深度 额外试招数 原路线 同层候选路线'
save('原未定111按已走手数',h,rows)
save('仍未确定37按已走手数',h,[r for r in rows if not r[13]])
save('换招通过74按已走手数',h,[r for r in rows if r[13]])
assert sum(bool(r[13]) for r in rows)==74
print(collections.Counter((r[0],r[2]) for r in rows))
