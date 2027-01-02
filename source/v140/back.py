from pathlib import Path
import csv,json
s=Path('source/v137/back139.cpp').read_text()
routes={r[0]:r[-1].split() for r in list(csv.reader(open('map/v137/限手反例447.csv',encoding='utf-8-sig')))[1:] if r[1]=='同层全部黑招超限'}
routes.update({r[0]:r[-1].split() for r in list(csv.reader(open('map/v140/exact3.csv')))[1:] if r[2]==r[3]})
assert len(routes)==245
groups={}
for k,v in routes.items():
 path=' '.join(v[:12 if len(v)>=15 else 10])
 groups.setdefault(path,[]).append(k)
with open('map/v140/groups.csv','w',newline='') as f:
 w=csv.writer(f);w.writerow(['path','count','IDs'])
 for a,b in groups.items():w.writerow([a,len(b),' '.join(b)])
groups['h8 g7 i7 i8 g9 f10 j8 k9 j6 k5']=[]
s=s[:s.index('paths={')]+'paths={'+','.join(json.dumps(g) for g in groups)+'};\n'+s[s.index(' Farm farm'):]
s=s.replace('v139','v140').replace('farm(2)','farm(5)').replace('30000000,180000000','35000000,260000000').replace('30000000?1:4','35000000?3:6').replace('b,12,21','b,split(paths[j],\' \').size(),21').replace('out<<12','out<<split(paths[j],\' \').size()')
Path('source/v140/back.cpp').write_text(s)
