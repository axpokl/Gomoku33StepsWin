// Retry the surviving over-limit cones with extra rounds, without discarding
// the successful replies from the first pass.
#include "../v123/tactics.hpp"
#define main initialSearch
#include "search.cpp"
#undef main
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();prepare();
 vector<int> pending;string l;
 ifstream status(folder+"status.csv");require(getline(status,l));
 while(getline(status,l)){
  auto c=split(l);
  if(stoi(c[7]))continue;
  int d=stoi(c[1]);
  if(d<9||d>21)continue;
  pending.push_back(lookup.at({ix.at(stoi(c[0])),z(c[2])}));
 }
 sort(pending.begin(),pending.end(),[&](int a,int b){
  auto score=[](Edge&e){return (e.goal==31?100:0)-abs(15-g[e.k].d);};
  return score(todo[a])>score(todo[b]);
 });
 atomic<int> cur{0};vector<thread> th;mutex lock;
 ofstream out(folder+"retry.csv");out<<"id,path,total,order\n";
 printf("retry_edges=%zu\n",pending.size());
 for(int i=0;i<12;i++)th.emplace_back([&](){
  auto s=make_unique<Search>();auto&q=s->q;
  for(;;){
   int j=cur++;if(j>=int(pending.size()))break;
   auto&e=todo[pending[j]];auto&u=g[e.k];
   fill(q,u.pos,1);q.update(e.w,8);s->lim=e.goal;s->result.clear();
   for(int depth=3;depth<=5&&u.d+2+depth*2<=e.goal;depth++){
    s->visits=-400000;s->until=Clock::now()+chrono::seconds(depth==3?5:depth==4?7:10);
    e.total=s->solve(u.d+2,depth,e.m,pt(e.w));if(e.total)break;
   }
   q.update(e.w,-8);fill(q,u.pos,-1);
   lock_guard<mutex> guard(lock);
   for(auto&r:s->result)out<<u.id<<","<<r<<"\n";out.flush();
   printf("attempt=%d/%zu id=%d ply=%d white=%s goal=%d total=%d leaves=%zu\n",j,pending.size(),u.id,u.d,pt(e.w).c_str(),e.goal,e.total,s->result.size());
  }
 });
 for(auto&t:th)t.join();require(out);
}

