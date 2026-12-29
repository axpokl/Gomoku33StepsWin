// Try multiple first moves for each remaining sparse H7 branch. Share the
// complete validated descendants of earlier passes, revisiting only failures.
#define WL_SEARCH_LIB
#include "search.cpp"
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();prepare();
 ifstream f("map/v124flower/status.csv");string l;require(getline(f,l));
 map<pair<int,int>,int> solved;
 while(getline(f,l)){
  auto c=split(l);int h=stoi(c[7]);if(h&&!stoi(c[8]))solved[{ix.at(stoi(c[0])),z(c[2])}]=h;
 }
 ifstream paths("map/v124flower/search.csv");require(getline(paths,l));
 while(getline(paths,l)){
  auto c=split(l);char*p=c[1].data();auto k=make_pair(ix.at(stoi(c[0])),tactics::coord(p));
  if(!lookup.count(k))continue;
  auto&e=todo[lookup.at(k)];if(solved.at(k)<=e.goal){e.total=solved.at(k);e.records.push_back(l.substr(l.find(',')+1));}
 }
 ofstream steps(folder+"search.csv"),status(folder+"status.csv"),retry(folder+"retry.csv");
 steps<<"id,path,total,order\n";retry<<"id,path,total,order\n";
 status<<"id,ply,white,black,goal,original,child,total,inherited,leaves\n";
 auto selector=make_unique<Search>();
 for(int d=29;d>=3;d-=2){
  vector<pair<int,int>> jobs;
  for(int i=0;i<int(todo.size());i++)if(g[todo[i].k].d==d){
   auto&e=todo[i];e.inherited=inherited(e);if(e.inherited||e.total||d<9||d>17)continue;
   auto&b=g[e.k].pos;auto&q=selector->q;fill(q,b,1);q.update(e.w,8);
   auto opts=selector->moves(e.m,false,200);q.update(e.w,-8);fill(q,b,-1);
   int n=0;
   for(auto [score,m]:opts){if(n++>=(d==9?4:7))break;jobs.emplace_back(i,m);}
  }
  atomic<int> cur{0};vector<thread> ts;mutex guard;
  for(int i=0;i<min(15,int(jobs.size()));i++)ts.emplace_back([&](){
   auto s=make_unique<Search>();auto&q=s->q;
   for(;;){
    int a=cur++;if(a>=int(jobs.size()))break;
    auto [index,m]=jobs[a];auto&e=todo[index];auto&u=g[e.k];
    {lock_guard<mutex> lock(guard);if(e.total)continue;}
    fill(q,u.pos,1);q.update(e.w,8);s->lim=e.goal;s->result.clear();
    int val=0;
    for(int depth:{3,4,5}){
     if(d+2+depth*2>e.goal)break;
     s->visits=-300000;s->until=Clock::now()+chrono::milliseconds(depth==3?900:depth==4?1800:3800);
     val=s->solve(u.d+2,depth,m,pt(e.w));if(val)break;
     lock_guard<mutex> lock(guard);if(e.total)break;
    }
    q.update(e.w,-8);fill(q,u.pos,-1);
    lock_guard<mutex> lock(guard);
    if(val&&(!e.total||s->result.size()<e.records.size())){e.total=val;e.records.swap(s->result);}
   }
  });
  for(auto&t:ts)t.join();
  int pass=0,n=0;
  for(auto&e:todo)if(g[e.k].d==d){
   auto&u=g[e.k];pass+=e.total!=0;n++;
   status<<u.id<<","<<d<<","<<pt(e.w)<<","<<pt(e.m)<<","<<e.goal<<","<<int(values[e.k][e.w])<<","<<(e.child<0?0:g[e.child].id)<<","<<e.total<<","<<e.inherited<<","<<e.records.size()<<"\n";
   for(auto&r:e.records)steps<<u.id<<","<<r<<"\n";
  }
  status.flush();steps.flush();printf("ply=%d opened=%d complete=%d alternatives=%zu\n",d,n,pass,jobs.size());
 }
 require(steps&&status&&retry);
}
