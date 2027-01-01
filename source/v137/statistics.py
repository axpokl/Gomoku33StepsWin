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
def counts(ids):return Counter(category[k] for k in ids)
stats=counts(allids)
assert [stats[i] for i in range(10)]==[20091,108,759,3560,55,12,216,230,1,135]
assert sum(len(q) for q in bywhite.values())==25167
leaves=1395599
base=leaves-len(allids)
legal=1402772
links=legal-leaves
pids=set(parent)
assert len(pids)==6554 and set(orig)==pids
def unresolved(k):return sum(id in left for id in parentids[k])
assert all(unresolved(k)<=int(v[6]) for k,v in parent.items())
assert sum(int(x[3]) for x in parent.values())==legal
def ready(a):return sum(int(r[6])==0 for r in a.values())
def adm(a):return legal-sum(int(r[6]) for r in a.values())
def begin(a):return sum(int(r[-1])>0 for r in a)
assert all(len(accepted[i])==n for i,n in enumerate([20091,20199,20958]))
assert all(adm(a)-(base+len(b))<=links for a,b in zip(parents,accepted))
def summary(s):
    c=counts(s)
    return [len(s),c[0]+c[1],c[2],sum(c[i] for i in range(3)),sum(c[i] for i in range(3,10)),pct(sum(c[i] for i in range(3)),len(s)),c[3],c[4]+c[5],c[6]+c[7]+c[8],c[9]]
def unresolved_stats(s):
    c=counts(s)
    return [len(s),c[2],c[3],c[4]+c[5],c[6],c[7]+c[8],c[9],len(s)-c[2],pct(c[2],len(s))]
def openings(w):return int(root[w][5])>0
assert sum(openings(w) for w in root)==8
def tag(k):
    return '新通过' if k in now else '仍未通过'
def op(k):return details[k][1].split()[1].upper()
numall=base+len(now)
assert numall==1391390
d=Counter()
for k,row in coverage.items():
    assert sum(map(int,row[3:7]))==int(row[2])
    if signal(k):
        d[k]=int(row[6])
assert len(d)==4386 and sum(d.values())==51415
assert set(new for new in now-previous)=={k for k in d if k not in left}
assert len([k for k in d if d[k]==0])==826
tables=[]
def add(name,title,desc,keys,rows,main=True):
    rows=list(rows)
    keys=keys.split()
    assert all(len(r)==len(keys) for r in rows), (name,len(keys),rows[:1])
    tables.append((name,title,desc,keys,rows,main))
def per(desc,items,total,percent=True):
    assert sum(n for s,n in items)==total,(desc,items,total)
    return [[s,n,pct(n,total)] for s,n in items]+[['合计',total,1.0]]
def groups(ids,key):
    res=defaultdict(list)
    for k in ids:res[key(k)].append(k)
    return res
