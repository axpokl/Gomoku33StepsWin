#define FOCUSED131
#include "search.cpp"
#include "../../map/v131/release.hpp"
int main(int argc,char**argv){
 bool splitTasks=argc>1,lower=splitTasks&&string(argv[1])=="lower";string batch=lower?"lower":splitTasks?"sublevel":"refine";
 setbuf(stdout,nullptr);init129();tactics::init();cert::init();readWl();
 openCompactData(book,"map/v131/game.g33p",release131::pages,release131::raw,release131::bytes,release131::hash);
 all.reserve(500000);all.emplace_back().b[112]=1;
 seen.assign(book.entries.size(),-1);seen[0]=0;lookup130.reserve(520000);
 for(int i=0;i<all.size();i++){
  auto&v=all[i];require(lookup130.emplace(canonical(v.b),i).second);rows.emplace_back();rows.back().get(i);auto&r=rows.back();
  for(int w=0;w<225;w++)if(int l=r.link[w]){
   int&dest=seen.at(l/8);if(dest>=0)continue;
   Position c;c.id=l/8;c.ply=v.ply+2;c.upper=r.cap[w];dest=all.size();
   for(int x=0;x<225;x++){int t=transform(l%8,x);c.b[x]=t==w?8:t==r.m[w]?1:v.b[t];}
   all.push_back(c);
  }
 }
 require(all.size()==release131::pages);
 extended=criticalSearch=true;
 struct Target {int i,w,limit;string path;};
 vector<Target> tasks;set<pair<int,int>> seenWhite;
 ifstream input(folder130+"blockers.csv");string line;require(getline(input,line));
 while(getline(input,line)){
  auto a=split(line);int id=stoi(a[1]),d=stoi(a[3]);
  bool key=id==646||id==133533||id==879||id==1018||id==1005;
  if(lower){
   if(id!=1528159&&id!=623540&&id!=645&&!(id==646&&a[2]=="g8")&&id!=132804&&!(id==299372&&a[2]=="j9")&&id!=1427364&&!(id==134123&&a[2]=="f10")&&id!=314287)continue;
  }else if(splitTasks){if(id!=299372&&id!=134170&&id!=134123)continue;}
  else if(!key&&!(a[0]=="h7"&&d==6&&(a[4].find("g7 d5")!=string::npos||a[4].find("g7 e6")!=string::npos||a[4].find("g7 i7")!=string::npos||a[4].find("g7 e8")!=string::npos)))continue;
  int i=seen.at(id),w=z(a[2]);require(rows[i].cap[w]==33);
  auto b=all[i].b;b[w]=8;
  require(canonical(b)==canonical(decode130(a[4])));
  if(seenWhite.emplace(i,w).second)tasks.push_back({i,w,31,a[4]});
 }
 printf("jobs=%zu\n",tasks.size());Farm farm(min(15,(int)tasks.size()));mutex g;
 ofstream out(folder130+batch+".tmp",ios::binary),log(folder130+batch+".csv");
 log<<"source,path,page,w,limit,closed,replacements,entries,steps,trials,queries,seconds\n";
 parallel129(0,tasks.size(),[&](int j,tactics::Engine&q,int k){
  auto t=tasks[j];Route r;spent=0;auto start=Clock::now();stopAt=start+chrono::seconds(lower?95:splitTasks?100:175);
  directFirst=lower&&all[t.i].id!=1528159&&all[t.i].id!=623540;
  bool pass=patchEdge(r,t.i,t.w,t.limit,q,engines[k]);
  lock_guard<mutex> hold(g);int entries=0,src=(lower?22000000:splitTasks?21000000:20000000)+10000*j;
  if(pass){int id=src;for(auto&a:r.chosen){save130(out,id++,a);entries+=a.size();}out.flush();}
  log<<src<<","<<t.path<<","<<all[t.i].id<<","<<pt(t.w)<<","<<t.limit<<","<<pass<<","<<r.chosen.size()<<","<<entries<<","<<r.steps<<","<<r.attempts<<","<<spent<<","<<chrono::duration<double>(Clock::now()-start).count()<<endl;
  printf("task=%d pass=%d entries=%d\n",j,pass,entries);
 },farm.n);require(log&&out);
}
