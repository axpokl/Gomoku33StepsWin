"""Independent reconstruction of all fifth-round Rapfi-only boards."""
import collections,csv,re,sys
from pathlib import Path
base=Path('map/v103')
def read(name):
    with (base/name).open(encoding='ascii',newline='') as f:
        yield from csv.DictReader(f)
def save(name,columns,rows):
    with (base/name).open('w',encoding='ascii',newline='') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow(columns.split())
        w.writerows(rows)
def pt(s):
    return ord(s[0])-97+15*(int(s[1:])-1)
def rot(m,t):
    x,y=m%15,m//15
    if t&1:x,y=y,x
    return (14-x if t&2 else x)+15*(14-y if t&4 else y)
bits=[[1<<rot(m,t) for m in range(225)] for t in range(8)]
def board(s,t=0):
    return sum(bits[t][pt(x)] for x in re.findall('[a-o][0-9]+',s))
def canonical(x,y):
    return min((a.to_bytes(32,'little')+b.to_bytes(32,'little')for a,b in zip(x,y)))
def stone_count(r):
    return len(re.findall('[a-o]',r['black']+r['white']))
p={int(r['id']):r for r in read('parents.csv') if int(r['reachable'])}
sources=list(read('../v102/pending_unique.csv'))
outcomes={}
default_rap=collections.Counter()
count=collections.Counter()
for file in sorted(base.glob('wl_v102_wb5_*.csv')):
    for r in read(file.name):
        i=int(r['id'])
        assert all(r[x]==sources[i][x] for x in ('limit','black','white'))
        if not int(p[i]['rapfi']):continue
        views=[[board(r[k],t) for t in range(8)] for k in ('black','white')]
        for default,field in [(1,'normal'),(0,'exceptions')]:
            for entry in r[field].split():
                if not entry.endswith(':4'): continue
                w,*m,d,k=entry.split(':')
                m=pt(r['default'] if default else m[0])
                key=canonical(*[[a|bits[t][move] for t,a in enumerate(v)] for v,move in zip(views,(m,pt(w)))])
                total=int(d)
                if key not in outcomes:outcomes[key]=[total,set()]
                outcomes[key][0]=min(total,outcomes[key][0])
                outcomes[key][1].add(i)
                default_rap[i]+=default
                count[i]+=1
        assert count[i]==int(p[i]['rapfi'])
pending={board(r['black']).to_bytes(32,'little')+board(r['white']).to_bytes(32,'little'):int(r['limit']) for r in read('pending_unique.csv')}
assert {k:v[0] for k,v in outcomes.items()}==pending,(len(outcomes),len(pending))
owned=collections.Counter()
degree=collections.Counter()
dist=collections.Counter()
for key,(d,ids) in outcomes.items():
    if len(ids)==1:owned[next(iter(ids))]+=1
    degree.update(ids)
    dist[sum(b.bit_count()for b in key)]+=1
order=sorted((i for i in p if count[i]),key=lambda i:(-owned[i],-degree[i],i))
save('priority.csv','id ply upper black white default paths default_paths distinct only_fifth_parent',
     ([i,p[i]['ply'],p[i]['upper'],sources[i]['black'],sources[i]['white'],p[i]['default_move'],count[i],default_rap[i],degree[i],owned[i]] for i in order))
groups=[]
for lo,hi in [(0,0),(1,1),(2,2),(3,5),(6,19),(20,99),(100,225)]:
    ids=[i for i in p if lo<=count[i]<=hi]
    groups.append([lo,hi,len(ids),sum(count[i] for i in ids),sum(default_rap[i]for i in ids),sum(owned[i]for i in ids)])
save('groups.csv','min max parents paths default_paths only_fifth_parent',groups)
old=collections.Counter(map(stone_count,sources))
save('depth.csv','ply v102_pending v103_pending',([ply,old[ply],dist[ply]]for ply in sorted(old.keys()|dist.keys())))
print("checked",len(pending),"distinct pending",sum(count.values()),"paths",sum(default_rap.values()),"default",sum(owned.values()),"single fifth parent")
print("groups",groups)
print("depth",sorted(dist.items()))
