// Verify the fixed black moves of the recovery queue. No score is a proof.
#include "tactics.hpp"
#define RECOVERY_LIB
#define main routes_main
#include "recover.cpp"
#undef main
int main(){
 tactics::init();cert::init();recover();result.resize(worklist.size());require(!readResults());
 vector<Hit> hits(worklist.size());atomic<int> current{0};
 auto execute=[&]{
  auto ptr=make_unique<tactics::Engine>();auto&q=*ptr;
  for(;;){
   int i=current++;if(i>=int(worklist.size()))return;
   auto&t=worklist[i];fill(q,t.pos,1);
   hits[i]=testWin(q,t.d,t.limit,0,true);
   fill(q,t.pos,-1);
  }
 };
 vector<thread> ts;for(int i=0;i<14;i++)ts.emplace_back(execute);for(auto&t:ts)t.join();
 ofstream out(dest+"routes_vct.csv");
 out<<"task,parent,white,black,ply,limit,rapfi_total,vct_total,type,nodes,us,order,reason\n";
 int n[4]{},maxus=0,maxnodes=0,within12=0;
 for(int i=0;i<int(hits.size());i++){
  auto&t=worklist[i];auto&h=hits[i];n[h.kind]++;maxus=max(maxus,h.us);maxnodes=max(maxnodes,h.nodes);
  require(result[i].total&&result[i].total<=t.limit);
  within12+=result[i].total<=t.d+12;
  out<<i<<","<<t.id<<","<<pt(t.w)<<","<<pt(t.m)<<","<<t.d<<","<<t.limit<<","<<result[i].total<<","<<h.total<<","<<h.kind<<","<<h.nodes<<","<<h.us<<","<<h.order<<","<<(h.total?"verified":result[i].total>t.d+12?"long_mate":"no_short_certificate")<<"\n";
 }
 require(out);printf("unique=%zu direct=%zu pending=%d five=%d vcf=%d vct=%d max_us=%d max_nodes=%d rapfi_short=%d\n",hits.size(),hits.size()-n[0],n[0],n[1],n[2],n[3],maxus,maxnodes,within12);
}

