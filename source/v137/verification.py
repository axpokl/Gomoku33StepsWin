from pathlib import Path
import csv
from collections import Counter,defaultdict
from openpyxl import Workbook
from openpyxl.styles import Font, Alignment, PatternFill
from openpyxl.cell import WriteOnlyCell
from openpyxl.utils import get_column_letter
from openpyxl.worksheet.filters import AutoFilter
from openpyxl import load_workbook
from datetime import datetime
p=Path('map/v137')
def data(file):
    with (p/file).open(encoding='utf-8-sig',newline='') as h:
        r=csv.reader(h)
        next(r)
        for a in r:
            if a:yield a
def index(file):
    return {int(a[0]):a for a in data(file)}
def both(a,b):return f'{a}/{b}'
def pct(n,d):return n/d if d else '—'
def num(n):return f'{n:,}'
def point(x):return int(x[1:])*15+ord(x[0])
def cap(s):return int(s) if s else 0
def head(file):
    with (p/file).open(encoding="utf-8-sig") as h:return next(csv.reader(h))
versions=[135,136,137]
accepted=[index(f'../v{v}/accepted.csv') for v in versions]
passed,previous,now=map(set,accepted)
prev=index('../v136/pending.csv')
left=index('pending.csv')
history=index('v94_trace.csv')
coverage=index('白防覆盖.csv')
suspect=index('未确认712.csv')
proof=index('proof_bounds.csv')
better=index('alternatives.csv')
past=index('pre94_search.csv')
deep=index('deep.csv')
jobs=index('round8jobs.csv')
audit=index('audit.csv')
initial=index('../v135/routes.csv')
raw=list(data('../v135/missing.csv'))
details={k:(int(raw[k-1][0]),r[-1]) for k,r in initial.items()}
for r in data('../v135/inherited.csv'):
    if not int(r[7]) and not int(r[8]) and not int(r[6]):
        details[len(details)+1]=int(r[0]),r[-1]
allids=set(details)
assert allids==set(range(1,25168)) and passed<=previous<=now
assert allids-now==set(left) and allids-previous==set(prev)==set(history)
assert not jobs.keys()&proof.keys() and set(proof)==set(suspect)
assert all(details[k][1]==h[-1] for k,h in history.items())
assert all(details[k][0]==int(r[1]) for k,r in left.items())
assert all(details[k][0]==int(r[2]) for k,r in accepted[-1].items())
assert all(float(r[6])<=float(r[5]) and r[10:14]==['1','1','1','0'] for r in accepted[-1].values())
assert len(coverage)==4524
parents=[index(f'../v{v}/parents.csv') for v in versions]
orig=index('../v135/status.csv')
root={r[0]:r for r in data('root.csv')}
game={r[0]:r for r in data('../v134/game_openings.csv')}
assert set(root)==set(game) and len(game)==224
parent=parents[-1]
parentids=defaultdict(list)
bywhite=defaultdict(list)
byply=defaultdict(list)
category={}
labels=['v135 已通过','v136 新通过','v137 新通过','白防有缺口','深层手数待查','固定黑招复算未过','同层所有黑招超限','原招超限，换招待查','原招超限，有替代','搜索未定']
zones=['原 v90 首检缺口','继承更紧上限后新增']
def signal(k):
    if k in jobs:return int(jobs[k][5])
    if k in deep:return int(deep[k][4])
    return 0
def before(k):
    if k in past:return int(past[k][6])
    return signal(k)
for k,(i,path) in details.items():
    pts=path.split()
    assert len(pts)==int(parent[i][1])+2 and pts[0]=='h8' and len(set(pts))==len(pts)
    parentids[i].append(k)
    bywhite[pts[1]].append(k)
    byply[len(pts)].append(k)
    if k in passed:t=0
    elif k in previous:t=1
    elif k in now:t=2
    elif k in audit and int(audit[k][1])>=8:t=4 if audit[k][12]=='1' else 5
    elif signal(k):t=3
    else:
        b=proof[k]
        q=int(better[k][1]) if k in better else int(b[6])
        t=9 if b[5]=='0' else {-1:6,0:7,1:8}[q]
    category[k]=t

