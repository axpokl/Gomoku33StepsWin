from pathlib import Path
import zipfile
files=["cert109","judge110","judge112","judge113","judge115","quick112","quick113","quick115","ready115","fold116","retest116","selftest116","solve116","verify116"]
p=Path("tools/legacy109-116.zip")
p.parent.mkdir(exist_ok=True)
with zipfile.ZipFile(p,"x",zipfile.ZIP_DEFLATED,compresslevel=6) as z:
 for name in files:z.write(name+".exe")
with zipfile.ZipFile(p) as z:
 for name in files:
  if z.read(name+".exe")!=Path(name+".exe").read_bytes():raise RuntimeError(name)
print("verified",len(files),"executables",p.stat().st_size)

