// LZMS stream with separate columns for ids, defaults, exceptions and links.
// Recover occupied cells exclusively from the rooted graph, never infer a defense.
#pragma once
#include <compressapi.h>
inline void openCompactData(Book& dst,const char* path,int N,int rawSize,int fileSize,unsigned hash){
 ifstream in(path,ios::binary|ios::ate);require(in.good()&&in.tellg()==fileSize);
 vector<Byte> zipped(size_t(in.tellg()));in.seekg(0);require(in.read((char*)zipped.data(),zipped.size()).good());
 unsigned sum=2166136261u;for(auto c:zipped)sum=(sum^c)*16777619u;require(sum==hash);
 int n;memcpy(&n,zipped.data()+8,4);require(!memcmp(zipped.data(),"G33CMP01",8)&&n==rawSize);
 vector<Byte> bytes(n);DECOMPRESSOR_HANDLE h;SIZE_T count;
 require(CreateDecompressor(5,nullptr,&h));bool ok=Decompress(h,zipped.data()+12,zipped.size()-12,bytes.data(),bytes.size(),&count);
 CloseDecompressor(h);require(ok&&count==bytes.size());
 const Byte*ptr[14],*end[14];int offset=0;
 for(int i=0;i<14;i++){
  int size;require(offset<=n-4);memcpy(&size,bytes.data()+offset,4);offset+=4;require(size>=0&&size<=n-offset);
  ptr[i]=bytes.data()+offset;offset+=size;end[i]=bytes.data()+offset;
 }
 require(n==offset);
 auto take=[&](int j){require(ptr[j]!=end[j]);return int(*ptr[j]++);};
 auto var=[&](int j){int v=0;for(int i=0;i<28;i+=7){int b=take(j);v|=(b&127)<<i;if(b<128)return (v>>1)^-(v&1);}throw runtime_error("varint");};
 struct Row{int id,off,links;Byte d=0,pos[32]{};};
 vector<Row> rows(N);vector<int> idx(3000000,-1);
 dst.entries.assign(3000000,0);auto&data=dst.data;data.clear();data.reserve(34000000);
 auto append=[&](int x){for(int h=0;h<32;h+=8)data.push_back(x>>h);};
 int child=0,id=0;
 for(int k=0;k<N;k++){
  auto&r=rows[k];r.id=id+=var(0);require(id>=0&&id<3000000&&idx[id]<0);idx[id]=k;
  int first=take(1),base=take(2),a=take(3),b=take(4),c=take(5);
  require(first<225&&base>0&&base<=33&&a<=225&&b<=225&&c<=225);
  r.off=data.size();data.push_back(first);data.push_back(base);data.push_back(a);
  for(int j=0;j<a;j++){int w=take(6),m=take(7);require(w<225&&m<225);data.push_back(w);data.push_back(m);}
  data.push_back(b);for(int j=0;j<b;j++){int w=take(8),v=take(9);require(w<225&&v<=33);data.push_back(w);data.push_back(v);}
  r.links=data.size();data.push_back(c);
  while(c--){int w=take(10),t=take(11);child+=var(12);require(child>0&&child<3000000&&w<225&&t<8);data.push_back(w);append(child*8+t);}
 }
 for(int j=0;j<14;j++)require(ptr[j]==end[j]);
 int inv[8][225];for(int t=0;t<8;t++)for(int w=0;w<225;w++)inv[t][transform(t,w)]=w;
 vector<int> queue;queue.reserve(N);queue.push_back(idx[0]);rows.at(idx[0]).pos[0]=112;rows.at(idx[0]).d=1;
 for(int k=0;k<int(queue.size());k++){
  auto&r=rows[queue[k]];int off=r.links,links=data[off++];
  while(links--){
   int w=data[off++],l=dst.integer(off),i=idx[l/8];require(i>=0);auto&next=rows[i];
   if(next.d)continue;
   int m=data[r.off];for(int j=r.off+3;j<r.off+3+2*data[r.off+2];j+=2)if(data[j]==w)m=data[j+1];
   require(r.d<=29&&m!=w);
   for(int j=0;j<r.d;j++)next.pos[j]=inv[l%8][r.pos[j]];
   next.pos[r.d]=inv[l%8][w];next.pos[r.d+1]=inv[l%8][m];next.d=r.d+2;queue.push_back(i);
  }
 }
 require(queue.size()==N);
 vector<Byte> raw;raw.swap(data);data.reserve(34000000);data.resize(8);
 for(auto&r:rows){
  int size=r.links+1+5*raw[r.links]-r.off+2*r.d;append(r.id);append(size);dst.entries[r.id]=data.size();
  int pos=r.off+3+2*raw[r.off+2];data.insert(data.end(),raw.begin()+r.off,raw.begin()+pos);
  require(raw[pos]+r.d<=225);data.push_back(raw[pos]+r.d);
  for(int j=0;j<r.d;j++){data.push_back(r.pos[j]);data.push_back(0);}
  data.insert(data.end(),raw.begin()+pos+1,raw.begin()+r.links+1+5*raw[r.links]);
 }
}
inline void openCompact(Book& dst){openCompactData(dst,"map/v121/game.g33p",515530,16167435,4685576,2692289082u);}
// Fully verified four-corner overlay. The main table remains independently testable.
inline void applyCorners(Book& dst){
 ifstream in("map/v123/corners.g33c",ios::binary|ios::ate);require(in.good()&&in.tellg()==15434);
 vector<Byte> zip(size_t(in.tellg()));in.seekg(0);require(in.read((char*)zip.data(),zip.size()).good());
 unsigned sum=2166136261u;for(auto c:zip)sum=(sum^c)*16777619u;require(sum==3027832579u);
 vector<Byte> data(40171);DECOMPRESSOR_HANDLE d;SIZE_T length;
 require(CreateDecompressor(5,nullptr,&d));auto ok=Decompress(d,zip.data(),zip.size(),data.data(),data.size(),&length);CloseDecompressor(d);
 require(ok&&length==data.size());int at=0;
 auto read=[&]{int v;require(at+4<=int(length));memcpy(&v,data.data()+at,4);at+=4;return v;};
 int rows=read();require(rows==623);
 for(int i=0;i<rows;i++){
  int id=read(),off=at;
  require(id>=0&&id<int(dst.entries.size())&&(!dst.entries[id]||!id||id==1827368||id==1847147||id==1849282));
  at+=2;for(int j=0;j<3;j++){int n=data.at(at++);at+=n*(j==2?5:2);}
  require(at<=int(length));dst.entries[id]=int(dst.data.size());
  dst.data.insert(dst.data.end(),data.begin()+off,data.begin()+at);
 }
 require(at==int(length));auto p=dst.page(0);
 for(int w:{0,14,210,224})require(p.cap[w]==25&&p.link[w]>0);
}
