#include "plan.hpp"
#include "../v127/transfer.hpp"
int main(){
 readRows("final");int id=279212,i=seen.at(id),w=98;
 auto&v=all.at(i);auto&r=rows.at(i);auto b=v.b;b[w]=8;b[r.m[w]]=1;
 openCompactData(book,"map/v129/game.g33p",release129::pages,release129::raw,release129::bytes,release129::hash);
 auto old=book.page(id);
 printf("page=%d defense=%s previous=%s old_cap=%d old_link=%d now=%s cap=%d link=%d\n",id,pt(w).c_str(),pt(old.move[w]).c_str(),old.cap[w],old.link[w],pt(r.m[w]).c_str(),r.cap[w],r.link[w]);
 auto q=make_unique<tactics::Engine>();fill(*q,v.b,1);q->update(w,8);
 Set127 legal;for(int x=0;x<225;x++)if(!v.b[x])legal.set(x);
 int count=0;for(int order=0;order<256;order++){
  auto a=solve127(*q,r.m[w],v.ply+2,r.cap[w],legal,order);
  if(a.total){printf("order=%d cap=%d nodes=%d us=%d\n",order,a.total,a.nodes,a.us);count++;}
 }
 printf("valid_orders=%d\n",count);
 auto k=canonical(b);
 for(string f:{"verified","liteverified","upperverified","retryverified"}){
  ifstream in(folder130+f+".tmp",ios::binary);int src;vector<Proposal> seq;
  while(get130(in,src,seq))for(auto&a:seq)if(a.d==v.ply+2){
   auto check=a.b;check[a.w]=8;check[a.m]=1;
   if(canonical(check)==k)printf("%s src=%d w=%s m=%s cap=%d inner=%d\n",f.c_str(),src,pt(a.w).c_str(),pt(a.m).c_str(),a.cap,a.inner);
  }
 }
 return !count;
}
