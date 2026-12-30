#include "../v123/trial.hpp"
const string resultsDir="map/v129/worst_";
void recover(){
 ifstream f("map/v129/priorities.csv");string line;require(getline(f,line));
 while(getline(f,line)){
  auto c=split(line);int src=stoi(c[0]),gap=stoi(c[5]),d=stoi(c[2])+1,lim=stoi(c[3]);if(gap<16)break;
  if(c[14]!="deeper_required")continue;
  auto s=split(c[6],' ');Board b{};int n=0;
  for(int j=0;j+1<s.size();j++)b[z(s[j])]=j%2?8:1;
  int w=z(s.back());require(w>=0&&w<225);
  for(int m=0;m<225;m++)if(!b[m]&&m!=w){
   addTask(b,src,w,m,d,lim,lim);
  }
 }
}
#define ROUTES_CHECK
#include "../v123/rapfi.cpp"
