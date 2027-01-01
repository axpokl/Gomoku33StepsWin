#include "tasks.hpp"
#include <set>
#include <map>
// Black has just moved. All wins here are on real five-in-a-row, no pass move.
// Ignoring a future white stone gives a superset of potential black threats.
vector<int> winningCells(Board&b,int color){
 vector<int> result;
 for(int k=0;k<225;k++)if(!b[k]){
  b[k]=color;if(won(b,k))result.push_back(k);b[k]=0;
 }
 return result;
}
bool finishInTwo(Board&b,int m){
 require(!b[m]);b[m]=1;
 bool ok=won(b,m)||(winningCells(b,1).size()>=2&&winningCells(b,8).empty());
 b[m]=0;return ok;
}
int stopFour(Board&b,int m){
 b[m]=1;
 if(won(b,m)){b[m]=0;return -1;}
 auto white=winningCells(b,8);
 if(!white.empty()){b[m]=0;return white[0];}
 auto immediate=winningCells(b,1);
 if(immediate.size()>1){b[m]=0;return -1;}
 // A unique immediate threat forces one reply. Otherwise use the empty
 // defense only to shortlist the moves that could possibly create two wins.
 vector<int> possible;
 if(immediate.empty()){
  for(int x=0;x<225;x++)if(!b[x]&&finishInTwo(b,x))possible.push_back(x);
 }else for(int x=0;x<225;x++)if(!b[x])possible.push_back(x);
 int block=-1;
 for(int w=0;w<225;w++)if(!b[w]&&(immediate.empty()||w==immediate.front())){
  b[w]=8;bool win=false;
  for(int x:possible)if(x!=w&&finishInTwo(b,x)){win=true;break;}
  b[w]=0;
  if(!win){block=w;break;}
 }
 b[m]=0;return block;
}
int main(){
 init129();tactics::init();cert::init();
 vector<pair<int,string>> cases;
 ifstream groups(dest136+"retreat.csv");string line;require(getline(groups,line));
 set<string> roots;
 while(getline(groups,line))roots.insert(split(line).at(4));
 for(auto&path:roots)cases.emplace_back(-1,path);
 ifstream file(dest136+"retry_roots.csv");require(getline(file,line));
 while(getline(file,line)){
  auto a=split(line);
  if(!stoi(a[4])&&stoi(a[3])-stoi(a[2])==6)cases.emplace_back(stoi(a[0]),a[9]);
 }
 ofstream stats(dest136+"six_ply.csv"),def(dest136+"defense_17.csv");
 stats<<"task,path,deadline,white16,black17_tried,refuted\n";
 def<<"black15_path,white16,black17,white18\n";
 int n=0,failed=0;
 parallel129(0,cases.size(),[&](int i,tactics::Engine&,int){
  auto [task,path]=cases.at(i);Board b=decode130(path);auto c=split(path,' ');
  int ply=c.size();require(!won(b,z(c.back())));
  auto threats=winningCells(b,1);auto white=winningCells(b,8);
  vector<int> order=white;
  for(int w:threats)order.push_back(w);
  for(auto s:{"l8","g3","g5","h7","g10","e7","h10","f9","i8"})order.push_back(z(s));
  for(int w=0;w<225;w++)if(!b[w])order.push_back(w);
  bool tried[225]{};int stopping=-1;
  string witness;
  for(int w:order){
   if(b[w]||tried[w])continue;
   tried[w]=true;b[w]=8;bool possible=false;
   if(!won(b,w)){
    if(any_of(threats.begin(),threats.end(),[&](int x){return x!=w;}))possible=true;
    else{
     string rows;
     for(int m=0;m<225;m++)if(!b[m]){
      int defense=stopFour(b,m);
      if(defense<0){possible=true;break;}
      if(task<0)rows+=path+","+pt(w)+","+pt(m)+","+pt(defense)+"\n";
     }
     if(!possible)witness=move(rows);
    }
   }
   b[w]=0;
   if(!possible){stopping=w;break;}
  }
  lock_guard<mutex> lock(gate);
  stats<<task<<","<<path<<","<<ply+6<<","<<(stopping<0?"":pt(stopping))<<","<<(stopping<0?0:224-ply)<<","<<(stopping>=0)<<"\n";
  if(task<0)def<<witness;
  failed+=stopping>=0;n++;
  if(n%50==0||n==cases.size()){
   stats.flush();def.flush();require(stats&&def);
   printf("six_ply_examined=%d counterexamples=%d\n",n,failed);
  }
 },8);
}