def plain(t):return t.upper() if t else '—'
def deadline(k):return int(accepted[-1][k][5] if k in now else left[k][4])
def opening(k):return details[k][1].split()[1]
def origlimit(k):return int(history[k][4])
def size(k):return len(details[k][1].split())
def wn(k):return int(coverage[k][2])
def missing(k):return int(coverage[k][6])
def u(k):return int(proof[k][5])
def movable(k):return -1 if category[k]==6 else 1 if category[k]==8 else 0
def shorten(a):return int(a[5])-int(a[6])
def case(k):return histLabel[category[k]]
histLabel=['此前通过','上轮通过','本轮通过','缺白防','深层超旧限','固定招复算与深层旧限均未过','同局换黑招仍超限','固定招超限，换招未知','固定招超限，有替代招','搜索仍未定']
assert len(jobs)==4256 and len(proof)==712
assert len(now-previous)==759
assert sum(start in past for start in proof)==558
assert sorted([sum(before(k)>0 for k in proof),sum(signal(k)>0 for k in proof)])==[130,688]
assert sum(int(r[6]) for r in parent.values())==5509
assert sum(int(r[6])==0 for r in parent.values())==5441
assert sum(int(r[6])>0 and not unresolved(i) for i,r in parent.items())==132
assert sum(int(r[3]) for r in orig.values())==legal
assert [len(s) for s in [allids,now,left,prev]]==[25167,20958,4209,4968]
assert all(deadline(k)==int(history[k][6]) for k in history)
assert sum(int(r[4])>int(r[6]) for r in history.values())==641
streams=[('v90 首次短杀复算',3328,1371245,1374789,24354),('v135 从严复核',ready(parents[0]),base+len(passed),adm(parents[0]),len(allids-passed)),('v136 上轮',ready(parents[1]),base+len(previous),adm(parents[1]),len(allids-previous)),('v137 本轮',ready(parent),numall,adm(parent),len(left))]
add('01进度','各轮原谱复验进度','同一棵 v90 骨架。每版单独统计，比例分母依次为 6,554 个父节点、1,395,599 个原叶入口、1,402,772 条白防应手。父节点通过要求所有白防及下级都在上限内。','阶段 父节点通过 父节点通过率 叶子通过 叶子通过率 未过叶子 白防应手通过 应手通过率',
[[name,readyN,pct(readyN,6554),le,pct(le,leaves),gap,edge,pct(edge,legal)] for name,readyN,le,edge,gap in streams])
add('02全谱','原谱上的三种节点统计','每行按该行总数计算百分比。父节点、应手和叶子有上下级关系，各行分别看。','统计单位 总数 通过 通过率 待处理 待处理率',
[[name,n,k,pct(k,n),n-k,pct(n-k,n)] for name,n,k in [('原谱父节点',6554,5441),('白防应手',legal,adm(parent)),('其中直接到叶子',leaves,numall),('其中转到下级父节点',links,adm(parent)-numall),('白二实际落点',224,8),('黑 H8 根节点',1,0)]])
add('03首验','原谱第一次短杀验证','分母为 v90 首验的全部 1,395,599 个叶子入口。短杀要求最多续 12 手、5,000 个节点、10 毫秒。扩展会改变树形，首验杀法只在本表统计。','首验杀法 数量 占全部叶子',per('短杀',[('直接成五',241505),('VCF 连续冲四',819019),('VCT 其他连续威胁',310721),('限内短杀未通过',24354)],leaves))
add('04入口来源','为什么有 25,167 个要补的叶子入口','1,371,245 个首验通过，其中 813 个因上级手数收紧重新打开。24,354 加 813 得到 25,167 个任务。扩展、短杀和引用均按原入口只计一次。','叶子最终状态 数量 占全部叶子',
per('来源',[('首验通过且从严保留',base),('v135 扩展通过',len(passed)),('v136 新通过',len(previous-passed)),('v137 新通过',len(now-previous)),('仍未闭合',len(left))],leaves))
add('05补白任务','补白入口按来源分类','通过率按每一行任务量计算。最后一行是原谱中曾经需要补证的全部 25,167 个入口。','来源 总入口 v136前已过 本轮新增 累计通过 仍缺 通过率 缺白防 待复核 固定黑招超限 搜索未定',
[[v]+summary(s) for v,s in [(zones[0],range(1,24355)),(zones[1],range(24355,25168)),('合计',allids)]])
add('06本轮分组','v136 剩余 4,968 个入口的去向','按本轮继承的手数上限判断。聚焦复算后，原报胜组通过 755 个，加深搜索组通过 4 个。','来源 入口数 新通过 还缺白防 待复核 同层无解 原招超限其余 待搜索 剩余 通过率',
[[v]+unresolved_stats(ids) for v,ids in [('上轮 Rapfi 报胜',jobs),('上轮未确认',proof),('合计',prev)]])
add('07未通过分类','4,209 个仍未通过的入口','按复核结果互斥分组，每个任务只进入一行。最后一列可判断某一类占整棵原谱多少。','当前状态 数量 占未通过 占25167项 占全部叶子',
[[histLabel[i],stats[i],pct(stats[i],len(left)),pct(stats[i],len(allids)),pct(stats[i],leaves)] for i in range(3,10)]+[['合计',len(left),1.0,pct(len(left),len(allids)),pct(len(left),leaves)]])
add('08限手对照','原未确认的 712 个入口，分别按两种限手复查','原限取 v94 放宽前的局部记录。本轮限手再服从更紧的上级目标。放宽前的引擎报胜不自动获得全白防证明。每列的分母都是 712。','结论 原限数量 占712原限 本轮数量 占712本轮',
[[name,l,pct(l,712),s,pct(s,712)] for name,l,s in [('全部白防已严格通过',4,4),('入口报胜，白防待补',684,126),('有白防反例',0,447),('仍然未确定',24,135),('合计',712,712)]])
add('09反例','447 个反例需要退到哪一步','原招超限表示已经找到白方应对，使这手黑棋无法保证在当前手数内取胜。所有 447 个按局部原限均能获得引擎报胜。','证据 能确定的入口 占反例 占712 回退位置',
[[histLabel[i],stats[i],pct(stats[i],447),pct(stats[i],712),s] for i,s in [(6,'退到黑第 13 手或更早'),(7,'回到原黑招前枚举替代应手'),(8,'#24624 黑25 F5 改 K8 待并谱')]]+[['合计',447,1.0,447/712,'原谱局部限手比本轮多 2 至 8 手']])
prefix='h8 g7 i7 i8 g9 f10 j8 k9 j6 k5 k7'
badids=[k for k in left if category[k]==6]
ref=groups(badids,lambda k:tuple(details[k][1].split()[11:14]))
roll=Counter(r[3] for r in data('rollback.csv'))
assert len(ref)==6 and sum(roll.values())==1266 and all(roll[prefix+' '+' '.join(seq)]==211 for seq in ref)
add('10回退六局','216 个入口集中到六个白十四局面','共同前缀 '+prefix.upper()+'。每个白十四局面剩 211 个黑点，逐个找到白十六反例。两条黑十三路线分别有 212 和 4 个入口。','白12 黑13 白14 入口数 占216 黑15已排除 同层排除率 本轮目标 原局部上限 示例编号',
[[*map(plain,a),len(v),pct(len(v),216),211,1.0,21,origlimit(min(v)),min(v)] for a,v in sorted(ref.items(),key=lambda b:-len(b[1]))])
def count_moves(seq):
    keys=list(seq)
    legalN=sum(wn(k) for k in keys)
    incomplete=sum(missing(k) for k in keys)
    return [len(keys),legalN,legalN-incomplete,incomplete,pct(legalN-incomplete,legalN),sum(missing(k)==0 for k in keys),sum(k in now for k in keys),pct(sum(k in now for k in keys),len(keys))]
