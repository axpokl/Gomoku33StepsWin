// Budget per first move, so an expensive losing move cannot monopolize a parent.
#include "../v123/tactics.hpp"
#define main initialSearch
#include "search.cpp"
#undef main
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();prepare();
 vector<pair<int,int>> pending;
 auto s=make_unique<Search>();
 for(int id:{1419193,1643354,1705699,903058,479155,1706677,1842896}){
  for(int i=0;i<int(todo.size());i++){
   auto&e=todo[i];auto&u=g[e.k];if(u.id!=id)continue;
   fill(s->q,u.pos,1);s->q.update(e.w,8);
   auto opts=s->moves(e.m,false,200);
   int n=0;for(auto [score,m]:opts){if(n++>=8)break;pending.emplace_back(i,m);}
   s->q.update(e.w,-8);fill(s->q,u.pos,-1);
  }
 }
 sort(pending.begin(),pending.end(),[](auto a,auto b){
  auto score=[](auto x){auto&e=todo[x.first];return (e.m==x.second?30:0)-abs(12-g[e.k].d);};
  return score(a)>score(b);
 });
 atomic<int> cur{0};atomic<bool> found{false};vector<thread> th;mutex lock;
 ofstream out(folder+"extra.csv");out<<"id,path,total,order\n";out.flush();
 printf("options=%zu\n",pending.size());
 for(int i=0;i<8;i++)th.emplace_back([&](){
  auto s=make_unique<Search>();auto&q=s->q;
  for(;;){
   int j=cur++;if(j>=int(pending.size())||found)return;
   auto [index,m]=pending[j];auto&e=todo[index];auto&u=g[e.k];
   fill(q,u.pos,1);q.update(e.w,8);s->lim=e.goal;s->result.clear();
   int v=0;
   for(int depth:{3,4,5}){
    s->visits=-300000;s->until=Clock::now()+chrono::milliseconds(depth==3?950:depth==4?2300:4600);
    v=s->solve(u.d+2,depth,m,pt(e.w));if(v||found)break;
   }
   q.update(e.w,-8);fill(q,u.pos,-1);
   lock_guard<mutex> guard(lock);
   if(v&&!found.exchange(true)){for(auto&r:s->result)out<<u.id<<","<<r<<"\n";out.flush();}
   printf("attempt=%d id=%d ply=%d white=%s first=%s goal=%d total=%d leaves=%zu\n",j,u.id,u.d,pt(e.w).c_str(),pt(m).c_str(),e.goal,v,s->result.size());
  }
 });
 for(auto&t:th)t.join();require(out);
}
