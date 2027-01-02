import csv
from pathlib import Path
p=Path('map/v143')
def read(n):
 with open(p/(n+'.csv')) as f:return list(csv.reader(f))[1:]
j={r[0]:r for r in read('jobs')}
a={r[0]:r for r in read('rapfi')}
v={(r[0],r[1]):r for r in read('jobs_vct')}
assert set(a)==set(j) and len(a)==1127
with open(p/'extra.csv','w',newline='') as f:
 w=csv.writer(f);w.writerow(range(13))
 for k,r in a.items():
  if r[6] and (k,r[6]) not in v:w.writerow(j[k]+[r[6]])
todo={}
for (k,m),r in v.items():
 if int(r[3]):todo[k,m]=int(r[3])
for k,r in a.items():
 if r[6]:todo.setdefault((k,r[6]),int(r[7]))
 if not int(r[5]) or not int(r[2]):
  todo.setdefault((k,j[k][11].split()[-1]),int(j[k][4]))
with open(p/'retry.csv','w',newline='') as f:
 w=csv.writer(f);w.writerow(range(12))
 for (k,m),cap in todo.items():
  r=j[k].copy();r[11]=' '.join(r[11].split()[:-1]+[m]);r[3]=r[4]=r[5]=r[6]=cap;w.writerow(r)
print(len(todo))