kinds=index("proof_kinds.csv")
assert set(kinds)==set(audit)
def group(ids,fn):return Counter(fn(k) for k in ids)
def limit_state(k):
  a=audit[k]
  if int(a[6])>int(a[5]):return '入口上限超限'
  if int(a[11])==0:return '深层未过'
  return '通过'
def route(k):return 5 if int(audit[k][7]) else 4 if int(audit[k][9]) else int(kinds[k][2])
def state(k):
  return 0 if int(audit[k][6])<int(audit[k][5]) else 1 if int(audit[k][6])==int(audit[k][5]) else 2
def diff(k):return int(audit[k][5])-int(audit[k][6])
def counttype(ids):return [sum(int(kinds[k][i]) for k in ids) for i in [5,6,7,8]]
def stat(a):return Counter((int(r[3]),int(r[4])) for r in data(a))
tp=now-previous
from openpyxl.styles import PatternFill,Alignment,Font
from openpyxl.cell import WriteOnlyCell
from openpyxl.utils import get_column_letter
import os
from zipfile import ZipFile
import xml.etree.ElementTree as ET
output_dir=p
acc=accepted[-1]
assert len(now)==20958 and len(tp)==759
assert len(audit)==21065 and len(set(audit)-now)==107
assert len(proof)==712 and len(jobs)==4256
assert all(r[10]=='1' and r[13]=='0' for r in audit.values())
assert all(int(audit[k][5])==int(history[k][6]) for k in prev if k in audit)
assert all(int(audit[k][6])<=int(audit[k][5]) and audit[k][10:14]==['1','1','1','0'] for k in now)
assert all(int(audit[k][8])==sum(map(int,kinds[k][5:9])) for k in audit)
assert counttype(now)==[166557,2870509,388220,0] and counttype(tp)==[24784,420474,58960,0]
assert all(0<signal(k)<=int(history[k][6]) for k in prev if category[k] in [2,3,4,5])
assert all((int(history[k][4])>int(history[k][6]) and int(history[k][6])<before(k)<=int(history[k][4])) for k in prev if category[k] in (6,7,8))
direct=Counter()
for a in data('direct_kinds.csv'):
    t=int(a[4]);d=int(a[2]);deadline=int(a[6]);total=int(a[7])
    assert d<=total<=deadline and total-d<=12 and t in (1,2,3)
    direct[t,total==deadline]+=1
assert sum(direct.values())==1370432
routes=['待查','直接成五','直接 VCF','直接 VCT','整段引用 v134','展开白防']
names=['v135 通过','v136 通过','v137 通过','有报胜，白防仍缺','深层限手未过','深层和固定黑招均未过','所有同层黑招超本轮上限','固定招超限，换招待查','固定招超限，有替代','搜索未定']
def how(k):
    if k not in audit:return '没有完整候选'
    if state(k)==2:return '候选入口超限'
    if audit[k][11]=='0':return '深层限手未过' if audit[k][12]=='1' else '深层及固定招均未过'
    assert k in now
    return '严格通过'
def alone(k):
    if k not in audit:return '无完整候选'
    if route(k)==4:return '旧谱引用'
    if route(k)==3:return '入口直接 VCT'
    assert route(k)==5
    return '下级含 VCT' if int(kinds[k][7]) else '下级含 VCF' if int(kinds[k][6]) else '下级成五' if int(kinds[k][5]) else '下级全引用'
def numstr(v):return f'{v:,}' if isinstance(v,int) else str(v)
def ratio(n,d):return n/d if d else ''
def rawBound(k):return int(history[k][4])
def strictBound(k):return int(history[k][6])
def percent(v):
    if isinstance(v,float):return f'{v:.4%}' if 0<v<.001 else f'{v:.2%}'
    return numstr(v)
def check(k):
    if k not in prev:return '未纳入本轮入口加深'
    if signal(k):return '限内报胜'
    if k in past:return '仅宽限报胜'
    return '尚无报胜'
