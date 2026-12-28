"""Encode/compare all orders under a single fixed evaluation rule."""
import csv,hashlib,io,subprocess,zipfile
from pathlib import Path
D=Path('map/v119')
def sha(b):return hashlib.sha256(b).hexdigest()
expect=sha(Path('map/v117/play_00.csv').read_bytes())
assert expect=='68631bdf5c95881eceac0dfe237f0256375c4385fad8cb99ed5ff54eb94c423a'
sizes=[]
for row in csv.DictReader((D/'order.csv').open()):
 name=row['method'];p=D/(name+'.bin');out=D/'test.tmp'
 subprocess.run([str(D/'policy.exe'),'decode',str(p),str(out)],check=True)
 matched=sha(out.read_bytes())
 if matched!=expect:raise ValueError(name)
 data=p.read_bytes()
 b=io.BytesIO()
 with zipfile.ZipFile(b,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:z.writestr('map/v119/policy.bin',data)
 sizes.append([name,len(data),b.tell(),sha(data),matched])
 print(name,len(data),b.tell(),matched,flush=True)
 if b.tell()==min(t[2] for t in sizes):
  with (D/'best.tmp').open('wb') as f:f.write(b.getvalue())
with (D/'sizes.csv').open('w',newline='') as f:
 w=csv.writer(f);w.writerow(['method','raw','zip','raw_sha256','restored_sha256']);w.writerows(sizes)
print('smallest',min(sizes,key=lambda t:t[2]),flush=True)
