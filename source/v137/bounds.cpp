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
 setbuf(stdout,nullptr);init129();tactics::init();cert::init();seed136();readWl();
 vector<vector<string>> jobs;string s;
 ifstream in("map/v137/unconfirmed.csv");require(getline(in,s));
 while(getline(in,s))jobs.push_back(split(s));
 require(jobs.size()==712);
 map<int,int> hint;
 for(auto file:{"two_ply","extra_two","six_ply","extra_six","extra_four"}){
  ifstream f(dest136+file+string(".csv"));require(getline(f,s));
  while(getline(f,s)){
   auto c=split(s);int id=stoi(c[0]);if(id<0)continue;
   auto cell=string(file).find("two")!=string::npos?c[4]:c[3];
   if(!cell.empty())hint[id]=z(cell);
  }
 }
 require(hint.size()==444);
 ofstream out("map/v137/proof_bounds.csv");
 out<<"task,ply,target,remaining,white_reply,after_black,after_white,black_wl_cap,black_row,white_wl_cap,white_row,fixed_nodes,all_nodes,path\n";
 int processed=0,denied=0,prior=0,original=0;
 parallel129(0,jobs.size(),[&](int j,tactics::Engine&,int){
  auto c=jobs[j];int id=stoi(c[0]),d=stoi(c[3]),cap=stoi(c[1]),left=cap-d;
  auto [i,w,lim]=gaps135.at(id-1);auto&v=base[i];auto b=decode130(c[2]);auto pts=split(c[2],' ');
  int m=z(pts.back());Board expected=v.pos;expected[w]=8;expected[v.move[w]]=1;
  require(cap==lim&&canonical(expected)==canonical(b)&&!won(b,m)&&d==pts.size());
  auto black=target(b);Defense137 core;core.set(b);
  if(hint.count(id))core.pref=hint.at(id);
  core.maxNodes=left<=6?300000:left<=10?150000:18000;
  auto fixed=core.solve(left,true,0);int effort=core.nodes;
  require(core.b==b);
  if(hint.count(id))require(fixed.result==Blocked);
  if(fixed.result==Blocked)require(fixed.move>=0&&!b[fixed.move]);
  b[m]=0;core.put(m,-1);auto white=target(b);
  core.pref=-1;core.nodes=0;core.maxNodes=left<=2?200000:left<=6?140000:18000;
  auto parent=fixed.result==Blocked?core.solve(left+1,false,0):Solved137{Undecided137,-1};
  require(core.b==b);
  lock_guard<mutex> lock(gate);
  denied+=fixed.result==Blocked;prior+=parent.result==Blocked;
  original+=fixed.result==Blocked&&black.cap&&black.cap<=cap;
  out<<id<<","<<d<<","<<cap<<","<<left<<","<<(fixed.move<0?"":pt(fixed.move))<<","<<fixed.result<<","<<parent.result<<","<<black.cap<<","<<(black.cap?black.id:0)<<","<<white.cap<<","<<(white.cap?white.id:0)<<","<<effort<<","<<core.nodes<<","<<c[2]<<"\n";
  if(++processed%100==0||processed==jobs.size()){
   out.flush();require(out);
   printf("tested=%d fixed_refuted=%d before_black_refuted=%d direct_source=%d\n",processed,denied,prior,original);
  }
 },6);
}
