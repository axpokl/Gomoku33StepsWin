// Target only genuine wl.csv limits. Conserve known solutions and avoid
// expanding all of the deep descendants of a single difficult opening.
#include "../v123/tactics.hpp"
#define main closeSearchEntry
#define prepare closePrepare
#define folder closeFolder
#include "../v124close/search.cpp"
#undef folder
#undef prepare
#undef main
#ifdef TAIL_CHECK
const string folder="map/v125tail/";
#elif defined(PAIR_CHECK)
const string folder="map/v125pair/";
#elif defined(FOCUS_CHECK)
const string folder="map/v125focus/";
#elif defined(H7_CHECK)
const string folder="map/v125/";
#elif defined(DEEP_CHECK)
const string folder="map/v124deep/";
#elif defined(FLOWER_CHECK)
const string folder="map/v124flower/";
#else
const string folder="map/v124wl/";
#endif
set<pair<int,int>> focus;

void prepare(){
 loadTrial();auto p=book.page(0);goals.resize(g.size());
 string line;ifstream in("map/v123/white4_pending.csv");require(getline(in,line));
 map<pair<int,int>,int> late;
 auto countLate=[&](auto&&self,int k,int goal)->int{
  auto key=make_pair(k,goal);auto it=late.find(key);if(it!=late.end())return it->second;
  int n=0;auto pg=book.page(g[k].id);
  for(int j=0;j<225;j++)if(values[k][j]>goal){
   int l=delta[k][j]?0:pg.link[j];n+=l?self(self,ix.at(l/8),goal):1;
   if(n>1000000){n=1000001;break;}
  }
  return late[key]=n;
 };
 ifstream tested("map/v124/probe.csv");require(getline(tested,line));map<Key,int> ready;
 while(getline(tested,line)){auto c=split(line);if(!stoi(c[9]))continue;
  Board b{};b[z(c[0])]=b[z(c[2])]=8;b[112]=b[z(c[1])]=1;ready[canonical(b)]=stoi(c[9]);
 }
#ifdef FLOWER_CHECK
 set<pair<int,int>> done;
 ifstream earlier("map/v124wl/white4.csv");require(getline(earlier,line));
 while(getline(earlier,line)){auto c=split(line);if(stoi(c[5]))done.emplace(z(c[0]),z(c[2]));}
#ifdef DEEP_CHECK
#ifdef H7_CHECK
 ifstream deep("map/v124deep/white4.csv");require(getline(deep,line));
 while(getline(deep,line)){auto c=split(line);if(stoi(c[5]))done.emplace(z(c[0]),z(c[2]));}
#endif
 ifstream flower("map/v124flower/white4.csv");require(getline(flower,line));
 while(getline(flower,line)){auto c=split(line);if(stoi(c[5]))done.emplace(z(c[0]),z(c[2]));}
#endif
#endif
 ofstream detail(folder+"work.csv");detail<<"white2,black3,white4,goal,late_leaves,chosen\n";
 int chosen=0;
 while(getline(in,line)){
  auto c=split(line);if(c[4]!="wl")continue;
  int x=z(c[0]),link=p.link[x],k=ix.at(link/8),goal=stoi(c[5]),j=0;
  while(j<225&&transform(link%8,j)!=z(c[2]))j++;
  require(j<225&&values[k][j]>goal&&g[k].d==3);
  auto b=g[k].pos;b[j]=8;auto prev=ready.find(canonical(b));
  int l=delta[k][j]?0:book.page(g[k].id).link[j];
  int n=l?countLate(countLate,ix.at(l/8),goal):1;
  bool take=n<=(goal==31?18:8)&&(prev==ready.end()||prev->second>goal);
#ifdef FLOWER_CHECK
  if(goal!=31)continue;
  take=
#ifndef H7_CHECK
  n<=30&&
#endif
  !done.count({x,z(c[2])})&&(prev==ready.end()||prev->second>goal);
#endif
#ifdef TAIL_CHECK
  if(take)take=j==z("i8");
#elif defined(PAIR_CHECK)
  if(take)take=j==z("g9")||j==z("i8");
#elif defined(FOCUS_CHECK)
  if(take)take=j==z("e4")||j==z("f8")||j==z("g9")||j==z("g6")||j==z("e6");
#endif
  detail<<c[0]<<","<<c[1]<<","<<c[2]<<","<<goal<<","<<n<<","<<int(take)<<"\n";
  if(!take)continue;
  focus.emplace(k,j);chosen++;
  require(!goals[k]||goals[k]==goal);goals[k]=goal;
 }
 for(int i=1;i<int(g.size());i++)if(goals[i]){
  auto q=book.page(g[i].id);
  for(int w=0;w<225;w++)if(values[i][w]>goals[i]&&(g[i].d!=3||focus.count({i,w}))){
   int j=!delta[i][w]&&q.link[w]?ix.at(q.link[w]/8):-1;
   if(j>=0){require(i<j);goals[j]=goals[j]?min(goals[j],goals[i]):goals[i];}
   lookup[{i,w}]=todo.size();
   todo.push_back({i,w,delta[i][w]?delta[i][w]-1:q.move[w],goals[i],j});
  }
 }
 printf("white4=%d branches=%zu target_edges=%zu\n",chosen,focus.size(),todo.size());
}
#ifndef WL_SEARCH_LIB
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();prepare();
 ofstream steps(folder+"search.csv"),status(folder+"status.csv"),retry(folder+"retry.csv");
 steps<<"id,path,total,order\n";retry<<"id,path,total,order\n";
 status<<"id,ply,white,black,goal,original,child,total,inherited,leaves\n";
 int depthMax=3;
