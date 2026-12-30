#pragma once
// This optional display index has no access to the move selection logic.
// Bind to the uncompressed, patched book. A missing or stale file hides nothing.
namespace defaults127 {
inline unsigned digest(const vector<Byte>&buf){
 unsigned n=2166136261u;for(auto b:buf)n=(n^b)*16777619u;return n;
}
struct View{
 bool tried=false,ready=false;
 vector<Byte> data;vector<int> offset;
 void load(const char *file="map/v127/view.g33f",int expected=515806){
  if(tried)return;tried=true;
  try{
   ifstream in(file,ios::binary|ios::ate);
   if(!in||in.tellg()<21||in.tellg()>20000000)return;
   vector<Byte> zip(size_t(in.tellg())-20);in.seekg(0);
   char head[8];unsigned words[3];
   if(!in.read(head,8)||memcmp(head,"G33VIEW1",8)||!in.read((char*)words,12)||
     !in.read((char*)zip.data(),zip.size())||words[0]!=digest(book.data)||
     words[1]>20000000||words[1]<1000000)return;
   data.resize(words[1]);DECOMPRESSOR_HANDLE dec;SIZE_T size=0;
   if(!CreateDecompressor(5,nullptr,&dec))return;
   bool ok=Decompress(dec,zip.data(),zip.size(),data.data(),data.size(),&size);
   CloseDecompressor(dec);
   if(!ok||size!=data.size()||digest(data)!=words[2])return;
   offset.assign(book.entries.size(),-1);
   int pos=0,id=-1,ct=0;
   while(pos<int(data.size())){
    int delta=0,shift=0,b;
    do{if(shift>21)return;b=data.at(pos++);delta|=(b&127)<<shift;shift+=7;}while(b&128);
    if(!delta||delta>=int(offset.size())-id)return;
    id+=delta;if(!book.entries[id])return;
    offset[id]=pos;ct++;
    int n=data.at(pos++);
    if(n==255){pos+=29;continue;}
    if(n>28)return;
    for(int i=0;i<n;i++)if(data.at(pos++)>=225)return;
   }
   ready=pos==int(data.size())&&ct==expected;
  }catch(...){ready=false;}
 }
 bool covered(int id,int w)const{
  if(!ready||unsigned(id)>=offset.size()||offset[id]<0||unsigned(w)>=225)return false;
  int p=offset[id],n=data[p++];
  if(n==255)return !(data[p+w/8]>>(w%8)&1);
  auto first=data.data()+p;return !binary_search(first,first+n,Byte(w));
 }
};
inline View view;
}
