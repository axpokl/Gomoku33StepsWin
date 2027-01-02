from pathlib import Path
s=Path('source/v140/html_report.py').read_text(encoding='utf-8-sig')
for a,b in [('140','141'),('2102','1560'),('本轮逐节点结果','本轮全部'),('剩余全部','剩余入口'),('补证总表.csv','原未定111按已走手数.csv'),('补证总表 CSV','原未定 111 CSV'),('24870','17432'),("['kind',1],['cap',4]","['kind',3],['cap',5]"),("r[1]!=='限内通过':k===r[1]","!r[8]:k===r[3]"),("r[4]===c","r[5]===c"),("r[22].includes","r[20].includes"),("r[24].includes","r[21].includes"),('[1,3,4,5,19,7,8]','[3,4,5,6,19,8,9]'),("i===1)cell.className=r[1]==='限内通过'","i===3)cell.className=r[8]"),('[22,24,2,25,6,18,19,23,10,11,12,13,14,15,16,17,20,21]','[20,21,1,2,7,10,11,12,13,14,15,16,17,18]'),('替代招</th>','同层首选</th>'),('原招报胜</th>','原招原限报胜</th>'),("if line.startswith('## 逐点文件')","if line.startswith('[')")]:s=s.replace(a,b)
exec(s)
import re
assert not re.search(r'r\[(22|24)\]',page)
assert len([r for r in data if not r[8]])==808
assert len([r for r in data if r[3]=='同层未定'])==37
print('HTML',len(data))
