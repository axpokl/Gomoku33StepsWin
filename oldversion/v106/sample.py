import csv
from pathlib import Path
D=Path("map/v106")
def read(name):
 with (D/(name+'.csv')).open()as f:yield from csv.DictReader(f)
p={int(r['id']):r for r in read('../v105/priority')}
links={int(r['child']):r for r in read('links')}
with (D/'tasks.csv').open('w',newline='')as f:
 w=csv.writer(f);w.writerow(['pending','ply','old','black','white','parent','w','slot'])
 for a in read('ranked'):
  if a['ply']!='13':continue
  r=links[int(a['id'])];q=p[int(r['source'])]
  w.writerow([a['paths'],13,r['reply'],q['black'],q['white']+r['white'],r['source'],r['white'],a['id']])
