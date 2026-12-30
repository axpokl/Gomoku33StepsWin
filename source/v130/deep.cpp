#include "plan.hpp"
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
  for(int n:{7000,65000,350000,2400000}){
   if(n>350000&&!important)break;
   a=mate(e,b,d-1,s.lim,n,n==7000?0:n==65000?6:n==350000?2:5);if(a.total)break;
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
int main(){
 start130();auto goals=goals130();string line;ifstream pilot(folder130+"pilot.csv");require(getline(pilot,line));
 vector<int> missing;while(getline(pilot,line)){auto c=split(line);require(stoi(c[0])==goals[missing.size()].src);missing.push_back(stoi(c[9]));}
 require(missing.size()==goals.size());
 Farm pool;ofstream f(folder130+"deep.tmp",ios::binary),stats(folder130+"deep.csv");
 stats<<"source,ply,goal,cap,old,path,move,pages,new_pages,asks,reason,proposals\n";
 int accepted=0;long long total=0;mutex lock;atomic<int> completed{0};
 parallel129(0,goals.size(),[&](int i,tactics::Engine&q,int k){
  auto&g=goals[i];if(!missing[i])return;
  Trial130 r;int gap=g.prior-g.target;
  r.budget=gap>=14?160:g.src<0?14:gap>=10?32:gap>=6?16:9;
  Work130 u;u.b=decode130(g.path);u.b[g.m]=1;u.d=g.d+1;u.lim=g.lim;
  bool ok=recurse(r,u,q,engines[k],true);
  lock_guard<mutex> guard(lock);
  if(ok){r.proof.push_back(first130(g,u));save130(f,g.src,r.proof);total+=r.proof.size();accepted++;}
  stats<<g.src<<","<<g.d<<","<<g.target<<","<<g.lim<<","<<g.prior<<","<<g.path<<","<<pt(g.m)<<","<<r.pages<<","<<r.newPages<<","<<r.asks<<","<<r.reason<<","<<(ok?r.proof.size():0)<<endl;
  if(i<5||++completed%80==0){f.flush();printf("processed=%d ready=%d total=%lld last=%d pages=%d reason=%d\n",int(completed),accepted,total,g.src,r.pages,r.reason);}
 });
 printf("accepted=%d tasks=%lld\n",accepted,total);
}
