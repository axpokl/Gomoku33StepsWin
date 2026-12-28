import csv,zipfile,io,hashlib,subprocess
from pathlib import Path
D=Path('map/v119')
costs=[]
for r in csv.DictReader((D/'order.csv').open()):
 name=r['method']
 p=D/(name+'.bin')
 t=D/'layout.tmp'
 subprocess.run([str(D/'layout.exe'),'pack',str(p),str(t)],check=True)
 b=t.read_bytes();buf=io.BytesIO()
 with zipfile.ZipFile(buf,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:z.writestr('map/v119/policy.bin',b)
 costs.append([name,len(b),buf.tell(),hashlib.sha256(b).hexdigest()])
 if costs[-1][2]==min(x[2]for x in costs):
  (D/'column.tmp').write_bytes(buf.getvalue())
 print(name,buf.tell(),flush=True)
with (D/'layout.csv').open('w',newline='') as f:
 w=csv.writer(f);w.writerow(['method','bytes','zip','sha256']);w.writerows(costs)
