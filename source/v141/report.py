from pathlib import Path
import csv,collections,shutil
from collections import Counter,defaultdict
p=Path('map/v141');f=p/'last';o=Path('map/v140')
def rows(file):
 with open(file,encoding='utf-8-sig') as fp:return list(csv.reader(fp))[1:]
def read(file):return {int(r[0]):r for r in rows(file)}
def save(file,h,data):
 with open(p/(file+'.csv'),'w',encoding='utf-8-sig',newline='') as fp:
  w=csv.writer(fp);w.writerow(h.split());w.writerows(data)
a=read(f/'audit.csv');kind=read(f/'classes.csv');prev=read(o/'accepted.csv');start=read(o/'剩余全部.csv');remain=read(f/'pending.csv')
ok={k:r for k,r in a.items() if r[10:14]==['1','1','1','0']}
new=set(ok)-set(prev)
assert set(prev)<=set(ok) and new<=set(start) and set(start)-new==set(remain)
assert len(ok)+len(remain)==25167 and not set(ok)&set(remain)
save('accepted','task round parent white black deadline total pages tactics book_refs local_pass wl_pass rapfi_entry conflict',[ok[k] for k in sorted(ok)])
changed={int(r[1]):r for r in rows(p/'原未定111按已走手数.csv')}
assert len(changed)==111 and len(set(changed)&new)==74
assert len(set(k for k in start if start[k][1]=='同层黑招全部超限'))==245
assert set(changed)&new=={int(r[1]) for r in rows(p/'换招通过74按已走手数.csv')}
runs={r:read(p/f'round{r}.csv') for r in range(19,25)}
exp={k:v for i in (19,21,22,24) for k,v in runs[i].items()}
assert len(exp)==1204 and all(start[k][1] in ('白防未齐','深层旧限未过') for k in exp)
assert all(int(ok[k][6])<=int(start[k][4])<=int(start[k][3]) for k in new)
assert all(sum(map(int,kind[k][2:5]))==int(ok[k][8]) and kind[k][5]=='0' for k in new)
def result(k):
 if k in new:return '换招通过' if k in changed else '原招通过'
 if k in changed:return '同层未定'
 if k not in exp:return '同层已证超限'
 if k in a and int(a[k][1])>=19:
  t=a[k]
  if int(t[13]):return '应手冲突'
  if not int(t[10]):return '本地回放未过'
  if not int(t[11]):return '深层旧限未过'
  if t[12]!='1':return '固定复核未过'
 if start[k][1]=='深层旧限未过':return '深层旧限未过'
 return '白防未补齐'
def percentages(x,y):return f'{x/y:.2%}' if y else '—'
allrows=[]
for k,v in sorted(start.items()):
 t=ok.get(k);u=exp.get(k);x=changed.get(k)
 allrows.append([k,len(v[22].split()),v[1],result(k),v[3],v[4],v[5],v[6],t[6] if t else '',int(t[6])-int(v[3]) if t else '',t[1] if t else '',*(kind[k][2:5] if t else ['']*3),u[6] if u else '',u[12] if u else '',u[11] if u else '',u[10].upper() if u else '',u[15] if u and len(u)>15 else '',x[10] if x else '',v[22],x[-1] if x else ''])
h='编号 已走 上轮状态 本轮状态 原局部限 继承限 原招原限报胜 原招继承限报胜 已验上界 已验减原限 通过批次 成五 VCF VCT 最后批次初始缺口 最后批次已闭合缺口 扩至黑手数 局部卡点 分段暂停 同层首选 原入口路线 同层候选路线'
for name,g in [('本轮全部',start),('新增通过',new),('剩余入口',remain),('待补白',[k for k in remain if result(k)=='白防未补齐'])]:
 save(name,h,[v for v in allrows if v[0] in g])
def group(keys,fn):
 g=defaultdict(list)
 for k in keys:g[fn(k)].append(k)
 return sorted(g.items())
doc=['# v141 深入补白和同层换招','',f'本轮 {len(start):,} 个入口中新增通过 {len(new):,} 个，剩余 {len(remain):,} 个。对战仍使用 v134。','',
'总手数从黑 H8 算起。原局部限沿用 v94 放宽前的记录，继承限还要满足上级要求。Rapfi 报胜是搜索上界，最终通过须满足入口固定招复核、真实白防全覆盖、无冲突、深层旧限、引用检查及独立短杀证明。每个短杀末端最多 12 手、5,000 节点、10 毫秒。','']
def tab(title,h,data):
 doc.extend(['## '+title,'','| '+' | '.join(h.split())+' |','|'+'---|'*len(h.split())])
 for r in data:doc.append('| '+' | '.join(f'{x:,}' if type(x)==int else str(x) for x in r)+' |')
 doc.append('')
