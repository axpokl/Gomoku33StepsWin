#include "plan.hpp"
#include "../game/defaults127.hpp"
int main(){
 start130();focus126::load();defaults127::view.load("map/v130/view.g33f",release130::pages);
 ofstream out(folder130+"baseline.csv");out<<"path,page,white,black,total,child,frequency,old_mask,shared\n";
 auto show=[&](string path,bool verbose){
  Board b=decode130(path);Ref ref(b);
  if(ref.i<0){printf("absent %s\n",path.c_str());return;}
  int i=ref.i,id=all[i].id;auto p=book.page(id);
  auto it=focus126::original.find(b);int recorded=0,shared=0;
  for(int w=0;w<225;w++)if(!b[w]){
   int x=rot[ref.t][w],m=ref.move(w);bool old=it!=focus126::original.end()&&it->second[w],d=defaults127::view.covered(id,x);
   recorded+=old;shared+=d;
   out<<path<<","<<id<<","<<pt(w)<<","<<pt(m)<<","<<int(ref.cap(w))<<","<<p.link[x]/8<<","<<int(p.freq[p.move[x]])<<","<<old<<","<<d<<"\n";
  }
  if(verbose)printf("%s page=%d original=%d shared=%d\n",path.c_str(),id,recorded,shared);
 };
 show("h8",true);
 for(int i=0;i<225;i++)if(i!=112)show("h8 "+pt(i)+" "+pt(rows[0].m[i]),i==64||i==96||i==52);
 string path="h8 h4 g9 f6 h9 g5 e7 f8 f7 e10";
 Board b{};
 for(auto a:split(path,' ')){
  int w=z(a),ply=count_if(b.begin(),b.end(),[](auto c){return c!=0;});
  if(ply>=1&&ply%2){Ref r(b);if(r.i>=0)printf("ply=%d page=%d w=%s m=%s cap=%d\n",ply+1,all[r.i].id,a.c_str(),pt(r.move(w)).c_str(),r.cap(w));}
  b[w]=ply%2?8:1;
 }
 for(int w=0;w<225;w++)if(b[w]==8){auto u=b;u[w]=0;Ref r(u);if(r.i>=0)printf("last=%s page=%d local=%s move=%s cap=%d\n",pt(w).c_str(),all[r.i].id,pt(rot[r.t][w]).c_str(),pt(r.move(w)).c_str(),r.cap(w));}
 auto q=make_unique<tactics::Engine>();
 for(int m=0;m<225;m++)if(!b[m]){b[m]=1;auto h=direct130(*q,b,11,23);if(h.total)printf("vct=%s total=%d\n",pt(m).c_str(),h.total);b[m]=0;}
 Farm pool(10);
 vector<string> paths={path};for(string w:{"h4","e5","h5","f5","g5","f6","g6","h6","g7","h7","a1","a2","b3","h1"})paths.push_back("h8 "+w);
 ofstream f(folder130+"opening_rapfi.csv");f<<"path,target,black,total,budget,depth\n";mutex mx;
 parallel129(0,paths.size(),[&](int j,tactics::Engine&,int k){
  auto b=decode130(paths[j]);int d=j?2:10;int goal=vector<int>{17,21,21,27,25,27,25,29,29,33,31,21,21,21,21}.at(j);
  for(int n:{80000,600000,2500000}){
   auto c=mate(engines[k],b,d,goal,n,n==80000?0:n==600000?3:6);
   lock_guard<mutex> guard(mx);
   f<<paths[j]<<","<<goal<<","<<(c.total?pt(c.m):"")<<","<<c.total<<","<<n<<","<<c.depth<<endl;
   if(c.total)break;
  }
 },pool.n);
}
