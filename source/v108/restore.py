from pathlib import Path
import subprocess,shutil,zipfile,csv,hashlib
root=Path.cwd()
tmp=Path('map/v108/scratch')
tmp.mkdir()
for p in Path('map').glob('v*'):
 if p.is_dir() and p.name!='v108':shutil.copytree(p,tmp/p)
for z in Path('map/archive').glob('v10[456]/*.zip'):
 with zipfile.ZipFile(z)as a:
  for n in a.namelist():
   assert n.startswith('map/v10')and '..' not in n and '\\' not in n
   a.extract(n,tmp)
for r in csv.DictReader(open('map/archive/entries.csv')):
 if r['archive'].split('/')[2] in ('v104','v105','v106'):
  assert hashlib.sha256((tmp/r['member']).read_bytes()).hexdigest()==r['sha256'].lower()
for cmd in ['base104','jobs104','cert104','prepare106','verify106 local 20 more 20 ai12 40 ai22 32','mode106 replay','snapshot107']:
 n,*args=cmd.split()
 print(n,flush=True)
 subprocess.run([str(root/(n+'.exe')),*args],cwd=tmp,check=True)
shutil.move(tmp/'map/v107/scratch_graph.bin','map/v108/scratch_graph.bin')
