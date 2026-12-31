#include "plan.hpp"
int main(){
 start130();
 auto assess=[&](int id,string label){
  int k=seen[id];auto&r=rows[k];int hi=r.high;
  printf("origin=%s id=%d ply=%d cap=%d ",label.c_str(),id,all[k].ply,hi);
  for(int limit=hi-2;limit>=max(hi-8,17);limit-=2){
   set<int> seen130;vector<int> q{k};int finals=0,first=0;
   for(int j=0;j<q.size();j++)if(seen130.insert(q[j]).second){
    auto&p=rows[q[j]];for(int w=0;w<225;w++)if(p.cap[w]>limit){
     first+=!j;if(int link=p.link[w])q.push_back(seen.at(link/8));else finals++;
    }
   }
   printf("target=%d children=%d pages=%zu leaves=%d ",limit,first,seen130.size(),finals);
  }puts("");
 };
 for(string label:{"h4","e5","f5","h6","g5","f6","g6","h5","h7"})assess(rows[0].link[z(label)]/8,label);
 for(auto [id,w]:vector<pair<int,string>>{{424,"h7"},{997,"i8"}})assess(rows[seen[id]].link[z(w)]/8,w);
}
