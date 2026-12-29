#define AUDIT_LIBRARY
#include "../audit/trace.cpp"
#include <unordered_map>
#include <thread>
#include <mutex>
#include <io.h>
#include <fcntl.h>
const string dest="map/v123/";
using Key=array<unsigned long long,8>;
struct Hash{size_t operator()(const Key& x)const{size_t h=0;for(auto y:x)h=(h*0x9e3779b97f4a7c15ull)^(y+(y>>31));return h;}};
Key canonical(const Board&b){
 Key best;best.fill(~0ULL);
 int pts[225],n=0;for(int j=0;j<225;j++)if(b[j])pts[n++]=j;
 for(int t=0;t<8;t++){
  Key key{};for(int i=0;i<n;i++){int j=pts[i],z=transform(t,j);key[(b[j]==1?0:4)+z/64]|=1ULL<<(z%64);}
  if(key<best)best=key;
 }return best;
}
bool won(const Board&b,int m){
 for(int step:{1,14,15,16}){
  int n=1;for(int d:{-step,step})for(int z=m;z+d>=0&&z+d<225&&abs((z+d)%15-z%15)<=1&&b[z+d]==b[m];z+=d)n++;
  if(n>=5)return true;
 }return false;
}
struct Ext{int m=-1,cap=0,order=0;map<int,Ext> next;};
map<pair<int,int>,Ext> extra;
struct Task{Board pos;int d,limit,goal,id,w,m,order;bool terminal;};
vector<Task> worklist;
#ifdef KEEP_ENTRIES
vector<Task> edges123;
#endif
vector<Board> delta,values;
vector<int> limit,reach,hi;
unordered_map<Key,int,Hash> known;
int incoming,extparents,cut;
map<string,pair<string,int>> replaceMove;
map<string,pair<int,int>> newMoves;
void applyUnified(const string&u,int&m,int&lim){
 auto it=replaceMove.find(u);if(it==replaceMove.end())return;
 auto [s,t]=it->second;int b=-1,d=0;
 if(s.substr(0,4)=="game"){
  int k=ix.at(stoi(s.substr(5))),w=z(s.substr(s.find_last_of('-')+1));b=delta[k][w]?delta[k][w]-1:book.page(g[k].id).move[w];d=values[k][w];
  require(delta[k][w]||!book.page(g[k].id).link[w]);
 }else tie(b,d)=newMoves.at(s);
 int j=0;while(j<225&&transform(t,j)!=b)j++;
 require(j<225&&d<=lim);m=j;lim=d;
}
void addTask(Board p,int id,int w,int m,int d,int lim,int goal,int order=0){
 require(!p[w]&&!p[m]&&m!=w&&d<=lim&&lim<=33);
 p[w]=8;require(!won(p,w));p[m]=1;incoming++;
#ifdef KEEP_ENTRIES
 edges123.push_back({p,d,lim,goal,id,w,m,order,won(p,m)});
#endif
 auto r=known.emplace(canonical(p),worklist.size());
 if(r.second)worklist.push_back({p,d,lim,goal,id,w,m,order,won(p,m)});
 else{auto&j=worklist.at(r.first->second);require(j.d==d);j.limit=min(j.limit,lim);j.goal=min(j.goal,goal);}
}
int walk(Ext&a,Board p,int w,int d,int id,string pre,int goal,bool emit){
 int m=a.m,v=a.cap;string addr=pre+pt(w);require(!p[w]&&!p[m]&&m!=w);
 if(emit)applyUnified(addr,m,v);
 if(a.next.empty()){
  require(v>=d&&v<=25);
  if(emit)addTask(p,id,w,m,d,v,goal,a.order);
  else newMoves[addr]={m,v};
 }else{
  require(int(a.next.size())==225-d);p[w]=8;p[m]=1;require(!won(p,w)&&!won(p,m));
  v=0;for(auto&[j,c]:a.next)v=max(v,walk(c,p,j,d+2,id,addr+pt(m),goal,emit));
  if(emit){p[w]=p[m]=0;extparents++;addTask(p,id,w,m,d,v,goal,-1);}
 }return v;
}
void loadTrial(){
 auto base=read("v87.csv");vector<int> tmp;inspect({},tmp);
 delta.resize(g.size());values.resize(g.size());hi.resize(g.size());limit.assign(g.size(),33);reach.resize(g.size());reach[0]=1;
 ifstream f("map/v122/delta.dat",ios::binary);require(f);
 while(f.peek()!=EOF){
  int id;require(f.read((char*)&id,4));int w=f.get(),m=f.get(),d=f.get(),k=ix.at(id);
  require(k>0&&w>=0&&w<225&&m>=0&&m<225&&w!=m&&!g[k].pos[w]&&!g[k].pos[m]);
  require(!delta[k][w]&&d>=g[k].d+2&&d<=g[k].d+14&&d%2);
  delta[k][w]=m+1;values[k][w]=d;
 }
 for(int deep:{0,1}){
  ifstream input(deep?"map/v122/corner_deep.csv":"map/v122/corner_new.csv");string line;require(getline(input,line));
  while(getline(input,line)){
   auto x=split(line);int k=ix.at(stoi(x[0]));
   string seq=deep?x[1]:x[1]+x[2]+x[3]+x[4];char*p=seq.data();Ext*node=nullptr;
   while(*p){int w=tactics::coord(p),m=tactics::coord(p);node=node?&node->next[w]:&extra[{k,w}];require(node->m==-1||node->m==m);node->m=m;}
   require(node&&!node->cap);node->cap=stoi(x[x.size()-2]);node->order=stoi(x.back());
  }
 }
 for(auto&[key,a]:extra){
  auto[k,w]=key;auto&u=g[k];values[k][w]=walk(a,u.pos,w,u.d+2,u.id,"ext-"+to_string(u.id)+"-",25,false);delta[k][w]=a.m+1;
 }
 for(int k=int(g.size())-1;k>=0;k--){
  auto p=book.page(g[k].id);
  for(int w=0;w<225;w++)if(p.cap[w]){
   if(!delta[k][w])values[k][w]=p.link[w]?hi.at(ix.at(p.link[w]/8)):p.cap[w];
   int d=values[k][w];require(d>=g[k].d+2&&d<=p.cap[w]&&d%2);hi[k]=max(hi[k],d);
  }
 }
 ifstream uni("map/v122/unified.csv");string line;require(getline(uni,line));
 while(getline(uni,line)){auto a=split(line);if(stoi(a[7]))replaceMove[a[0]]={a[3],stoi(a[6])};}
 require(replaceMove.size()==5);
 for(auto&[addr,v]:replaceMove)if(addr.substr(0,4)=="game"){
  int k=ix.at(stoi(addr.substr(5))),w=z(addr.substr(addr.find_last_of('-')+1)),m=0,d=values[k][w];
  applyUnified(addr,m,d);delta[k][w]=m+1;values[k][w]=d;
 }
 known.reserve(700000);
 for(int k=0;k<int(g.size());k++)if(reach[k]){
  auto&u=g[k];auto p=book.page(u.id);
  for(int w=0;w<225;w++)if(p.cap[w]){
   int goal=k?limit[k]:base[0].cap[w];
   if(delta[k][w]){
    auto it=extra.find({k,w});
    if(it!=extra.end())walk(it->second,u.pos,w,u.d+2,u.id,"ext-"+to_string(u.id)+"-",goal,true);
    else addTask(u.pos,u.id,w,delta[k][w]-1,u.d+2,values[k][w],goal);
   }else if(int l=p.link[w]){int j=ix.at(l/8);reach[j]=1;limit[j]=min(limit[j],goal);}
  }
 }else cut++;
 int terminal=0,late=0;for(auto&a:worklist){terminal+=a.terminal;late+=a.limit>a.goal;}
 printf("pruned=%d added_parents=%d entries=%d independent=%zu terminal=%d above_white2=%d\n",cut,extparents,incoming,worklist.size(),terminal,late);
}