def info(k):
    a=audit.get(k);r=kinds.get(k);tr=history.get(k);b=proof.get(k)
    path=details[k][1].upper()
    return [k,names[category[k]],'通过' if k in now else '待查',check(k),signal(k) or '' if tr else '',before(k) or '' if tr else '',
        rawBound(k) if tr else '',int(a[5] if a else left[k][4]),int(a[6]) if a else '',diff(k) if a else '',
        routes[route(k)] if a else '无完整候选',alone(k),how(k),*([int(j) for j in a[10:13]] if a else ['']*3),
        *([int(j) for j in r[5:9]] if r else ['']*4),int(a[9]) if a else '',int(a[7]) if a else '',int(coverage[k][6]) if k in coverage else '',
        b[4].upper() if b else '',tr[13].upper() if tr else '',int(a[1]) if a else '',details[k][0],path]
def detail(name,ids):
    header='编号 当前状态 正式复核 入口搜索 本轮报胜总手 原限报胜总手 放宽前局部限 本轮限 候选总手上界 余量 证明方式 新增证明里出现的杀法 最后候选判定 局部复验 逐层旧限 固定招复算 新增成五 新增VCF 新增VCT 重放无结果 引用次数 展开页 首层缺点数 反例白点 替代黑招 最近候选轮次 父编号 原黑招实战路线'.split()
    values=[info(k) for k in ids];assert all(len(r)==len(header) for r in values)
    sheets.append((name,header,values))
    with (p/(name+'.csv')).open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.writer(f);w.writerow(header);w.writerows(values)
sheets=[]
doc=['# v137 五子棋验收条件与手数统计','',
'**通过**指当前入口形成可回放的限内证明。从黑 H8 计数，黑白落子各算一手。黑棋能保证在第 N 手或以前赢，就满足该入口的 N 手上限。白方可以选择最难防的一手，黑棋必须在所有白防下都守限。','',
'**报胜**指 Rapfi 在指定黑招之后返回限内杀棋结果。报胜可用于选招和排序。单独报胜、只找到一条进攻线、深层超过旧限、超时或搜索无结论均不计入通过。','',
'## 如何读手数','',
'已走 d 手，总限 N 手，本地短杀最多继续 min(12, N−d) 手。单次成功搜索最多 5,000 个节点、10 毫秒，回放证书核查白防。超过短杀预算时可以转入显式扩展，每次补一手白防和固定黑应，再检查所有下级。局部短杀预算与引擎搜索深度分开记录。','',
'展开页每个白点都有合法应手才继续向上回推，取子分支上界的最大值。若子分支另有较紧上限，则同时遵守。老谱引用按 v134 已核验子树上界和深层限制检查。新增候选还要通过固定招复算、局部回放、旧限和无冲突检查。直接成五可由棋盘直接确认。','',
'限内报胜手数和候选总手上界都是从 H8 开始的总手数。上界等于目标算通过，提前也算通过。上界只说明当前方案能保证多少手，不能据此断定最快杀法。','']
def tab(name,desc,header,rows):
    h=header.split()
    rows=list(rows);assert all(len(a)==len(h) for a in rows),name
    sheets.append((name,h,rows))
    doc.extend(['## '+name[2:],'',desc,'','| '+' | '.join(h)+' |','|'+'|'.join('---:' if isinstance(v,(int,float)) else '---' for v in rows[0])+'|'])
    for row in rows:doc.append('| '+' | '.join(percent(z) for z in row)+' |')
    doc.append('')
def distribution(name,note,pairs,total):
    assert sum(v for label,v in pairs)==total,(name,pairs,total)
    tab(name,note,'类别 数量 占比',[[label,v,ratio(v,total)] for label,v in pairs]+[['合计',total,1.]])
def gateids(ids):
    return [len(ids),sum(state(k)==0 for k in ids),sum(state(k)==1 for k in ids),sum(state(k)==2 for k in ids)]
