#pragma once
#define _WIN32_WINNT 0x0A00
#include "../game/engine.hpp"
#include "../game/published.hpp"
#include "../game/focus126.hpp"
#include "../v123/tactics.hpp"
struct Position{Board b{};int id=0,ply=1,upper=33;};
vector<Position> all;
vector<int> seen;
void loadPositions(){
 setbuf(stdout,nullptr);tactics::init();cert::init();openCompact(book);applyPublished(book);focus126::load();
 all.reserve(520000);all.emplace_back().b[112]=1;
 seen.assign(book.entries.size(),-1);seen[0]=0;int edges=0,links=0;
 for(int i=0;i<int(all.size());i++){
  auto&v=all[i];auto p=book.page(v.id);int high=0;
  for(int w=0;w<225;w++){
   int m=p.move[w],l=p.link[w],d=p.cap[w];
   if(v.b[w]){require(!d&&!l);continue;}
   require(d>=v.ply+2&&d<=v.upper&&d%2&&w!=m&&!v.b[m]);
   edges++;high=max(high,d);if(!l)continue;links++;
   Position child;child.id=l/8;child.ply=v.ply+2;child.upper=d;
   for(int j=0;j<225;j++){int z=transform(l%8,j);child.b[j]=z==w?8:z==m?1:v.b[z];}
   auto&where=seen.at(child.id);
   if(where<0){require(all.size()<all.capacity());where=all.size();all.push_back(child);}
   else require(all[where].b==child.b&&all[where].upper==d);
  }
  require(high==v.upper);
 }
 printf("parents=%zu edges=%d links=%d\n",all.size(),edges,links);
 require(all.size()==515806&&edges==109406886&&links==543699);
}