add('11白防','4,386 个引擎报胜入口的首层白防','首层统计按实战坐标逐点计。白点有候选应手后，仍需查下一级白防、固定黑招及深层上限。每一行的白点覆盖率按白点总数算，入口通过率按入口数算。','来源 入口数 白点总数 有候选黑应 缺白点 白点覆盖率 全树候选 入口通过 入口通过率',
[[s]+count_moves(ids) for s,ids in [('原报胜',jobs),('加深新报胜',[k for k in proof if signal(k)]),('合计',d)]])
buckets=groups(d,lambda k:next(i for i,u0 in enumerate([0,1,2,4,10,24,225]) if d[k]<=u0))
add('12缺口','每个入口还差几个白点','按 4,386 个报胜入口分类。首层无缺口的 826 个中仍有 67 个在深层旧限或固定黑招复算时未通过。','缺口数 入口数 占报胜入口 未闭合白点 占全部缺口 样例编号',
[[label,len(buckets[i]),pct(len(buckets[i]),len(d)),sum(d[k] for k in buckets[i]),pct(sum(d[k] for k in buckets[i]),51415),min(buckets[i],default='—')] for i,label in enumerate(['0 个','1 个','2 个','3～4 个','5～10 个','11～24 个','25 个以上'])])
add('13候选复验','白防已补齐的 826 个候选','已逐层回放并通过局部验证。严格通过还需要旧限和固定黑招复算都通过。','复验结论 入口数量 占全部候选',
per('候选',[('严格通过',759),('深层旧限待查，固定招通过',55),('深层与固定招同时待查',12)],826))
add('14新通过','本轮 759 个通过入口的首层白防','按每个入口当前局面统计，分母 164,460 个首层实际白点。所有新增子树合计 2,988 个展开页、504,218 个短杀叶、131,801 处引用。深层统计包含多层白防。','白防处理方式 白点数 占首层白点',per('本轮白点',[(n,sum(int(coverage[k][j]) for k in now-previous)) for n,j in [('引用已复验应手',3),('直接短杀',4),('继续展开并验证',5),('未覆盖',6)]],164460))
add('15父节点','6,554 个原谱父节点的验证状态','父节点按黑棋落下后的手数归类。未过应手包括直接缺口和跳到下级后仍待证明的连接。','黑已走 父节点 通过父节点 通过率 缺直接叶 仅下级待证 未过应手 其中直接缺叶 其中下级连接',
[[name,len(s),sum(int(parent[i][6])==0 for i in s),pct(sum(int(parent[i][6])==0 for i in s),len(s)),sum(unresolved(i)>0 for i in s),sum(int(parent[i][6])>0 and not unresolved(i) for i in s),sum(int(parent[i][6]) for i in s),sum(unresolved(i) for i in s),sum(int(parent[i][6])-unresolved(i) for i in s)] for name,s in [(d,groups(pids,lambda i:int(parent[i][1]))[d]) for d in sorted(set(int(r[1]) for r in parent.values()))]+[('合计',pids)]])
ps=groups(pids,lambda i:int(parent[i][1])+2)
def leafline(x,ids,pset):
    pendingN=sum(k in left for k in ids)
    return [x,len(ids),len(ids)-pendingN,pendingN,pct(len(ids)-pendingN,len(ids)),pct(pendingN,len(left)),sum(category[k]==3 for k in ids),sum(category[k] in [4,5] for k in ids),sum(category[k] in [6,7,8] for k in ids),sum(category[k]==9 for k in ids)]
