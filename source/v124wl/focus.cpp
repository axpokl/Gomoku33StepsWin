// Reroute only the remaining chains under white4 branches with one white6 gap.
#define WL_SEARCH_LIB
#include "search.cpp"
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();prepare();
 string l;ofstream saved(folder+"search.csv"),out(folder+"retry.csv"),stat(folder+"status.csv");
 saved<<"id,path,total,order\n";out<<"id,path,total,order\n";
 stat<<"id,ply,white,black,goal,original,child,total,inherited,leaves\n";
 for(string file:{"search","retry"}){
  ifstream f("map/v125/"+file+".csv");require(getline(f,l));
  while(getline(f,l)){
   auto c=split(l);char*p=c[1].data();int w=tactics::coord(p);
   auto it=lookup.find({ix.at(stoi(c[0])),w});if(it==lookup.end())continue;
   auto&e=todo[it->second];e.total=max(e.total,stoi(c[2]));require(e.total<=31);saved<<l<<"\n";
  }
 }
 saved.close();require(saved);
 map<pair<int,int>,int> guide;
 ifstream fg("map/v125/guide.csv");require(getline(fg,l));
 while(getline(fg,l)){auto c=split(l);if(c[4].size())guide[{stoi(c[0]),z(c[2])}]=z(c[4]);}
 auto ixw=[&](int k,int w){return lookup.at({k,w});};
 for(int i=int(todo.size())-1;i>=0;--i){auto&e=todo[i];e.inherited=inherited(e);}
 vector<int> rootId(todo.size(),-1);
 auto mark=[&](auto&&self,int i,int w)->void{
  auto&e=todo[i];if(e.total||rootId[i]>=0)return;rootId[i]=w;
  if(e.child>=0)for(int j=0;j<225;++j)if(values[e.child][j]>31)self(self,ixw(e.child,j),w);
 };
 for(auto [k,w]:focus)mark(mark,ixw(k,w),w);
 auto q0=make_unique<Search>();int picked=0;
 for(int d=29;d>=3;d-=2){
  vector<pair<int,int>> jobs;int distinct=0;
  for(int i=0;i<int(todo.size());i++){
   auto&e=todo[i];auto&u=g[e.k];if(u.d!=d||rootId[i]<0||e.total)continue;
   if((e.inherited=inherited(e)))continue;
   if(d<9||d>17)continue;
   int w=rootId[i];bool tiny=w==z("e4")||w==z("g9")||w==z("f8");
   if(!tiny&&d>13)continue;
   auto&q=q0->q;fill(q,u.pos,1);q.update(e.w,8);
   auto it=guide.find({u.id,e.w});int first=it==guide.end()?e.m:it->second;
   auto opts=q0->moves(first,false,200);
   int n=0;for(auto [score,b]:opts){
    if(n++>=(tiny?11:4))break;
    jobs.emplace_back(i,b);
   }
   q.update(e.w,-8);fill(q,u.pos,-1);distinct++;
  }
  vector<thread> team;atomic<int> cur{0};mutex guard;
  for(int i=0;i<min(15,int(jobs.size()));i++)team.emplace_back([&](){
   auto s=make_unique<Search>();auto&q=s->q;
   for(;;){
    int a=cur++;if(a>=jobs.size())return;
    auto [i,m]=jobs[a];auto&e=todo[i];auto&u=g[e.k];int w=rootId[i];
    bool tiny=w==z("e4")||w==z("g9")||w==z("f8");
    {lock_guard<mutex> lock(guard);if(e.total)continue;}
    fill(q,u.pos,1);q.update(e.w,8);s->lim=31;s->result.clear();int val=0;
    for(int depth:{3,4,5,6}){
     if(d+2+depth*2>31||(!tiny&&depth>4))break;
     s->visits=-300000;
     int ms=tiny?(depth==3?450:depth==4?1200:depth==5?2400:4500):(depth==3?400:1250);
     s->until=Clock::now()+chrono::milliseconds(ms);
     val=s->solve(u.d+2,depth,m,pt(e.w));if(val)break;
     lock_guard<mutex> lock(guard);if(e.total)break;
    }
    q.update(e.w,-8);fill(q,u.pos,-1);
    lock_guard<mutex> lock(guard);
    if(val&&(!e.total||s->result.size()<e.records.size())){e.total=val;e.records.swap(s->result);}
   }
  });
  for(auto&t:team)t.join();
  int unresolved=0,newLines=0;
  for(int i=0;i<int(todo.size());i++){
   auto&e=todo[i];auto&u=g[e.k];if(u.d!=d)continue;
   if(rootId[i]>=0&&!e.total)unresolved++;
   for(auto&rec:e.records)out<<u.id<<","<<rec<<"\n";
   stat<<u.id<<","<<d<<","<<pt(e.w)<<","<<pt(e.m)<<",31,"<<int(values[e.k][e.w])<<","<<(e.child<0?0:g[e.child].id)<<","<<e.total<<","<<e.inherited<<","<<e.records.size()<<"\n";
   if(!e.records.empty())newLines++;
   if(d==3){printf("white4=%s total=%d\n",pt(e.w).c_str(),e.total);picked+=!!e.total;}
  }
  out.flush();stat.flush();printf("ply=%d chains=%d choices=%zu repaired=%d left=%d\n",d,distinct,jobs.size(),newLines,unresolved);
 }
 require(out&&stat);printf("restored=%d/%zu\n",picked,focus.size());
}
