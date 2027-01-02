from pathlib import Path
import csv
p=Path('map/v141');src=Path('source/v141')
def rows(n):return list(csv.reader(open(p/(n+'.csv'))))[1:]
old={r[0] for n in ('round19','round21') for r in rows(n) if int(r[9])}
jobs=[r for r in rows('round19jobs') if r[0] not in old]
assert len(jobs)==977
(p/'pieces').mkdir(exist_ok=True)
with open(p/'round22jobs.csv','w',newline='') as f:
 w=csv.writer(f);w.writerow('task deadline path ply parent found block reason'.split());w.writerows(jobs)
z=(src/'wide.cpp').read_text().replace('#include "large.hpp"','')
z='#include "../v136/tasks.hpp"\n#include "large.hpp"\nthread_local string tag;thread_local Clock::time_point until141;thread_local int resumed;thread_local bool paused;\n'+z.split('\n',1)[1]
z=z.replace('deepest=max(deepest,ply);','''if(Clock::now()>until141){paused=true;return false;}
 deepest=max(deepest,ply);''')
z=z.replace('  int limit=narrow(white,cap);','''  auto priorSize=proof.size();
  string file=tag+"_"+to_string(w)+".dat";
  if(!depth){
   ifstream cached(file,ios::binary);int task=0;vector<Proposal> v;
   if(cached&&get141(cached,task,v)){
    auto e=v.back();require(e.b==b&&e.w==w&&e.cap<=cap&&e.d==d);
    page.edges.push_back(e);proof.insert(proof.end(),v.begin(),v.end()-1);
    high=max(high,e.cap);freq[e.m]++;finishCount++;resumed++;continue;
   }
  }
  if(Clock::now()>until141){paused=true;return false;}
  int limit=narrow(white,cap);''')
z=z.replace('if(solved&&!depth)finishCount++;','''if(solved&&!depth){
   finishCount++;
   vector<Proposal> v(proof.begin()+priorSize,proof.end());v.push_back(page.edges.back());
   ofstream piece(file+".part",ios::binary);save141(piece,w,v);piece.close();require(piece.good());
   require(MoveFileExA((file+".part").c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING));
  }''').replace('if(!solved&&copied)','if(paused)return false; if(!solved&&copied)')
z=z.replace('if(moves.empty()&&page.missing.size()>15','if(!depth&&moves.empty()&&page.missing.size()>15')
z=z.replace('for(int n:{6000,65000,650000})','for(int n:{3500,36000,320000})').replace('n==6000?1:n==65000?4:6','n==3500?2:n==36000?6:5')
z=z.replace('  expand(j,q,proof,gap,reuse);','''  tag="map/v141/pieces/"+to_string(j+1);resumed=0;paused=false;
  until141=Clock::now()+chrono::seconds(argc>3?stoi(argv[3]):15);
  expand(j,q,proof,gap,reuse);''')
z=z.replace('probes,no_mate','probes,no_mate,paused,resumed').replace('<<probeFail<<"\\n"','<<probeFail<<","<<paused<<","<<resumed<<"\\n"')
(src/'pieces.cpp').write_text(z)
z=(src/'wideaudit.cpp').read_text().replace('map/v141/final/','map/v141/verified/')
(p/'verified').mkdir(exist_ok=True)
(src/'check.cpp').write_text(z)
