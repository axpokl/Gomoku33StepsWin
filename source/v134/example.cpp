#include "../v133/plan.hpp"
#include "../../map/v133/release.hpp"
#include "../../map/v132/release.hpp"
#include "../game/defaults127.hpp"
int main(){
 init129();tactics::init();cert::init();
 openCompactData(book,"map/v133/game.g33p",release133::pages,release133::raw,release133::bytes,release133::hash);
 Book prior;openCompactData(prior,"map/v132/game.g33p",release132::pages,release132::raw,release132::bytes,release132::hash);
 defaults127::view.load("map/v133/view.g33f",release133::pages);
 for(string line:{"h8 h12 g7 f10 h7 g11 e9 f8 f9","h8 h4 g9 f6 h9 g5 e7 f8 f7"}){
  Board b{};int frame=0,id=0,n=0;
  auto path=split(line,' ');
  for(int j=0;j<path.size();j++){
   int w=z(path[j]);b[w]=j%2?8:1;
   if(!(j%2))continue;
   int x=rot[inv129[frame]][w];auto p=book.page(id);
   printf("id=%d w=%s m=%s cap=%d expected=%s link=%d\n",id,pt(w).c_str(),pt(rot[frame][p.move[x]]).c_str(),int(p.cap[x]),path[j+1].c_str(),p.link[x]);
   if(!p.link[x]){id=-1;break;}
   frame=compose[frame][p.link[x]%8];id=p.link[x]/8;
  }
  if(id<0)continue;
  auto p=book.page(id);auto o=prior.page(id);map<int,int> caps,old;
  ofstream out(folder130+"frame_"+path[1]+".csv");out<<"point,before,now,reply,covered\n";
  for(int w=0;w<225;w++)if(p.cap[w]){
   int x=rot[frame][w];require(!b[x]);int m=rot[frame][p.move[w]];
   old[o.cap[w]-9]++;caps[p.cap[w]-9]++;n+=defaults127::view.covered(id,w);
   out<<pt(x)<<","<<o.cap[w]-9<<","<<p.cap[w]-9<<","<<pt(m)<<","<<defaults127::view.covered(id,w)<<endl;
  }
  for(auto[k,v]:old)cout<<k<<"="<<v<<" ";cout<<" -> ";
  for(auto[k,v]:caps)cout<<k<<"="<<v<<" ";cout<<" shared="<<n<<endl;
 }
}