"""Create two small archives. Retain the unmodified v117 CSV and proof archive."""
from pathlib import Path
import hashlib,zipfile,csv,io
D=Path("map/v118")
def write(name, member):
 dest=D.parent/'archive'/'v118'/name
 dest.parent.mkdir(exist_ok=True)
 with zipfile.ZipFile(dest,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:z.writestr((D/member).as_posix(),(D/member).read_bytes())
 with zipfile.ZipFile(dest) as z:
  if z.read((D/member).as_posix())!=(D/member).read_bytes():raise ValueError(name)
 print(name,dest.stat().st_size)
with (D/'sizes.csv').open('w',newline='') as f:
 w=csv.writer(f);w.writerow(['file','bytes','zip_bytes','sha256'])
 for p in [D.parent/'v117/play_00.csv',*[D/('stage%d.bin'%k) for k in (1,2,3)],D/'unique.bits']:
  data=p.read_bytes()
  buf=io.BytesIO()
  with zipfile.ZipFile(buf,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:z.writestr(p.as_posix(),data)
  w.writerow([p.name,len(data),buf.tell(),hashlib.sha256(data).hexdigest()])
write('policy.zip','stage3.bin')
write('tasks.zip','unique.bits')

