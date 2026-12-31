#include "plan.hpp"
#include "../v127/transfer.hpp"
// Shortest proved sibling gives a length and a move to try first.
// Test the identical move on every slower, real defense at every depth.
int main(){
 start130();mutex lock;atomic<int> positions=0;
 ofstream f(folder130+"uniform.tmp",ios::binary),csv(folder130+"uniform.csv");
 csv<<"page,ply,best,prior,points,proved\n";int src=20000000;
 parallel129(0,all.size(),[&](int i,tactics::Engine&q,int){
  auto&v=all[i];auto&p=rows[i];int d=v.ply+2;
  int best=99;Set127 legal;int hits[225]{};
  for(int w=0;w<225;w++)if(p.cap[w]){legal.set(w);best=min(best,int(p.cap[w]));}
  if(v.upper<=best||best>d+12)return;
  for(int w=0;w<225;w++)if(p.cap[w]==best)hits[p.m[w]]++;
  int m=max_element(hits,hits+225)-hits;
  fill(q,v.b,1);int checked=0;vector<Proposal> ok;
  for(int w=0;w<225;w++)if(p.cap[w]>best&&w!=m){
   if(p.cap[w]-best<4&&v.ply>9)continue;
   q.update(w,8);checked++;
   for(int order:{0,1,2,3,4,7,16,32,64,128}){
    auto a=solve127(q,m,d,best,legal,order);
    if(a.total){ok.push_back({v.b,w,m,a.total,d,false});break;}
    if(v.ply>9||q.nodes<5)break;
   }
   q.update(w,-8);
  }
  fill(q,v.b,-1);positions++;
  if(!ok.empty()){
   lock_guard<mutex> l(lock);
   csv<<v.id<<","<<d-1<<","<<best<<","<<v.upper<<","<<checked<<","<<ok.size()<<endl;
   for(auto&x:ok){vector<Proposal> line{x};save130(f,++src,line);}
  }
 },8);
 printf("checked_parents=%d found=%d\n",int(positions),src-20000000);
}