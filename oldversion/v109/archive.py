"""Group superseded datasets and fresh verification streams. No source removal."""
import zipfile,csv,re,hashlib,sys
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
M=Path('map');A=M/'archive';D=M/'v109'
def sha(p):
 h=hashlib.sha256()
 with p.open('rb')as f:
  for b in iter(lambda:f.read(1048576),b''):h.update(b)
 return h.hexdigest()
def old(f):
 with (A/f).open(encoding="utf-8-sig",newline="")as h:return list(csv.reader(h))
a,e=old('archives.csv'),old('entries.csv')
known={q[1]for q in e}
jobs=[]
def batch(tag,key,paths):
 paths=sorted(paths)
 if paths:
  dest=A/tag/(key+'.zip');assert not dest.exists(),dest
  jobs.append((dest,paths))
refs=set()
for p in [Path('README.md'),*M.rglob('README.md'),*Path('oldversion').rglob('README.md')]:
 if 'scratch' in p.parts:continue
 for name in re.findall(r'\]\(([^)]+)\)',p.read_text(encoding="utf-8-sig",errors='replace')):
  if ':'not in name:refs.add((p.parent/name).resolve())
for root in sorted(M.glob('v*')):
 if not root.is_dir()or root.name in ('v107','v108','v109'):continue
 group=[];total=part=0
 for p in sorted(root.rglob('*')):
  if not p.is_file()or p.suffix not in ('.proof','.tree','.csv')or p.as_posix()in known or p.resolve()in refs:continue
  if p.suffix!='.proof'and p.stat().st_size<200000 and not re.search(r'_\d+\.',p.name):continue
  if total+p.stat().st_size>250000000:
   batch('legacy',root.name+('_%02d'%part),group);part+=1;total=0;group=[]
  group.append(p);total+=p.stat().st_size
 batch('legacy',root.name+('_%02d'%part),group)
for ver in (107,108):
 batch('v109',f'proof{ver}',[D/f'cap{ver}.bin',*D.glob(f'proof{ver}_*.dat')])
 batch('v109',f'timing{ver}',[D/f'time{ver}.bin'])
 batch('v109',f'result{ver}',[D/f'baseline{ver}.bin',D/f'final{ver}.bin'])
batch('v109','probe',D.glob('probe??.csv'))
def pack(job):
 target,paths=job;target.parent.mkdir(exist_ok=True);temp=target.with_suffix('.tmp')
 with zipfile.ZipFile(temp,'w',zipfile.ZIP_DEFLATED,compresslevel=5)as z:
  for p in paths:
   assert p.as_posix()not in known and re.fullmatch('map/[a-zA-Z0-9_./-]+',p.as_posix()) and not p.is_symlink()
   z.write(p,p.as_posix())
 if temp.stat().st_size>=95000000:
  temp.unlink();mid=len(paths)//2;assert mid
  return sum([pack((target.with_name(target.stem+'_'+str(j)+'.zip'),part))for j,part in enumerate((paths[:mid],paths[mid:]))],[])
 rows=[]
 with zipfile.ZipFile(temp)as z:
  for p in paths:
   digest=sha(p);h=hashlib.sha256()
   with z.open(p.as_posix())as f:
    for b in iter(lambda:f.read(1048576),b''):h.update(b)
   assert h.hexdigest()==digest
   rows.append([target.as_posix(),p.as_posix(),str(p.stat().st_size),digest])
 temp.replace(target)
 return [([target.as_posix(),len(paths),target.stat().st_size,sha(target)],rows)]
with ThreadPoolExecutor(7)as pool:
 for results in pool.map(pack,jobs):
  for item,rows in results:
   print(item[:3],flush=True);a.append(item);e.extend(rows)
for name,rows in [('archives.csv',a),('entries.csv',e)]:
 tmp=(A/name).with_suffix('.tmp')
 with tmp.open('w',encoding='utf-8',newline='')as f:csv.writer(f,lineterminator='\n').writerows(rows)
 tmp.replace(A/name)
print('archives',len(a)-1,'members',len(e)-1,'total raw',sum(int(row[2])for row in e[1:]))
