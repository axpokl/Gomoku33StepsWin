#include "farm.hpp"
struct Goal{int id,d,target,old;string path,previous;Choice chosen;int nodes=0;};
int main(){
 setbuf(stdout,nullptr);init129();tactics::init();cert::init();
 ifstream f("map/v129/slower_paths.csv");string line;require(getline(f,line));vector<Goal> jobs;
 while(getline(f,line)){
  auto c=split(line);if(c[1]!="white")continue;
  jobs.push_back({stoi(c[0]),stoi(c[2]),stoi(c[3]),stoi(c[4]),c[7],c[8]});
 }
 printf("white=%zu\n",jobs.size());Farm farm;
 ifstream old(folder130+"survey.csv");int start=0;if(old&&getline(old,line))while(getline(old,line)) {auto c=split(line);require(stoi(c[0])==jobs.at(start++).id);}old.close();ofstream tab(folder130+"survey.csv",ios::app);if(!start)tab<<"source,ply,target,old,path,old_move,new_move,total,budget,depth\n";
 int found=0,met=0;atomic<int> count{0};
 for(int a=start,e;a<jobs.size();a=e){
  int gap=jobs[a].old-jobs[a].target;for(e=a+1;e<a+100&&e<jobs.size()&&jobs[e].old-jobs[e].target==gap;e++);
  parallel129(a,e,[&](int i,tactics::Engine&q,int k){
   auto&j=jobs[i];auto b=decode130(j.path);
   auto look=[&](int goal,int budget,int frame){
    if(j.chosen.total&&j.chosen.total<=goal)return;
    auto c=mate(engines[k],b,j.d,goal,budget,frame);j.nodes+=budget;
    if(!j.chosen.total||(c.total&&c.total<j.chosen.total))j.chosen=c;
   };
   look(j.target,12000,0);
   look(j.target,gap>=12?1200000:gap>=8?220000:gap>=4?70000:30000,1);
   if(gap>=4&&!j.chosen.total){
    if(gap>=8)look(j.target+2,150000,2);
    look(j.old-2,gap>=12?700000:60000,3);
   }
   if(++count%200==0)printf("progress=%d\n",(int)count);
  });
  for(int i=a;i<e;i++){
   auto&j=jobs[i];auto&c=j.chosen;
   found+=c.total>0;met+=c.total>0&&c.total<=j.target;
   tab<<j.id<<","<<j.d<<","<<j.target<<","<<j.old<<","<<j.path<<","<<j.previous<<","<<(c.m<0?"":pt(c.m))<<","<<c.total<<","<<j.nodes<<","<<c.depth<<"\n";
  }
  tab.flush();printf("gap=%d checked=%d found=%d met=%d\n",gap,e,found,met);
 }
}