def reportline(label,ids):
    return [label,*gateids(ids),sum(k in now for k in ids),ratio(sum(k in now for k in ids),len(ids))]
def tier(k):
    return 0 if route(k)==3 else 1 if route(k)==4 else 2 if int(kinds[k][7]) else 3 if int(kinds[k][6]) else 4
assert group(now,tier)==Counter({0:475,1:11930,2:8493,3:19,4:41})
full=1395599
total=sum(direct.values())+len(now)
assert total==1391390
distribution('01原叶入口分类','以放宽前原谱骨架的 1,395,599 个入口为分母。直接短杀按入口第一层分类，展开和引用各计一个原入口。首验保留的短杀与后来补证的短杀合并。',[
 ('直接成五',sum(v for (t,_),v in direct.items() if t==1)),('直接 VCF',sum(v for (t,_),v in direct.items() if t==2)),('直接 VCT',sum(v for (t,_),v in direct.items() if t==3)+475),('整段复用 v134 已过子树',11930),('显式展开后通过',8553),('尚未通过',len(left))],full)
tab('02补证方式与限手','25,167 个待补证入口里已有 20,958 个严格通过。余量按入口目标减候选上界。引用的 v134 内部杀法不在此重复展开。','通过方式 入口数 提前 达上限 超上限 占20958 本轮新增',
[[s,len(ids),sum(state(k)==0 for k in ids),sum(state(k)==1 for k in ids),sum(state(k)==2 for k in ids),ratio(len(ids),len(now)),len(set(ids)&tp)] for s,ids in [(name,[k for k in now if tier(k)==t]) for t,name in enumerate(['直接 VCT','整段引用已过谱','展开且新增叶含 VCT','展开含 VCF，新增叶无 VCT','展开只新增成五或引用'])]+[('总计',now)]])
tab('03短杀叶实际回放','每次叶子回放计一条。一个入口可能有几百个叶子，引用旧谱的部分单列。VCF 指冲四杀，VCT 指证明中使用活三威胁的类别。','范围 成五 VCF VCT 回放无结果 本地短杀总数 VCT占比 引用次数',
[[s,*counttype(ids),sum(counttype(ids)),ratio(counttype(ids)[2],sum(counttype(ids))),sum(int(audit[k][9]) for k in ids)] for s,ids in [('本轮新增759',tp),('历轮累计20958',now)]])
tab('04手数够不够','看的是已证上界和允许的总手数，两个数字都包括已经走完的手数。按编号取最后一轮候选。','范围 入口数 提前完成 正好用满 入口超限 最终通过 通过率',
[reportline(s,ids) for s,ids in [('从严保留短杀',[])] if ids]+[['从严保留短杀',1370432,sum(n for (t,q),n in direct.items() if not q),sum(n for (t,q),n in direct.items() if q),0,1370432,1.0]]+[reportline(s,ids) for s,ids in [('全部完整候选',audit),('其中正式补证通过',now),('其中完整候选被拒',set(audit)-now),('本轮补齐候选',[k for k in audit if int(audit[k][1])>=8]),('其中新增通过',tp)]])
distribution('05完整候选复核','21,065 个编号有候选记录，以每个编号最后一条为准。已完成局部证明的候选如果更深层触及旧上限，仍会被拒。12 条同时未通过固定招复算。',[
 ('全部条件通过',len(now)),('入口候选超过目标',35),('入口够，深层旧限未过，固定招过',60),('入口够，深层和固定招都未过',12)],len(audit))
assert group(audit,lambda k:(state(k)==2,audit[k][11],audit[k][12]))==Counter({(False,'1','1'):20958,(True,'0','1'):35,(False,'0','1'):60,(False,'0','0'):12})
distribution('06本轮入口报胜','本轮剩余 4,968 项中 4,386 个在目标内报胜，包含原报胜 4,256 个和加深后新增 130 个。报胜只说明引擎找到了候选。',[
 ('全白防和限手严格通过',759),('还有白点没补齐',3560),('全防候选深层旧限未过',55),('深层和固定招复算均未过',12)],4386)
