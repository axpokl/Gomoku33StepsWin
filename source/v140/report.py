import csv,collections
from pathlib import Path
from collections import Counter
p=Path("map/v140")
def rows(path):
 with Path(path).open(encoding='utf-8-sig',newline='') as f:return list(csv.reader(f))[1:]
def read(path):return {int(r[0]):r for r in rows(path)}
def save(file,h,t):
 with (p/(file+'.csv')).open('w',encoding='utf-8-sig',newline='') as f:
  w=csv.writer(f);w.writerow(h.split());w.writerows(t)
def totals(ks,r,j):return sum(int(r[k][j]) for k in ks)
old=read('map/v139/accepted.csv');start=read('map/v139/pending.csv')
prev=read('map/v139/本轮逐节点结果.csv')
f=p/'final'
a=read(f/'audit.csv');l=read(f/'pending.csv');cl=read(f/'classes.csv')
swap=read(f/'replacement.csv');rap=read(p/'round18_entry.csv')
assert len(swap)==len(rap)==202 and all(0<int(r[2])<=int(r[1]) for r in rap.values())
e=read(p/'round17.csv');d=read(p/'deep.csv');x=read(p/'exact3.csv')
ce=read('map/v137/限手反例447.csv')
acc={k:v for k,v in a.items() if v[10:14]==['1','1','1','0']}
new=set(acc)-set(old)
assert set(old)<=set(acc) and new<=set(start) and not new&set(l)
assert set(acc)|set(l)==set(range(1,25168)) and not set(acc)&set(l)
assert len(e)==1544 and len(d)==111 and len(x)==230 and len(ce)==447
assert set(e)|set(d)|set(ce)==set(start) and set(x)<=set(ce)
assert all(int(r[6])<=int(r[5]) and sum(map(int,cl[k][2:5]))==int(r[8]) and int(cl[k][5])==0 for k,r in acc.items())
assert all(int(r[5])>0 and int(r[5])<=int(r[2]) for k,r in prev.items() if k in start)
save('accepted','task round parent white black deadline total pages tactics book_refs local_pass wl_pass rapfi_entry conflict',[acc[k] for k in sorted(acc)])
caps={k:int(r[4]) for k,r in enumerate(rows('map/v135/missing.csv'),1)}
routes={k:r[5] for k,r in read('map/v135/routes.csv').items()}
for r in rows('map/v135/inherited.csv'):
 if not int(r[7]) and not int(r[8]) and not int(r[6]):
  i=len(caps)+1;caps[i]=int(r[3]);routes[i]=r[9]
assert len(caps)==len(routes)==25167 and all(caps[k]==int(prev[k][2]) for k in start)
assert all(int(r[6])<=caps[k] for k,r in acc.items())
def signal(k):return int(d[k][3]) if k in d else int(prev[k][4])
def result(k):
 if k in acc:return '限内通过'
 if k in ce and k not in swap:
  if k in x:
   r=x[k]
   if int(r[2])==int(r[3]):return '同层黑招全部超限'
   if r[5]:return '原招超限，有替代'
   return '原招超限，换招未定'
  return '原招超限，有替代' if ce[k][8] else '同层黑招全部超限'
 if not signal(k) and k not in swap:return '较紧目标未算定'
 if k in a and int(a[k][1])>=14:
  v=a[k]
  if int(v[13]):return '同局应手冲突'
  if v[10]!='1':return '局部证明未过'
  if v[11]!='1':return '深层旧限未过'
  if v[12]!='1':return '入口复核未过'
 return '白防未齐'
origin=read(p/'source.csv')
def bucket(k):
 n=int(e[k][6])
 return '0' if not n else '1' if n==1 else '2 至 5' if n<=5 else '6 至 40' if n<=40 else '41 至 199' if n<200 else '200 以上'
