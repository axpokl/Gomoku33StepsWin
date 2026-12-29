#include "../v123/trial.hpp"
const string resultsDir="map/v124close/extra_";
void recover(){
 ifstream f(resultsDir+"ai.csv");string line;require(getline(f,line));
 while(getline(f,line)){
  auto c=split(line);int id=stoi(c[0]),w=z(c[1]),m=z(c[2]),d=stoi(c[3]),lim=stoi(c[4]);
  Board b{};for(int j:{5,6}){
   char*u=c[j].data();while(*u){int v=tactics::coord(u);require(!b[v]);b[v]=j==5?1:8;}
  }
  require(b[w]==8&&b[m]==1&&!won(b,w)&&!won(b,m));b[w]=b[m]=0;
  addTask(b,id,w,m,d,lim,lim);
 }
 printf("extra_decisions=%d unique=%zu\n",incoming,worklist.size());
}
#define ROUTES_CHECK
#include "../v123/rapfi.cpp"