add('16叶子手数','按黑招落下的手数统计全部补白任务','从 H8 计为第 1 手。表中手数是到达原叶子的手数。每行通过率按该行总入口计算，未过占比以 4,209 为分母。','黑招手序 需要补证 已通过 仍缺 通过率 占未通过 缺防 待复验 超限 待搜索',
[leafline(x,ids,ps[x]) for x,ids in sorted(byply.items())]+[leafline('合计',allids,pids)])
limits=groups(allids,deadline)
add('17目标手数','按本轮要求的终局总手数统计','上限指从黑 H8 到黑方取得胜利的总手数。通过可以提前。','目标总手 需要补证 已通过 仍缺 通过率 占未通过 缺防 待复验 超限 待搜索',
[leafline(x,ids,[]) for x,ids in sorted(limits.items())]+[leafline('合计',allids,[])])
span=groups(now,lambda k:shorten(accepted[-1][k]))
add('18手数余量','通过的入口还剩多少余量','按 20,958 个已通过的补白入口。目标减去已证上界，正数代表提前。旧入口可能在更深的应手中分叉。','比目标提前 累计通过 占累计通过 本轮新增 占本轮新增 入口示例',
[[str(x)+' 手',len(s),pct(len(s),len(now)),len(set(s)-previous),pct(len(set(s)-previous),759),min(s)] for x,s in sorted(span.items())]+[['合计',len(now),1.,759,1.,'—']])
opGroup=groups(root,lambda w:int(root[w][2]))
targets=sorted(opGroup)
add('19白二目标','224 个实际白二落点按目标分类','白二在黑 H8 后落子。每个点必须能把整棵子树压到该点上限。0 表示本轮还没有完整证明。','总手目标 白二数 占224 已闭合 闭合率 待证明 实战谱限内 实战达标率',
[[v,len(ws),pct(len(ws),224),sum(openings(w) for w in ws),pct(sum(openings(w) for w in ws),len(ws)),sum(not openings(w) for w in ws),sum(int(game[w][1])<=v for w in ws),pct(sum(int(game[w][1])<=v for w in ws),len(ws))] for v,ws in [(v,opGroup[v]) for v in targets]+[(33,list(root))]][:-1]+[['合计',224,1.,8,8/224,216,sum(int(game[w][1])<=int(root[w][2]) for w in root),pct(sum(int(game[w][1])<=int(root[w][2]) for w in root),224)]])
def op_summary(w):
    s=bywhite[w]
    return [plain(w),int(root[w][2]),int(game[w][1]),'通过' if openings(w) else '待证',len(s),sum(k in now for k in s),sum(k in left for k in s),pct(sum(k in now for k in s),len(s)),pct(sum(k in left for k in s),len(left))]
ordered=sorted(root,key=lambda w:(-sum(k in left for k in bywhite[w]),point(w)))
add('20开局分布','待查入口最多的白二路线','同一棋形可以由多个开局到达，此表按任务保留的一条实战路线归类。闭合状态按谱内连接回推。任务计数在对称合并前可能集中于一条代表路线。','白二 目标 实战谱上限 本轮闭合 任务数 已过 仍缺 任务通过率 占4209',
[op_summary(w) for w in ordered[:12]]+[['其余212点','—','—','—',*summary([k for w in ordered[12:] for k in bywhite[w]])[0:1],*[sum(k in now for w in ordered[12:] for k in bywhite[w]),sum(k in left for w in ordered[12:] for k in bywhite[w])],pct(sum(k in now for w in ordered[12:] for k in bywhite[w]),sum(len(bywhite[w]) for w in ordered[12:])),pct(sum(k in left for w in ordered[12:] for k in bywhite[w]),4209)],['合计','—','—','8/224',25167,20958,4209,20958/25167,1.]])
add('21放宽复盘','v94 直接改动过的四个入口','查 4,968 个入口时有 4 个直接命中 v94 上调表，3 个已恢复原限。每个入口已走 7 手，剩余 218 个白点。','编号 白二 原限 v94 本轮 白点 已有应手 缺防点 覆盖率 判定',
[[k,op(k),origlimit(k),int(history[k][5]),deadline(k),wn(k),wn(k)-missing(k),missing(k),pct(wn(k)-missing(k),wn(k)),case(k)] for k in sorted(history) if origlimit(k)<int(history[k][5])])
assert len(tables[-1][4])==4
add('22实战谱','当前 v134 实战谱与本轮原限复验','实战谱使用发布前全谱回放结果。本次对原限任务做统计复核，尚未形成可以与 v134 直接相比的完整新谱。','实战谱项目 数量 分母 通过率或占比',
[[name,n,m,pct(n,m)] for name,n,m in [('父节点验证',423946,423946),('白防应手验证',89756472,89756472),('叶子验证',89303932,89303932),('其中直接成五',9529937,89303932),('其中 VCF',68000673,89303932),('其中 VCT',11773322,89303932),('达到 33 手总上限的白二',sum(int(a[1])<=33 for a in game.values()),224),('达到各自更细目标的白二',sum(int(game[w][1])<=int(root[w][2]) for w in root),224)]])
assert sum([9529937,68000673,11773322])==89303932
def branch(v):
    if not int(v[6]):return '全防通过'
    return '直接应手缺口' if unresolved(int(v[0])) else '下级待证'
