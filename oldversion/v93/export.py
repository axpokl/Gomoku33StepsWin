"""Export the changed rows only. All searches and proof replay are in C."""
from pathlib import Path
import csv,collections
base=Path('map/v93')
def read(name):
    with (base/name).open() as f:
        return list(csv.DictReader(f))
def pending(ver):
    with open('map/v%d/pending_unique.csv'%ver) as f:
        next(f)
        return {b:int(a) for a,b in (l.strip().split(',',1) for l in f)}
a=pending(92)
b=pending(93)
assert b.keys()<=a.keys()
with (base/'limits_changed.csv').open('w') as f:
    f.write('old_limit,new_limit,black,white\n')
    for key,d in b.items():
        if a[key]!=d:f.write(f'{a[key]},{d},{key}\n')
del a,b
rows=read('replace.csv')
p=collections.defaultdict(dict)
for r in rows:
    assert r['white'] not in p[r['v91_parent']]
    p[r['v91_parent']][r['white']]=r
seen=set()
links={i['target']:(int(i['v91_upper_bound']),int(i['v91_max_bound'])) for i in read('links.csv')}
nd=strict=0
with (base/'wl_v91_reselected_wb3_delta.csv').open('w') as out:
    for idx,file in enumerate(sorted(Path('map/v91').glob('wl_v90_reselected_wb3_*.csv'))):
        with file.open() as f:
            header=next(f)
            if not idx:out.write(header)
            for s in f:
                k=s.split(',',1)[0]
                if k not in p:continue
                assert k not in seen
                seen.add(k)
                v=s.rstrip().split(',')
                moves={w:(v[11],int(d),int(t)) for w,d,t in (x.split(':') for x in v[12].split())}
                moves.update({w:(m,int(d),int(t)) for w,m,d,t in (x.split(':') for x in v[13].split())})
                import re
                free={c+str(n) for c in 'abcdefghijklmno' for n in range(1,16)}-set(re.findall('[a-o][0-9]+',v[9]+v[10]))
                assert set(moves)==free and len(moves)==225-int(v[6])
                for w,r in p[k].items():
                    assert moves[w]==(r['old_black'],int(r['old_total']),4)
                    moves[w]=(r['new_black'],int(r['new_total']),int(r['kind']))
                cap,mx=links[k]
                assert (cap,mx)==(int(r['new_v91_cap']),max(m[1] for m in moves.values()))
                assert mx<=cap<=33 and any(m[0]==v[11] for m in moves.values())
                strict+=all(m[2]!=4 for m in moves.values())
                nd+=len(moves)
                v[7:9]=str(cap),str(mx)
                same=[];other=[]
                for w,(m,d,t) in moves.items():
                    assert m!=w and m in free and d%2==1 and int(v[6])+2<=d<=cap
                    if m==v[11]:same.append(f'{w}:{d}:{t}')
                    else:other.append(f'{w}:{m}:{d}:{t}')
                v[12:]=[' '.join(same),' '.join(other)]
                out.write(','.join(v)+'\n')
assert seen==p.keys()==links.keys()
print(len(seen),strict,nd)

