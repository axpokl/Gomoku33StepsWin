#include "original_lines.hpp"
thread_local int spent=0;
bool extended=false;
bool criticalSearch=false;
thread_local bool directFirst=false;
thread_local Clock::time_point stopAt;
bool exhausted(int cost){
 return spent>(criticalSearch?48:cost)||(extended&&Clock::now()>stopAt);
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
  for(int n:{3500,24000,205000,600000,2100000}){
   if((criticalSearch&&n>24000)||(n>205000&&!important)||(n>600000&&!criticalSearch))break;
   ++spent;if(exhausted(180))return false;
   a=mate(e,b,d-1,s.lim,n,n==3500?0:extended?(n==24000?6:n==205000?2:n==600000?5:3):5);if(a.total)break;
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
   if(criticalSearch&&d==5&&k<-2)continue;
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
  Trial130 t;t.budget=criticalSearch?12:extended?(d<=7?75:32):(d<=7?20:9);
  if(recurse(t,work,q,e)){
   t.proof.push_back({u.b,w,old,lim,d,true});
   r.chosen.push_back(move(t.proof));return true;
  }
 }
 return false;
}
