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
 ifstream f(dest136+"raw_recheck.csv");string s;require(getline(f,s));
 ofstream report(dest136+"extra_four.csv");
 report<<"task,path,deadline,reply,checked\n";
 while(getline(f,s)){
  auto c=split(s);
  if(stoi(c[4])||stoi(c[3])-stoi(c[2])!=4)continue;
  auto b=decode130(c[9]);auto pts=split(c[9],' ');int x=z(pts.back());
  require(!won(b,x));b[x]=0;
  int w=stopFour(b,x);
  report<<c[0]<<","<<c[9]<<","<<c[3]<<","<<(w<0?"":pt(w))<<","<<(w>=0)<<"\n";
  printf("task=%s block=%s\n",c[0].c_str(),w<0?"open":pt(w).c_str());
 }
 require(report);
}
