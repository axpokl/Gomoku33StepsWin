#pragma once
#include "../game/defaults127.hpp"
namespace shortcuts133 {
inline vector<unsigned> ids;
inline vector<Byte> orders;
inline int order(int page,int white){
 unsigned key=page*225u+white;
 auto f=lower_bound(ids.begin(),ids.end(),key);
 return f==ids.end()||*f!=key?0:orders[f-ids.begin()];
}
inline void load(){
 ifstream f("map/v133/search.g33h",ios::binary|ios::ate);
 require(f&&f.tellg()>24&&f.tellg()<50000000);
 vector<Byte> packed(size_t(f.tellg())-24);f.seekg(0);
 char magic[8];unsigned words[4];
 require(f.read(magic,8)&&!memcmp(magic,"G33ORD01",8)&&f.read((char*)words,16)&&words[0]==defaults127::digest(book.data));
 require(words[1]<=80000000&&words[3]<=words[1]/2&&f.read((char*)packed.data(),packed.size()));
 vector<Byte> raw(words[1]);DECOMPRESSOR_HANDLE dec;SIZE_T n=0;
 require(CreateDecompressor(5,nullptr,&dec));bool ok=Decompress(dec,packed.data(),packed.size(),raw.data(),raw.size(),&n);CloseDecompressor(dec);
 require(ok&&n==raw.size()&&defaults127::digest(raw)==words[2]);
 unsigned count=words[3];ids.clear();ids.reserve(count);orders.assign(raw.begin(),raw.begin()+count);
 unsigned pos=count,k=0;
 for(unsigned j=0;j<count;j++){
  unsigned x=0,shift=0,t;
  do{require(shift<32);t=raw.at(pos++);x|=(t&127)<<shift;shift+=7;}while(t&128);
  require((!j||x)&&x<675000000u-k&&orders[j]);k+=x;
  require(book.entries.at(k/225)>0);ids.push_back(k);
 }
 require(pos==raw.size());
}
}
