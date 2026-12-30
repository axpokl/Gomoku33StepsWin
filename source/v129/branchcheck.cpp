#include "../v123/trial.hpp"
#include "tree.hpp"
const string resultsDir="map/v129/sub_";
void recover(){
 readBranches();
 ifstream f("map/v129/priorities.csv");string line;require(getline(f,line));map<int,string> paths;
 while(getline(f,line)){auto c=split(line);paths[stoi(c[0])]=c[6];}
 ofstream out(resultsDir+"mapping.csv");out<<"trial,page,white,task\n";
 for(auto&[k,g]:subs)for(auto&t:g){
  auto add=[&](Board b,int page,int w,int m,int d,int lim){
   addTask(b,k,w,m,d,lim,lim);b[w]=8;b[m]=1;
   out<<k<<","<<page<<","<<w<<","<<known.at(canonical(b))<<"\n";
  };
  if(t.page==0){
   Board b=t.b;int w=z(split(paths.at(t.src),' ').back());require(b[w]==8&&b[t.m]==1);
   b[t.m]=b[w]=0;add(b,-1,w,t.m,t.d,t.h);
  }
  for(int w=0;w<225;w++)if(t.cap[w])add(t.b,t.page,w,t.reply[w],t.d+2,t.cap[w]);
 }
}
#define ROUTES_CHECK
#include "../v123/rapfi.cpp"
