from pathlib import Path
import csv
from collections import Counter
p=Path('map/v137')
def rows(f):
    with (p/f).open(encoding='utf-8-sig',newline='') as h:
        for r in csv.reader(h):
            if r:yield r
def table(f):
    it=rows(f)
    next(it)
    return {int(a[0]):a for a in it}
def write(f,head,data):
    with (p/f).open('w',encoding='utf-8-sig',newline='') as h:
        w=csv.writer(h)
        w.writerow(head.split() if isinstance(head,str) else head)
        w.writerows(data)
hist=table('v94_trace.csv')
old=table('../v136/pending.csv')
jobs=table('round8jobs.csv')
unknown=table('unconfirmed.csv')
bounds=table('proof_bounds.csv')
baseline=table("pre94_search.csv")
assert len(baseline)==558 and all(int(r[1])<int(r[6])<=int(r[2]) for r in baseline.values())
assert {k for k in bounds if int(hist[k][4])>int(hist[k][6])}==set(baseline)
extra=table('alternatives.csv')
deep=table('deep.csv')
audit=table('audit.csv')
pending=table('pending.csv')
focus={k for k,v in table('round10.csv').items() if int(v[9])}
coverage=table('round8_coverage.csv')
coverage.update(table('round9_coverage.csv'))
for k,v in table('round10_coverage.csv').items():
    if k in focus:coverage[k]=v
assert set(old)==set(hist)==jobs.keys()|unknown.keys()
assert set(bounds)==set(unknown) and len(unknown)==712 and len(jobs)==4256
assert len(deep)==268
assert set(pending)<=set(old)
assert all(int(r[4])>=int(r[6]) and r[-1]==old[k][-1] for k,r in hist.items())
accepted={k:r for k,r in audit.items() if r[10:14]==['1','1','1','0']}
assert len(accepted)==25167-len(pending)
assert not (pending.keys() & accepted.keys())
assert set(accepted).union(pending)==set(range(1,25168))
write('accepted.csv',next(rows('audit.csv')),(accepted[k] for k in sorted(accepted)))
sharper=set()
if (p/'round11.csv').exists():
    sharper={k for k,v in table('round11.csv').items() if int(v[9])}
    for k,v in table('round11_coverage.csv').items():
        if k in sharper:coverage[k]=v
state={}
cnt=Counter()
for k in jobs:
    a=audit.get(k)
    if not a or int(a[1])<8:
        state[k]='白防仍有缺口'
    elif a[10]!='1' or a[13]!='0':
        state[k]='局部复验待查'
    elif a[12]!='1':
        state[k]='固定黑招复算未过'
    elif a[11]!='1':
        state[k]='入口限内通过，深层旧限待查'
    else:
        state[k]='严格通过'
    cnt[state[k]]+=1
def engine(k):
    return int(deep[k][4]) if k in deep else 0
result={}
for k,b in bounds.items():
    f=int(b[5])
    before=int(extra[k][1] if k in extra else b[6])
    if f==-1:
        assert not engine(k)
        if before==-1:result[k]='同层全部黑招超限'
        elif before==1:result[k]='原黑招超限，已找到替代'
        else:result[k]='原黑招超限，换招待查'
    else:
        result[k]='加深后引擎报限内，待全白防' if engine(k) else '搜索未定'
    state[k]=result[k]
    if k in sharper:state[k]="加深后补齐，复核通过" if k in accepted else "补齐后待复核"
def prior(k):
    return int(baseline[k][6]) if k in baseline else engine(k)
assert all(not engine(k) for k in baseline)
assert all(int(hist[k][4])==int(hist[k][5]) for k in bounds)
assert sum(bool(prior(k)) for k in bounds)==688
def rollback(k):
    b=bounds[k]
    if b[6]!='-1':return ''
    pts=b[13].split()
    if pts[13] in ('l6','h10') and pts[11]=='j9':return '回退黑13 I9，重算白12 J9后的应手'
    return '回退黑13 H6，重算白12 J7后的应手'
