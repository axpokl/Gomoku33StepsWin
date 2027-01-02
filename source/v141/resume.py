import csv
from pathlib import Path
p=Path('map/v141')
def read(name):
 with open(p/name) as f:return list(csv.reader(f))
jobs=read('round22jobs.csv')
r={int(v[0]):v for v in read('round22.csv')[1:]}
assert len(r)==977
ids=[int(j[0]) for j in jobs[1:] if (v:=r[int(j[0])])[9]=='0' and (int(v[6])-int(v[12])<=2 or int(v[0])==17432)]
with open(p/'round24jobs.csv','w',newline='') as f:
 w=csv.writer(f);w.writerow(jobs[0]);w.writerows(j for j in jobs[1:] if int(j[0]) in ids)
print('continue',len(ids))