def tasks(k):
    i,path=details[k]
    a=accepted[-1].get(k)
    r=left.get(k)
    h=history.get(k)
    c=coverage.get(k)
    f=proof.get(k)
    assert bool(a)!=bool(r)
    move=path.split()[-1]
    return [k,case(k),zones[k>24354],i,op(k),size(k),deadline(k),int(a[6]) if a else '',int(a[1]) if a else '',move.upper(),plain(a[3] if a else r[2]),plain(a[4] if a else r[3]),origlimit(k) if h else '',int(h[5]) if h else '',int(c[2]) if c else '',int(c[6]) if c else '',c[7].upper() if c else '',f[4].upper() if f else '',plain(h[13]) if h and h[13] else '',path.upper()]
def trace(k):
    b=proof[k]
    return [k,case(k),int(b[1]),deadline(k),origlimit(k),before(k) or '未报胜',signal(k) or '未报胜',details[k][1].split()[-1].upper(),plain(b[4]),plain(history[k][13]),histLabel[category[k]],details[k][1].upper()]
def allopen(w):
    r=root[w];a=int(r[5]);return [w.upper(),plain(r[1]),int(r[2]),int(game[w][1]),a if a else '待证',('通过' if a else '待证'),*summary(bywhite[w]),' '.join(str(k) for k in sorted(bywhite[w]) if k in left)]
add('23白二224','白二全部落点与实战谱对读','按实战坐标排序。入口编号只统计规范路线。实际落点能否闭合应看本轮回推。','白二 黑三 目标 实战谱 本轮上界 回推 任务数 上轮已过 本轮新增 已通过 未过 通过率 缺防 待复验 反例 搜索未定 待查编号',
[allopen(w) for w in sorted(root,key=point)],False)
add('24父节点6554','父节点全表','直接缺叶是该父节点下列为任务且尚未通过的原叶。下级缺口由本层未过应手减去直接缺叶得到。','父编号 已走 上限 白点 通过白点 通过率 未过白点 直接缺叶 下级缺口 复核状态 初始缺口 v135缺口 v136缺口 本轮补证 新增编号 待查编号',
[[i,int(v[1]),int(v[2]),int(v[3]),int(v[3])-int(v[6]),pct(int(v[3])-int(v[6]),int(v[3])),int(v[6]),unresolved(i),int(v[6])-unresolved(i),branch(v),int(orig[i][5]),int(parents[0][i][6]),int(parents[1][i][6]),sum(k in now-previous for k in parentids[i]),' '.join(str(k) for k in parentids[i] if k in now-previous),' '.join(str(k) for k in parentids[i] if k in left)] for i,v in sorted(parent.items())],False)
cols='编号 状态 来源 父编号 白二 已走 本轮限 已证上限 通过轮次 路线原黑 局部白 局部黑 原局部限 v94局部限 白点数 缺防数 缺防坐标 反例白点 替代黑点 原入口路线'
for name,title,ids in [('25剩余4209','未通过入口',sorted(left,key=lambda k:(category[k],op(k),k))),('26任务25167','全部补证任务',sorted(allids)),('27新增759','本轮新通过的入口',sorted(now-previous))]:
    add(name,title,'局部坐标与实战路线有旋转差异。路线中的最后一手保留原黑招。放宽前的局部上限及本轮白点数据只对复查范围中的入口填写。',cols,[tasks(k) for k in ids],False)
