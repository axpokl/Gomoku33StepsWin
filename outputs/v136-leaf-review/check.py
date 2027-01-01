from pathlib import Path
import zipfile,xml.etree.ElementTree as et,collections as C
out=Path('outputs/v136-leaf-review')
files=list(out.glob('*.xlsx'));assert len(files)==1
path=files[0];ns={'s':'http://schemas.openxmlformats.org/spreadsheetml/2006/main'}
with zipfile.ZipFile(path) as z:
 assert z.testzip() is None
 ix=et.fromstring(z.read('xl/workbook.xml'));tabs=[x.get("name") for x in ix.findall('.//s:sheet',ns)]
 st=[''.join(i.itertext()) for i in et.fromstring(z.read('xl/sharedStrings.xml'))]
 for i,n in enumerate(tabs):
  doc=et.fromstring(z.read(f'xl/worksheets/sheet{i+1}.xml'))
  cells={x.get('r'):x for x in doc.findall('.//s:c',ns)}
  def v(key):
   if key not in cells:return ''
   x=cells[key];t=x.findtext("s:v",'',ns)
   if x.get("t")=="s":return st[int(t)]
   return t
  fs=[x for x in cells.values() if x.find('s:f',ns)!=None]
  print(n,len(fs),sum(1 for x in fs if x.find("s:v",ns) is None),sum(x.get("t")=='e' for x in cells.values()),'filter',len(doc.findall('.//s:tablePart',ns)))
  if i==0:print('summary',[v(x) for x in ['B10','D6','C7','E7','C8','H17','D17','I17','C25','B29','B31']])
  if i==3:print('parent',[v(x) for x in ['C19','D19','E19','D23','E23']])
  if i==5:
   print('detail',C.Counter(v('C'+str(j)) for j in range(6,4974)),len(set(v('B'+str(j)) for j in range(6,4974))),len([j for j in range(6,4974) if v('M'+str(j)).startswith('H8 ')]))
  if i==1:print('time', [v(i) for i in ['C20','I20','C33','I33']])
  if i==8:print('cap counts',v('C7'),v('C8'),v('C9'))
 tables=[f for f in z.namelist() if f.startswith('xl/tables/table') and f.endswith('.xml')];print('filter ranges',[et.fromstring(z.read(t)).get('ref') for t in tables])
print(str(path.resolve()),path.stat().st_size)
from PIL import Image
for i in range(9):
 im=Image.open(out/f'preview{i}.png');print(i,im.size,end=' ')
im=Image.open(out/'preview0.png');im.thumbnail((780,500));im.save(out/'view.png')
