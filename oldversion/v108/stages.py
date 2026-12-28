import csv,re,collections
from pathlib import Path
d=Path('map/v108')
def rows(name):
 with (d/name).open(encoding='ascii',newline='')as f:yield from csv.DictReader(f)
wins=set()
elapsed=0
with (d/'stages.csv').open('w',encoding='ascii',newline='')as f:
 w=csv.writer(f,lineterminator='\n')
 w.writerow('pass tasks solved left focus_both focus_one focus_neither seconds'.split())
 for h in range(14):
  files=sorted(d.glob(('deep%d'%h if h else 'result')+'_??.csv'))
  assert len(files)==20
  tasks={}
  for p in files:
   for i,m,lim,k,off,end in csv.reader(p.open()):
    assert int(i)not in tasks and (int(k)!=0)==(int(lim)>0)
    tasks[int(i)]=int(lim)
  assert set(tasks)==set(range(16872))-wins
  hit={i for i in tasks if tasks[i]}
  wins.update(hit)
  stats=collections.Counter(sum(t in wins for t in [i,i+1])for i in range(0,13908,2))
  log=(d/('deep%d.log'%h if h else 'solve.log')).read_text()
  s=float(re.search(r'wall=([0-9.]+)',log)[1]);elapsed+=s
  w.writerow([h,len(tasks),len(hit),16872-len(wins),stats[2],stats[1],stats[0],s])
assert len(wins)==16872
print('total search seconds',round(elapsed,2))
print('target increases',sum(int(r['after'])>int(r['before'])for r in rows('focus.csv')))
print('target reductions',sum(int(r['after'])<int(r['before'])for r in rows('focus.csv')))
print('largest target bound',max(int(r['after'])for r in rows('focus.csv')))
print('local candidates',collections.Counter(r['kind']for r in rows('trials.csv')))
print('parents by ply',sorted(collections.Counter(int(r['ply'])for r in rows('play_00.csv')).items()))
print('last batch',[(r['parent'],r['white'],r['old'],r['reply'],r['total']) for r in rows('trials.csv') if int(r['part'])>=260])