h='编号 当前结论 上轮结论 原局部限 继承限 原招原限内报胜上界 原招继承限内报胜上界 已验上界 已验减原限 已验减继承限 本轮扩展前缺口 本轮首个卡点局部坐标 最近候选批次 最近候选上界 局部回放 深层旧限 入口复核 冲突 白防反例 替代黑招 深搜节点预算 搜索深度 原入口路线 换招后复核上界 替代路线 扩展方式'
records=[]
for k,v in sorted(start.items()):
 r=a.get(k);q=d.get(k);b=e.get(k);u=int(acc[k][6]) if k in acc else None
 records.append([k,result(k),prev[k][1],caps[k],v[4],prev[k][5],signal(k) or '',u,u-caps[k] if u else '',u-int(v[4]) if u else '',b[6] if b else '',b[10].upper() if b else '',r[1] if r else '',r[6] if r else '',*(r[10:14] if r and r[13]=='0' else ['','','',r[13] if r else '']),prev[k][12],(swap[k][2] if k in swap else '').upper(),q[7] if q else '',q[6] if q else '',v[6].upper(),rap[k][2] if k in rap else '',swap[k][5].upper() if k in swap else '',('快速' if origin[k][1]=='quick' else '常规') if k in origin else '换招' if k in swap else ''])
for name,subset in [('本轮逐节点结果',start),('本轮新通过',new),('剩余全部',l),('最终未算定',[k for k in d if not signal(k)]),('限手反例',ce),('待补白与复核',set(l)-(set(ce)-set(swap))-set(d))]:
 save(name,h,[r for r in records if r[0] in subset])
save('补证总表','编号 状态 原局部限 继承限 通过上界 上界减原限 采纳批次 展开页 成五 VCF VCT 旧谱引用 原入口路线 替代路线',[[k,result(k),caps[k],a[k][5] if k in acc else l[k][4],*([acc[k][6],int(acc[k][6])-caps[k],acc[k][1],acc[k][7],*cl[k][2:5],acc[k][9]] if k in acc else ['']*8),routes[k].upper(),swap[k][5].upper() if k in swap else ''] for k in sorted(caps)])
doc=['# v140 原谱限手与补白验收','',f'从 v139 的 2,102 个未通过入口出发，本轮新增 **{len(new):,}** 个通过，剩余 **{len(l):,}** 个。对战仍使用 v134。本轮是候选验收，尚未发布。','',
'原局部限指 v94 放宽前该入口的总手数。继承限还取上级和旧谱较紧要求。手数从黑 H8 开始，黑白各落一次算两手。Rapfi 报胜是搜索上界，不能推断最短杀。','',
'计入通过须有对应的入口黑招复核，全部合法白防有应手，局部直接成五或能以 VCF、VCT 证书回放，旧谱引用可用，并满足深层限手且无应手冲突。短杀最多续走 12 手，5,000 节点，10 毫秒。第 14 批起 Rapfi 复核固定入口，后续由本地证书及旧谱引用验证。','']
def tab(title,h,t):
 doc.extend(['## '+title,'','| '+' | '.join(h.split())+' |','|'+'---|'*len(h.split())])
 for row in t:doc.append('| '+' | '.join(f'{a:.2%}' if isinstance(a,float) else f'{a:,}' if isinstance(a,int) else str(a) for a in row)+' |')
 doc.append('')
def group(keys,fn):
 g=collections.defaultdict(list)
 for k in keys:g[fn(k)].append(k)
 return sorted(g.items())
def dist(title,keys,fn):
 tab(title,'类别 数量 占比',[[s,len(ks),len(ks)/len(keys)] for s,ks in group(keys,fn)]+[['合计',len(keys),1.]])
parents=read(f/'parents.csv');op=rows(f/'root.csv')
base=1370432
t=[]
for s,n,pre,now in [('原叶入口',1395599,base+len(old),base+len(acc)),('待补证入口',25167,len(old),len(acc)),('原谱父局面',6554,sum(r[6]=='0' for r in read('map/v139/parents.csv').values()),sum(r[6]=='0' for r in parents.values())),('白二落点',224,sum(int(r[5])>0 for r in rows('map/v139/root.csv')),sum(int(r[5])>0 for r in op))]:
 t.append([s,n,pre,now,now-pre,n-now,now/n])
