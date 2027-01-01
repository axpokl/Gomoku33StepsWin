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
 ifstream f(dest136+"retreat.csv");string line;require(getline(f,line));
 set<string> roots;
 while(getline(f,line))roots.insert(split(line).at(4));
 ofstream allMoves(dest136+"black15.csv"),witness(dest136+"new15.csv");
 allMoves<<"path14,black15,white16,pass,was_original\n";
 witness<<"path15,white16,black17,white18,black19,total\n";
 for(string path:roots){
  auto p=split(path,' ');require(p.size()==15);
  string prefix=path.substr(0,path.find_last_of(' '));int last=z(p.back());
  vector<string> lines(225),continuations(225);
  parallel129(0,225,[&](int m,tactics::Engine&,int){
   Board b=decode130(prefix);if(b[m])return;
   b[m]=1;int block=-1;
   vector<int> order;
   for(string key:{"l8","g3","h7","f9","i5","h10","l7","k8","f6","i10","j7","g6","h6","j10","f4","h5","g5"})order.push_back(z(key));
   for(int i=0;i<225;i++)order.push_back(i);
   string best=prefix+" "+pt(m),record;
   bool tried[225]{};int count=0;
   if(!won(b,m))for(int w:order){
    if(b[w]||tried[w])continue;
    tried[w]=true;b[w]=8;count++;
    int chosen=-1;vector<pair<int,int>> routes;
    if(!won(b,w)){
     vector<int> moves=winningCells(b,1);
     if(moves.empty())for(int j=0;j<225;j++)if(!b[j])moves.push_back(j);
     for(int j:moves){
      if(stopFour(b,j)<0){chosen=j;break;}
     }
    }
    if(chosen<0){block=w;b[w]=0;break;}
    b[chosen]=1;
    if(won(b,chosen))record+=best+","+pt(w)+","+pt(chosen)+",,,17\n";
    else{
     for(int y=0;y<225;y++)if(!b[y]){
      b[y]=8;require(!won(b,y));
      int attack=-1;
      for(int x=0;x<225;x++)if(!b[x]&&finishInTwo(b,x)){attack=x;break;}
      require(attack>=0);
      b[y]=0;
      record+=best+","+pt(w)+","+pt(chosen)+","+pt(y)+","+pt(attack)+",21\n";
     }
    }
    b[chosen]=b[w]=0;
   }
   require(block>=0||count==210||won(b,m));
   lines[m]=prefix+","+pt(m)+","+(block<0?"":pt(block))+","+to_string(block<0)+","+to_string(m==last)+"\n";
   if(block<0)continuations[m]=move(record);
  },10);
  int checked=0,ok=0;
  for(int j=0;j<225;j++)if(!lines[j].empty()){
   allMoves<<lines[j];checked++;
   if(!continuations[j].empty()){witness<<continuations[j];ok++;}
  }
  require(checked==211&&allMoves&&witness);
  printf("prefix=%s black15_tested=%d complete=%d\n",prefix.c_str(),checked,ok);
 }
}
