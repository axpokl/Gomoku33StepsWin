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

struct Lane{int slot,w,lim;string name;};
struct Route{
 int steps=0,attempts=0;
 vector<vector<Proposal>> chosen;
};
bool patchEdge(Route&r,int i,int w,int lim,tactics::Engine&q,Engine&e){
 auto&u=all[i];auto&p=rows[i];int d=u.ply+2;if(p.cap[w]<=lim)return true;
 if(++r.steps>500||d>lim)return false;
 if(p.link[w]){
  auto j=seen[p.link[w]/8];auto&c=rows[j];size_t save=r.chosen.size();bool works=true;
  for(int x=0;x<225&&works;x++)if(c.cap[x]>lim)works=patchEdge(r,j,x,lim,q,e);
  if(works)return true;r.chosen.resize(save);
 }
 if(r.attempts++>=85)return false;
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
 for(int k=0;k<3;k++){
  int bound=lim;
  auto pick=mate(e,after,d-1,bound,k==0?12000:k==1?90000:380000,k==0?0:k==1?5:3);
  if(!pick.total||pick.m==old)continue;old=pick.m;
  if(direct(old))return true;
  Board b=after;b[old]=1;Ref other(b);
  if(other.i>=0&&rows[other.i].high<=lim){r.chosen.push_back({{u.b,w,old,rows[other.i].high,d,true}});return true;}
  Work130 work;work.b=b;work.d=d;work.lim=lim;
  Trial130 t;t.budget=d<=7?26:10;
  if(recurse(t,work,q,e)){
   t.proof.push_back({u.b,w,old,lim,d,true});
   r.chosen.push_back(move(t.proof));return true;
  }
 }
 return false;
}
int main(){
 start130();Farm pool(14);vector<Lane> todo;
 for(string label:{"h4","e5","h5","g5","f6","f5","h6","g6"}){
  int i=seen[rows[0].link[z(label)]/8];
  for(int w=0;w<225;w++)if(rows[i].cap[w]>31)todo.push_back({i,w,31,label});
 }
 int f=seen[424];for(int cap:{29,27,25})todo.push_back({f,z("h7"),cap,"f5"});
 int e=seen[98];for(int w=0;w<225;w++)if(rows[e].cap[w]>29)todo.push_back({e,w,29,"e5"});
 ofstream data(folder130+"upper.tmp",ios::binary),summary(folder130+"upper.csv");mutex lock;
 summary<<"id,white2,page,white4_local,target,attempts,changes,success\n";
 int n=0,ok=0,size=0;
 parallel129(0,todo.size(),[&](int j,tactics::Engine&q,int k){
  auto a=todo[j];Route r;bool solved=patchEdge(r,a.slot,a.w,a.lim,q,engines[k]);
  lock_guard<mutex> guard(lock);n++;ok+=solved;int idx=10000000+j*10000;
  summary<<idx<<","<<a.name<<","<<all[a.slot].id<<","<<pt(a.w)<<","<<a.lim<<","<<r.attempts<<","<<r.chosen.size()<<","<<solved<<endl;
  if(solved)for(auto&seq:r.chosen){save130(data,idx++,seq);size+=seq.size();}
  printf("done=%d successes=%d proposed=%d label=%s white=%s target=%d result=%d\n",n,ok,size,a.name.c_str(),pt(a.w).c_str(),a.lim,solved);
 },pool.n);
}