def parent(root):return sum(r[6]=='0' for r in rows(root/'parents.csv'))
def opening(root):return {v[0]:v for v in rows(root/'root.csv') if int(v[5])}
summary=[['原谱叶入口',1395599,1370432+len(prev),1370432+len(ok)],['补证入口',25167,len(prev),len(ok)],['父局面',6554,parent(o),parent(f)],['白二落点',224,len(opening(o)),len(opening(f))]]
tab('累计完成情况','单位 总数 上轮通过 累计通过 新增 剩余 完成率',[[n,s,v,t,t-v,s-t,percentages(t,s)] for n,s,v,t in summary])
doc.extend(['新增闭合的白二及黑三应手为 '+'、'.join(k.upper()+' → '+v[1].upper()+'（'+v[5]+' 手）' for k,v in opening(f).items() if k not in opening(o))+'。',''])
tab('从上轮到本轮','上轮状态 数量 新通过 剩余 通过率',[[n,len(g),len(set(g)&new),len(set(g)-new),percentages(len(set(g)&new),len(g))] for n,g in group(start,lambda k:start[k][1])])
tab('待处理分类','类别 数量 占剩余',[[n,len(g),percentages(len(g),len(remain))] for n,g in group(remain,result)])
tab('按上轮首层缺口看原白防未齐的 1,186 个入口','白防缺口 入口数 已通过 剩余 通过率',[[str(lo)+'～'+str(hi),len(g),len(set(g)&new),len(set(g)-new),percentages(len(set(g)&new),len(g))] for lo,hi in [(1,1),(2,5),(6,40),(41,199),(200,224)] if (g:=[k for k in start if start[k][1]=='白防未齐' and lo<=int(start[k][10])<=hi])])
tab('原 111 个未定入口按已走手数排列','已走手数 数量 换招通过 仍未定 换招通过率',[[n,len(g),len(set(g)&new),len(set(g)-new),percentages(len(set(g)&new),len(g))] for n,g in group(changed,lambda k:int(changed[k][0]))])
doc.extend(['撤回最后一手黑棋，在相同继承限下从白棋刚落子的位置重新选招。对找到报胜的候选再固定黑招复核。同层首选仍为原招时另试候选点。未定表示未找到证明，不能推断该层所有黑招都超限。',''])
tab('新增通过的手数差','已验减原局部限 数量 占新增',[[n,len(g),percentages(len(g),len(new))] for n,g in group(new,lambda k:int(ok[k][6])-int(start[k][3]))])
tab('新增通过的验证工作量','批次 入口 展开页 成五 VCF VCT 引用',[[n,len(g),sum(int(ok[k][7]) for k in g),*[sum(int(kind[k][i]) for k in g) for i in [2,3,4]],sum(int(ok[k][9]) for k in g)] for n,g in group(new,lambda k:int(ok[k][1]))])
tab('按继承限统计','总限 本轮入口 新增通过 未通过 通过率',[[n,len(g),len(set(g)&new),len(set(g)-new),percentages(len(set(g)&new),len(g))] for n,g in group(start,lambda k:int(start[k][4]))])
doc.extend(['第 19 批达到旧存储格式上限后从已落盘记录接续。第 20 批为同层换招。第 21 批取消旧格式限制，内存达到约 9 GB 后停止并保留完整记录。第 22 批改用分段保存，每个入口每次约 14 秒，第 23 批统一冲突应手，第 24 批对接近完成的入口和 #17432 续算，每个入口约 80 秒。第 25 批对第 24 批未过的三个候选统一应手并独立重验，沿用已验证的第 24 批入口和手数。各批次没有规定固定展开层数，实际以棋谱限手、搜索结果及本次时间片为界。暂停记录不当作白防反例。','',
'局部卡点为内部棋盘坐标，不能直接接到实战路线末尾。分段暂停为 1 表示尚有未完成的分支。待补白的已保存子分支在 pieces 目录中。第 19 批以后的候选、入口复核、独立回放与最终汇总分别见 round 文件、entry 文件和 last 目录。','',
' · '.join('['+n+']('+n+'.csv)' for n in ['原未定111按已走手数','换招通过74按已走手数','仍未确定37按已走手数','本轮全部','新增通过','剩余入口','待补白','last/root','last/parents'])])
(p/'最终统计.md').write_text('\n'.join(doc),encoding='utf-8-sig')
assert sum(result(k)=='同层已证超限' for k in remain)==245
for path in f.glob('*'):
 if path.is_file():shutil.copyfile(path,p/path.name)
print(summary,Counter(result(k) for k in remain),Counter(start[k][1] for k in new))
print('Tactics',sum(int(ok[k][8]) for k in new),'new',len(new),'remaining',len(remain))
