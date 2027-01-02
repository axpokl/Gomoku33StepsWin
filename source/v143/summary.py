from pack import *
from collections import Counter
assert {int(r[0]) for r in rows('v136/Rapfi未过全部')}==history
assert all(int(r[0]) in jobs for r in rows('v136/未确认且没有反例'))
def pct(i,n):return f'{i/n:.2%}'
def table(h,data):
 doc.extend(['| '+' | '.join(h.split())+' |','|'+'---|'*len(h.split())])
 for r in data:doc.append('| '+' | '.join(str(v) for v in r)+' |')
 doc.append('')
def tally(g):
 a=Counter(D[k][3] for k in g)
 return [a[v] for v in ('原有已过','全部限手通过','展示路线通过，严限待解','仅部分其他路线通过','未新增通过')]
_,allok,routeok,some,no=tally(left)
doc=['# v143 分路线重算与验证','',
'正式对战仍为 v134。此目录是重算后的候选谱及其证明索引，尚未完成所有分支。统计单位为原入口编号。同一编号可能对应多个不同限手。','',
'## 一、旧编号的结果','']
table('范围 总数 旧版已过 新增全部通过 展示路线通过但严限未过 仅其他路线通过 未新增通过',[[n,len(g),*tally(g)] for n,g in [('复算总集',jobs),('历史未过',history),('上轮未完成',left),('原111',prior),('原37',set(prior)&set(left))]])
doc.extend(['各行有重叠，不可相加。展示路线取历史清单中的实战坐标，全部通过要求同一编号在每个可达限手下都有证明。',''])
table('统计标准 总数 已过 剩余 比例',[[label,s,s-gap,gap,pct(s-gap,s)] for label,s,gap in [('全部来源均达标的原叶入口',1395599,len(left)-allok),('全部来源均达标的补证入口',25167,len(left)-allok),('展示路线达标的原叶入口',1395599,no+some),('展示路线达标的补证入口',25167,no+some),('父局面按限手展开',len(keys),len(keys)-sum(bool(v) for v in results.values())),('白二落点',224,sum(not v[2] for v in roots))]])
doc.extend(['## 二、Rapfi 复算','',
'逐号核对 v136 的 Rapfi未过全部.csv，并加入 v141 剩余入口、历史复核失败和多限手任务。先用总限 225 搜索，再针对原局部限、各条路线限手分别筛选和复算。换招后重新固定黑招验证。未报胜不等于已经证明超限。',''])
table('组别 原招原限内报胜 原招原限未报胜 原招展示路线内报胜 原招最严限内报胜',[[name,sum(bool(D[k][9]) for k in g),sum(not D[k][9] for k in g),sum(0<int(D[k][9] or 0)<=int(D[k][5]) for k in g),sum(0<int(D[k][9] or 0)<=int(D[k][6]) for k in g)] for name,g in [('全部',jobs),('历史712',history),('原111',prior),('原37',set(left)&set(prior))]])
cn('原招本轮未复现','编号 已走 原状态 重算结论 原局部限 展示路线限 最严限 全部限手 原黑招 原招限内报胜上界 不限手初搜 新候选 新证明上界 原路线 历史712 历史复核失败',[r for r in D.values() if not r[9]])
doc.extend([f'固定复核覆盖 {len(fix)} 个编号和落点组合。65 个原招追加 400 万、1200 万节点，仍未报胜的 {len(read("deep"))} 个继续尝试 2400 万及 6000 万节点。达到目标即停止当前组合。保留旧版已经验收的证明，未复现的搜索记录不冒充新报胜。','',
'## 三、#24659 回归测试','',
'白四 I8 和 H9 经黑五 G9 后共用旧节点 1653。新编号按原局面与继承限分开，I8 从 31 手收紧到 23 手，H9 仍要求 21 手。第 1711 号父局面对应的 23 手页已闭合，21 手页仍缺一个应手。',''])
case=[r for r in read('replayed') if r[0]=='24659']
assert {r[1] for r in case}=={'k9','j9','g6'}
def parse(code,at=0):
 n=code[at];at+=1;children={}
 for _ in range(n):
  w,m=code[at:at+2];sub,at=parse(code,at+2);children[w]=(m,sub)
 return children,at
for r in case:
 t=bytes.fromhex(r[9]);tree,end=parse(t);assert end==len(t)
 if r[1]=='j9':assert tree[point('g6')][0]==point('g4')
table('黑十三 Rapfi上界 VCT上界 搜索节点 证书回放',[[r[1].upper(),rap(24659,r[1]),r[4],next(t[5] for t in read('jobs_vct') if t[0]==r[0] and t[1]==r[1]),'通过'] for r in case])
doc.extend(['新 VCT 先按总手数从短到长搜索。被迫挡四时允许保留原有威胁。回放器独立核对该点确实阻止白方成五，并继续验证后续威胁和白防。J9 证书已检查到白 G6 后黑 G4。','',
'## 四、文件与复验','',
' · '.join('['+s+']('+s+'.csv)' for s in ['全部复算1127','历史712','原111','原37','原808','尚未全部通过','展示路线待解决','原招本轮未复现']),'',
'strategy.bin 是按局面和限手展开的候选策略表，使用 parents.csv 定位页面。每页 225 个小端记录，每个记录按 BBBBII 保存黑落点、限手、已证上界、类型、链接和任务号。坐标从 A1 开始按行编号。类型 0 未闭合或已占，1 原直接证明，2 子页，3 沿用 v141 补证，4 本轮新证书。上界 0 不能作为已验收应手使用。链接为子页号乘 8 加变换号。已逐格回读，检查可达性、手数、落子与所有子页变换。','',
'新证书在 certificates.csv，使用展示路线方向，moves.csv 同时记录内部坐标。既有证明仍依赖 v135 至 v141 数据。本次重新验证了新增证书及重算后的策略表，未逐个重跑历史全部末端证书。重新生成汇总使用项目根目录下的 python -B source/v143/summary.py。',''])
(p/'最终统计.md').write_text('\n'.join(doc),encoding='utf-8-sig')
print('\n'.join(doc[18:32]))