tab('累计完成情况','单位 总数 上轮完成 本轮累计 新增 剩余 完成率',t)
doc.extend(['本轮白二新增 I3，黑应 H7，已验总上界 31 手。原招补白与复核通过 340 个，替代招通过 202 个。原招中 337 个复用相同局面的限内记录，3 个重新搜索，202 个替代招均由 Rapfi 重新搜索确认。本轮两路扩展分别完成 460 和 1,097 个，覆盖全部入口后停止重复扩展，去重 13 个，合计 1,544 个。',''])
doc.extend(['原谱 1,402,772 条白防边中，7,173 条通向下层父局面，其余 1,395,599 条是原叶入口。初验缺 24,354 个，收紧上级限手后重开 813 个，共 25,167 个待补证。父局面须所有白防及其下层均通过才算完成。',''])
dist('本轮 2,102 个入口的互斥结果',start,result)
tab('按上轮状态追踪','上轮状态 数量 新通过 剩余 转化率',[[s,len(ks),len(set(ks)&new),len(set(ks)&set(l)),len(set(ks)&new)/len(ks)] for s,ks in group(start,lambda k:prev[k][1])])
dist('剩余入口的工作分布',l,result)
tab('按本轮继承限细分','总限 入口 新通过 已报胜待补或复核 原招超限 未算定 通过率',[[s,len(ks),len(set(ks)&new),sum((signal(k)>0 or k in swap) and k in l for k in ks),len(set(ks)&(set(ce)-set(swap))),sum(result(k)=='较紧目标未算定' for k in ks),len(set(ks)&new)/len(ks)] for s,ks in group(start,lambda k:int(start[k][4]))])
for label,ks in [('新增',new),('累计补证',acc)]:
 dist(label+'通过入口的手数差（已验上界减原局部限）',ks,lambda k:int(acc[k][6])-caps[k])
 dist(label+'通过入口的手数差（已验上界减继承限）',ks,lambda k:int(acc[k][6])-int(acc[k][5]))
dist('本轮按原黑招 Rapfi 已知报胜上界减原局部限分组',start,lambda k:int(prev[k][5])-caps[k])
dist('未过入口中，原招已知报胜上界比继承限多几手',l,lambda k:max(0,int(prev[k][5])-int(start[k][4])))
doc.extend(['上表的 0 包含限内报胜但证明未齐的入口。正值只代表已有报胜线路超过目标，不证明必须多走这么多手。',''])
t=[]
for s,ks in [('本轮新通过',new),('累计补证通过',acc)]:
 vals=[totals(ks,cl,i) for i in (2,3,4)]
 t.append([s,len(ks),totals(ks,acc,7),*vals,sum(vals),totals(ks,acc,9)])
