from pathlib import Path
import shutil,csv,hashlib,json
p=Path('map/v140')
(p/'stage17').mkdir(exist_ok=True)
for q in (p/'final').iterdir():
 t=p/q.name
 if t.exists() and not (p/'stage17'/q.name).exists():shutil.copyfile(t,p/'stage17'/q.name)
 shutil.copyfile(q,t)
 assert q.read_bytes()==t.read_bytes()
s=Path('source/v140/report.py')
v=s.read_text(encoding='utf-8-sig').replace('in group(e,bucket)','in sorted(group(e,bucket),key=lambda pair:int(pair[0].split()[0]))')
v=v.replace("doc.extend(['原谱 1,402", """doc.extend(['本轮白二新增 I3，黑应 H7，已验总上界 31 手。原招补白与复核通过 340 个，替代招通过 202 个。原招复核复用相同局面的限内记录，替代招均由 Rapfi 重新搜索确认。本轮两路扩展分别完成 460 和 1,097 个，覆盖全部入口后停止重复扩展，去重 13 个，合计 1,544 个。',''])
doc.extend(['原谱 1,402""")
s.write_text(v,encoding='utf8')
(p/'交接.md').write_text('''# v140 最终状态

正式对战仍为 v134。新候选尚未做整谱发布、全局对称合并和压缩回读。所有生成物只放在本项目内。

- final 目录为验收至第 18 批的输出，根目录同名文件与其一致。stage17 为中间快照，未包含换招，不用于统计。
- 第 17 批由常规 slow 与快速 quick 去重生成，source.csv 标记采用来源。两路并集覆盖 1,544 个后停止常规进程，原始 slow 文件只读 CSV 对应的完整二进制记录。round17.tmp 为已经回读的合并版。第 18 批对应替换黑招，使用 replacement.csv 查看实战坐标。
- 继续时从 pending.csv 与剩余全部.csv 的 1,560 个入口开始。保留第 18 批替换招的实际落点与对应白防。以 source/v140/final.cpp 为后续验收基础。第 17、18 批在 map/v140。已复核后才更新 accepted.csv。诊断用 exact3.csv 和 responses3.csv，早期 exact、exact2 为中间计算。
- 报告可在项目根目录依次执行 python -B source/v140/report.py、python -B source/v140/html_report.py 重新生成。prepare、join 与各批次程序用于一次性生成，勿直接覆盖已有数据。
''',encoding='utf-8-sig')
