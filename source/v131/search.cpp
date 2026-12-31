#include "original_lines.hpp"
thread_local int spent=0;
bool extended=false;
bool criticalSearch=false;
thread_local bool directFirst=false;
thread_local Clock::time_point stopAt;
bool exhausted(int cost){
 return spent>(criticalSearch?4000:extended?1300:cost)||(extended&&Clock::now()>stopAt);
}

struct Trial130{
 int pages=0,newPages=0,asks=0,budget=0,reason=0;
 vector<Proposal> proof;
 unordered_map<Key,int,Hash> done;
};
bool recurse(Trial130&r,Work130&s,tactics::Engine&q,Engine&e,bool first=false){
 bool important=r.budget>=60;
 if(++r.pages>r.budget||s.d+2>s.lim){r.reason=1;return false;}
 Ref original(s.b);
 if(original.i<0&&++r.newPages>r.budget){r.reason=2;return false;}
 level130(s,q,important||s.d>=9);
 if(r.pages+int(s.missing.size())>r.budget+2){r.reason=3;return false;}
 for(int w:s.missing){
  Board b=s.b;b[w]=8;int d=s.d+2;
  Choice a;r.asks++;
  for(int n:{7000,52000,205000,600000,2100000}){
   if((n>205000&&!important)||(n>600000&&!criticalSearch))break;
   ++spent;if(exhausted(180))return false;
   a=mate(e,b,d-1,s.lim,n,n==7000?0:extended?(n==52000?6:n==205000?2:n==600000?5:3):5);if(a.total)break;
  }
  if(!a.total){r.reason=4;return false;}
  b[a.m]=1;
  auto h=direct130(q,b,d,s.lim);
  if(h.total){s.edges.push_back({s.b,w,a.m,h.total,d,false});continue;}
  auto key=canonical(b);auto it=r.done.find(key);
  int cap=s.lim;
  if(it!=r.done.end())cap=it->second;
  else{
   Ref old(b);
   if(old.i>=0&&rows[old.i].high<=s.lim)cap=rows[old.i].high;
   else{
    if(d+2>s.lim||won(b,a.m)){r.reason=5;return false;}
    Work130 sub;sub.b=b;sub.d=d;sub.lim=s.lim;
    if(!recurse(r,sub,q,e))return false;
   }
   r.done.emplace(key,cap);
  }
  s.edges.push_back({s.b,w,a.m,cap,d,true});
 }
 r.proof.insert(r.proof.end(),s.edges.begin(),s.edges.end());return true;
}

struct Lane{int slot,w,lim;string name;};
struct Route{
 int steps=0,attempts=0;
 vector<vector<Proposal>> chosen;
};
bool patchEdge(Route&r,int i,int w,int lim,tactics::Engine&q,Engine&e){
 auto&u=all[i];auto&p=rows[i];int d=u.ply+2;if(p.cap[w]<=lim)return true;
 if(++r.steps>(extended?2300:260)||exhausted(180)||d>lim)return false;
 if(p.link[w]&&!(directFirst&&r.steps==1)){
  auto j=seen[p.link[w]/8];auto&c=rows[j];size_t save=r.chosen.size();bool works=true;
  for(int x=0;x<225&&works;x++)if(c.cap[x]>lim)works=patchEdge(r,j,x,lim,q,e);
  if(works)return true;r.chosen.resize(save);
 }
 if(r.attempts++>=(extended?440:42)||exhausted(145))return false;
 auto after=u.b;after[w]=8;
 vector<int> tried;
 auto direct=[&](int m){
  if(m<0||after[m]||find(tried.begin(),tried.end(),m)!=tried.end())return false;
  tried.push_back(m);Board b=after;b[m]=1;auto h=direct130(q,b,d,lim);
  if(!h.total)return false;
  r.chosen.push_back({{u.b,w,m,h.total,d,false}});return true;
 };
 if(d+12>=lim||d>=7){
  if(direct(p.m[w]))return true;
  fill(q,after,1);q.out.clear();q.three=true;q.nodes=0;q.budget=12000;q.cut=false;q.order=0;q.saved.clear();++q.epoch;
  int choice=-1;if(q.attack(min(lim-d+1,13),nullptr)>0&&!q.out.empty())choice=q.out[0];
  fill(q,after,-1);if(direct(choice))return true;
 }
 if(d==lim)return false;
 int old=-1;
 auto options=wlMoves(after,lim);
 for(int k=-int(options.size());k<(extended?4:3);k++){
  int bound=lim;
  Choice pick;
  if(k<0){
   auto [value,m]=options[options.size()+k];auto b=after;b[m]=1;
   if(direct(m))return true;
   if(d>=5&&d+2<=lim){
    auto known=Ref(b);
    if(known.i>=0&&rows[known.i].high<=lim){r.chosen.push_back({{u.b,w,m,rows[known.i].high,d,true}});return true;}
   }
   if(exhausted(140))break;
   auto fixed=mate(e,b,d,lim,extended?150000:50000);spent++;
   if(!fixed.total)continue;pick.m=m;pick.total=fixed.total;
  }else{
   if(exhausted(140))break;
   pick=mate(e,after,d-1,bound,k==0?10000:k==1?72000:k==2?270000:1250000,k==0?4:k==1?1:k==2?7:2);spent++;
  }
  if(!pick.total||pick.m==old)continue;old=pick.m;
  if(direct(old))return true;
  Board b=after;b[old]=1;Ref other(b);
  if(other.i>=0&&rows[other.i].high<=lim){r.chosen.push_back({{u.b,w,old,rows[other.i].high,d,true}});return true;}
  Work130 work;work.b=b;work.d=d;work.lim=lim;
  Trial130 t;t.budget=criticalSearch?380:extended?(d<=7?75:32):(d<=7?20:9);
  if(recurse(t,work,q,e)){
   t.proof.push_back({u.b,w,old,lim,d,true});
   r.chosen.push_back(move(t.proof));return true;
  }
 }
 return false;
}

