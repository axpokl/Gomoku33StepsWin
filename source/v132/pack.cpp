#define _WIN32_WINNT 0x0A00
#include "base.hpp"
#include "../game/defaults127.hpp"
#include <compressapi.h>
#include <iostream>
using namespace std;
int main(){
 readRows("final");
 vector<Byte> s[14];int last=0,child=0;
 auto var=[](auto&v,int x){unsigned d=x<0?(-x*2-1):x*2;while(d>127){v.push_back((d&127)|128);d>>=7;}v.push_back(d);};
 for(int i=0;i<int(seen.size());i++)if(seen[i]>=0){
  auto&p=rows[seen[i]];int freq[225]{},caps[34]{};
  for(int x=0;x<225;x++)if(p.cap[x]){freq[p.m[x]]++;caps[p.cap[x]]++;}
  int m=max_element(freq,freq+225)-freq,base=max_element(caps,caps+34)-caps;
  var(s[0],i-last);last=i;s[1].push_back(m);s[2].push_back(base);int a=0,b=0,c=0;
  for(int w=0;w<225;w++)if(p.cap[w]){
   if(p.m[w]!=m){s[6].push_back(w);s[7].push_back(p.m[w]);a++;}
   if(p.cap[w]!=base){s[8].push_back(w);s[9].push_back(p.cap[w]);b++;}
   if(int l=p.link[w]){s[10].push_back(w);s[11].push_back(l%8);var(s[12],l/8-child);child=l/8;c++;}
  }
  s[3].push_back(a);s[4].push_back(b);s[5].push_back(c);
 }
 vector<Byte> all;for(auto&v:s){int n=v.size();for(int j=0;j<4;j++)all.push_back(n>>(8*j));all.insert(all.end(),v.begin(),v.end());cout<<n<<" ";}
 vector<Byte> compressed(all.size()+4096);COMPRESSOR_HANDLE h;require(CreateCompressor(5,nullptr,&h));DWORD block=32<<20;require(SetCompressorInformation(h,COMPRESS_INFORMATION_CLASS_BLOCK_SIZE,&block,4));SIZE_T size;
 require(Compress(h,all.data(),all.size(),compressed.data(),compressed.size(),&size));CloseCompressor(h);printf("raw=%zu compressed=%zu\n",all.size(),size);
 ofstream out("map/v132/game.g33p",ios::binary);out.write("G33CMP01",8);int n=all.size();out.write((char*)&n,4);out.write((char*)compressed.data(),size);out.close();require(out.good());
 ifstream input(base129+"game.g33p",ios::binary);vector<Byte> bytes((istreambuf_iterator<char>(input)),istreambuf_iterator<char>());
 unsigned digest=defaults127::digest(bytes);
 ofstream cfg(base129+"release.hpp");cfg<<"#pragma once\nnamespace release132 {\nconstexpr int pages="<<::all.size()<<",raw="<<n<<",bytes="<<bytes.size()<<";\nconstexpr unsigned hash="<<digest<<"u;\n}\n";
 openCompactData(book,"map/v132/game.g33p",::all.size(),n,bytes.size(),digest);
 long long edges=0;
 for(int i=0;i<::all.size();i++){
  auto pg=book.page(::all[i].id);auto&r=rows[i];
  for(int x=0;x<225;x++){
   require(pg.cap[x]==r.cap[x]&&pg.link[x]==r.link[x]);
   if(r.cap[x]){edges++;require(pg.move[x]==r.m[x]);}
  }
 }
 printf("verified=%lld pages=%zu hash=%u\n",edges,::all.size(),digest);require(cfg);
}
