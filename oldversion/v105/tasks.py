import csv,re
from collections import Counter,defaultdict
def read(p):
 with open('map/'+p,encoding='utf-8-sig')as f:yield from csv.reader(f)
def key(moves):
 def tr(p,t):
  x,y=ord(p[0])-97,int(p[1:])-1
  if t&1:x,y=y,x
  return (14-x if t&2 else x)+15*(14-y if t&4 else y)
 return min(tuple(tuple(sorted(tr(p,t)for p in a))for a in (moves[::2],moves[1::2]))for t in range(8))
base={r[0]:r for r in list(read('v87/first.csv'))[1:]}
groups=defaultdict(set);seen={};cost=Counter();leaves=set()
for r in list(read('v104/paths.csv'))[1:]:
 p=r[4].split()
 if len(p)==11:
  for s in r[6].split():
   k=key(p+s.split(':')[:2]);leaves.add(k);groups[p[1],p[2]].add(k)
 for n in range(len(p),4,-2):
  k=key(p[:n-1]);seen[k]=p[:n];cost[k]+=int(r[3])
print('unique',len(leaves),'sum',sum(map(len,groups.values())))
with open('map/v105/openings.csv','w',newline='')as f:
 w=csv.writer(f);w.writerow(['white','current','v87','v86_child','unique13'])
 for (a,b),s in sorted(groups.items(),key=lambda x:-len(x[1])):
  row=[a,b,base[a][1],base[a][3],len(s)];w.writerow(row);print(row)
with open('map/v105/tasks.csv','w',newline='')as f:
 w=csv.writer(f);w.writerow(['weight','ply','old','black','white'])
 for k,c in cost.most_common():
  p=seen[k];w.writerow([c,len(p),p[-1],''.join(p[:-1:2]),''.join(p[1::2])])
