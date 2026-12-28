from pathlib import Path
import struct,csv,shutil
D=Path('map/v99')
def skip(b,i):
 n=b[i];i+=1
 for _ in range(n):i=skip(b,i+2)
 return i
todo={int(r[0]):int(r[2]) for p in D.glob('search_*.csv') for r in csv.reader(open(p)) if not int(r[11])}
assert len(todo)==39871
seen=set()
out={}
for p in D.glob('deep_*.csv'):
 q=p.with_suffix('.proof');b=q.read_bytes();a=p.read_bytes()
 off=n=0;children={};ab=bytearray();bb=bytearray()
 for line in a.splitlines(True):
  if not line.endswith(b'\n'):break
  tag,*r=line.strip().split(b',');t,*v=map(int,r)
  if tag==b'C':
   if v[3]>1:children[v[0]]=tuple(v[2:4])
   continue
  assert tag==b'R' and t in todo
  if v[2] in (2,3):children[todo[t]]=tuple(v[1:3])
  i=off
  try:
   while children:
    task,w,k,d=struct.unpack_from('<IBBB',b,i)
    assert task==t and children.pop(w)==(d,k)
    i=skip(b,i+7)
  except (IndexError,struct.error,AssertionError,KeyError):break
  end=a.index(line,n)+len(line)
  if t not in seen:
   ab.extend(a[n:end]);bb.extend(b[off:i]);seen.add(t)
  off=i;n=end
 out[p]=ab;out[q]=bb
print('retained',len(seen),'todo',len(todo)-len(seen))
if __name__=='__main__' and 'save' in __import__('sys').argv:
 backup=D/'interrupted'
 backup.mkdir(exist_ok=True)
 for p,data in out.items():
  if not (backup/p.name).exists():shutil.copy2(p,backup/p.name)
  p.write_bytes(data)

