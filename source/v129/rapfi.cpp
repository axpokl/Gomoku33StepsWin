#include "../v123/trial.hpp"
const string resultsDir="map/v129/";
void recover(){
 ifstream f(resultsDir+"candidates.csv");string line;require(getline(f,line));
 ofstream mapping(resultsDir+"mapping.csv");mapping<<"source,task\n";
 while(getline(f,line)){
  auto c=split(line);int w=stoi(c[2]),m=stoi(c[3]),d=stoi(c[4]),lim=stoi(c[5]);Board b{};
  require(c[8].size()==225);for(int x=0;x<225;x++)b[x]=c[8][x]-'0';
  addTask(b,stoi(c[1]),w,m,d,lim,lim);
  b[w]=8;b[m]=1;mapping<<c[0]<<","<<known.at(canonical(b))<<"\n";
 }
 require(mapping&&worklist.size()>0);
}
#define ROUTES_CHECK
#include "../v123/rapfi.cpp"
