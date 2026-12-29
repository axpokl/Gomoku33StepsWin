#pragma once
#include "cases.hpp"
// Read after game.g33p and corners.g33c. Coordinates below are in each page's
// own frame. Each pair has the same black reply and a verified total of 17.
// Only the higher side needs a record. The other side is already a VCT leaf.
namespace sym124 {
struct Fold {int white,twin,oldCap,oldLink;};
struct Bundle {int id;unsigned expected;int black,n;Fold pair[3];};
inline constexpr Bundle patches[]{
 {607,2595164421u,142,1,{{141,143,19,16811920}}},
 {130133,3601729907u,117,2,{{65,155,21,16920880},{97,127,21,16920888}}},
 {131086,214832821u,48,3,{{83,125,21,16921264},{130,158,21,13161632},{145,159,19,13219512}}}
};
inline int maxCap(const Page&p){return *std::max_element(p.cap,p.cap+225);}
inline void encode(const Page&p,int first,int base,std::vector<Byte>&out){
 out.push_back(first);out.push_back(base);
 auto write=[&](auto values,int def,int size){
  size_t start=out.size();out.push_back(0);
  for(int w=0;w<225;++w)if(values[w]!=def){
   ++out[start];out.push_back(w);
   for(int j=0;j<size;++j)out.push_back((unsigned(values[w])>>(8*j))&255);
  }
 };
 write(p.move,first,1);write(p.cap,base,1);write(p.link,0,4);
}
}
inline void applySymmetry124(Book&dst){
 std::vector<Byte> bytes;int offsets[3],k=0;
 for(auto &x:sym124::patches){
  auto p=dst.page(x.id);require(sym124::signature(p)==x.expected);
  int high=sym124::maxCap(p);
  for(int i=0;i<x.n;++i){
   auto f=x.pair[i];int w=f.white,v=f.twin;
   require(p.move[w]==x.black&&p.move[v]==x.black&&p.cap[w]==f.oldCap&&p.link[w]==f.oldLink);
   require(p.cap[v]==17&&!p.link[v]&&p.cap[v]<p.cap[w]);
   p.link[w]=0;p.cap[w]=p.cap[v];
  }
  // The maximum is unchanged, so all incoming edge limits remain exact.
  require(sym124::maxCap(p)==high);
  int off=dst.entries.at(x.id);
  offsets[k++]=int(dst.data.size()+bytes.size());
  sym124::encode(p,dst.data.at(off),dst.data.at(off+1),bytes);
 }
 // Commit all three pages only after validating the complete input.
 dst.data.insert(dst.data.end(),bytes.begin(),bytes.end());
 k=0;for(auto &x:sym124::patches)dst.entries.at(x.id)=offsets[k++];
}