add('28疑难712','原未确认的逐条证据','报胜总手为搜索找到的候选上界，白方反例在当前较紧上限下有效。','编号 当前状态 已走 本轮目标 放宽前目标 原限报胜 本轮报胜 原黑招 白反例 替代招 分类 实战路线',[trace(k) for k in sorted(proof)],False)
add('29白防4524','每个已展开入口的白防进度','含 138 个未报胜的试探入口。按实际落子路线列出缺点。', '编号 当前状态 已走 白点数 引用 直接短杀 继续展开 缺防数 首层覆盖率 缺防坐标 目标总手 实战路线',
[[k,case(k),size(k),*map(int,r[2:7]),pct(wn(k)-missing(k),wn(k)),r[7].upper(),deadline(k),details[k][1].upper()] for k,r in sorted(coverage.items())],False)
def group_gaps():
    for k in sorted(d):
        if d[k]:
            for xy in coverage[k][7].split():yield [k,op(k),xy.upper(),size(k)+1,deadline(k),case(k),details[k][1].upper()+' '+xy.upper()]
add('30缺点51415','还没有合格黑应的具体白点','仅列 4,386 个限内报胜入口中的 3,560 个有缺点的入口。','编号 白二 白防 白防手序 总限 当前状态 落白后路线',group_gaps(),False)
assert len(tables[-1][4])==51415
add('31反例1266','六个白十四后的每个黑点与白防反例','黑 15 全部 211 点分别枚举。以下白 16 能使黑方无法保证在总第 21 手内取胜。','父编号 白12 黑13 白14 黑15 白16 节点数 走到白14的路线',[[int(a[0]),*a[3].upper().split()[-3:],a[4].upper(),a[5].upper(),int(a[6]),a[3].upper()] for a in data('rollback.csv')],False)
print('validated',len(tables),[len(a[4]) for a in tables])
print('sections',tables[11][4],tables[7][4],tables[19][4][:3])
print('source',sum(int(game[w][1])<=int(root[w][2]) for w in root))

def fmt(v):
    if isinstance(v,float):return f'{v:.4%}' if 0<v<0.001 else f'{v:.2%}'
    if isinstance(v,int):return f'{v:,}'
    return str(v)
summarydoc=['# 五子棋限手复验统计 · v137','',
'**原谱 1,395,599 个叶子入口，1,391,390 个通过（'+fmt(numall/leaves)+'），4,209 个还要处理（'+fmt(len(left)/leaves)+'）。** 其中 3,560 个已有引擎限内报胜，仍缺 51,415 个首层白防应手。','',
'**验收到根节点时，224 个白二落点中有 8 个闭合（3.57%）。** 白棋只需选一条缺少完整证明的路线，就无法从现有记录推出全谱限内必胜。v134 是当前游戏使用的 33 手完整谱，v137 是恢复各分支更短手数的试验。','',
'查看 [筛选工作簿](节点核验.xlsx) · [缺白防坐标](待补白.csv) · [全部反例](限手反例447.csv) · [所有白点与黑应](白防逐点.csv)','',
'## 从哪张表看起','',
'先看表 1、2 掌握整谱进度，表 5 至 8 查未通过的原因，表 9、10 查回退位置，表 11 至 14 查白防，表 15 至 21 查开局和手数，表 22 单列实战谱。工作簿的表 23 至 31 可按编号、父节点、坐标、目标手数筛选。','',
'对局从黑 H8 起计，黑白各下一子算 1 手。叶子按原谱中到达该局面的应手入口计，同型可以有多个入口。一个原叶扩成多个新节点后，只有整棵应手树通过才能把它计入通过。分母不同的百分比不能相加。','',
'**举例。** #60 走到黑第 19 手 E7，按放宽前 27 手目标可以报胜。收紧到 21 手后，白 A1 即可破坏限手。沿实战路线回退到白 14 L6，黑第 15 手 211 个落点均有反例。#24624 在 31 手目标下将黑 25 从 F5 改为 K8 有替代解，仍待正式并谱复核。','']
for ix,(name,title,desc,keys,arr,main) in enumerate(tables,1):
    if not main:continue
    summarydoc+=['## '+str(ix)+'．'+title,'',desc,'','| '+' | '.join(keys)+' |','|'+'|'.join('---:' if isinstance(arr[0][j],(int,float)) else '---' for j in range(len(keys)))+'|']
    for row in arr:summarydoc.append('| '+' | '.join(fmt(c).replace('|','/').replace('\n',' ') for c in row)+' |')
    summarydoc.append('')
    if ix==2:summarydoc+=['应手缺口 5,509 条，其中 4,209 条直接到未过叶，另有 1,300 条连接下级。连接和下级叶子可以沿同一条路线同时出现。','']
    if ix==7:summarydoc+=['3,560 个白防有缺口的入口中，3,434 个上轮就已报胜，126 个是本轮加深后才报胜。另有 67 个复验待查、447 个出现反例、135 个搜索未定，共 4,209 个。','']
    if ix==8:summarydoc+=['在 712 个旧疑难入口中，558 个本轮目标比原局部上限更短，另外 154 个相同。447 条反例都来自前 558 个。其余 111 个只在原限内报胜。按原限加深仍未定的 24 个全部在黑三之后。报胜记录中的步数只作搜索证据。','']
    if ix==10:summarydoc+=['#60 属于 J9、I9、L6 这一组。改黑 19 或改黑 15 都已经无法保证 21 手。详见 [1,266 条黑十五逐点复验](rollback.csv)。','']
    if ix==14:summarydoc+=['白防逐点表包含 4,524 个首层展开试验，共 980,304 个白点。其中 138 个入口在加深后仍无引擎报胜，属于探查，表 11 至 13 只计有报胜的 4,386 个。','']
    if ix==15:summarydoc+=['未通过父节点合计 1,113 个，其中 981 个本层直接缺叶，132 个只等下级完成。H8 根节点有 216 个应手仍无法按目标完成回推。','']
    if ix==21:summarydoc+=['#17432 的实际路线为 H8 E5 I9 F4 I7 B8 D6。白 8 还缺 I1、H2、G3、J6、F8、G9、F10、I10。其余 3 个已在第 17 手内通过。','']
