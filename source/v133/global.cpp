#include "plan.hpp"
#include "../v84/cores.h"
#include "../v127/transfer.hpp"
#include "../v132/shortcuts.hpp"
// Empty-defense search only selects moves. Test every real defense.
int main(){
 start130();shortcuts132::load();
 ofstream file(folder130+"global.tmp",ios::binary),stats(folder130+"global.csv");
 stats<<"page,white_ply,empty,before,shortened,changed,high,limit\n";
 mutex guard;atomic<int> count{0},improved{0};int src=0;
 auto mask=preferred84(GetCurrentProcess());if(mask)SetProcessAffinityMask(GetCurrentProcess(),mask);
 parallel129(0,all.size(),[&](int i,tactics::Engine&q,int){
  auto&v=all[i];auto&p=rows[i];int d=v.ply+2;Set127 legal;
  int shortest=99,high=0,limit=0,changed=0;vector<int> moves;
  for(int w=0;w<225;w++)if(p.cap[w]){
   legal.set(w);shortest=min(shortest,int(p.cap[w]));high=max(high,int(p.cap[w]));
   if(find(moves.begin(),moves.end(),p.m[w])==moves.end())moves.push_back(p.m[w]);
  }
  require(high==v.upper);fill(q,v.b,1);
  if(high>d+2){
   q.nodes=0;q.budget=2500;q.cut=false;q.out.clear();q.saved.clear();q.order=0;q.three=true;++q.epoch;
   if(q.attack(min(13,high-d-1),nullptr)>0&&!q.out.empty())moves.insert(moves.begin(),q.out[0]);
  }
  // Search each distinct reply with the white stone removed.
  Board best=p.cap,chosen=p.m;Set127 tried;
  for(int m:moves)if(!tried[m]){
   tried.set(m);auto a=solve127(q,m,d,high,legal,0);
   if(!a.total)continue;
   for(int w=0;w<225;w++)if(a.valid[w]&&best[w]>a.total){
    best[w]=a.total;chosen[w]=m;
   }
  }
  vector<Proposal> accepted;
  for(int w=0;w<225;w++)if(legal[w]){
   int original=p.cap[w],pick=p.m[w],cap=original;
   int goal=min(original-2,shortest);
   if(original>shortest||best[w]<original){
    q.update(w,8);
    auto test=[&](int m,int bound,int ord){
     if(m==w||bound<d||cap<=d)return;
     auto a=solve127(q,m,d,min(bound,cap-2),legal,ord);
     if(a.total&&a.total<cap){pick=m;cap=a.total;}
    };
    if(best[w]<original)test(chosen[w],best[w],0);
    if(cap>goal){
     test(p.m[w],min(d+6,goal),shortcuts132::order(v.id,w));
     if(cap>goal&&shortest<=d+12){
      for(int m:moves)if(m!=p.m[w]&&cap>goal)test(m,goal,0);
     }
    }
    q.update(w,-8);
   }
   if(cap<original){accepted.push_back({v.b,w,pick,cap,d,false});changed+=pick!=p.m[w];}
   limit=max(limit,cap);
  }
  fill(q,v.b,-1);
  int n=++count;
  if(!accepted.empty()){
   lock_guard<mutex> h(guard);improved+=accepted.size();
   for(auto&a:accepted){vector<Proposal> one{a};save130(file,++src,one);}
   stats<<v.id<<","<<d-1<<","<<legal.count()<<","<<shortest<<","<<accepted.size()<<","<<changed<<","<<high<<","<<limit<<"\n";
  }
  if(n%20000==0)printf("pages=%d improved=%d\n",n,int(improved));
 },14);
 require(file&&stats);
 printf("all=%d proposals=%d\n",int(count),int(improved));
}
