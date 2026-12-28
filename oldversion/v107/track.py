from pathlib import Path
import re,csv,collections
D=Path('map/v107/extended')
def read(p):
 with p.open(encoding='ascii') as f:yield from csv.DictReader(f)
def coords(s):return re.findall('[a-o][0-9]+',s)
def turn(s,t):
 x,y=ord(s[0])-97,int(s[1:])-1
 if t&1:x,y=y,x
 if t&2:x=14-x
 if t&4:y=14-y
 return chr(97+x)+str(y+1)
board=[x+str(i)for x in 'abcdefghijklmno'for i in range(1,16)]
maps=[{s:turn(s,t)for s in board}for t in range(8)]
book={}
for p in sorted(D.glob('play_*.csv')):
 for r in read(p): book[r['parent']]=[r[x]for x in ('black','white','default','exceptions','links')]
def get(i):
 b,w,m,e,l=book[i];return set(coords(b)),set(coords(w)),m,dict(a.split(':')for a in e.split()),{x:(j,int(t))for x,j,t in (a.split(':')for a in l.split())}
options=[set(range(8))for _ in range(8)]
for i in book:
 b,w,m,e,l=get(i)
 for x,(j,t)in l.items():
  if len(options[t])<=1:continue
  y=e.get(x,m);bb,ww=book[j][:2]
  options[t]={k for k in options[t]if {maps[k][p]for p in coords(bb)}==b|{y} and {maps[k][p]for p in coords(ww)}==w|{x}}
 if all(len(s)==1 for s in options):break
print('D4',options);assert all(len(s)==1 for s in options)
rot=[maps[next(iter(s))]for s in options]
def follow(seq):
 i='0';view=maps[0]
 for h in range(1,len(seq),2):
  b,w,m,e,l=get(i)
  assert {view[x] for x in b}==set(seq[:h:2])and {view[x]for x in w}==set(seq[1:h:2])
  x=next(x for x in board if view[x]==seq[h]);y=view[e.get(x,m)]
  if y!=seq[h+1]:return 'changed',h+2,y,i
  if x not in l:return 'leaf',h+2,y,i
  i,t=l[x];view={s:view[v]for s,v in rot[t].items()}
 return 'same',len(seq),seq[-1],i
prior=[r for r in read(Path('map/v106/optimized/paths.csv'))if int(r['ply'])==13 and int(r['pending'])>=100]
remaining={r['parent']:r for r in read(D/'paths.csv')}
removed={r['id']for r in read(D/'removed.csv')}
with (D/'focus51.csv').open('w',newline='')as f:
 w=csv.writer(f);w.writerow(['old_id','old_path','previous_pending','removed','outcome','ply','old_move','current_move','current_parent','remaining_at_old_id'])
 counts=collections.Counter()
 for r in prior:
  seq=r['path'].split();out,h,y,i=follow(seq);counts[out,h]+=1
  w.writerow([r['parent'],r['path'],r['pending'],int(r['parent']in removed),out,h,seq[h-1],y,i,remaining.get(r['parent'],{}).get('pending',0)])
print('old focus',len(prior),counts,'removed',sum(r['parent']in removed for r in prior))
assert len(prior)==51
print('remaining 100+',[(i,r['pending']) for i,r in remaining.items() if int(r['pending'])>=100])