summarydoc+=['## 数据和复查入口','','- 原始叶子与父子连接取自 v135 对 v90 骨架的首验日志、status.csv 和 inherited.csv。加严后沿用 v135 编号，逐版对齐 accepted.csv、parents.csv、root.csv。','- 本轮候选依据 audit.csv 最后一条复验、全白防覆盖表、白防反例表和两个限手下的搜索记录分类。未通过的候选仍将具体应手保存在白防逐点表。','- v134 首检分类来自实战谱回放日志。实战显示手数见 [game_openings.csv](../v134/game_openings.csv)。','- [未过入口原始清单](pending.csv) · [候选复核](audit.csv) · [放宽前逐层对照](history_edges.csv) · [生成统计的脚本](../../source/v137/statistics.py)。','']
import sys
if '--resume-verified' in sys.argv:
    resume=p/'节点核验_生成中.xlsx'
    assert resume.stat().st_size>4000000
    resume.replace(p/'节点核验.xlsx')
    (p/'分类统计.md').write_text('\n'.join(summarydoc),encoding='utf-8-sig')
    print('OK',len(tables))
    sys.exit(0)
book=Workbook(write_only=True)
book.properties.title='五子棋 v137｜节点核验与白防缺口'
book.properties.creator='Gomoku33StepsWin'
front=book.create_sheet('使用说明')
front.sheet_view.showGridLines=False
front.freeze_panes='B6'
navy='18334B'
jade='076D65'
steel='315B82'
gold='9C5314'
colors=['FFFFFF','EFF6FA','E3F4EC','FFF1DB','FFE7E4']
fonts=[Font(name='Microsoft YaHei',size=10,color=cl,bold=b) for cl,b in [('253B4F',False),('FFFFFF',True),('174675',True),('07604A',True),('9F3D24',True),('556B7F',False)]]
fills={key:PatternFill('solid',fgColor=key) for key in colors+[navy,jade,steel,gold,'E1ECF4','DDEFEF']}
aligns=[Alignment(vertical='center',horizontal='left',indent=1),Alignment(vertical='center',horizontal='right',indent=1),Alignment(vertical='center',horizontal='left',wrap_text=True,indent=1)]
def cell(sh,val,bg='FFFFFF',font=0,wrap=False):
    c=WriteOnlyCell(sh,value=val)
    c.fill=fills[bg];c.font=fonts[font]
    c.alignment=aligns[2 if wrap else int(isinstance(val,(int,float)))]
    if isinstance(val,float):c.number_format='0.0000%' if 0<val<0.001 else '0.00%'
    elif isinstance(val,int) and val>=1000:c.number_format='#,##0'
    return c
def strip(sh,n,ncols,s,color,ht=26):
    sh.merged_cells.add('A%d:%s%d'%(n,get_column_letter(ncols),n))
    sh.row_dimensions[n].height=ht
    sh.append([cell(sh,s,color,1 if color in [navy,jade,steel,gold] else 0,True)])
def jump(sh,name,value):
    c=cell(sh,value,'DDEFEF',2);c.hyperlink="#'"+name+"'!A1"
    return c
