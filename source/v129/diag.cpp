#include "base.hpp"
int main(){
 readRows("final");openCompact(book);applyPublished(book);
 for(auto [id,w]:vector<pair<int,int>>{{261972,115},{981,173},{133135,z("h7")}}){
  int i=seen[id];auto v=all[i];int m=rows[i].m[w],cap=rows[i].cap[w];auto old=book.page(id);
  printf("page=%d white=%s m=%s cap=%d prior=%d link=%d frame=%d\n",id,pt(w).c_str(),pt(m).c_str(),cap,old.cap[w],old.link[w]/8,old.link[w]%8);
  Board b=v.b;b[w]=8;b[m]=1;for(int x=0;x<225;x++)if(b[x])printf("%c%s ",b[x]==1?'B':'W',pt(x).c_str());puts("");
  parallel129(0,8,[&](int t,tactics::Engine&q,int){
   for(int x=0;x<225;x++)if(b[x])q.update(rot[t][x],b[x]);
   int best=1000000,order=-1,peak=0;int d=v.ply+2;
   for(int ord=0;ord<256;ord++){
    q.order=ord;int l=q.solve(cap-d,30000);if(l<0||q.nodes>=best)continue;
    best=q.nodes;order=ord;peak=l;
   }
   printf("frame=%d bestnodes=%d order=%d len=%d\n",t,best,order,peak);
  },8);
 }
}
