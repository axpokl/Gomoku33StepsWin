from pathlib import Path
import csv,re
from collections import Counter,defaultdict
D=Path('map/v113/recheck')
def log(f):
 b=(D/f).read_bytes()
 return b.decode('utf-16' if b.startswith(b'\xff\xfe') else 'utf-8-sig')
d=defaultdict(Counter)
def merge(a,b):
 for k,v in b.items():a[k]=max(a[k],v) if k.startswith('max_') else a[k]+v
for x in csv.DictReader((D/'bins.csv').open()):
 i,m,j=[int(x.pop(k)) for k in ('axis','mode','bin')]
 merge(d[i,m,j],{k:int(v) for k,v in x.items()})
def get(i,mm=(1,2),jj=range(40)):
 a=Counter()
 for m in mm:
  for j in jj:merge(a,d[i,m,j])
 return a
for m in range(3):
 for i in range(1,6):assert get(0,[m])==get(i,[m])
a,b,t=get(0,[1]),get(0,[2]),get(0)
z=get(0,[0])
assert t['n']+z['n']==95102843 and z['n']==10392721 and not z['work']
assert get(1,jj=range(0,13,2))==t
assert 'full=451497 H8=33' in log('run.log') and 'failed=0' in log('run.log')
assert 'root_ok=1 upper=33' in log('judge.log') and 'unproved=0' in log('judge.log')
assert 'conflict=0' in log('audit.log') and 'table_ok=1' in log('audit.log')
wall=re.search(r'peak=\d+ wall=([\d.]+)',log('run.log'))[1]
r=[]
def p(line=''):r.append(line+'\n')
def fmt(x):return f'{x:,}' if isinstance(x,int) else x
def table(name,head,rows):
 with (D/(name+'.csv')).open('w',encoding='utf-8-sig',newline='') as f:
  w=csv.writer(f);w.writerow(head);w.writerows(rows)
 p('|'+'|'.join(head)+'|')
 p('|---|'+'---:|'*(len(head)-1))
 for row in rows:p('|'+'|'.join(map(fmt,row))+'|')
 p()
p('# v113 全谱复核 · VCF 与 VCT 的三项分布\n')
p(f"从 H8 回推，451,497 个父局面全部通过，95,576,666 条真实白防无同型应手冲突。独立回放与从头搜索均通过，根节点上界 33 手，叶子剩余最多 12 手。全程未调用 Rapfi。\n")
p(f"95,102,843 条叶子记录中，{z['n']:,} 条已经成五，无需继续算杀。以下三表只统计剩余 {t['n']:,} 次算杀。按真实白防对应的记录逐条重算，同型记录也计入。先找 VCF（连续冲四），未找到时再尝试 VCT（允许活三）。两列互斥，分类取决于本轮找到的路线。\n")
p('## 一、单次算杀用时\n')
p(f"20 线程搜索阶段实际经过 {wall} 秒。VCF 单次平均 {a['us']/a['n']:.2f} 微秒，最长 {a['max_us']/1000:.3f} 毫秒。VCT 单次平均 {b['us']/b['n']:.2f} 微秒，最长 {b['max_us']/1000:.3f} 毫秒。VCT 耗时包含之前尝试 VCF 的时间。采用整数微秒，区间左开右闭，首档包括 0。计时包括搜索、重试及内部回放，不计文件加载、汇总和独立核验。并行调度会影响耗时。\n")
def distr(i,j,label):
 x,y,h=d[i,1,j],d[i,2,j],get(i,jj=[j])
 return [label,x['n'],y['n'],h['n'],f"{h['n']/t['n']:.7%}"]
labels=['≤10 μs','10–50 μs','50–100 μs','100–500 μs','0.5–1 ms','1–5 ms','5–10 ms','10–25 ms','25–50 ms','50–100 ms','>100 ms']
total=['合计',a['n'],b['n'],t['n'],'100%']
table('01_time',['单次用时','VCF 次数','VCT 次数','合计','占全部算杀'],[distr(0,j,l)for j,l in enumerate(labels)]+[total])
p(f"超过 10 ms 的有 {get(0,jj=range(7,11))['n']:,} 次。用时阈值和获胜手数是两个独立指标。\n")
p('## 二、剩余算杀手数\n')
p(f"从叶子黑招落下之后算起，白黑各落一子计两手。统计本次找到的路线在最强防守下的长度上界，未证明最短。VCF 平均 {a['steps']/a['n']:.2f} 手，VCT 平均 {b['steps']/b['n']:.2f} 手，合计平均 {t['steps']/t['n']:.2f} 手。\n")
table('02_length',['剩余手数','黑棋还需落子','VCF 次数','VCT 次数','合计','占全部算杀'],[[l,l//2]+distr(1,l,l)[1:] for l in range(2,13,2)]+[['合计','—']+total[1:]])

p('## 三、后续搜索节点与证明树内部节点\n')
p('每一行按单次算杀访问的后续节点数分档。前两列计算量为该档全部搜索实际访问的节点数之和。包括黑棋通过预算检查的搜索调用、白棋非根搜索调用，含试错、重试、重复访问和缓存命中。排除初始局面、统计及验证回放。计数为 0 表示程序在根局面直接识别杀法，例如已有两个不同成五点。\n')
p('最后四列独立按最终证明树的内部节点数分档，先列各档内部节点之和，再列各档证明树数量。内部节点指有显式子招的节点，含有子招的根，不含终端。默认应手计一次，隐式胜着不展开。两种分档独立，不能横向相加。\n')
labels=['0','1','2–5','6–10','11–20','21–50','51–100','101–200','201–500','501–1,000','1,001–2,000','2,001–5,000','5,001–10,000','10,001–20,000','20,001–50,000','>50,000']
def calc(l,x,y,k,h):
 return [l,x['work'],y['work'],x['work']+y['work'],x['n'],y['n'],k['internal'],h['internal'],k['n'],h['n']]
rows=[calc(label,d[2,1,j],d[2,2,j],d[5,1,j],d[5,2,j]) for j,label in enumerate(labels)]
rows.append(calc('总计',a,b,a,b))
rows.append(['单次平均']+[f"{x['work']/x['n']:.2f}" for x in [a,b,t]]+['—','—']+[f"{x['internal']/x['n']:.2f}" for x in [a,b]]+['—','—'])
rows.append(['单次最大']+[x['max_work'] for x in [a,b,t]]+['—','—']+[x['max_inner'] for x in [a,b]]+['—','—'])
table('03_nodes',['单次节点数','VCF 搜索节点','VCT 搜索节点','总搜索节点','VCF 搜索次数','VCT 搜索次数','VCF 证明树内部节点','VCT 证明树内部节点','VCF 证明树数','VCT 证明树数'],rows)
p(f"全部搜索访问 {t['work']:,} 个后续节点，黑棋 {t['black']:,} 个，白棋 {t['work']-t['black']:,} 个。黑棋计数沿用 v113 旧统计口径。最终证明树内部节点共 {t['internal']:,} 个，平均 {t['internal']/t['n']:.2f} 个，最大 {t['max_inner']:,} 个。若统计整棵显式证明树并包括根与终端，VCF 平均 {1+a['descendants']/a['n']:.2f} 个，VCT 平均 {1+b['descendants']/b['n']:.2f} 个。\n")
p('[搜索日志](run.log) · [独立回放](judge.log) · [同型核对](audit.log) · [逐线程原始汇总](bins.csv) · [超过 10 ms 的记录（含直接成五）](residual.csv)')
(D/'README.md').write_text(''.join(r),encoding='utf-8')

