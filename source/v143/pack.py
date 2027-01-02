from report import *
def point(w):return ord(w[0])-97+15*(int(w[1:])-1)
def rev(x):return chr(97+x%15)+str(x//15+1)
def flip(x,t):
 a=x%15;b=x//15
 if t&1:a,b=b,a
 return (14-a if t&2 else a)+15*(14-b if t&4 else b)
import re
def board(i):
 return {point(m):side for col,side in [(3,1),(4,8)] for m in re.findall('[a-o][0-9]+',source[i][col])}
raw=(p/'policy.dat').read_bytes();newmoves={(int(v[0]),v[3]):v for v in moves}
block=struct.Struct('<BBBBII')
with open(p/'strategy.bin','wb') as out:
 for page,(i,c) in enumerate(keys):
  line=source[i];exc={x.split(':')[0]:x.split(':')[1] for x in line[11].split()}
  for x in range(225):
   w=rev(x)
   if w not in pages[i][0]:out.write(bytes(12));continue
   lim=bound(i,w,c);total=raw[225*page+x];m=exc.get(w,line[9]);code=0;task=idmap.get((i,w),0);typ=1
   if w in pages[i][1]:
    j,t=pages[i][1][w];code=8*idx[j,lim]+t;typ=2
   elif task in old:m=old[task][4];typ=3
   elif (page,w) in newmoves:m=newmoves[page,w][4];typ=4
   elif task in left:typ=0
   out.write(block.pack(point(m),lim,total,typ,code,task))
data=(p/'strategy.bin').read_bytes()
assert len(data)==len(keys)*225*12
reach={0};count=Counter()
for page in sorted(range(len(keys)),key=lambda n:int(source[keys[n][0]][2])):
 i,c=keys[page];b=board(i);assert page in reach
 vals=[]
 for x in range(225):
  off=(225*page+x)*12;m,lim,total,typ,code,task=block.unpack_from(data,off)
  if x in b:assert data[off:off+12]==bytes(12);continue
  assert m!=x and m not in b and total<=lim<=c and total==raw[off//12]
  assert lim==bound(i,rev(x),c)
  if typ==2:
   child,t=divmod(code,8);j,clim=keys[child];assert lim==clim and results[j,lim]==total
   assert {flip(k,t):v for k,v in {**b,x:8,m:1}.items()}==board(j)
   reach.add(child)
  elif typ==4:assert certs[task][2]==rev(m) and int(certs[task][4])==total and 0<rap(task,certs[task][1])<=total
  elif typ==3:assert old[task][4]==rev(m) and total==int(old[task][6])
  else:assert bool(total)==bool(typ)
  vals.append(total);count[typ]+=1
 assert len(vals)==225-len(b) and (max(vals) if min(vals) else 0)==results[i,c]
assert len(reach)==len(keys)
print(count,'pages',len(reach))
(p/'readback.txt').write_text(str((len(reach),count)),encoding='utf8')