#ifndef FOCUSED131
struct Target131{int i,w,lim;string label;int priority131;};
int main(int argc,char**argv){
 extended=argc==2&&string(argv[1])=="extra";
 start130();readWl();Farm pool(extended?8:15);vector<Target131> work;set<tuple<int,int,int>> done;
 auto add=[&](int i,int w,int lim,string label,int priority131){
  if(rows[i].cap[w]>lim&&lim>=all[i].ply+2&&done.emplace(i,w,lim).second)work.push_back({i,w,lim,label,priority131});
 };
 auto sample=decode130("h8 h4 g9 f6 h9 g5 e7 f8 f7");Ref ref(sample);require(ref.i>=0);
 if(!extended){
 int special=rot[ref.t][z("e10")];add(ref.i,special,17,"example",0);
 for(int w=0;w<225;w++)if(w!=special&&rows[ref.i].cap[w]>=23)add(ref.i,w,min(21,int(rows[ref.i].cap[w])-2),"siblings",2);
 ofstream origins(folder130+"wl_routes.csv");origins<<"white2,black3,page,white4,goal2,goal4,old,black5,original_black5_candidates\n";
 set<int> pages;
 for(string label:{"h5","h6","g6","e5","h4","g7","h7","g5","f5","f6","a1","b3","h1","a2"}){
  int x=z(label),i=seen[rows[0].link[x]/8];if(!pages.insert(i).second)continue;
  auto&u=all[i];auto&p=rows[i];Board white=all[0].b;white[x]=8;int goal=target(white).cap;
  printf("white2=%s cap=%d goal=%d page=%d\n",label.c_str(),u.upper,goal,u.id);
  for(int w=0;w<225;w++)if(p.cap[w]){
   Board b=u.b;b[w]=8;int old=p.cap[w],g=target(b).cap;
   auto options=wlMoves(b,33);
   origins<<label<<","<<pt(rows[0].m[x])<<","<<u.id<<","<<pt(w)<<","<<goal<<","<<g<<","<<old<<","<<pt(p.m[w])<<",";
   for(auto [cap,m]:options)origins<<pt(m)<<"="<<cap<<" ";
   origins<<"\n";
   if(u.id==1080&&(w==z("i9")||w==z("h9")))add(i,w,w==z("i9")?31:25,label,1);
   if(old==u.upper&&(!goal||u.upper>goal))add(i,w,u.upper-2,label,goal?3:5);
   if(g&&old-g>=6)add(i,w,g,label,4);
  }
 }
 origins.close();
 stable_sort(work.begin(),work.end(),[](auto&a,auto&b){return a.priority131<b.priority131;});
 }else{
  ifstream old(folder130+"results.csv");string line;require(getline(old,line));
  vector<vector<string>> tasks;
  while(getline(old,line)){
   auto c=split(line);if(c[6]=="0"&&(c[11]=="3"||c[11]=="5"||c[11]=="1"))tasks.push_back(c);
  }
  for(string label:{"h4","e5","g5","f6","h5","h6","g6","g7","a2","b3"}){
   for(auto&c:tasks)if(c[1]==label)add(seen.at(stoi(c[2])),z(c[3]),stoi(c[5]),label,stoi(c[11]));
  }
 }
 printf("tasks=%zu\n",work.size());
 ofstream files(folder130+(extended?"extra.tmp":"proposed.tmp"),ios::binary),log(folder130+(extended?"extra.csv":"results.csv"));mutex guard;
 log<<"id,group,page,white,old,goal,solved,subtrees,entries,attempts,spent,priority\n";
 atomic<int> count{0};int total=0,good=0;
 parallel129(0,work.size(),[&](int j,tactics::Engine&q,int k){
  auto t=work[j];auto&v=all[t.i];Route r;spent=0;stopAt=Clock::now()+chrono::seconds(360);
  bool ok=false;
  if(t.label=="example"){
   int m=rot[ref.t][z("h7")];Board b=v.b;b[t.w]=8;b[m]=1;
   auto a=mate(engines[k],b,11,t.lim,450000);
   printf("example fixed_h7=%d original=%d\n",a.total,target(b).cap);
   Work130 u;u.b=b;u.d=11;u.lim=t.lim;Trial130 test;test.budget=80;
   if(recurse(test,u,q,engines[k])){
    test.proof.push_back({v.b,t.w,m,t.lim,11,true});r.chosen.push_back(move(test.proof));ok=true;
   }
  }
  if(!ok)ok=patchEdge(r,t.i,t.w,t.lim,q,engines[k]);
  lock_guard<mutex> hold(guard);int n=++count,entries=0;
  if(ok){
   for(auto&a:r.chosen)entries+=a.size();
   int id=(extended?5000000:0)+1000*(j+1);good++;total+=entries;
   for(auto&a:r.chosen)save130(files,id++,a);
   files.flush();
  }
  log<<(extended?5000000:0)+1000*(j+1)<<","<<t.label<<","<<v.id<<","<<pt(t.w)<<","<<int(rows[t.i].cap[t.w])<<","<<t.lim<<","<<ok<<","<<r.chosen.size()<<","<<entries<<","<<r.attempts<<","<<spent<<","<<t.priority131<<endl;
  if(extended||n%10==0||t.priority131<=1||n==work.size())printf("done=%d success=%d entries=%d last=%s/%s ok=%d\n",n,good,total,t.label.c_str(),pt(t.w).c_str(),ok);
 },pool.n);
}
#endif
