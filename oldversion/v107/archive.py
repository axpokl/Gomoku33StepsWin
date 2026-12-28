"""Store the raw sixth-round records separately from the playable CSV files."""
import csv, hashlib, zipfile, re
from pathlib import Path
from itertools import chain
src = Path("map/v107")
root = Path("map/archive")
dest = root / "v107"
dest.mkdir(exist_ok=True)
def sha(x):
    return hashlib.sha256(x).hexdigest()
def table(name):
    with (root/name).open(encoding='utf-8-sig',newline='') as f:
        return [row for row in csv.reader(f) if not row[0].startswith(dest.as_posix()+'/')]
def save(name,rows):
    path=root/name
    tmp=path.with_suffix('.tmp')
    with tmp.open("w",newline="",encoding="utf-8") as f:
        csv.writer(f,lineterminator='\n').writerows(rows)
    tmp.replace(path)
packages,entries=table('archives.csv'),table('entries.csv')
paths = sorted(p for folder in [src,src/'refine',src/'extended'] for p in folder.iterdir() if re.fullmatch(r'(?:records|engine|plan|cut|long|wide)_\d\d\.(?:csv|proof)',p.name))
assert len(paths)==300, len(paths)
for folder in [src,src/'refine']:
    for n in ('new','removed','origin','change','adopt','bounds','parents','priority','ranked','paths','direct'):
        p=folder/(n+'.csv')
        if p.exists():paths.append(p)
assert len(paths)==321,len(paths)
for n in ('new','removed','origin','change','adopt','bounds','parents','priority','ranked','paths','direct','play_00'):
    paths.append(src/'final'/(n+'.csv'))
assert len(paths)==333
groups=[[]]
total=0
for p in paths:
    assert not p.is_symlink() and p.is_file()
    n=p.stat().st_size
    if total+n>84000000:
        groups.append([])
        total=0
    groups[-1].append(p)
    total+=n
for i,group in enumerate(groups):
    target=dest/('evidence_%02d.zip'%i)
    tmp=target.with_suffix('.partial')
    with zipfile.ZipFile(tmp,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=5) as z:
        for p in group: z.write(p,p.as_posix())
    with zipfile.ZipFile(tmp) as z:
        assert z.namelist()==[p.as_posix() for p in group]
        for p in group:
            content=p.read_bytes()
            assert z.read(p.as_posix())==content
            entries.append([target.as_posix(),p.as_posix(),str(len(content)),sha(content)])
    data=tmp.read_bytes()
    assert len(data)<100000000
    tmp.replace(target)
    packages.append([target.as_posix(),str(len(group)),str(len(data)),sha(data)])
    print(target,len(group),len(data),flush=True)
save('archives.csv',packages)
save('entries.csv',entries)
print(len(packages)-1,len(entries)-1,sum(int(r[2]) for r in packages[1:]))