tab('展开后的验证工作量','范围 入口 展开页 成五 VCF VCT 战术叶合计 引用次数',t)
doc.extend(['上述战术叶按回放次数统计，同一局面可重复出现。原谱保留的 1,370,432 个直接验证入口另有成五 241,505、VCF 818,797、VCT 310,130。两类计数单位不同。',''])
tab('加深搜索','继承限 复算数 限内报胜 未算定 未定占比',[[s,len(ks),sum(bool(signal(k)) for k in ks),sum(not signal(k) for k in ks),sum(not signal(k) for k in ks)/len(ks)] for s,ks in group(d,lambda k:int(d[k][1]))])
doc.extend(['上轮每个未定入口预算 1.2 亿节点，本轮改用另一棋盘方向，每个预算 2 亿。原局部限内已有报胜。未算定只表示当前未找到更紧目标的杀法。',''])
dist('原招出现白防反例的 447 个入口',ce,lambda k:('替代招'+result(k)) if k in swap else result(k))
dist('202 个替代招的实际坐标',swap,lambda k:swap[k][2].upper())
dist('本轮限内报胜后重新补白或复核的 1,544 个原招',e,result)
tab('补白难度与完成情况','首层初始缺口 入口 本轮形成候选 通过 待处理 通过率',[[n,len(ks),sum(int(e[k][8])>0 for k in ks),len(set(ks)&new),len(set(ks)-new),len(set(ks)&new)/len(ks)] for n,ks in sorted(group(e,bucket),key=lambda pair:int(pair[0].split()[0]))])
tab('按扩展方式统计','方式 入口 形成候选 通过 通过率',[[n,len(ks),sum(int(e[k][8])>0 for k in ks),len(set(ks)&new),len(set(ks)&new)/len(ks)] for n,ks in group(e,lambda k:'快速' if origin[k][1]=='quick' else '常规')])
doc.extend(['常规与快速从队列两端处理。常规优先复查深层旧限、冲突和小缺口，快速从大缺口开始，使用较少的下层引擎提示。两组难度不同，不能用通过率直接比较算法。首层初始缺口表示本轮在补白前待单独求解的白防数。未完成的首个卡点表示本次搜索停止处，不能当作超限反例。',''])
dist('本轮补白前的首层缺口（1,544 个入口）',e,lambda k:'0' if not int(e[k][6]) else '1至5' if int(e[k][6])<=5 else '6至40' if int(e[k][6])<=40 else '41及以上')
g={r[0]:int(r[1]) for r in rows(p/'groups.csv')}
back=rows(p/'backtrack.csv')
assert len(back)==8 and sum(g.values())==245
tab('同层无解后的回退搜索','前序路线 关联入口 黑招候选 总手上界 深度 节点预算',[[r[6].upper(),g.get(r[6],'共同上层'),r[2].upper(),int(r[3]) or '未定',int(r[4]),int(r[5])] for r in sorted(back,key=lambda v:v[6])])
doc.extend(['回退搜索目标为 21 手。共同上层与前面分组有重叠。结果仅作回退线索，未计入通过。',''])
doc.extend(['对其中 230 个同层未定入口遍历所有合法替代黑招。每招只需找到一种有效白防即可否定该招，未找到则保留未知或另列替代。本轮 201 个入口找到替代，29 个同层全部超限。另加既有的 #24624，共复核 202 个替代招。仅通过验收的替代才计入补证，未写入对战。responses3.csv 中 -1 为反例，0 为未知，1 为找到替代。',''])
tab('按父局面层级统计','已走手数 父局面 全白防完成 未完成 完成率 待证白防边',[[s,len(ks),sum(parents[k][6]=='0' for k in ks),sum(parents[k][6]!='0' for k in ks),sum(parents[k][6]=='0' for k in ks)/len(ks),totals(ks,parents,6)] for s,ks in group(parents,lambda k:int(parents[k][1]))])
doc.extend(['白二已完成的落点及总手数为 '+'、'.join(r[0].upper()+'（'+r[5]+'）' for r in op if int(r[5]))+'。其余白二仍有下层缺口。','',
'## 逐点文件','', ' · '.join('['+s+']('+s+'.csv)' for s in ['本轮逐节点结果','本轮新通过','剩余全部','待补白与复核','限手反例','最终未算定','补证总表','final/parents','final/root','exact3','responses3','final/replacement','groups','backtrack']),'',
'逐点文件中的空白表示没有对应结果。最近候选可能来自旧批次，局部回放、深层旧限及入口复核的 1 表示该项通过，0 表示未过。冲突列 1 表示存在冲突。首个卡点为扩展程序局部坐标，不能直接拼接实战路线。root.csv 的 admitted_bound 为 0 表示尚未闭合。'])
(p/'最终统计.md').write_text('\n'.join(doc),encoding='utf-8-sig')
assert all(len(r)==14 for r in rows(p/'补证总表.csv'))
assert len(rows(p/'剩余全部.csv'))==len(l)
assert set(read(p/'本轮新通过.csv'))==new
assert len(rows(p/'最终未算定.csv'))==111
assert len(records)==2102 and all(len(r)==len(h.split()) for r in records)
print(t,Counter(result(k) for k in start),len(new),len(l))


