#include "../v123/trial.hpp"
const string resultsDir="map/v129/deep_";
void recover(){
 ifstream f("map/v129/priorities.csv");string line;require(getline(f,line));
 while(getline(f,line)){
  auto c=split(line);int src=stoi(c[0]),gap=stoi(c[5]),d=stoi(c[2])+1,lim=stoi(c[3]);if(gap<14)break;
  if(c[14]!="deeper_required")continue;
  auto s=split(c[6],' ');Board b{};int n=0;
  for(int j=0;j+1<s.size();j++)b[z(s[j])]=j%2?8:1;
  int w=z(s.back());require(w>=0&&w<225);
  for(int m=0;m<225;m++)if(!b[m]&&m!=w){
   int score=0;
   for(int st:{1,14,15,16})for(int t=0;t<5;t++){
    int hits=0;
    for(int k=-t;k<5-t;k++){
     int x=m+k*st;if(x<0||x>=225||abs(x%15-m%15)>abs(k)||b[x]==8||x==w){hits=-1;break;}
     hits+=b[x]==1;
    }
    if(hits>=2)score++;
   }
   if(score||(w==z(c[8])&&m==z(c[9]))||(src==10729&&m==z("k8")))addTask(b,src,w,m,d,lim,lim);
  }
 }
}
#define ROUTES_CHECK
#include "../v123/rapfi.cpp"
