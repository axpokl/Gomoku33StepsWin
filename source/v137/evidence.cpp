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
 init129();tactics::init();cert::init();seed136();
 string common="h8 g7 i7 i8 g9 f10 j8 k9 j6 k5 k7";
 ofstream out("map/v137/rollback.csv");
 out<<"parent,ply,deadline,white_route,black,white_refutation,nodes\n";
 for(auto [i,suffix]:vector<pair<int,string>>{{1721," j9 i9 l6"},{1720," j9 i9 h10"},{1719," j7 h6 g10"},{1719," j7 h6 h9"},{1719," j7 h6 k6"},{1719," j7 h6 l5"}}){
  auto path=common+suffix;auto b=decode130(path);auto pts=split(path,' ');auto pos=b;
  pos[z(pts.back())]=0;int parent=-1;for(int k=0;k<base.size();k++)if(base[k].ply==13&&canonical(base[k].pos)==canonical(pos)){parent=k;break;}require(parent>=0);i=parent;
  int n=0;
  for(int m=0;m<225;m++)if(!b[m]){
   b[m]=1;require(!won(b,m));
   Defense137 d;d.set(b);d.maxNodes=15000000;
   auto answer=d.solve(6,true,0);require(answer.result==Blocked&&answer.move>=0&&!b[answer.move]);
   out<<i<<",15,21,"<<path<<","<<pt(m)<<","<<pt(answer.move)<<","<<d.nodes<<"\n";
   b[m]=0;n++;
  }
  require(n==211);out.flush();printf("parent=%d white=%s rejected=%d\n",i,pts.back().c_str(),n);
 }
}

