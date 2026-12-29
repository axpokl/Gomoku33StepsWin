#pragma once
#include <compressapi.h>
#include "../v124sym/symmetry.hpp"
#include "fingerprint.hpp"
// Load after applyCorners and applySymmetry124. A mismatched page must fail
// before modifying the book, including on a second application.
inline void applyClose124(Book& dst){
 using namespace close124;
 std::ifstream file("map/v124close/close.g33c",std::ios::binary|std::ios::ate);
 require(file.good()&&file.tellg()==bytes);
 std::vector<Byte> zip(bytes),raw(rawSize);file.seekg(0);
 require(file.read((char*)zip.data(),zip.size()).good());
 unsigned sum=2166136261u;for(auto c:zip)sum=(sum^c)*16777619u;require(sum==checksum);
 DECOMPRESSOR_HANDLE dec;SIZE_T length;
 require(CreateDecompressor(5,nullptr,&dec));
 bool ok=Decompress(dec,zip.data(),zip.size(),raw.data(),raw.size(),&length);
 CloseDecompressor(dec);require(ok&&length==raw.size());
 int offset=0;
 auto read=[&](){require(offset+4<=rawSize);unsigned n=0;memcpy(&n,raw.data()+offset,4);offset+=4;return n;};
 require(read()==pages);
 std::vector<std::pair<int,int>> loc;int last=-1;
 for(int i=0;i<pages;i++){
  int id=read();auto before=read();require(id>last&&id<int(dst.entries.size()));
  if(before)require(dst.entries.at(id)&&sym124::signature(dst.page(id))==before);
  else require(!dst.entries.at(id));
  last=id;loc.emplace_back(id,dst.data.size()+offset);
  offset+=2;
  for(int j=0;j<3;j++){int n=raw.at(offset++);offset+=n*(j<2?2:5);}
  require(offset<=rawSize);
 }
 require(offset==rawSize&&loc.front().first==0);
 dst.data.insert(dst.data.end(),raw.begin(),raw.end());
 for(auto[id,off]:loc)dst.entries[id]=off;
}

