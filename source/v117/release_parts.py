"""Deduplicate stored ZIP members of the old local release; no source is removed here."""
from pathlib import Path
import csv, hashlib, struct, sys, json, zipfile, re
root=Path('release/full')
def digest(data):return hashlib.sha256(data).hexdigest()
def check(ok):
 if not ok:raise ValueError('release mismatch')
def ref(name):
 check(re.fullmatch('map/(archive/[a-zA-Z0-9_]+|original)/[a-zA-Z0-9_.-]+[.]zip',name) is not None)
 p=Path(name)
 check(p.resolve().is_relative_to(Path('map').resolve()))
 return p
def pieces(src):
 records=[];pos=0;body=bytearray()
 raw=src.read_bytes()
 with zipfile.ZipFile(src) as z:
  for e in sorted(z.infolist(),key=lambda e:e.header_offset):
   if e.compress_type or not e.filename.startswith(('map/archive/','map/original/')) or not e.filename.endswith('.zip'):continue
   f=ref(e.filename)
   if not f.is_file():continue
   length,extra=struct.unpack_from('<HH',raw,e.header_offset+26)
   start=e.header_offset+30+length+extra
   if raw[start:start+e.file_size]!=f.read_bytes():continue
   body+=raw[pos:start];pos=start+e.file_size
   records.append((len(body),e.filename))
 body+=raw[pos:]
 return records,body
def main(mode):
 total=0;count=0;original=0
 with (root/'manifest.csv').open(encoding='utf-8-sig') as f:
  for r in csv.DictReader(f):
   name=r['part'];check(re.fullmatch('project_[0-9]{2}[.]zip',name))
   p=root/name;index=p.with_suffix('.refs');content=p.with_suffix('.part')
   expected=r['sha256'].lower()
   if mode=='pack':
    check(digest(p.read_bytes())==expected)
    records,body=pieces(p)
    if records:
     with content.open('xb')as out:out.write(body)
     with index.open('x')as out:json.dump(records,out)
   if not index.exists():
    check(digest(p.read_bytes())==expected)
    continue
   chunk=content.read_bytes();data=bytearray();at=0
   for stop,key in json.loads(index.read_text()):
    data+=chunk[at:stop];data+=ref(key).read_bytes();at=stop
   data+=chunk[at:];check(digest(data)==expected)
   if p.exists():check(digest(p.read_bytes())==expected)
   elif mode=='restore':
    with p.open('xb') as out:out.write(data)
   original+=len(data);total+=len(chunk)+index.stat().st_size;count+=1
 print('reconstructed',count,'bytes',original,'compact',total,'saved',original-total)
if __name__=='__main__':main(sys.argv[1] if len(sys.argv)>1 else 'check')