assert len(jobs)==4256 and sum(signal(k)>0 for k in prev)==4386
assert all(signal(k)<=strictBound(k) for k in history)
assert all(k not in now for k in proof if int(proof[k][5])<0)
def raprow(s,ids):
    x=sum(signal(k)==strictBound(k) for k in ids);y=sum(signal(k)<strictBound(k) for k in ids)
    return [s,len(ids),x,ratio(x,len(ids)),y,ratio(y,len(ids)),len(set(ids)&now),ratio(len(set(ids)&now),len(ids))]
tab('07报胜手数与通过','引擎按总手数报胜，完整复核按最慢白防确定上界。表中两种手数可以不同。','组别 入口 报胜用满 占比 报胜提前 提前率 复核通过 通过率',
 [raprow(s,ids) for s,ids in [('上轮报胜组',jobs),('新增报胜组',[k for k in proof if signal(k)]),('合计',[k for k in prev if signal(k)]),('已通过组',tp)]])
tab('08剩余4209','以下状态互斥。候选上限超目标说明当前材料不满足要求。白防反例可证明固定黑招在更紧目标下无法按时杀。','待处理原因 数量 占4209 有完整候选 缺入口报胜',
 [[names[t],len(ids),ratio(len(ids),len(left)),sum(k in audit for k in ids),sum(not signal(k) for k in ids)] for t in range(3,10) for ids in [[k for k in left if category[k]==t]]]+[['合计',4209,1.,107,582]])
def verdict(k):
    return 0 if k in now else 1 if signal(k) else 2 if category[k] in (6,7,8) else 3
tab('09原限与收紧对照','712 个旧疑难按本轮结果分行。原限指 v94 放宽前的局部记录。同样的黑招在较紧目标下有反例时，在原限内仍可能报胜。','本轮较紧目标 总数 占712 原限严格通过 原限仅引擎报胜 原限仍未知',
 [[s,len(ids),ratio(len(ids),712),sum(k in now for k in ids),sum(before(k)>0 and k not in now for k in ids),sum(not before(k) for k in ids)] for i,s in enumerate(['严格通过','报胜待补防','固定招有超限反例','搜索未定','合计']) for ids in [[k for k in proof if i==4 or verdict(k)==i]]])
