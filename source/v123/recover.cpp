// Test the remaining v87 routes without relaxing a single white2 target.
// This is a separate search queue and never edits a published proof.
#ifndef RECOVERY_LIB
#include "trial.hpp"
#endif
const string resultsDir=dest+"routes_";
void recover(){
 auto a=read("v87.csv");vector<int> budgets(a.size(),34);budgets[0]=33;
 for(int ply=1;ply<=31;ply+=2)for(int i=0;i<int(a.size());i++)if(a[i].ply==ply){
  require(budgets[i]<=33);
  for(int w=0;w<225;w++)if(int l=a[i].link[w]){
   int j=l/8;require(a.at(j).ply==ply+2);budgets[j]=min(budgets[j],i?budgets[i]:int(a[0].cap[w]));
  }
 }
 ifstream f("map/v122/remaining.csv");string line;require(getline(f,line));
 ofstream out(dest+"routes.csv");out<<"parent,white,black,old_limit,white2_limit,task\n";
 while(getline(f,line)){
  auto c=split(line);int i=stoi(c[0]),w=z(c[2]),m=z(c[3]),d=stoi(c[1]),prev=stoi(c[4]);
  auto&u=a.at(i);int lim=i?budgets[i]:prev;
  require(!u.link[w]&&u.cap[w]==prev&&u.move[w]==m&&prev<=lim&&d==u.ply+2);
  addTask(u.pos,i,w,m,d,lim,lim);auto b=u.pos;b[w]=8;b[m]=1;
  out<<i<<","<<pt(w)<<","<<pt(m)<<","<<prev<<","<<lim<<","<<known.at(canonical(b))<<"\n";
 }
 require(incoming==15651&&out);
 printf("old_entries=%d strict_white2_searches=%zu\n",incoming,worklist.size());
}
#define ROUTES_CHECK
#include "rapfi.cpp"

