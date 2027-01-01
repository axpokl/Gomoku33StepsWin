#include "../v136/tasks.hpp"
#include "../v135/original_lines.hpp"
#include <array>
// Three-valued proof search. A white witness needs one reply. A refutation
// on Black's turn must account for every legal black move.
enum Result { Blocked=-1,Undecided137=0,Mate=1 };
struct Solved137{int result,move;};
struct FiveLines {
 vector<array<int,5>> lines;
 vector<int> touch[225];
 FiveLines(){
  for(int i=0;i<225;i++)for(auto [x,y]:{pair<int,int>{1,0},{0,1},{1,1},{-1,1}}){
   int t=i%15+x*4,v=i/15+y*4;if(t<0||t>14||v>14)continue;
   array<int,5>a{};for(int m=0;m<5;m++){a[m]=i+(15*y+x)*m;touch[a[m]].push_back(lines.size());}
   lines.push_back(a);
  }
  require(lines.size()==572);
 }
} table137;
struct Defense137{
 Board b{};
 int nodes=0,maxNodes=0,pref=-1;
 array<int,572> black{},white{};
 void put(int x,int col){
  require((col>0&&!b[x])||(col<0&&b[x]==-col));
  b[x]+=col;
  for(int l:table137.touch[x])(abs(col)==1?black[l]:white[l])+=col>0?1:-1;
 }
 void set(const Board&v){for(int x=0;x<225;x++)if(v[x])put(x,v[x]);}
 bool finish(int x,int col){
  for(int l:table137.touch[x])if((col==1?black[l]:white[l])==5)return true;
  return false;
 }
 // Record at most two distinct winning points for either color.
 pair<int,int> threat(int col){
  int first=-1;
  auto&us=col==1?black:white;auto&them=col==1?white:black;
  for(int i=0;i<572;i++)if(us[i]==4&&them[i]==0){
   for(int m:table137.lines[i])if(!b[m]){
    if(first<0)first=m;else if(first!=m)return {first,m};
   }
  }
  return {first,-1};
 }
 vector<int> rankMoves(int rem,bool defense){
  int score[225]{};
  for(int i=0;i<572;i++){
   int p=black[i],u=white[i];
   if((p&&u)||(!p&&!u))continue;
   int v=(p?p==4?100000:p==3?7000:p==2?100:1:u==4?120000:u==3?6000:u==2?80:1);
   for(int m:table137.lines[i])if(!b[m])score[m]+=v;
  }
  if(defense&&pref>=0&&!b[pref])score[pref]+=200000;
  vector<int> order;
  for(int k=0;k<225;k++)if(!b[k])order.push_back(k);
  sort(order.begin(),order.end(),[&](int i,int j){return score[i]==score[j]?i<j:score[i]>score[j];});
  return order;
 }
 Solved137 solve(int r,bool defend,int depth){
  if(++nodes>maxNodes)return {Undecided137,-1};
  if(!r)return {Blocked,-1};
  auto t=threat(1),u=threat(8);
  if(defend){
   if(u.first>=0)return {Blocked,u.first};
   if(t.second>=0)return {Mate,t.first};
   if(r==2){
    if(t.first>=0)return {Blocked,t.first};
    for(int w=0;w<225;w++)if(!b[w])return {Blocked,w};
   }
  }else{
   if(t.first>=0)return {Mate,t.first};
   if(r==1||u.second>=0)return {Blocked,-1};
  }
  int forced=defend?t.first:u.first;
  vector<int> moves=forced<0?rankMoves(r,defend):vector<int>{forced};
  bool unsure=false;int tries=0;
  for(int x:moves){
   if(nodes>=maxNodes)return {Undecided137,-1};
   // At wide white nodes the subset can prove failure, never success.
   if(defend&&r>4&&tries++>=(depth?4:12)){unsure=true;break;}
   int color=defend?8:1;
   put(x,color);
   auto y=solve(r-1,!defend,depth+1);
   put(x,-color);
   if((defend&&y.result==Blocked)||(!defend&&y.result==Mate))return {y.result,x};
   if(y.result==Undecided137)unsure=true;
  }
  if(unsure)return {Undecided137,-1};
  return {defend?Mate:Blocked,-1};
 }
};
int main(){
 init129();tactics::init();cert::init();seed136();auto snapshot=read("v90_variant_wl_v88_reselected_v90_base.csv");
 map<pair<int,int>,int> raised,links,prior;
 string s;
 for(string file:{"ancestors","links"}){
  ifstream in("map/audit/v94_"+file+".csv");require(getline(in,s));
  while(getline(in,s)){
   auto c=split(s);if(c[0]!="0")continue;
   auto key=make_pair(stoi(c[1]),z(c[2]));int k=file=="links"?6:7;
   auto&a=snapshot.at(key.first);if(a.move[key.second]!=z(c[3])||a.cap[key.second]!=stoi(c[k])){static int bad=0;if(++bad<=5)cerr<<s<<" base="<<pt(a.move[key.second])<<","<<int(a.cap[key.second])<<endl;}
   require(a.move[key.second]==z(c[3]));prior[key]=stoi(c[k]);(k==6?links:raised)[key]=stoi(c[k+1]);
  }
 }
 map<Board,int> index;for(int i=0;i<base.size();i++)index[base[i].pos]=i;
 map<int,vector<string>> bounds;
 ifstream pf("map/v137/proof_bounds.csv");require(getline(pf,s));
 while(getline(pf,s)){auto c=split(s);bounds[stoi(c[0])]=c;}
 ifstream in("map/v136/pending.csv");require(getline(in,s));
 ofstream out("map/v137/v94_trace.csv");
 out<<"task,parent,local_white,local_black,v90,v94,inherited,change,first_raise,leaf_ply,v90_leaf,previous_link,previous_cap,alternative,path\n";
 ofstream layers("map/v137/history_edges.csv");layers<<"task,ply,parent,real_white,real_black,local_white,local_black,v90,delta_new,link,delta_old\n";int n=0,seen94=0,affected=0;
 while(getline(in,s)){
  auto c=split(s);int id=stoi(c[0]);auto [i,w,lim]=gaps135.at(id-1);
  auto pts=split(c[6],' ');Board b{};int first=0,last=0,prev=0,pcap=0;
  for(int d=0;d<pts.size();d++){
   int m=z(pts[d]);require(!b[m]);b[m]=d%2?8:1;require(!won(b,m));
   if(d%2||d+2>=pts.size())continue;
   int x=z(pts[d+1]),y=z(pts[d+2]);
   int r=-1,u=-1;
   for(int t=0;t<8;t++){
    Board p{};for(int k=0;k<225;k++)p[transform(t,k)]=b[k];
    auto it=index.find(p);if(it==index.end())continue;
    int a=it->second,f=transform(t,x);
    if(base[a].move[f]!=transform(t,y))continue;
    if(d+3==pts.size()&&(a!=i||f!=w))continue;
    r=a;u=f;break;
   }
   if(r<0)continue;
   auto key=make_pair(r,u);
   auto&node=snapshot[r];
   int recorded=raised.count(key)?raised[key]:links.count(key)?links[key]:0;
   layers<<id<<","<<d+3<<","<<r<<","<<pt(x)<<","<<pt(y)<<","<<pt(u)<<","<<pt(node.move[u])<<","<<int(node.cap[u])<<","<<recorded<<","<<(node.link[u]?node.link[u]/8:0)<<","<<(prior.count(key)?prior[key]:0)<<"\n";
   if(!first&&recorded&&recorded>prior.at(key))first=d+3;
   if(d+3<pts.size()){prev=r;pcap=snapshot[r].cap[u];}
   else last=base[r].cap[u];
  }
  require(last&&last==base[i].cap[w]&&lim==stoi(c[4]));
  auto key=make_pair(i,w);int original=snapshot[i].cap[w];int v94=links.count(key)?links[key]:original;
  string alt="";
  if(bounds.count(id)&&bounds[id][6]=="1"){
   b[z(pts.back())]=0;Defense137 engine;engine.set(b);engine.maxNodes=500000;
   auto sol=engine.solve(lim+1-pts.size(),false,0);
   require(sol.result==Mate);alt=pt(sol.move);
  }
  out<<id<<","<<i<<","<<pt(w)<<","<<pt(base[i].move[w])<<","<<original<<","<<v94<<","<<lim<<","<<(links.count(key)?"link":"base")<<","<<first<<","<<pts.size()<<","<<pts.back()<<","<<prev<<","<<pcap<<","<<alt<<","<<c[6]<<"\n";
  n++;seen94+=v94>original;affected+=first!=0;
 }
 printf("tasks=%d v94_longer=%d changed_path=%d\n",n,seen94,affected);require(n==4968);
}



