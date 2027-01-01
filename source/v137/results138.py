import csv
from pathlib import Path
from collections import Counter,defaultdict
p=Path("map/v138")
def read(path):
 with Path(path).open(encoding="utf-8-sig",newline="") as f:return {int(r[0]):r for r in list(csv.reader(f))[1:] if r}
left0=read(p/"starting_pending.csv")
audit=read(p/"audit.csv")
left=read(p/"pending.csv")
old=read("map/v137/accepted.csv")
hist=read("map/v137/v94_trace.csv")
jobs=read("map/v137/round8jobs.csv")
deep0=read("map/v137/deep.csv")
deep=read(p/"deep.csv")
past=read("map/v137/pre94_search.csv")
proof=read("map/v137/proof_bounds.csv")
alternative=read("map/v137/alternatives.csv")
accepted={k:r for k,r in audit.items() if r[10:14]==["1","1","1","0"]}
assert set(old)<=set(accepted) and not set(accepted)&set(left)
assert set(accepted)|set(left)==set(range(1,25168))
assert len(deep)==135
new=set(accepted)-set(old)
assert new<=set(left0)
def signal(k):
 if k in deep:return int(deep[k][3])
 if k in jobs:return int(jobs[k][5])
 return int(deep0[k][4]) if k in deep0 else 0
def original(k):
 if signal(k):return signal(k)
 if k in deep and int(deep[k][4]):return int(deep[k][4])
 return int(past[k][6]) if k in past else 0
def counter(k):return k in proof and proof[k][5]=="-1"
def status(k):
 if k in accepted:return "完整限内通过"
 if k in audit and int(audit[k][1])>=12:
  if audit[k][13]=="1":return "白防应手冲突"
  if audit[k][10]!="1":return "局部回放未过"
  if audit[k][12]!="1":return "白防补齐，固定招复算未过"
  return "白防补齐，深层旧限未过"
 if signal(k):return "限内报胜，白防未补齐"
 if counter(k):return "较紧目标有反例"
 return "较紧目标搜索未定"
def save(name,header,rows):
 with (p/name).open("w",encoding="utf-8-sig",newline="") as f:
  w=csv.writer(f);w.writerow(header.split());w.writerows(rows)
save("accepted.csv","task round parent white black deadline total pages tactics book_refs local_pass wl_pass rapfi conflict",[r for k,r in sorted(accepted.items())])
records=[]
for k,r in sorted(left0.items()):
 a=audit.get(k)
 records.append([k,status(k),int(hist[k][4]),int(r[4]),signal(k),original(k),int(a[6]) if a else "",int(a[6])-int(hist[k][4]) if a else "",int(a[6])-int(r[4]) if a else "",a[10] if a else "",a[11] if a else "",a[12] if a else "",proof[k][4].upper() if counter(k) else "",int(deep[k][7]) if k in deep else "",r[6].upper()])
save("本轮逐节点结果.csv","编号 结论 原局部限 本轮限 引擎本轮报胜 原限报胜 最后候选上界 相差原谱 相差本轮 局部证明 深层旧限 固定招复算 白防反例 加深预算 实战路线",records)
save("本轮新通过.csv","编号 总限 证得上界 比原限少手数 展开页 战术叶 引用次数 路线",[[k,int(accepted[k][5]),int(accepted[k][6]),int(hist[k][4])-int(accepted[k][6]),*accepted[k][7:10],left0[k][6].upper()] for k in sorted(new)])
save("最终未算定.csv","编号 原限 本轮限 原限是否报胜 最后深度 节点预算 路线",[[k,hist[k][4],r[1],original(k),r[6],r[7],r[8].upper()] for k,r in sorted(deep.items()) if not signal(k)])
save("原限也未报胜.csv","编号 原限 本轮限 最后深度 节点预算 路线",[[k,hist[k][4],r[1],r[6],r[7],r[8].upper()] for k,r in sorted(deep.items()) if not signal(k) and not original(k)])
doc=["# v138 补白和加深搜索结果","","通过要求全部白防、独立战术回放、固定黑招和继承限手均满足。原限是 v94 放宽前本应手的局部记录。本轮另受上级较紧目标约束。报胜为 Rapfi 搜得上界，缺防、未知和超限均不计通过。",""]
def tab(title,header,rows):
 doc.extend(["## "+title,"","| "+" | ".join(header.split())+" |","|"+"|".join("---" for _ in header.split())+"|"])
 for row in rows:doc.append("| "+" | ".join(f"{v:.2%}" if isinstance(v,float) else f"{v:,}" if isinstance(v,int) else str(v) for v in row)+" |")
 doc.append("")
