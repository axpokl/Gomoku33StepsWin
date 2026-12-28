from pathlib import Path
import zipfile,hashlib,io,csv,os,concurrent.futures
d=Path("release");full=d/"full";full.mkdir(parents=True,exist_ok=True)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
p=d/"Gomoku33-v108-proof.zip"
with zipfile.ZipFile(p,"w",zipfile.ZIP_DEFLATED,compresslevel=6)as z:
 for f in ('judge109.exe','verify108.bat','oldversion/v109/judge.c','map/v108/play_00.csv','map/archive/v109/proof108.zip','map/archive/records.ps1','LICENSE','map/v109/judge108.log','map/v109/slow108.csv','map/v109/timing108.csv'):
  z.write(f)
 for name in ('entries.csv','archives.csv'):
  f='map/archive/'+name
  rows=list(csv.reader(open(f,encoding='utf-8-sig')))
  s=io.StringIO();csv.writer(s,lineterminator='\n').writerows([rows[0]]+[a for a in rows if a[0]=='map/archive/v109/proof108.zip'])
  z.writestr(f,s.getvalue())
 z.writestr("README.txt","Extract this ZIP first. Run verify108.bat in Windows cmd. Check root_ok=1 and upper=33. Standalone C checker source is in oldversion/v109/judge.c. Freestyle 15x15, black H8, five or more wins, no forbidden moves, no swaps. No Rapfi or Internet connection required. Allow 600 MB of temporary space.\n")
with zipfile.ZipFile(p)as z:assert z.testzip()is None
assert p.stat().st_size<100000000
print(p,p.stat().st_size,sha(p),flush=True)
groups=[[]];size=0
for f in sorted(Path('.').rglob('*')):
 if f.parts[0] in ('.git','release')or f.is_symlink()or f.suffix in ('.lnk','.pyc')or not f.is_file():continue
 if f.stat().st_size+size>91000000:groups.append([]);size=0
 assert f.stat().st_size<95000000
 groups[-1].append(f);size+=f.stat().st_size
def pack(it):
 i,group=it
 name=full/f'project_{i:02d}.zip'
 with zipfile.ZipFile(name,'w',zipfile.ZIP_DEFLATED,compresslevel=5)as z:
  for f in group:z.write(f,compress_type=zipfile.ZIP_STORED if f.suffix=='.zip' else zipfile.ZIP_DEFLATED)
 with zipfile.ZipFile(name)as z:
  for f in group:assert z.read(f.as_posix())==f.read_bytes()
 assert name.stat().st_size<100000000
 return (name.name,len(group),name.stat().st_size,sha(name))
with concurrent.futures.ThreadPoolExecutor(5)as pool:out=list(pool.map(pack,enumerate(groups,1)))
with (full/'manifest.csv').open('w',newline='')as f:
 w=csv.writer(f);w.writerow(['part','files','bytes','sha256']);w.writerows(out)
(full/'README.txt').write_text('Extract all project_*.zip files into one empty folder. Every part is an independent ZIP. The manifest contains SHA-256 digests. Excludes Git metadata, machine shortcuts and the release folder.\n')
print('parts',len(out),'files',sum(a[1]for a in out),'bytes',sum(a[2]for a in out))

