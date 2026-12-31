#include "plan.hpp"
#include "../v127/transfer.hpp"
// For every parent, solve the free-white attack at the lowest sibling bound.
// Replay against real stones. Only materialize a response after a real-board proof.
int main(){
 start130();
 mutex guard;int id=1000000;ofstream f(folder130+"pass.tmp",ios::binary),csv(folder130+"pass.csv");
 csv<<"page,ply,goal,old,shorter,black,virtual_hits,real_hits\n";
 atomic<int> done=0;
 parallel129(0,all.size(),[&](int i,tactics::Engine&q,int){
  auto&v=all[i];auto&p=rows[i];int d=v.ply+2;
  int best=99;Set127 legal;bool tried[225]{};
  for(int w=0;w<225;w++)if(p.cap[w]){legal.set(w);best=min(best,int(p.cap[w]));}
  if(best>=v.upper||best>d+12)return;
  fill(q,v.b,1);Set127 passed;
  auto attempt=[&](int m,int order){
   if(m<0||q.board[m])return;
   auto a=solve127(q,m,d,best,legal,order);if(!a.total)return;
   Set127 add=a.valid&~passed;vector<Proposal> block;
   for(int x=0;x<225;x++)if(add[x]&&p.cap[x]>best){
    q.update(x,8);auto ok=solve127(q,m,d,best,legal,order);
    q.update(x,-8);
    if(ok.total){block.push_back({v.b,x,m,ok.total,d,false});passed.set(x);}
   }
   if(block.empty())return;
   lock_guard<mutex> l(guard);for(auto&x:block){vector<Proposal> one{x};save130(f,++id,one);}
   csv<<v.id<<","<<d-1<<","<<best<<","<<v.upper<<","<<block.size()<<","<<pt(m)<<","<<a.valid.count()<<","<<passed.count()<<"\n";
  };
  if(v.ply<=11){
   q.order=0;q.three=true;q.nodes=0;q.budget=1400;q.cut=false;q.saved.clear();q.out.clear();++q.epoch;
   if(q.attack(best-d+1,nullptr)>0&&!q.out.empty())attempt(q.out.front(),0);
  }
  for(int w=0;w<225;w++)if(p.cap[w]==best&&!tried[p.m[w]]){
   int m=p.m[w];tried[m]=true;
   attempt(m,0);
   if(v.ply<=11&&!passed.any())for(int o:{1,2,3,7,64,128,192}){attempt(m,o);if(passed.any())break;}
  }
  fill(q,v.b,-1);done++;
 },5);
 printf("tested=%d improved=%d\n",int(done),id-1000000);require(f&&csv);
}