#ifdef FLOWER_CHECK
 depthMax=5;
#ifdef H7_CHECK
 depthMax=3;
#endif
 // Reuse a previous response only on the same page and under the new bound.
 map<pair<int,int>,int> solved;
 string prior=
#ifdef H7_CHECK
 "map/v124deep/";
#else
 "map/v124wl/";
#endif
 ifstream prev(prior+"status.csv");string l;require(getline(prev,l));
 while(getline(prev,l)){
  auto c=split(l);int h=stoi(c[7]);if(h&&!stoi(c[8]))solved[{ix.at(stoi(c[0])),z(c[2])}]=h;
 }
 ifstream paths(prior+"search.csv");require(getline(paths,l));
 while(getline(paths,l)){
  auto c=split(l);char*t=c[1].data();auto k=make_pair(ix.at(stoi(c[0])),tactics::coord(t));
  if(!lookup.count(k)||!solved.count(k))continue;
  auto&e=todo[lookup.at(k)];if(solved.at(k)<=e.goal){e.total=solved.at(k);e.records.push_back(l.substr(l.find(',')+1));}
 }
#endif
 for(int d=29;d>=3;d-=2){
  vector<int> work;int pass=0,kept=0,leaves=0;
  for(int i=0;i<int(todo.size());i++)if(g[todo[i].k].d==d){
   auto&e=todo[i];e.inherited=inherited(e);if(!e.inherited&&!e.total)work.push_back(i);else kept++;
  }
  atomic<int> cur{0};vector<thread> th;
  for(int i=0;i<min(16,int(work.size()));i++)th.emplace_back([&](){
   auto s=make_unique<Search>();auto&q=s->q;
   for(;;){
    int j=cur++;if(j>=int(work.size()))break;
    auto&e=todo[work[j]];auto&u=g[e.k];
    if(d<9||d+2>e.goal)continue;
    fill(q,u.pos,1);q.update(e.w,8);s->lim=e.goal;s->result.clear();
    for(int depth=0;depth<=(d>=11?depthMax:depthMax==5?4:1)&&d+2+depth*2<=e.goal;depth++){
     s->visits=0;
     int ms=depth<2?95:depth==2?215:440;
#ifdef FLOWER_CHECK
#ifdef H7_CHECK
     ms=depth<=1?22:depth==2?50:125;
#else
     s->visits=-300000;ms=depth<=2?200:depth==3?1000:depth==4?2000:2800;
#endif
#endif
     s->until=Clock::now()+chrono::milliseconds(ms);
     e.total=s->solve(d+2,depth,e.m,pt(e.w));if(e.total)break;
     require(s->result.empty());
    }
    q.update(e.w,-8);fill(q,u.pos,-1);s->result.swap(e.records);
   }
  });
  for(auto&t:th)t.join();
  for(auto&e:todo)if(g[e.k].d==d){
   auto&u=g[e.k];pass+=e.total!=0;leaves+=e.records.size();
   status<<u.id<<","<<d<<","<<pt(e.w)<<","<<pt(e.m)<<","<<e.goal<<","<<int(values[e.k][e.w])<<","<<(e.child<0?0:g[e.child].id)<<","<<e.total<<","<<e.inherited<<","<<e.records.size()<<"\n";
   for(auto&r:e.records)steps<<u.id<<","<<r<<"\n";
  }
  status.flush();steps.flush();
  printf("ply=%d pass=%d inherited=%d trials=%zu leaves=%d\n",d,pass,kept,work.size(),leaves);
 }
 require(steps&&status&&retry);return 0;
}
#endif