distribution('10反例与换招','447 个白防反例都来自限手收紧入口。手数超出按当前黑招及本轮目标判定，原限下的报胜尚待核对全白防。',[(names[i],sum(category[k]==i for k in proof)) for i in (6,7,8)],447)
distribution('11候选超限手数','35 个入口的最后候选上界超过本轮入口目标。其中 6 个还查到独立的白防反例，属于两套统计的交集。',[(str(x)+' 手',sum(diff(k)==-x for k in audit)) for x in [2,4,6,8]],35)
assert len(set(audit)&set(left))==107 and sum(k in audit and state(k)==2 and category[k] in (6,7,8) for k in left)==6
distribution('12新过手数余量','以 759 个新通过入口为分母。按白方走得最顽强的上界计。',[(str(x)+' 手',sum(diff(k)==x for k in tp)) for x in [0,2,4,6]],759)
distribution('13全部通过余量','按 1,391,390 个严格通过的原叶入口计。短杀用已存的验证手数，补证用证书上界。',[(s,n) for s,n in [('上界正好等于目标',sum(v for (t,eq),v in direct.items() if eq)+sum(diff(k)==0 for k in now)),('上界有余量',sum(v for (t,eq),v in direct.items() if not eq)+sum(diff(k)>0 for k in now)),('超过目标仍计通过',0)]],total)
tab('14实例','坐标使用实战方向。入口报胜只查本轮 4,968 个复查任务。空白表示没有相应记录。','编号 本轮限 报胜 候选上界 旧限复核 固定招复算 复核结论 局部原限 原限报胜',
[[k,strictBound(k),signal(k) or '未报胜',int(audit[k][6]) if k in audit else '—',audit[k][11] if k in audit else '—',audit[k][12] if k in audit else '—',names[category[k]],rawBound(k),before(k) or '未报胜'] for k in [18195,24028,1675,24215,60,24624,25155,24186]])
doc+=['## 对照实例和读表注意事项','',
'**#24028** 第 5 手走完，总限 29。引擎报 21，补齐后证明上界为 23，仍提前 6 手。**#18195** 第 7 手走完，目标 17，后续最多 10 手。218 个白点逐一补齐并回放，最慢证明上界 17，恰好达标。','',
'**#1675** 目标 29，引擎报 29，局部候选上界也为 29，复核时深层上限未通过。**#24215** 目标 29，入口引擎报 23，但引用分支同时存在旧限和固定招复算问题。两者均未列入正式通过。','',
'**#60** 黑 19 E7 后，按 27 手局部原限报胜。若必须在 21 手内杀，白 20 A1 后黑方无法保证在第 21 手取胜。**#24624** 原招 F5 遇 E5 守不住 31 手，替代 K8 仍待合谱复核。','',
'## 记录来源','',
'- [入口逐条判定](补证验收25167.csv) · [最后候选没过的 107 个](完整候选未过107.csv) · [本轮 4,968 个复查入口](本轮手数4968.csv)。','- [保留短杀原始数据](direct_kinds.csv) 的 kind 为 1 成五、2 VCF、3 VCT。prior 是原首验分类。收紧后重新检索了 689 个，按新回放分类。','- [展开证明重放](proof_kinds.csv) 与 [复核记录](audit.csv) 均按编号关联。多轮重复取最后一条。根类 4 表示完整引用，5 表示展开。统计杀法只计本版本显式叶，旧谱引用次数不等于不同棋形数。','- [复验逻辑](../../source/v137/audit.cpp) · [短杀回放](../../source/v137/kinds.cpp) · [Rapfi 报胜判定](../../source/v137/farm.hpp) · [白防反例](限手反例447.csv)。','',
'首验保留的 1,370,432 个依据本地短杀记录。20,958 个补证入口另外核查了固定黑招门槛。直接成五可在盘面判定。旧谱引用使用已有证明，复查其上限和继承约束。本次按已存顺序重放新增战术叶，检查回放和分类。计时采用原独立复核的记录。','',
'试验谱的 224 个白二仍只有 8 个全防通过。这里按原谱入口统计，游戏当前使用的 v134 实战谱另行统计。']
detail('补证验收25167',sorted(allids))
detail('完整候选未过107',sorted(set(audit)-now))
detail('本轮手数4968',sorted(prev))
detail('本轮通过759',sorted(tp))
detail('仅报胜待补3560',sorted(k for k in left if category[k]==3))
detail('仍未确定135',sorted(k for k in proof if category[k]==9))
book=Workbook(write_only=True)
def color(s):return PatternFill("solid",fgColor=s)
def box(ws,v,style):
    a=WriteOnlyCell(ws,value=v);a.font=fs[style];a.fill=bg[style];a.alignment=al[style]
    if isinstance(v,float):a.number_format='0.0000%' if 0<v<0.001 else '0.00%'
    elif isinstance(v,int):a.number_format='#,##0'
    return a
fs=[Font(name='Microsoft YaHei',size=10,color=c,bold=t) for c,t in [('173650',0),('FFFFFF',1),('FFFFFF',1),('415565',0),('0A653E',1),('9E4626',1),('15374B',0),('0B5261',1)]]
bg=list(map(color,['FFFFFF','193958','057265','E7F0F6','E0F4EC','FFEEDD','F1F6F8','D8EBEF']))
al=[Alignment(vertical='center',indent=1,wrap_text=i==3) for i in range(8)]
def band(ws,r,cols,v,t,h):
    ws.merged_cells.add(f'A{r}:{get_column_letter(cols)}{r}')
    ws.row_dimensions[r].height=h
    ws.append([box(ws,v,t)])
def jump(ws,name):
    a=box(ws,name,7);a.hyperlink="#'"+name+"'!A1";return a
