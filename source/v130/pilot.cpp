#include "plan.hpp"
int main(){
 start130();auto jobs=goals130();printf("jobs=%zu\n",jobs.size());int ok=0,ct=0,activity=0;
 ofstream out(folder130+"simple.tmp",ios::binary),stats(folder130+"pilot.csv");
 stats<<"source,ply,target,old,cap,path,move,existing,new,missing,points\n";
 for(int a=0;a<jobs.size();a+=96){
  int e=min((int)jobs.size(),a+96);vector<Work130> results(e-a);
  parallel129(a,e,[&](int i,tactics::Engine&q,int){results[i-a]=begin130(jobs[i],q,false);});
  for(int i=a;i<e;i++){
   auto&t=jobs[i];auto&u=results[i-a];
   stats<<t.src<<","<<t.d<<","<<t.target<<","<<t.prior<<","<<t.lim<<","<<t.path<<","<<pt(t.m)<<","<<u.reuse<<","<<u.edges.size()<<","<<u.missing.size()<<",";
   for(int x:u.missing)stats<<(x<0?"?":pt(x));stats<<"\n";
   if(u.missing.empty()){u.edges.push_back(first130(t,u));save130(out,t.src,u.edges);ok++;ct+=u.edges.size();}
   else if(u.missing.size()<=3)activity++;
  }
  printf("done=%d ready=%d close=%d edges=%d\n",e,ok,activity,ct);stats.flush();out.flush();
 }
}
