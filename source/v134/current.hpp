#pragma once
#include "../v127/positions.hpp"
#include "../../map/v134/release.hpp"
void loadCurrent(){
 setbuf(stdout,nullptr);tactics::init();cert::init();openCompactData(book,"map/v134/game.g33p",release134::pages,release134::raw,release134::bytes,release134::hash);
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
 require(all.size()==release134::pages&&edges>0&&links>=all.size()-1);
}
