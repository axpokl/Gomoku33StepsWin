// Ask for a black move on the actual board, then reconstruct every defense.
// The answer is only ordering information. Proofs go through the fixed-black
// Rapfi pass, VCT replay and compression separately.
#define WL_SEARCH_LIB
#include "search.cpp"
#include <mmsystem.h>
#include "../game/scan.hpp"
struct Advice{int move=-1,total=0;};
struct Guide{
 unique_ptr<panel::Session> engine;
 Advice suggest(const Board&pos,int w,int d){
  auto deadline=Clock::now()+chrono::seconds(4);
  auto active=[&]{return Clock::now()<deadline;};
  auto drop=[&](){engine.reset();return Advice{};};
  string line;
  if(!engine){
   engine=make_unique<panel::Session>();if(!engine->start())return drop();
   do{if(!engine->line(line,active))return drop();}while(line.rfind("OK",0));
  }
  Sleep(1);if(!engine->send("ABOUT\n"))return drop();
  do{if(!engine->line(line,active))return drop();}while(line.find("name=")==string::npos);
  string s="INFO timeout_turn 550\nINFO max_moves 31\nINFO max_node 38000\nINFO time_left 50000000\nBOARD\n";
  int n=0;for(int j=0;j<225;j++)if(pos[j]||j==w){
   s+=to_string(j%15)+","+to_string(j/15)+","+(pos[j]==1?"1\n":"2\n");n++;
  }
  require(n==d);if(!engine->send(s+"DONE\n"))return drop();
  int pv=-1,length=0,x,y;
  while(engine->line(line,active)){
   if(sscanf(line.c_str(),"%d,%d",&x,&y)==2){
    if(unsigned(x)>=15||unsigned(y)>=15)return drop();int m=x+15*y;
    if(m==w||pos[m])return drop();
    return {m,pv==m&&length%2&&length>0?d+length:0};
   }
   if(line.rfind("MESSAGE depth ",0))continue;
   pv=-1;length=0;auto a=line.find(" ev "),b=line.find(" pv ");char sep;
   if(a==string::npos||b==string::npos||b+5>=line.size())continue;
   if(sscanf(line.c_str()+a+4,"+M%d%c",&length,&sep)!=2||sep!=' ')continue;
   x=tolower(line[b+4])-'a';y=atoi(line.c_str()+b+5)-1;
   if(unsigned(x)<15&&unsigned(y)<15)pv=x+15*y;
  }
  return drop();
 }
};
#ifndef GUIDED_LIBRARY
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();prepare();
 ifstream sf(folder+"status.csv");string line;require(getline(sf,line));int count=0;
 while(getline(sf,line)){
  auto c=split(line);auto&e=todo.at(lookup.at({ix.at(stoi(c[0])),z(c[2])}));e.total=stoi(c[7]);count++;
 }
 require(count==todo.size());timeBeginPeriod(1);
 ofstream out(folder+"retry.csv"),log(folder+"guide.csv");out<<"id,path,total,order\n";
 log<<"id,ply,white,original,guide,guide_total,closed_total,leaves\n";
 vector<Guide> sessions(14);vector<Advice> advice(todo.size());vector<int> under(todo.size());
 auto indexOf=[&](int k,int w){return lookup.at({k,w});};
 auto trace=[&](auto&&self,int idx,int w)->void{
  auto&e=todo[idx];if(e.total||under[idx])return;
  under[idx]=w+1;if(e.child<0)return;
  for(int v=0;v<225;v++)if(values[e.child][v]>31)self(self,indexOf(e.child,v),w);
 };
 for(auto [k,w]:focus)trace(trace,indexOf(k,w),w);
 int recovered=0,guessed=0;
 for(int d=27;d>=3;d-=2){
  vector<int> work;
  for(int i=0;i<int(todo.size());i++){
   auto&e=todo[i];if(!under[i]||e.total||g[e.k].d!=d)continue;
   if(inherited(e)){recovered++;continue;}
   if(d>=9&&d<=17)work.push_back(i);
  }
  atomic<int> cur{0};vector<thread> threads;
  for(int n=0;n<min(14,int(work.size()));n++)threads.emplace_back([&,n](){
   auto s=make_unique<Search>();auto&q=s->q;
   for(;;){
    int j=cur++;if(j>=int(work.size()))break;
    int i=work[j];auto&e=todo[i];auto&u=g[e.k];
    auto a=advice[i]=sessions[n].suggest(u.pos,e.w,d+1);
    if(a.move<0)continue;
    int w=under[i]-1;
    bool narrow=(w==z("e4")||w==z("g9")||w==z("f8"));
    fill(q,u.pos,1);q.update(e.w,8);s->lim=31;s->result.clear();
    bool longRun=narrow||d<=11;
    for(int depth=2;depth<=(longRun?5:3);depth++){
     s->visits=-50000;
     int ms=longRun?(depth==2?250:depth==3?900:depth==4?2100:4000):(depth==2?35:100);
     s->until=Clock::now()+chrono::milliseconds(ms);
     e.total=s->solve(d+2,depth,a.move,pt(e.w));if(e.total)break;
    }
    q.update(e.w,-8);fill(q,u.pos,-1);s->result.swap(e.records);
   }
  });
  for(auto&t:threads)t.join();
  int ok=0,hits=0;
  for(int i:work){
   auto&e=todo[i];auto&u=g[e.k];auto a=advice[i];
   hits+=a.total>0&&a.total<=31;ok+=!!e.total;
   log<<u.id<<","<<d<<","<<pt(e.w)<<","<<pt(e.m)<<","<<(a.move>=0?pt(a.move):"")<<","<<a.total<<","<<e.total<<","<<e.records.size()<<"\n";
   for(auto&r:e.records)out<<u.id<<","<<r<<"\n";
  }
  guessed+=ok;log.flush();out.flush();printf("ply=%d tried=%zu mate=%d proved=%d inherited_sum=%d\n",d,work.size(),hits,ok,recovered);
 }
 timeEndPeriod(1);
 int passed=0;for(auto [k,w]:focus){auto&e=todo[indexOf(k,w)];passed+=!!e.total;printf("white4=%s goal=31 upper=%d\n",pt(w).c_str(),e.total);}
 require(out&&log);printf("closed=%d/%zu direct=%d\n",passed,focus.size(),guessed);return 0;
}
#endif