counts=Counter(status(k) for k in left0)
tab("本轮4209个入口","状态 数量 占4209",[[s,n,n/len(left0)] for s,n in counts.items()]+[["合计",len(left0),1.]])
tab("累计通过","范围 总数 已过 未过 通过率",[["补证任务",25167,len(accepted),len(left),len(accepted)/25167],["原叶入口",1395599,1370432+len(accepted),len(left),(1370432+len(accepted))/1395599]])
by=defaultdict(list)
for k in left0:by[int(left0[k][4])].append(k)
tab("按要求总手数","总限 入口数 完整通过 报胜后待补或复核 反例 未定 通过率",[[n,len(ks),sum(k in accepted for k in ks),sum(signal(k)>0 and k in left for k in ks),sum(counter(k) for k in ks),sum(not signal(k) and not counter(k) for k in ks),sum(k in accepted for k in ks)/len(ks)] for n,ks in sorted(by.items())])
gaps=Counter(int(hist[k][4])-int(accepted[k][6]) for k in new)
tab("新通过与原谱差异","比原局部限提前手数 入口数 占新通过",[[n,v,v/len(new)] for n,v in sorted(gaps.items())])
ds=Counter(("较紧目标报胜" if signal(k) else "仅原限报胜" if original(k) else "两种上限均未报胜") for k in deep)
tab("135个未知入口加深后","结果 数量 占135",[[s,n,n/135] for s,n in ds.items()])
tab("加深后仍不确定","原限 本轮限 数量",[[a,b,n] for (a,b),n in sorted(Counter((int(hist[k][4]),int(r[1])) for k,r in deep.items() if not signal(k)).items())])
doc.extend(["447 个旧反例保留在表内。出现反例可否定固定黑招在较紧目标下的限内保证，搜索未定保持未知。新增报胜再进入补白验证。","",
"[全部入口结果](本轮逐节点结果.csv) · [本轮新通过](本轮新通过.csv) · [加深后仍未定](最终未算定.csv) · [原限也未报胜](原限也未报胜.csv)",""])
(p/"最终统计.md").write_text("\n".join(doc),encoding="utf-8-sig")
print("RESULT",len(new),len(accepted),len(left),counts,ds,flush=True)

assert len(new)==948 and len(accepted)==21906 and len(left)==3261
assert all(int(r[6])<=int(r[5]) for r in accepted.values())
assert all(signal(k)<=int(hist[k][6]) for k in left0)
assert all(original(k)>0 and original(k)<=int(hist[k][4]) for k in left0)
extra=["","## 原限与较紧限手对照","","|范围|数量|占原疑难712|","|---|---:|---:|",
"|局部原限内已有报胜|712|100.00%|","|较紧目标下完整通过|4|0.56%|","|较紧目标下已报胜、待补白|150|21.07%|","|较紧目标下有白防反例|447|62.78%|","|较紧目标下仍未确定|111|15.59%|","","本轮对有报胜的3,627个入口全部尝试扩展。未补齐的入口保留缺口，完整候选再逐条复验。继承的更紧上限仍然生效。原局部上限下报胜可以继续提供搜索线索，恢复到较宽限手的分支需重新验证对上级的影响。","",
"1,017个完整候选中，948个严格通过，56个深层旧限未过，12个深层旧限和固定招复算均未过，1个同局应手冲突。24个加深后新报胜的入口已全部尝试补白，本轮均仍有缺口。","",
"固定招共1,013,491个独立棋盘，其中37,408个复用同局且不超限的既有记录，其余重新搜索。加深重试后1,013,489个确认限内，剩2个关联12个入口。固定招复算中断后按检查点续算。独立回放再检查全部白防和深层限手。"]
with (p/"最终统计.md").open("a",encoding="utf-8") as f:f.write("\n".join(extra))
print("validated original",Counter(original(k)-int(hist[k][4]) for k in left0),"new proof",sum(int(accepted[k][8]) for k in new),flush=True)

cases=Counter(int(r[1]) for k,r in deep.items() if not signal(k))
with (p/"最终统计.md").open("a",encoding="utf-8") as f:
 f.write("\n\n## 加严目标仍未确定的111个入口\n\n|本轮总限|入口数|占111|\n|---|---:|---:|\n")
 for n,v in sorted(cases.items()):f.write(f"|{n}|{v}|{v/111:.2%}|\n")
 f.write("\n它们均已获得放宽前局部原限内的引擎报胜，但增加到2,400万和6,000万节点后仍未解决更紧目标。447条反例的较紧目标失败属于已知结论，另表保留。\n")
for k in new:
 assert accepted[k][10:14]==["1","1","1","0"]
 assert int(accepted[k][6])<=int(accepted[k][5])<=int(hist[k][4])
print("checks",cases,"root",sum(int(r[5])>0 for r in list(csv.reader((p/"root.csv").open()))[1:]),flush=True)

