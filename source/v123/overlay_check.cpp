#define _WIN32_WINNT 0x0A00
#include "tactics.hpp"
#include "../game/compact.hpp"
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();
 Book before;openCompact(before);openCompact(book);applyCorners(book);
 vector<Node> rows;rows.reserve(520000);rows.emplace_back();rows[0].pos[112]=1;rows[0].d=1;ix[0]=0;
 int edges=0,links=0,five=0,vcf=0,vct=0,retests=0,branch=0,changed=0,peak=0,us=0;
 for(int k=0;k<int(rows.size());k++){
  auto&u=rows[k];int id=u.id;auto p=book.page(id);bool orig=before.entries.at(id)!=0;
  bool stable=orig&&book.entries[id]==before.entries[id];Page old;if(!stable&&orig)old=before.page(id);
  debugId=id;
  for(int w=0;w<225;w++){
   debugW=w;int m=p.move[w],l=p.link[w],d=u.d+2;
   require(bool(p.cap[w])!=bool(u.pos[w]));if(!p.cap[w])continue;
   edges++;require(m!=w&&!u.pos[m]&&p.cap[w]>=d&&p.cap[w]<=33&&p.cap[w]%2);
   u.hi=max(u.hi,int(p.cap[w]));
   bool newEdge=!stable&&(!orig||old.move[w]!=m||old.cap[w]!=p.cap[w]||old.link[w]!=l);
   if(newEdge){
    changed++;auto b=u.pos;b[w]=8;require(!won(b,w));b[m]=1;
    if(orig)require(p.cap[w]<=old.cap[w]);
    if(l)require(!won(b,m));
    else{
     if(won(b,m)){require(p.cap[w]==d);five++;}
     else{
      State game;game.moves.resize(d);game.cap=p.cap[w];copy(b.begin(),b.end(),game.board.begin());
      game.solveLeaf();
      require(game.len<=12&&game.nodes<=5000&&game.ms<=10&&game.cap<=p.cap[w]);
      peak=max(peak,game.nodes);us=max(us,int(1000*game.ms));auto ptr=game.trace.data();
      cert::Reader r{};r.three=game.kind==3;r.end=ptr+game.trace.size();
      require(r.skip(ptr,game.len)==r.end&&r.replay(b.data(),ptr,game.len,true)<=game.len);
      (r.three?vct:vcf)++;
     }
     retests++;
    }
   }
   if(!l)continue;
   links++;int j=l/8,rot=l%8;
   if(ix.at(j)<0){
    require(rows.size()<rows.capacity());ix[j]=rows.size();auto&c=rows.emplace_back();c.d=d;c.id=j;
    for(int a=0;a<225;a++){int v=transform(rot,a);c.pos[a]=v==w?8:v==m?1:u.pos[v];}
   }else{
    auto&c=rows[ix.at(j)];require(c.d==d);
    for(int a=0;a<225;a++){int v=transform(rot,a);require(c.pos[a]==(v==w?8:v==m?1:u.pos[v]));}
   }
  }
 }
 int exact=0;
 for(auto&u:rows){
  auto p=book.page(u.id);
  for(int w=0;w<225;w++)if(p.link[w]){
   int hi=rows.at(ix[p.link[w]/8]).hi;require(hi<=p.cap[w]);exact+=hi==p.cap[w];
   if(!u.id&&(w==0||w==14||w==210||w==224)){require(hi==25&&p.cap[w]==25);branch++;}
  }
 }
 require(branch==4&&retests==134205);
 printf("rows=%zu white=%d links=%d exact_links=%d inverted=0 leaves=%d changed=%d rechecked=%d five=%d vcf=%d vct=%d max_nodes=%d max_us=%d corners_25=%d\n",rows.size(),edges,links,exact,edges-links,changed,retests,five,vcf,vct,peak,us,branch);
}