nav=book.create_sheet('使用说明')
for k,w in zip('ABC',[29,14,130]):nav.column_dimensions[k].width=w
nav.sheet_view.showGridLines=False;nav.freeze_panes='B6'
band(nav,1,3,'五子棋  /  v137      验证方式、总手上限和报胜记录',1,36)
band(nav,2,3,'1,391,390 个入口通过     ·     本轮新增 759     ·     只靠 Rapfi 计入通过 0     ·     超限计入通过 0',2,32)
band(nav,3,3,'看手数请对照本轮限、引擎报胜、候选上界、旧限复核和最终状态。候选不完整时留空。核验项 1 表示通过，0 表示未过。候选有多轮时用最后一轮。',3,36)
band(nav,4,3,'短杀以实际证书分类。扩展页和引用按入口计数，叶子证明按回放次数计数。引用内部不重复计数。点击表名跳转，明细表支持筛选。',3,32)
nav.append([box(nav,v,1) for v in ['统计目录','数据行','统计对象和口径']])
for idx,(name,h,rows) in enumerate(sheets,1):
    assert all(len(r)==len(h) for r in rows)
    sh=book.create_sheet(name)
    sh.sheet_view.showGridLines=False;sh.sheet_view.zoomScale=85;sh.freeze_panes='B5' if idx<=14 else 'C5'
    sh.sheet_properties.tabColor='047568' if idx<=4 else '335C84' if idx<=14 else 'A2552D'
    desc=next((doc[i+2] for i,line in enumerate(doc) if line=='## '+name[2:]),'空白表示没有对应记录。入口编号、父编号和实战路线可在原分类统计表交叉核对。未进入本轮复查的旧入口不填引擎报胜手数。')
    nav.row_dimensions[idx+5].height=35
    nav.append([jump(nav,name),box(nav,len(rows),6),box(nav,desc,3)])
    for i,head in enumerate(h):
        width=max(15,min(44,max([len(head.encode('gbk','replace'))+5]+[len(str(a[i]).encode('gbk','replace'))+3 for a in rows[:60] if isinstance(a[i],str)])))
        if '路线' in head:width=102
        if '占' in head:width=max(width,17)
        sh.column_dimensions[get_column_letter(i+1)].width=width
    band(sh,1,len(h),name,1,32)
    band(sh,2,len(h),desc,3,84 if len(h)<5 else 54)
    sh.append([jump(sh,'使用说明'),box(sh,f'{len(rows):,} 行',7)])
    sh.row_dimensions[4].height=26
    sh.append([box(sh,s,2) for s in h])
    for j,row in enumerate(rows):
        c=[]
        for i,v in enumerate(row):
            t=7 if row[0]=='合计' else 0 if j%2==0 else 6
            if h[i] in ('正式复核','最后候选判定','当前状态','复核结论'):
                t=4 if '通过' in str(v) else 5
            if h[i]=='余量' and isinstance(v,int) and v<0:t=5
            c.append(box(sh,v,t))
        sh.append(c)
    sh.auto_filter.ref='A4:'+get_column_letter(len(h))+str(4+len(rows))
    print(idx,len(rows),flush=True)
x=p/'验证方式与手数.xlsx'
mid=p/'验证方式与手数_check.xlsx'
book.save(mid)
with ZipFile(mid) as zf:
    assert zf.testzip() is None
    for ix,t in enumerate(sheets,2):
        assert zf.read('xl/worksheets/sheet%d.xml'%ix).count(b'<row ')==len(t[2])+4
with mid.open('rb') as stream:
    test=load_workbook(stream,read_only=True,data_only=True)
    assert len(test.sheetnames)==len(sheets)+1
    assert list(test[sheets[0][0]].iter_rows(min_row=5,max_row=5,values_only=True))[0][1]==241505
    test.close()
mid.replace(x)
(p/'验收标准和手数.md').write_text('\n'.join(doc),encoding='utf-8-sig')
print('verified',x.stat().st_size,group(now,route),counttype(now),counttype(tp),flush=True)

