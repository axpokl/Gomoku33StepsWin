from pathlib import Path
import csv,collections
p=Path('map/v141')
def read(n):
 with open(p/(n+'.csv'),encoding='utf-8-sig') as f:return list(csv.reader(f))
a=read('fixed28')[1:];d={r[0]:r for r in a}
assert len(d)==28 and all(r[4]=='0' for r in a)
for n in ['仍未确定37按已走手数','原未定111按已走手数','换招通过74按已走手数']:
 rows=read(n);h=rows[0][:19]+['追加固定搜索节点预算','追加搜索深度','追加搜索结果']
 assert [int(r[0]) for r in rows[1:]]==sorted(int(r[0]) for r in rows[1:])
 with open(p/(n+'.csv'),'w',encoding='utf-8-sig',newline='') as f:
  w=csv.writer(f);w.writerow(h)
  for r in rows[1:]:
   v=d.get(r[1]);w.writerow(r[:19]+([v[6],v[5],'未报胜'] if v else ['','','']))
s=(p/'最终统计.md').read_text(encoding='utf-8-sig').replace('同层首选仍为原招时另试候选点。','剩余 37 个中，28 个选出不同黑招，固定该招各追加 1,800 万节点仍未报胜。9 个首选仍为原招，另各试了 3 个不同黑招。').replace('1～1 |','1 |')
s=s.replace('## 按继承限统计','本轮新增的 752 个入口共回放 19,303,151 个战术叶，含成五 577,636、VCF 17,808,262、VCT 917,253。回放次数不计入原叶入口总数。\\n\\n## 按继承限统计'.replace('\\n','\n'))
(p/'最终统计.md').write_text(s,encoding='utf-8-sig')
(p/'交接.md').write_text('''# v141 已完成至第 25 批

正式对战仍是 v134。最新验收为 last 目录，根目录同名输出已同步。final、verified、result 分别为截至第 21、22、24 批的中间版本。第 25 批从 result 的逐节点审计状态接续，仅重验最后 3 条，再全量回推父节点。复核入口均为相同棋盘及相同手数。第 20 批有 74 个换招，后续合谱按 replacement.csv 回填实际黑招。原先第 18 批换招继续保留。

继续时以 pending.csv 的 808 个编号和剩余入口.csv 分类为准。245 个同层超限已有反例，未重复计算。513 个白防未齐中有 486 个在分段搜索时暂停。pieces 保存已完成的单个白防子树，以编号和局部白点索引。使用 pieces.exe 时使用新批次文件名，从 round19jobs.csv 按待处理编号筛选，参数依次为批次名、线程数和每个入口本次时间片秒数，不能复用旧批次输出名。续算只复用已闭合的首层白防，未完成子树须重新搜索。保持原招和继承限不变。读取第 21 批及以后的二进制须用 large.hpp 的 get141。新候选仍须入口复核、全部白防回放、检查冲突与旧限。独立验证程序参考 result.cpp、delta.cpp，修改批次范围并使用新输出目录。第 19、21 批任务列表包含当时中断的入口，应按实际结果表确定完成情况。

重新生成报告时按 details111.py、report.py、close.py、query.py 的顺序运行。不要重跑旧版 list111.py 覆盖清单。所有文件均留在指定 G 盘项目中。
''',encoding='utf-8-sig')
assert len(read('pending'))==809 and len(read('accepted'))==24360 and len(read('待补白'))==514
print('ok')