write('未确认712.csv','编号 本轮目标判定 已走 本轮限手 原黑招 本轮白防反例 替代黑招 本轮加深报胜总手数 本轮加深节点预算 深度 父节点 局部白 局部黑 v94直接上限 放宽前原限 放宽前限内报胜总手数 放宽前判定 回退建议 实战路线',
    ([k,state[k],b[1],b[2],b[-1].split()[-1],b[4],hist[k][13],engine(k),deep[k][8] if k in deep else '',deep[k][7] if k in deep else '',*hist[k][1:4],hist[k][5],hist[k][4],prior(k),'全防通过' if k in accepted else '引擎报胜待全防' if prior(k) else '加深仍未定',rollback(k),b[-1]] for k,b in sorted(bounds.items())))
write('叶子追溯4968.csv','编号 本轮判定 父节点 局部白 局部黑 放宽前局部上限 v94直接上限 本轮上限 首见放宽黑手序号 最近匹配上级 上级原始上限 本轮候选上限 真实路线',
    ([k,state[k],*v[1:7],v[8],v[11],v[12],audit[k][6] if k in audit and int(audit[k][1])>=8 else 0,v[-1]] for k,v in sorted(hist.items())))
write('原限对比.csv','编号 局部原限 本轮上限 差值 v94本边 放宽前报胜总手 本轮白防 本轮状态 路线',
    ([k,hist[k][4],hist[k][6],int(hist[k][4])-int(hist[k][6]),hist[k][5],prior(k),bounds[k][4],state[k],bounds[k][-1]] for k in sorted(bounds)))
write('新增通过.csv','编号 轮次 目标 证得上界 完整展开页 短杀叶 引用数 白点数 黑招 路线',
    ([k,a[1],a[5],a[6],a[7],a[8],a[9],coverage[k][1],hist[k][10],hist[k][-1]] for k,a in sorted(accepted.items()) if k in old))
write('白防覆盖.csv','编号 判定 真实白点 引用 直接短杀 递归分支 首层缺口 未解决白点 总限 实战路线',
    ([k,state[k],*c[1:7],hist[k][4],hist[k][-1]] for k,c in sorted(coverage.items())))
moves=Counter()
with (p/'白防逐点.csv').open('w',encoding='utf-8-sig',newline='') as h:
    w=csv.writer(h)
    w.writerow('编号 白棋 黑应 总手上限 来源 入口判定'.split())
    for n in (8,9,10,11):
        it=rows('round%d_white.csv'%n)
        next(it)
        for row in it:
            k=int(row[0])
            if (n==8 and k in focus) or (n==10 and k not in focus) or (n==9 and k in sharper) or (n==11 and k not in sharper):continue
            assert len(row)==5 and int(row[3])<=int(hist[k][4])
            moves[k]+=1
            w.writerow(row+[state[k]])
assert all(moves[k]==int(v[1]) for k,v in coverage.items())
for k in jobs:
    assert (int(coverage[k][5])==0)==(k in audit and int(audit[k][1])>=8)
assert (set(jobs)|sharper)-set(pending)==set(accepted)&set(old)
new=[k for k in old if k in accepted]
limits=[k for k in hist if int(hist[k][5])>int(hist[k][4])]
verified=sum(int(coverage[k][1]) for k in new)
print(cnt,Counter(result.values()))
print('total',len(accepted),'new',len(new),'pending',len(pending),'legal',sum(moves[k] for k in jobs),'missing',sum(int(coverage[k][5]) for k in jobs),'full',verified)
print('base gain',sum(int(r[4])>int(r[6]) for r in hist.values()),sum(int(r[4])>int(r[6]) for k,r in hist.items() if k in new))
print('focus',[(k,state[k]) for k in limits])
print('deep',len(deep),sum(engine(k)>0 for k in deep),'no source',sum(int(v[8])==0 for v in hist.values()))
print('admitted proof totals', [sum(int(accepted[k][j]) for k in new) for j in [7,8,9]])
print('first source',Counter(hist[k][8] for k in bounds))
print('extra',Counter(result[k] for k in deep))

