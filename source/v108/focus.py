from pathlib import Path
import csv,collections
D=Path("map/v108")
def read(p):
 with (D/p).open(encoding="ascii",newline="")as f:yield from csv.DictReader(f)
def save(p,keys,records):
 with (D/p).open('w',encoding="ascii",newline="")as f:
  w=csv.writer(f,lineterminator='\n');w.writerow(keys.split());w.writerows(records)
old=list(read("../v107/extended/ranked.csv"))
target={r['id']:r for r in old if r['ply']=='13' and r['paths']=='2'}
assert len(target)==6954
before={r['parent']:r for r in read('../v107/extended/paths.csv')}
after={r['id']:r for r in read("ranked.csv")}
status={r['id']:r for r in read("parents.csv")}
gone={r["id"]for r in read("removed.csv")}
changes={(r['parent'],r['white']):r for r in read("change.csv")}
baseline={(r['id'],s.split(':')[0])for r in old for s in r['defenses'].split()}
pending={(r['id'],s.split(':')[0])for r in after.values()for s in r['defenses'].split()}
assert pending<=baseline
print('pending responses',len(pending),'remaining parents',len(after),'max',max((int(r['paths'])for r in after.values()),default=0))
hist=collections.Counter()
def data():
 for i,r in target.items():
  pair=[]
  for s in r['defenses'].split():
   w,m,d=s.split(':')
   a=changes.get((i,w))
   if i in gone:pair.extend([w,m,'-','removed','-']);continue
   assert (a is None)==((i,w)in pending)
   if a:
    assert a['previous']==m and a['before']==d
    pair.extend([w,m,a['reply'],a['kind'],a['total']])
   else:pair.extend([w,m,m,4,d])
  left=sum(k[0]==i for k in pending)
  full=int(i not in gone and (i not in status or status[i]['local_only']=='1'))
  assert not full or not left
  hist[left,full]+=1
  yield [i,before[i]['path'],r['black'],r['white'],r['total'],status[i]['after']if i in status else r['total'],left,full,*pair]
save('focus.csv','id H8_path black white before after direct_left subtree_local w1 old1 reply1 kind1 bound1 w2 old2 reply2 kind2 bound2',data())
print("target",hist,"removed",len(gone&target.keys()))
assert sum(hist.values())==6954
print("other issues in target subtree",hist[0,0])
print("local replacements",collections.Counter(r['kind']for key,r in changes.items() if key in baseline))
print("target changed responses",sum(r['reply']!=r['previous']for key,r in changes.items() if key in baseline and key[0]in target))
print("direct tasks",len(baseline))
print("subset of old tasks",len(pending&baseline))
print("validated",len(baseline)-len(pending))
