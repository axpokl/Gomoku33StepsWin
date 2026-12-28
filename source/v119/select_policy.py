import zipfile,io,hashlib,csv,subprocess
from pathlib import Path
def digest(b):return hashlib.sha256(b).hexdigest()
d=Path('map/v119');a=Path('map/archive')
def load(p):return list(csv.reader((a/p).open(encoding='utf-8-sig')))
def store(p,rows):
 t=(a/p).with_suffix('.tmp')
 with t.open('w',newline='',encoding='utf-8') as f:csv.writer(f,lineterminator='\n').writerows(rows)
 t.replace(a/p)
table=list(csv.DictReader((d/'layout.csv').open()))
selected=min((r for r in table if r['method']!='groups'),key=lambda r:int(r['zip']))
method=selected['method']
source=d/(method+'.bin')
packed=d/'chosen.tmp'
subprocess.run([str(d/'layout.exe'),'pack',str(source),str(packed)],check=True)
assert digest(packed.read_bytes())==selected['sha256']
match=next(r for r in csv.DictReader((d/'sizes.csv').open()) if r['method']==method)
assert match['raw_sha256']==digest(source.read_bytes()) and match['restored_sha256']==digest(Path('map/v117/play_00.csv').read_bytes())
dest=a/'v119/policy.zip';dest.parent.mkdir(exist_ok=True)
member='map/v119/policy.bin'
with zipfile.ZipFile(dest,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:z.writestr(member,packed.read_bytes())
with zipfile.ZipFile(dest) as z:assert z.read(member)==packed.read_bytes()
assert dest.stat().st_size==int(selected['zip'])
for path,data in [('archives.csv',[dest.as_posix(),1,dest.stat().st_size,digest(dest.read_bytes())]),('entries.csv',[dest.as_posix(),member,packed.stat().st_size,selected['sha256']])]:
 rows=[r for r in load(path) if r[0]!=dest.as_posix()];rows.append(data);store(path,rows)
print('selected',selected)
