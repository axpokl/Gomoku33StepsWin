// Work only on the two small v123 over-limit cones. Each alternative
// includes all actual white replies or a strict, independently replayed VCT.
#include "../v123/tactics.hpp"
const string folder="map/v124close/";
struct Edge {
 int k,w,m,goal,child;
 bool inherited=false;
 vector<string> records;
 int total=0;
};
vector<Edge> todo;
map<pair<int,int>,int> lookup;
vector<int> goals;
void prepare(){
 loadTrial();
 auto p=book.page(0);
 goals.resize(g.size());
 for(auto x:{32,36})goals[ix.at(p.link[x]/8)]=x==32?29:31;
 for(int i=1;i<int(g.size());i++)if(goals[i]){
  auto q=book.page(g[i].id);
  for(int w=0;w<225;w++)if(values[i][w]>goals[i]){
   int j=!delta[i][w]&&q.link[w]?ix.at(q.link[w]/8):-1;
   if(j>=0){require(i<j);goals[j]=goals[j]?min(goals[j],goals[i]):goals[i];}
   lookup[{i,w}]=todo.size();
   todo.push_back({i,w,delta[i][w]?delta[i][w]-1:q.move[w],goals[i],j});
  }
 }
 printf("target_edges=%zu\n",todo.size());
}
struct Search{
 tactics::Engine q;
 int lim,visits;
 Clock::time_point until;
 vector<string> result;
 vector<pair<int,int>> moves(int pref,bool white,int minScore=0){
  vector<pair<int,int>> v;
  int forced=white?-1:q.fivepoint(32);
  for(int z=0;z<225;z++)if(!q.board[z]&&(forced==-1||forced==z)){
   int s=pref==z?1000000:0;
   for(int j=0;j<tactics::deg[z];j++){
    int a=q.win[tactics::hit[z][j].id].score;
    s+=a==4?50000:a==3?3000:a==24?1500:a==2?350:a==16?120:a==1?3:0;
   }
   if(s>=minScore||forced==z)v.emplace_back(-s,z);
  }
  sort(v.begin(),v.end());return v;
 }
 // q is after white. A valid result stores all leaf paths.
 int solve(int d,int depth,int pref,const string&path){
  if(d>lim||q.set[40].n)return 0;
  if(q.set[4].n){
   int m=*q.gaps(q.set[4].ids[0]);
   result.push_back(path+pt(m)+","+to_string(d)+",0");return d;
  }
  if(d+2>lim||q.fivepoint(32)==-2)return 0;
  auto check=[&](int m){
   if(m<0||q.board[m])return 0;
   q.update(m,1);auto h=testWin(q,d,lim);q.update(m,-1);
   if(h.total)result.push_back(path+pt(m)+","+to_string(h.total)+","+to_string(h.order));
   return h.total;
  };
  if(auto n=check(pref))return n;
  auto opts=moves(pref,false,200);
  for(auto [prio,m]:opts)if(m!=pref)if(auto n=check(m))return n;
  if(!depth)return 0;
  for(auto [prio,m]:opts){
   if(++visits>4500||Clock::now()>until)break;
   int high=0,count=0,best=-1,freq[225]{},peak=0;size_t mark=result.size();
   q.update(m,1);auto replies=moves(-1,true);
   require(int(replies.size())==225-d);
   string stem=path+pt(m);
   for(auto [value,w]:replies){
    q.update(w,8);
    auto start=result.size();
    int n=solve(d+2,depth-1,best,stem+pt(w));
    q.update(w,-8);
    if(!n)break;
    char* token=result[start].data()+stem.size()+pt(w).size(); int reply=tactics::coord(token);
    if(++freq[reply]>peak){peak=freq[reply];best=reply;}
    high=max(high,n);count++;
   }
   q.update(m,-1);
   if(count==225-d)return high;
   result.resize(mark);
  }
  return 0;
 }
 void run(Edge&e){
  auto&u=g[e.k];fill(q,u.pos,1);q.update(e.w,8);
  lim=e.goal;result.clear();
  for(int depth=0;depth<=(u.d<11?0:3);depth++){
   visits=0;until=Clock::now()+chrono::milliseconds(depth==1?700:depth==2?1250:3200);
   e.total=solve(u.d+2,depth,e.m,pt(e.w));
   if(e.total)break;
   require(result.empty());
  }
  q.update(e.w,-8);fill(q,u.pos,-1);
  e.records.swap(result);
 }
};
bool inherited(Edge&e){
 if(e.child<0)return false;
 int hi=0;
 for(int w=0;w<225;w++){
  int v=values[e.child][w];
  if(v>goals[e.child]){
   v=todo[lookup.at({e.child,w})].total;
   if(!v)return false;
  }
  hi=max(hi,v);
 }
 if(hi>e.goal)return false;
 e.total=hi;return true;
}
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();prepare();
 ofstream steps(folder+"search.csv"),status(folder+"status.csv");
 steps<<"id,path,total,order\n";status<<"id,ply,white,black,goal,original,child,total,inherited,leaves\n";
 for(int d=27;d>1;d-=2){
  vector<int> work;
  for(int i=0;i<int(todo.size());i++)if(g[todo[i].k].d==d){
   auto&e=todo[i];e.inherited=inherited(e);if(!e.inherited)work.push_back(i);
  }
  atomic<int> cur{0};vector<thread> th;
  for(int i=0;i<min(12,int(work.size()));i++)th.emplace_back([&](){
   auto s=make_unique<Search>();
   for(;;){int j=cur++;if(j>=int(work.size()))break;s->run(todo[work[j]]);}
  });
  for(auto&t:th)t.join();
  int n=0,inherited=0,ok=0,gaps=0,leaves=0;
  for(auto&e:todo)if(g[e.k].d==d){
   auto&u=g[e.k];n++;inherited+=e.inherited;ok+=e.total!=0;gaps+=e.total==0;
   status<<u.id<<","<<d<<","<<pt(e.w)<<","<<pt(e.m)<<","<<e.goal<<","<<int(values[e.k][e.w])<<","<<(e.child<0?0:g[e.child].id)<<","<<e.total<<","<<e.inherited<<","<<e.records.size()<<"\n";
   for(auto&r:e.records)steps<<u.id<<","<<r<<"\n";
   leaves+=e.records.size();
  }
  steps.flush();status.flush();
  printf("ply=%d edges=%d ok=%d inherited=%d gaps=%d new_leaves=%d\n",d,n,ok,inherited,gaps,leaves);
 }
 require(steps&&status);
 return 0;
}

