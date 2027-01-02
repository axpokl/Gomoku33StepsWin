from pathlib import Path
p=Path('source/v140/report.py')
s=p.read_text(encoding='utf-8-sig')
s=s.replace('h=\'编号 当前结论',"""origin=read(p/'source.csv')
def bucket(k):
 n=int(e[k][6])
 return '0' if not n else '1' if n==1 else '2 至 5' if n<=5 else '6 至 40' if n<=40 else '41 至 199' if n<200 else '200 以上'
h='编号 当前结论""")
s=s.replace("原入口路线 换招后复核上界 替代路线'","原入口路线 换招后复核上界 替代路线 扩展方式'").replace("swap[k][5].upper() if k in swap else ''])","swap[k][5].upper() if k in swap else '',('快速' if origin[k][1]=='quick' else '常规') if k in origin else '换招' if k in swap else ''])")
s=s.replace("dist('本轮补白前", """tab('补白难度与完成情况','首层初始缺口 入口 本轮形成候选 通过 待处理 通过率',[[n,len(ks),sum(int(e[k][8])>0 for k in ks),len(set(ks)&new),len(set(ks)-new),len(set(ks)&new)/len(ks)] for n,ks in group(e,bucket)])
tab('按扩展方式统计','方式 入口 形成候选 通过 通过率',[[n,len(ks),sum(int(e[k][8])>0 for k in ks),len(set(ks)&new),len(set(ks)&new)/len(ks)] for n,ks in group(e,lambda k:'快速' if origin[k][1]=='quick' else '常规')])
doc.extend(['常规与快速从队列两端处理。常规优先复查深层旧限、冲突和小缺口，快速从大缺口开始，使用较少的下层引擎提示。两组难度不同，不能用通过率直接比较算法。首层初始缺口表示本轮在补白前待单独求解的白防数。未完成的首个卡点表示本次搜索停止处，不能当作超限反例。',''])
dist('本轮补白前""")
s=s.replace("assert len(records)==2102","""assert all(len(r)==14 for r in rows(p/'补证总表.csv'))
assert len(rows(p/'剩余全部.csv'))==len(l)
assert set(read(p/'本轮新通过.csv'))==new
assert len(rows(p/'最终未算定.csv'))==111
assert len(records)==2102""")
s=s.replace("if r[0] in subset])","if r[0] in subset])")
p.write_text(s,encoding='utf8')
