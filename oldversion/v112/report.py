import sys
sys.stdout.reconfigure(encoding="utf-8")
from pathlib import Path
import csv
from collections import Counter
D=Path('map/v112')
rows=[{k:int(v) for k,v in x.items()}for x in csv.DictReader((D/'metrics.csv').open())]
def get(m,l=None):
 a=Counter()
 for x in rows:
  if x['mode'] in m and (l is None or x['length']==l):
   for k,v in x.items():
    if k in ('max_tree','max_work','peak'):a[k]=max(v,a[k])
    else:a[k]+=v
 return a
groups={'直接成五':[0],'VCF':[1],'VCT（不含 VCF）':[2],'两类算杀合计':[1,2],'全谱':[0,1,2]}
def tab(header,lines):
 print('|'+'|'.join(header)+'|')
 print('|---|'+'---:|'*(len(header)-1))
 for r in lines:print('|'+'|'.join(f'{y:,}' if isinstance(y,int) else y for y in r)+'|')
 print()
def avg(a,k):return format(a[k]/a['n'],'.2f')if a['n'] else '—'
print('## 一、全谱重新搜索\n')
a=get([0,1,2]);assert a['n']==83527720
tab(['分类','叶子','占全谱','平均剩余手数','最长','超过 10 ms','最长 ms'],[[k,x['n'],format(x['n']/a['n'],'.3%'),format(sum(y['n']*y['length'] for y in rows if y['mode'] in m)/x['n'],'.2f'),max(y['length']for y in rows if y['mode'] in m),x['over10'],format(x['peak']/1000,'.3f')]for k,m in groups.items()for x in [get(m)]])
print('## 二、节点量\n')
tab(['分类','证明树总节点','平均树节点','最大树','搜索总节点','平均搜索节点','最大搜索'],[[k,x['tree'],avg(x,'tree'),x['max_tree'],x['work'],avg(x,'work'),x['max_work']]for k,m in groups.items()for x in [get(m)]])
print('## 三、按剩余手数分组\n')
tab(['剩余手数','黑棋还需落子','VCF','VCT','合计','占全谱'],[[l,l//2,get([1],l)['n'],get([2],l)['n'],x['n'],format(x['n']/a['n'],'.5%')]for l in sorted({y['length']for y in rows})for x in [get([0,1,2],l)]])
for k,m in list(groups.items())[1:4]:
 print('### '+k+'\n')
 tab(['剩余手数','记录数','总树节点','平均树节点','最大树','总搜索节点','平均搜索','最大搜索','超 10 ms'],[[l,x['n'],x['tree'],avg(x,'tree'),x['max_tree'],x['work'],avg(x,'work'),x['max_work'],x['over10']]for l in sorted({y['length']for y in rows if y['mode'] in m}) for x in [get(m,l)]])
for prefix,label in [('t','四、证明树大小分布'),('w','五、搜索节点分布')]:
 print('## '+label+'\n')
 tab(['节点量','直接成五','VCF','VCT','两类算杀合计','全谱'],[[s]+[get(m)[prefix+key]for m in groups.values()] for s,key in zip(['0–1','2–5','6–10','11–20','21–50','51–100','101–500','501–1000','>1000'],['1','5','10','20','50','100','500','1000','_more'])])
print('## 六、各阶段搜索量\n')
tab(['最终分类','VCF 搜索阶段','VCT 搜索阶段','合计'],[[k,x['vcf_work'],x['vct_work'],x['work']]for k,m in groups.items()for x in [get(m)]])


