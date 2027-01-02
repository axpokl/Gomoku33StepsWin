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
   // With three plies left, Black needs two distinct winning points after
   // the move and must cover any immediate White win.
   if(r==3){
    int first[225]{};
    for(int i=0;i<572;i++)if(black[i]==3&&!white[i]){
     int a=-1,b=-1;
     for(int x:table137.lines[i])if(!this->b[x]){if(a<0)a=x;else b=x;}
     require(a>=0&&b>=0);
     for(int m:{a,b})if(u.first<0||u.first==m){
      int other=a+b-m+1;
      if(first[m]&&first[m]!=other)return {Mate,m};
      first[m]=other;
     }
    }
    return {Blocked,-1};
   }
  }
  int forced=defend?t.first:u.first;
  vector<int> moves=forced<0?rankMoves(r,defend):vector<int>{forced};
  bool unsure=false;int tries=0;
  for(int x:moves){
   if(nodes>=maxNodes)return {Undecided137,-1};
   // At wide white nodes the subset can prove failure, never success.
   if(defend&&r>4&&tries++>=(depth?18:80)){unsure=true;break;}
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
 setbuf(stdout,nullptr);init129();tactics::init();cert::init();
 vector<vector<string>> jobs;string line;ifstream in("map/v137/proof_bounds.csv");require(getline(in,line));
 while(getline(in,line)){auto c=split(line);if(c[5]=="-1"&&c[6]=="0")jobs.push_back(c);}
 require(jobs.size()==230);
 map<pair<int,int>,vector<string>> prior;
 ifstream pre("map/v140/responses.csv");require(getline(pre,line));while(getline(pre,line)){auto v=split(line);prior[{stoi(v[0]),z(v[1])}]=v;}
 require(prior.size()==48538);
 ofstream out("map/v140/exact2.csv"),trace("map/v140/responses2.csv");
 out<<"task,cap,legal,refuted,unknown,mate,nodes,path\n";
 trace<<"task,black,white,result,nodes\n";
 int done=0,blocked=0;
 parallel129(0,jobs.size(),[&](int j,tactics::Engine&,int){
  auto c=jobs[j];auto b=decode130(c[13]);int m=z(split(c[13],' ').back());require(b[m]==1);b[m]=0;
  Defense137 core;core.set(b);
  int n=0,denied=0,unknown=0,mate=-1,count=0;
  ostringstream tr;
  for(int x=0;x<225;x++)if(!b[x]){
    n++;
    auto row=prior.at({stoi(c[0]),x});
    if(row[3]=="-1"){
     denied++;count+=stoi(row[4]);tr<<row[0]<<","<<row[1]<<","<<row[2]<<",-1,"<<row[4]<<"\n";continue;
    }
    core.nodes=0;core.maxNodes=stoi(c[3])==6?240000:400000;
    core.pref=x==m?z(c[4]):-1;
    core.put(x,1);auto v=core.finish(x,1)?Solved137{Mate,-1}:core.solve(stoi(c[3]),true,0);
    core.put(x,-1);require(core.b==b);
    if(v.result==Blocked){denied++;require(v.move>=0);}
    else if(v.result==Mate)mate=x;
    else unknown++;
    count+=core.nodes;
    tr<<c[0]<<","<<pt(x)<<","<<(v.result==Blocked?pt(v.move):"")<<","<<v.result<<","<<core.nodes<<"\n";
  }
  lock_guard<mutex> lock(gate);
  trace<<tr.str();out<<c[0]<<","<<c[2]<<","<<n<<","<<denied<<","<<unknown<<","<<(mate>=0?pt(mate):"")<<","<<count<<","<<c[13]<<"\n";out.flush();trace.flush();
  blocked+=denied==n;printf("%d refuted=%d\n",++done,blocked);
 },4);
}
