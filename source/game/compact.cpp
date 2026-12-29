#define _WIN32_WINNT 0x0A00
#include "engine.hpp"
#include <compressapi.h>
#include <iostream>
using namespace std;
int main(){
 book.open();
 vector<Byte> s[14];int last=0,child=0;
 auto var=[](auto&v,int x){unsigned d=x<0?(-x*2-1):x*2;while(d>127){v.push_back((d&127)|128);d>>=7;}v.push_back(d);};
 for(int i=0;i<int(book.entries.size());i++)if(book.entries[i]){
  auto p=book.page(i);int off=book.entries[i];int m=book.data[off],base=book.data[off+1];
  var(s[0],i-last);last=i;s[1].push_back(m);s[2].push_back(base);int a=0,b=0,c=0;
  for(int w=0;w<225;w++)if(p.cap[w]){
   if(p.move[w]!=m){s[6].push_back(w);s[7].push_back(p.move[w]);a++;}
   if(p.cap[w]!=base){s[8].push_back(w);s[9].push_back(p.cap[w]);b++;}
   if(int l=p.link[w]){s[10].push_back(w);s[11].push_back(l%8);var(s[12],l/8-child);child=l/8;c++;}
  }
  s[3].push_back(a);s[4].push_back(b);s[5].push_back(c);
 }
 vector<Byte> all;for(auto&v:s){int n=v.size();for(int j=0;j<4;j++)all.push_back(n>>(8*j));all.insert(all.end(),v.begin(),v.end());cout<<n<<" ";}
 vector<Byte> compressed(all.size()+4096);COMPRESSOR_HANDLE h;require(CreateCompressor(5,nullptr,&h));DWORD block=32<<20;require(SetCompressorInformation(h,COMPRESS_INFORMATION_CLASS_BLOCK_SIZE,&block,4));SIZE_T size;
 require(Compress(h,all.data(),all.size(),compressed.data(),compressed.size(),&size));CloseCompressor(h);printf("raw=%zu compressed=%zu\n",all.size(),size);
 ofstream out("map/v121/game.g33p",ios::binary);out.write("G33CMP01",8);int n=all.size();out.write((char*)&n,4);out.write((char*)compressed.data(),size);out.close();require(out.good());
}
