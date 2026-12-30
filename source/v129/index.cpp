#include "current.hpp"
#include "shortcuts.hpp"
#include <bitset>
using Mask129=bitset<225>;
int main(){
 loadCurrent();string dir="map/v129/";
 vector<Mask129> hide(all.size());vector<bool> visited(all.size());
 ifstream masks(dir+"final_mask.tmp",ios::binary);
 ofstream anchors(dir+"defaults.csv");anchors<<"page,white_ply,black,cap,anchor,hits,same_black\n";
 for(size_t k=0;k<all.size();k++){
  int id;require(masks.read((char*)&id,4));int i=seen.at(id);require(i>=0&&!visited[i]);visited[i]=true;
  int m=masks.get(),d=masks.get(),w=masks.get(),n=masks.get();
  require(m>=0&&m<225&&!all[i].b[m]&&d>=all[i].ply+2&&d<=all[i].upper);
  for(int x=0;x<225;x+=8){int b=masks.get();require(b>=0);hide[i]|=Mask129(b)<<x;}
  for(int x=0;x<225;x++)require(!hide[i][x]||!all[i].b[x]);
  anchors<<id<<","<<all[i].ply+1<<","<<pt(m)<<","<<d<<","<<(w==255?"":pt(w))<<","<<n<<","<<hide[i].count()<<"\n";
 }
 require(masks.peek()==EOF&&anchors);
 vector<Byte> raw;int prev=-1;
 for(int id=0;id<seen.size();id++)if(seen[id]>=0){
  int i=seen[id],delta=id-prev;prev=id;
  while(delta>=128){raw.push_back((delta&127)|128);delta>>=7;}raw.push_back(delta);
  Mask129 main;
  for(int w=0;w<225;w++)if(!all[i].b[w]&&!hide[i][w])main.set(w);
  if(main.count()<29){
   raw.push_back(main.count());for(int x=0;x<225;x++)if(main[x])raw.push_back(x);
  }else{
   raw.push_back(255);
   for(int x=0;x<225;x+=8)raw.push_back(((main>>x)&Mask129(255)).to_ulong());
  }
 }
 vector<Byte> zip(raw.size()+4096);SIZE_T len;COMPRESSOR_HANDLE enc;
 require(CreateCompressor(5,nullptr,&enc));DWORD block=32<<20;
 require(SetCompressorInformation(enc,COMPRESS_INFORMATION_CLASS_BLOCK_SIZE,&block,4));
 require(Compress(enc,raw.data(),raw.size(),zip.data(),zip.size(),&len));CloseCompressor(enc);
 unsigned words[]={defaults127::digest(book.data),unsigned(raw.size()),defaults127::digest(raw)};
 ofstream out(dir+"view.g33f",ios::binary);out.write("G33VIEW1",8);out.write((char*)words,12);out.write((char*)zip.data(),len);out.close();require(out.good());
 defaults127::view.load("map/v129/view.g33f",release129::pages);require(defaults127::view.ready);
 for(int i=0;i<all.size();i++)for(int x=0;x<225;x++)if(!all[i].b[x])
  require(defaults127::view.covered(all[i].id,x)==hide[i][x]);

 printf("view=%zu\n",len+20);
 ifstream orders(dir+"final_order.csv");string line;require(getline(orders,line));
 vector<pair<unsigned,Byte>> hints;
 while(getline(orders,line)){
  auto c=split(line);int id=stoi(c[0]),w=stoi(c[1]),o=stoi(c[2]);
  require(seen.at(id)>=0&&w>=0&&w<225&&o>0&&o<256);
  hints.emplace_back(id*225u+w,o);
 }
 sort(hints.begin(),hints.end());
 raw.clear();for(auto p:hints)raw.push_back(p.second);unsigned k=0;
 for(auto p:hints){
  unsigned diff=p.first-k;k=p.first;
  while(diff>=128){raw.push_back((diff&127)|128);diff>>=7;}raw.push_back(diff);
 }
 zip.resize(raw.size()+4096);require(CreateCompressor(5,nullptr,&enc));
 require(SetCompressorInformation(enc,COMPRESS_INFORMATION_CLASS_BLOCK_SIZE,&block,4));
 require(Compress(enc,raw.data(),raw.size(),zip.data(),zip.size(),&len));CloseCompressor(enc);
 unsigned meta[]={defaults127::digest(book.data),unsigned(raw.size()),defaults127::digest(raw),unsigned(hints.size())};
 ofstream hintsout(dir+"search.g33h",ios::binary);
 hintsout.write("G33ORD01",8);hintsout.write((char*)meta,16);hintsout.write((char*)zip.data(),len);hintsout.close();require(hintsout.good());
 shortcuts129::load();require(shortcuts129::ids.size()==hints.size());
 for(auto p:hints)require(shortcuts129::order(p.first/225,p.first%225)==p.second);
 printf("orders=%zu bytes=%zu\n",hints.size(),len+24);
}