for i,w in enumerate([23,42,14,110],1):front.column_dimensions[get_column_letter(i)].width=w
strip(front,1,4,'GOMOKU   /   v137      五子棋原限复验   ·   统计目录',navy,37)
strip(front,2,4,'原谱 1,395,599 叶   /   通过 1,391,390   /   待处理 4,209   /   本轮新增 759   /   父节点通过 5,441 个   /   白二完成 8 个',jade,29)
strip(front,3,4,'点工作表名跳转。表 25 可查全部未通过编号，表 26 查每个补证入口，表 30 按白防点查缺招。表中总手数包括已走手数，0 或空白的回推上限表示未闭合。','EFF6FA',34)
strip(front,4,4,'上限分为放宽前的局部记录与本轮继承上限。实战谱的复核结果单列在表 22。父节点、白点和叶子的统计单位不同。','EFF6FA',29)
front.append([cell(front,k,steel,1) for k in ['表名 · 点击进入','内容','数据行','阅读说明']])
for j,(name,title,desc,keys,arr,main) in enumerate(tables,1):
    front.row_dimensions[j+5].height=38
    bg=colors[j%2]
    front.append([jump(front,name,name),cell(front,title,bg,0,True),cell(front,len(arr),bg),cell(front,desc,bg,0,True)])
    sh=book.create_sheet(name)
    sh.sheet_view.showGridLines=False
    sh.sheet_view.zoomScale=85
    sh.freeze_panes='B5' if main else 'C5'
    sh.sheet_properties.pageSetUpPr.fitToPage=True
    sh.page_setup.orientation='landscape'
    sh.page_setup.fitToWidth=1
    sh.page_setup.fitToHeight=0
    sh.print_title_rows='1:4'
    color=jade if j<=5 or j in [13,14,18,22,27] else gold if j in [7,8,9,10,12,25,28,30,31] else steel
    sh.sheet_properties.tabColor=color
    for i,key in enumerate(keys):
        wide=max((len(str(v[i]).encode('gbk','replace')) for v in arr[:120]),default=0)
        width=max(13,len(key.encode('gbk','replace'))+5,min(42,wide+5))
        if '路线' in key or '坐标' in key or '编号' in key and i>11:width=80
        sh.column_dimensions[get_column_letter(i+1)].width=width
    final=get_column_letter(len(keys))
    strip(sh,1,len(keys),name[:2]+'   '+title,navy,31)
    strip(sh,2,len(keys),desc,'EFF6FA',46 if len(keys)>5 else 74)
    sh.append([jump(sh,'使用说明','返回目录'),cell(sh,f'{len(arr):,} 行','DDEFEF',2)])
    sh.row_dimensions[4].height=25
    sh.append([cell(sh,key,color,1) for key in keys])
    for n,row in enumerate(arr):
        if not main and n%10000==0:print(name,n,flush=True)
        foot=row[0]=='合计'
        bg='DDEFEF' if foot else colors[n%2]
        cells=[]
        for i,v in enumerate(row):
            tint=bg
            f=3 if foot else 0
            if keys[i] in ('状态','当前状态','复核状态','本轮闭合','回推','判定','分类'):
                if '通过' in str(v):tint=colors[2];f=3
                elif '超限' in str(v) or '超旧限' in str(v):tint=colors[4];f=4
                else:tint=colors[3]
            if isinstance(v,str) and len(v)>32767:raise ValueError((name,n,i))
            cells.append(cell(sh,v,tint,f))
        sh.append(cells)
    sh.auto_filter.ref=f'A4:{final}{4+len(arr)}'
file=p/'节点核验.xlsx'
tmp=p/'节点核验_生成中.xlsx'
book.save(tmp)
import zipfile
with zipfile.ZipFile(tmp) as z:
    assert z.testzip() is None
    for j,tbl in enumerate(tables,2):
        key='xl/worksheets/sheet'+str(j)+'.xml'
        with z.open(key) as fp:
            count=sum(block.count(b'<row ') for block in iter(lambda:fp.read(1024*1024),b''))
        assert count==len(tbl[4])+4,(key,count,len(tbl[4]))
file_handle=tmp.open('rb')
test=load_workbook(file_handle,read_only=True,data_only=True)
assert len(test.sheetnames)==32
assert next(test[tables[0][0]].iter_rows(min_row=8,max_row=8,values_only=True))[3]==1391390
test.close()
file_handle.close()
tmp.replace(file)
(p/'分类统计.md').write_text('\n'.join(summarydoc),encoding='utf-8-sig')
print('SAVED',file.stat().st_size,len(tables),flush=True)