print("new proof direct",sum(int(accepted[k][7])>0 for k in new),"new",len(new),"round11",sharper)
print("candidates",len(focus),sum(k in audit and int(audit[k][1])>=8 for k in jobs))
print('reopened',len(set(old)-set(pending)), 'strict/extended coverage',sum(moves[k] for k in new),sum(int(v[5]) for v in coverage.values()))
print('nonstrict complete',sum(1 for k in coverage if int(coverage[k][5])==0 and k not in new))
assert len(set(old)-set(pending))==len(new)
assert all(int(accepted[k][6])<=int(hist[k][6]) for k in new)
assert all(int(r[4])<=int(r[5]) for r in hist.values())
assert len(coverage)==4524 and len(moves)==4524
assert len(list(rows('rollback.csv')))==1267
assert all(int(hist[k][6])==int(bounds[k][2]) for k in bounds)
assert not (set(jobs) & set(bounds))
assert all(int(coverage[k][1])==225-int(hist[k][9]) for k in coverage)
assert all(int(v[6])<=int(hist[k][4]) for k,v in baseline.items())
assert all(int(hist[k][4])==int(hist[k][5]) for k in bounds)
assert all(int(deep[k][4])<=int(bounds[k][2]) for k in deep)
assert all(int(v[4])==0 or v[9]==hist[k][-1] for k,v in deep.items())
print("unresolved",len(pending),sorted((k,audit[k][10:14]) for k in sharper))
print('legal rounded',sum(int(v[1]) for k,v in coverage.items() if k in unknown and engine(k)),sum(int(v[5]) for k,v in coverage.items() if k in unknown and engine(k)))
print('self checks',sum(int(v[4])>int(v[6]) for v in hist.values()),len(set(hist)-set(coverage)))

for k,v in bounds.items():
    if int(v[6])==-1:assert v[13].split()[13] in ('l6','h10','g10','h9','k6','l5')
write("限手反例447.csv","编号 反例分类 本轮上限 原局部上限 原限报胜 已走 原黑招 白方反例 替换黑招 前层建议 路线",
    ([k,result[k],v[2],hist[k][4],prior(k),v[1],v[13].split()[-1],v[4],hist[k][13],rollback(k),v[13]] for k,v in sorted(bounds.items()) if v[5]=='-1'))
write("继续搜索.csv","编号 当前状态 本轮上限 原局部上限 原限报胜 本轮报胜 本轮深度 本轮节点预算 已走 首层缺口 未闭合白点 路线",
    ([k,state[k],v[2],hist[k][4],prior(k),engine(k),deep[k][7],deep[k][8],v[1],coverage[k][5],coverage[k][6],v[13]] for k,v in sorted(bounds.items()) if v[5]=='0' and k not in accepted))
print("active",len(new),sum(int(accepted[k][7]) for k in new),sum(int(accepted[k][8]) for k in new),sum(int(accepted[k][9]) for k in new))

check=set()
for k,r in hist.items():
    a=audit.get(k)
    if a and int(a[1])>=8 and a[10]=='1' and a[12]=='1' and a[13]=='0' and int(a[6])<=int(r[4]):check.add(k)
assert check.issuperset(new)
print('entry pass',len(check),len(check-set(new)))
write('补白待复验.csv','编号 判定 原限 本轮上限 候选上限 入口复算 全树旧限 搜索轮次 路线',
      ([k,state[k],hist[k][4],hist[k][6],a[6],a[12],a[11],a[1],hist[k][-1]] for k,a in sorted(audit.items()) if int(a[1])>=8 and k not in accepted))
write('待补白.csv','编号 本轮状态 原限 本轮上限 原限报胜 本轮报胜 缺防数 白点 路线',
      ([k,state[k],hist[k][4],hist[k][6],prior(k),engine(k) if k in bounds else jobs[k][5],coverage[k][5],coverage[k][6],hist[k][-1]] for k in sorted(coverage) if int(coverage[k][5]) and (k in jobs or engine(k))))
print('new pages',sum(int(v[5]) for k,v in coverage.items() if k in jobs or engine(k)))
print('all',len(check),len(new),sum(int(hist[k][4])>int(hist[k][6]) for k in new))
assert len(set(old)&set(accepted))==len(new)
print('unstable',len(set(old)-set(pending)-set(new)))
print(Counter((int(a[10]),int(a[11]),int(a[12])) for a in audit.values() if int(a[1])>=8))
print(Counter((hist[k][4],hist[k][6]) for k,v in bounds.items() if v[6]=='-1'))
print("prior",len(baseline),sum(int(prior(k))>0 for k in bounds))

