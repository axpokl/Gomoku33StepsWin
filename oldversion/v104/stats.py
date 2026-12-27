"""Rebuild Rapfi leaf keys from the final move list independently of the C buckets."""
from pathlib import Path
from collections import Counter,defaultdict
import csv,re
D=Path('map/v104')
def read(f):
    with (D/f).open(encoding='ascii', newline='') as h:
        yield from csv.DictReader(h)
def write(f,fields,rows):
    with (D/f).open('w',newline='',encoding='ascii') as h:
        w=csv.writer(h,lineterminator='\n');w.writerow(fields.split());w.writerows(rows)
def point(s):
    return ord(s[0])-97+15*(int(s[1:])-1)
def points(s):
    return [point(i)for i in re.findall(r'[a-o]\d+',s)]
def bits(i,t):
    x,y=i%15,i//15
    if t&1:x,y=y,x
    return 1<<((14-x if t&2 else x)+15*(14-y if t&4 else y))
rb=[[bits(i,t)for i in range(225)] for t in range(8)]
def key(b,w,t):
    return b''.join(sum(rb[t][i]for i in a).to_bytes(32,'little')for a in (b,w))
def bykey(f):
    out={}
    for r in read(f):
        b,w=map(points,(r['black'],r['white']))
        k=key(b,w,0)
        assert k not in out and 0<len(w)==len(b)-1 and len(set(b+w))==len(b+w)
        out[k]=int(r['limit'])
    return out
old=bykey('../v103/pending_unique.csv')
new=bykey('pending_unique.csv')
assert len(old)==149522
recalc={};owners=defaultdict(set);raw=list(read('priority.csv'))
for r in raw:
    b,w=points(r['black']),points(r['white'])
    assert len(b)+len(w)==int(r['ply'])
    seq=r['defenses'].split()
    assert len(seq)==int(r['paths'])
    seen=set()
    for a in seq:
        x,y,tot=a.split(':');x,y=point(x),point(y);d=int(tot)
        assert x not in seen and x!=y and x not in b+w and y not in b+w
        seen.add(x)
        assert len(b+w)+2<d<=int(r['total'])<=33 and d%2
        k=min(key(b+[y],w+[x],t)for t in range(8))
        recalc[k]=min(recalc.get(k,99),d)
        owners[k].add(int(r['id']))
assert new==recalc
single=Counter(next(iter(s))for s in owners.values()if len(s)==1)
unique=Counter(i for s in owners.values()for i in s)
def rank(r):
    return (-single[int(r['id'])],-unique[int(r['id'])],int(r['id']))
write('ranked.csv','id exclusive distinct ply total paths default default_paths black white defenses',
    ([r['id'],single[int(r['id'])],unique[int(r['id'])]]+list(r.values())[1:] for r in sorted(raw,key=rank)))
depth=lambda c:sum(b.bit_count()for b in c)
a,b=Counter(map(depth,old)),Counter(map(depth,new));keep=Counter(map(depth,new.keys()&old.keys()))
write('depth.csv','ply old new retained removed added',([d,a[d],b[d],keep[d],a[d]-keep[d],b[d]-keep[d]]for d in sorted(a.keys()|b.keys())))
parents={int(r['id']):r for r in read('parents.csv')}
removed={int(r['id'])for r in read('removed.csv')}
profile={}
for label,n in [('large',100),('pair',2),('single',1)]:
    counts=Counter()
    for r in read('../v103/parents.csv'):
        m=int(r['pending_direct']) if int(r['reachable']) else 0
        if not (m>=100 if n==100 else m==n):continue
        i=1290000+int(r['id'])
        if i in removed:counts['bypassed']+=1;continue
        s=parents[i]
        if int(s['local_only']):counts['strict']+=1
        elif int(s['ai_direct'])<m:counts['smaller']+=1
        else:counts['remaining']+=1
    profile[label]=[sum(counts.values())]+[counts[k]for k in ('bypassed','strict','smaller','remaining')]
write('groups.csv','v103_group original bypassed strict smaller remaining',([k]+x for k,x in profile.items()))
r=next(read('graph.csv'));u=next(read('unique.csv'));assert int(u['pending'])==len(new)and int(u['all'])==int(u['strict'])+len(new)and int(r['ai'])==sum(int(z['paths'])for z in raw)
assert int(r['H8'])==33 and not int(r['conflicts'])
print('v103 profiles',profile)
print('paths',r['ai'],'rebuilt',len(recalc),'retained',sum(keep.values()),'removed',len(old)-sum(keep.values()),'added',len(new)-sum(keep.values()))
print('distribution',sorted(b.items()))
print('direct parents',len(raw),'one',sum(int(z['paths'])==1 for z in raw))
print('shares',len(new)-sum(single.values()),'single',sum(single.values()))
print('top',[list(r.values())[:8]for r in sorted(raw,key=rank)[:3]])
