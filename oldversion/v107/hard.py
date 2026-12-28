import csv
from pathlib import Path
D=Path('map/v107')
initial=list(csv.reader((D/'refine/tasks.csv').open()))
assert len(initial)==28450
with (D/'extended/tasks.csv').open('w',newline='')as f:
 w=csv.writer(f);w.writerows(initial)
 for r in csv.DictReader((D/'final/focus51.csv').open()):
  if r['outcome']!='same':continue
  seq=r['old_path'].split()
  for n in [13,11,9,7,5]:
   p=seq[:n];w.writerow([212,n,p[-1],''.join(p[:-1:2]),''.join(p[1::2]),1])

