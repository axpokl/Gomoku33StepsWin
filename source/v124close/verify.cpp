#define _WIN32_WINNT 0x0A00
#include "gains.hpp"
#include "../game/compact.hpp"
#include "close.hpp"
#define main localAudit
#include "audit.cpp"
#undef main
int main(){
 setbuf(stdout,nullptr);cert::init();tactics::init();
 openCompact(book);applyCorners(book);applySymmetry124(book);Book before=book;
 applyClose124(book);auto first=before.page(0),root=book.page(0);
 int restored=0,passed=0;
 auto original=read("v87.csv");
 for(int w=0;w<225;w++)if(w!=112){
  int cap=original[0].cap[w];
  require(root.move[w]==first.move[w]&&root.cap[w]<=first.cap[w]);
  bool target=false;for(int t=0;t<8;t++)target|=transform(t,32)==w||transform(t,36)==w;
  if(target){require(root.cap[w]<=cap&&first.cap[w]>cap);restored++;}
  else require(root.cap[w]==first.cap[w]&&root.link[w]==first.link[w]);
  passed+=root.cap[w]<=cap;
 }
 require(restored==12);
 mt19937_64 rng(124);for(int a=0;a<8;a++)for(int z=0;z<225;z++)cell[a][z]=transform(a,z);
 for(auto&r:salt)for(auto&x:r)x=rng();
 g.reserve(520000);g.emplace_back();g[0].d=1;g[0].pos[112]=1;ix[0]=0;
 int five=0,vcf=0,vct=0,nodes=0,us=0,over=0,rechecked=0,links=0,total=0;
 for(int i=0;i<int(g.size());i++){
  auto&u=g[i];int id=u.id;auto p=book.page(id);
  bool altered=before.entries[id]!=book.entries[id];Page prev;
  if(altered&&before.entries[id])prev=before.page(id);
  for(int w=0;w<225;w++){
   require(bool(p.cap[w])!=bool(u.pos[w]));
   if(!p.cap[w])continue;
   int m=p.move[w],l=p.link[w],d=u.d+2;
   debugId=id;debugW=w;total++;u.hi=max(u.hi,int(p.cap[w]));
   require(!u.pos[m]&&m!=w&&p.cap[w]%2&&p.cap[w]<=33&&p.cap[w]>=d);
   bool fresh=altered&&(!before.entries[id]||m!=prev.move[w]||l!=prev.link[w]||p.cap[w]!=prev.cap[w]);
   if(fresh){
    if(before.entries[id])require(p.cap[w]<=prev.cap[w]);
    auto b=u.pos;b[w]=8;require(!won(b,w));b[m]=1;bool end=won(b,m);
    if(l)require(!end);
    else if(end){require(p.cap[w]==d);five++;}
    else{
     State state;state.moves.resize(d);state.cap=p.cap[w];copy(b.begin(),b.end(),state.board.begin());
     state.solveLeaf();
     require(state.cap<=p.cap[w]&&state.len>=2&&state.len<=12&&state.nodes<=5000);
     if(state.ms>10)over++;
     us=max(us,int(state.ms*1000));nodes=max(nodes,state.nodes);
     auto begin=state.trace.data();cert::Reader r{};r.three=state.kind==3;r.end=begin+state.trace.size();
     require(r.skip(begin,state.len)==r.end&&r.replay(b.data(),begin,state.len,true)<=state.len);
     (r.three?vct:vcf)++;
    }
    rechecked++;
    cases.emplace(Hashed(u.pos).white(w),edges123.size());
    edges123.push_back({b,d,p.cap[w],p.cap[w],id,w,m,0,end});
   }
   if(l){
    int c=l/8,t=l%8;links++;auto&j=ix.at(c);
    if(j<0){j=g.size();require(g.size()<g.capacity());auto&v=g.emplace_back();v.id=c;v.d=d;
     for(int a=0;a<225;a++){int z=transform(t,a);v.pos[a]=z==w?8:z==m?1:u.pos[z];}
    }else{
     require(g[j].d==d);
     for(int a=0;a<225;a++){int z=transform(t,a);require(g[j].pos[a]==(z==w?8:z==m?1:u.pos[z]));}
    }
   }
  }
 }
 printf("roots_restored=%d white2_met=%d pages=%zu edges=%d links=%d changed=%d five=%d vcf=%d vct=%d max_nodes=%d max_us=%d over10ms=%d\n",restored,passed,g.size(),total,links,rechecked,five,vcf,vct,nodes,us,over);
 issues.open(folder+"global_conflicts.csv");
 issues<<"id,white,black,cap,child,edge,new_id,new_white,new_black,new_cap\n";
 int exact=0;
 for(auto&u:g){
  auto p=book.page(u.id);Hashed h(u.pos);
  for(int w=0;w<225;w++)if(p.cap[w]){
   checkNew(u.id,h,u.pos,w,p.move[w],p.cap[w],p.link[w]);
   if(int l=p.link[w]){
    int v=g.at(ix.at(l/8)).hi;require(v==p.cap[w]);exact++;
   }
  }
 }
 issues.flush();
 printf("exact_links=%d changed_decisions=%zu compared_pairs=%d conflicts=%d\n",exact,edges123.size(),checked,conflicts);
 require(issues&&exact==links&&!conflicts&&!over);
}
