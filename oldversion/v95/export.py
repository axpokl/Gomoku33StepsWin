"""Export the changed rows only. All searches and proof replay are in C."""
from pathlib import Path
import csv,collections
base=Path('map/v95')
def read(name):
    with (base/name).open() as f:
        return list(csv.DictReader(f))
def pending(ver):
    with open('map/v%d/pending_unique.csv'%ver) as f:
        next(f)
        return {b:int(a) for a,b in (l.strip().split(',',1) for l in f)}
def records(path):
    with open('map/'+path+'.csv') as f:
        next(f)
        yield from csv.reader(f)
def write(name,header,data):
    with (base/name).open('w',newline='') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow(header.split(','))
        w.writerows(data)
import sys
if 'compare' in sys.argv:
    a=pending(93)
    b=pending(95)
    print('before after removed new',len(a),len(b),len(a.keys()-b.keys()),len(b.keys()-a.keys()))
    assert b.keys()<=a.keys()
    with (base/'limits_changed.csv').open('w') as f:
        f.write('old_limit,new_limit,black,white\n')
        for key,d in b.items():
            if a[key]!=d:f.write(f'{a[key]},{d},{key}\n')
    sys.exit()
rows=[]
for ver,name in [(93,'replace'),(94,'extra'),(95,'extra')]:
    with open('map/v%d/%s.csv'%(ver,name)) as f:
        for r in csv.DictReader(f):
            r['proof_file']='v%d/'%ver+r['proof_file']
            rows.append(r)
assert len({r['stop_v92'] for r in rows})==len(rows)
p=collections.defaultdict(dict)
for r in rows:
    assert r['white'] not in p[r['v91_parent']]
    p[r['v91_parent']][r['white']]=r
p3=p
p=collections.defaultdict(dict)
for r in read('fourth.csv'):
    assert r['white'] not in p[r['v92_parent']]
    p[r['v92_parent']][r['white']]=r
assert not ({r['stop_v92'] for r in rows}&p.keys())
seen=set()
links={}
nd=strict=0
with (base/'wl_v92_reselected_wb4_delta.csv').open('w') as out:
    for idx,file in enumerate(sorted(Path('map/v92').glob('wl_v91_wb4_*.csv'))):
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
                mx=max(m[1] for m in moves.values())
                cap=max(mx,int(v[7]))
                links[k]=(cap,mx)
                for r in p[k].values():r['new_v92_cap']=str(cap)
                assert (cap,mx)==(int(r['new_v92_cap']),max(m[1] for m in moves.values()))
                assert mx<=cap<=33
                if not any(m[0]==v[11] for m in moves.values()):
                    v[11]=collections.Counter(m[0] for m in moves.values()).most_common(1)[0][0]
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


for k,group in p.items():
    r=next(iter(group.values()))
    a,w,m=r['v91_parent'],r['v91_white'],r['v91_black']
    assert all((g['v91_parent'],g['v91_white'],g['v91_black'])==(a,w,m) for g in group.values())
    assert w not in p3[a]
    p3[a][w]=dict(old_black=m,new_black=m,old_total=r['v91_total'],new_total=str(links[k][0]),kind=4)
p=p3
seen=set()
links={}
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
                mx=max(m[1] for m in moves.values())
                cap=max(mx,int(v[7]))
                links[k]=(cap,mx)
                for r in p[k].values():r['new_v91_cap']=str(cap)
                assert (cap,mx)==(int(r['new_v91_cap']),max(m[1] for m in moves.values()))
                assert mx<=cap<=33
                if not any(m[0]==v[11] for m in moves.values()):
                    v[11]=collections.Counter(m[0] for m in moves.values()).most_common(1)[0][0]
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

with (base/'replace.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,fieldnames=rows[0].keys(),lineterminator='\n')
    w.writeheader();w.writerows(rows)
# Every inherited entrance must support the new worst-case total.
pos={(a,i):(int(n),int(c),int(m)) for a,i,n,c,m,*_ in records('v90/variant/positions')}
mx={k:x[2] for k,x in pos.items()}
touched=set()
out=[]
for a,i,w,m,j,t,d in records('v91/third_links'):
    if j not in links:continue
    cap,worst=links[j]
    total=max(int(d),worst)
    assert pos[a,i][0]+2<=worst<=total<=33
    mx[a,i]=max(mx[a,i],total)
    out.append((a,i,w,m,j,t,d,total,cap,worst))
    touched.add(j)
assert touched==seen
write('links.csv','layer,parent,white,black,target,transform,old_limit,new_limit,v91_upper_bound,v91_max_bound',out)
edges=sorted(records('v90/variant/links'),key=lambda e:-pos[e[0],e[1]][0])
root=('0','0')
assert pos.keys()-{(r[4],r[5]) for r in edges}=={root}
out=[]
for a,i,w,m,b,j,t,d in edges:
    assert pos[a,i][0]+2==pos[b,j][0]
    u=max(int(d),mx[b,j])
    mx[a,i]=max(mx[a,i],u)
    assert u%2==1 and u<=33
    if u!=int(d):out.append([a,i,w,m,b,j,t,d,u])
assert mx[root]==33
write('ancestors.csv','layer,parent,white,black,to_layer,child,transform,old_limit,new_limit',out)
# Cap is an upper bound. Tighten any legacy loose cap to its tightest incoming edge.
caps={k:max(v[1],mx[k]) for k,v in pos.items()}
for a,i,w,m,b,j,t,d in edges:
    caps[b,j]=min(caps[b,j],max(int(d),mx[b,j]))
for a,i,w,m,b,j,t,d in edges:
    assert mx[b,j]<=caps[b,j]<=max(int(d),mx[b,j])<=mx[a,i]<=caps[a,i]<=33
out2=[(*k,c,caps[k],old,mx[k]) for k,(ply,c,old) in pos.items() if c!=caps[k] or old!=mx[k]]
write('parents.csv','layer,parent,old_cap,new_cap,old_max,new_max',out2)
print('internal edges',len(edges),'changed',len(out),'base parents updated',len(out2),'root bound',mx[root])


