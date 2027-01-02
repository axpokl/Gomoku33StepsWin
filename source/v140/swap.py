from pathlib import Path
import csv
p=Path('map/v140')
with open(p/'responses3.csv') as f:
 moves={}
 for r in list(csv.reader(f))[1:]:
  if r[3]=='1':moves.setdefault(int(r[0]),[]).append(r[1])
moves[24624]=['k8']
with open(p/'round18jobs.csv','w',newline='') as f:
 w=csv.writer(f);w.writerow('task deadline path ply parent found moves'.split())
 for v in list(csv.reader(open('map/v139/pending.csv')))[1:]:
  k=int(v[0])
  if k in moves:w.writerow([k,v[4],v[6],len(v[6].split()),v[1],0,' '.join(sorted(moves[k],key=lambda m:m!='h7'))])
assert len(moves)==202
s=Path('source/v140/expand.cpp').read_text().replace(' vector<int> todo;', ' vector<int> todo;map<int,vector<int>> choices;')
s=s.replace('  todo.push_back(j);','''  auto actual=decode130(c[2]);int t=orientation(actual,b);
  require(rot[t][z(split(c[2],' ').back())]==base[i].move[w]);
  for(auto m:split(c[6],' '))choices[j].push_back(rot[t][z(m)]);
  todo.push_back(j);''')
s=s.replace('  expand(j,q,proof,gap,reuse);','''  auto [ii,ww,lim]=gaps135[j];auto&a=base[ii];int ply=a.ply+2;
  auto wh=a.pos;wh[ww]=8;
  for(int m:choices.at(j)){
   Board b=wh;require(!b[m]);b[m]=1;
   int cap=narrow(b,narrow(wh,lim));if(cap<ply)continue;
   a.move[ww]=m;
   auto h=direct130(q,b,ply,cap);
   if(h.total){proof.push_back({a.pos,ww,m,h.total,ply,false});break;}
   expand(j,q,proof,gap,reuse);
   if(!proof.empty())break;
  }''')
Path('source/v140/swap.cpp').write_text(s)
s=Path('source/v140/audit.cpp').read_text().replace('n==3||top.m','n==3||n==18||top.m').replace('if(candidate[id]!=3)','if(candidate[id]!=3&&candidate[id]!=18)').replace('const string dest138="map/v140/";','const string dest138="map/v140/final/";').replace('n>=17?dest138','n>=17?string("map/v140/")').replace('dest138+"ready"','string("map/v140/")+"ready"')
Path('source/v140/final.cpp').write_text(s)
(p/'final').mkdir(exist_ok=True)
