"""Read back the effective edge overrides. Does not search for moves."""
import re,csv,collections
def rows(path):
    with open('map/'+path+'.csv') as f:
        next(f)
        yield from csv.reader(f)
def point(s):
    return ord(s[0])-97+15*(int(s[1:])-1)
def norm(s):
    return frozenset(point(m) for m in re.findall(r'[a-o]\d+',s))
def tr(i,t):
    x,y=i%15,i//15
    if t&1:x,y=y,x
    return (14-x if t&2 else x)+15*(14-y if t&4 else y)
def follow(src,w,m,t):
    b,a=src
    x,y=point(w),point(m)
    assert x!=y and not {x,y}&(a|b)
    return (frozenset(tr(i,t) for i in b|{y}),frozenset(tr(i,t) for i in a|{x}))
pos={}
for a,i,n,c,m,b,w,_ in rows('v90/variant/positions'):
    pos[a,i]=((norm(b),norm(w)),int(n),int(c),int(m))
for a,i,c,u,m,v in rows('v95/parents'):
    board,n,oldc,oldm=pos[a,i]
    assert (oldc,oldm)==(int(c),int(m))
    pos[a,i]=(board,n,int(u),int(v))
over={(a,i,w):(m,b,j,t,d,u) for a,i,w,m,b,j,t,d,u in rows('v95/ancestors')}
seen={('0','0')}
for a,i,w,m,b,j,t,d in sorted(rows('v90/variant/links'),key=lambda r:pos[tuple(r[:2])][1]):
    src,n,c,mx=pos[a,i];dest,ply,cap,worst=pos[b,j]
    assert (a,i) in seen and ply==n+2 and follow(src,w,m,int(t))==dest,(a,i,w,b,j)
    if (a,i,w) in over:
        r=over.pop((a,i,w))
        assert r[:5]==(m,b,j,t,d)
        d=r[5]
    assert worst<=cap<=int(d)<=mx<=c<=33,(a,i,b,j)
    seen.add((b,j))
assert not over and seen==pos.keys() and pos['0','0'][0]==(norm('h8'),norm(''))
print('reachable base',len(seen))
def delta(path):
    return {r[0]:((norm(r[9]),norm(r[10])),int(r[6]),int(r[7]),int(r[8])) for r in rows('v95/'+path)}
d3=delta('wl_v91_reselected_wb3_delta')
d4=delta('wl_v92_reselected_wb4_delta')
links={(a,i,w):(m,j,t,d,u,c,mx) for a,i,w,m,j,t,d,u,c,mx in rows('v95/links')}
hit=set()
for a,i,w,m,j,t,d in rows('v91/third_links'):
    if j not in d3:continue
    old=links.pop((a,i,w))
    assert old[:4]==(m,j,t,d)
    src,n,c,mx=pos[a,i];dest,ply,cap,worst=d3[j]
    assert n+2==ply and follow(src,w,m,int(t))==dest,(a,i,w,j,t)
    assert worst<=cap<=int(old[4])<=mx<=c<=33,(a,i,w,j,cap,old,mx)
    hit.add(j)
assert not links and hit==d3.keys()
print('reachable changed third',len(hit))
hit=set()
for r in rows('v95/fourth'):
    i,j,w,m,total=r[1],*r[11:]
    if i in hit:continue
    src,n,c,mx=d3[j];dest,ply,cap,worst=d4[i]
    assert n+2==ply and any(follow(src,w,m,t)==dest for t in range(8))
    assert worst<=cap<=mx<=c<=33
    hit.add(i)
assert hit==d4.keys()
print('reachable changed fourth',len(hit))
def pending(v):
    with open('map/v%d/pending_unique.csv'%v) as f:
        next(f);return {b:int(a) for a,b in (s.strip().split(',',1) for s in f)}
a=pending(93);b=pending(95)
assert b.keys()<=a.keys()
print('removed',len(a)-len(b),'still pending',len(b),'limit changes',collections.Counter((a[k],v) for k,v in b.items() if a[k]!=v))

