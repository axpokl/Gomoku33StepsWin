#pragma once
#include "../v127/positions.hpp"
using Q=unsigned long long;
const string base129="map/v131/";
int rot[8][225],compose[8][8],inv129[8];
Q salts[9][225][8];
void init129(){
 for(int t=0;t<8;t++)for(int x=0;x<225;x++){
  rot[t][x]=transform(t,x);
  for(int c:{1,8})salts[c][x][t]=cert::mix(c*4096+rot[t][x]);
 }
 for(int i=0;i<8;i++)for(int j=0;j<8;j++)for(int t=0;t<8;t++)
  if(rot[t][1]==rot[i][rot[j][1]]){compose[i][j]=t;if(!t)inv129[i]=j;}
}
int orientation(const Board&before,const Board&after){
 for(int t=0;t<8;t++){
  int x=0;while(x<225&&before[x]==after[rot[t][x]])++x;
  if(x==225)return t;
 }
 throw runtime_error("different board");
}
struct Finger{
 Q h[8]{};
 Finger(const Board&b){for(int x=0;x<225;x++)if(b[x])for(int t=0;t<8;t++)h[t]^=salts[b[x]][x][t];}
 unsigned key(int w=-1,int m=-1)const{
  Q k=~0ULL;for(int t=0;t<8;t++)k=min(k,h[t]^(w>=0?salts[8][w][t]:0)^(m>=0?salts[1][m][t]:0));
  return cert::mix(k)&((1u<<28)-1);
 }
};
struct Filter{
 vector<Byte> bits;
 Filter():bits(1<<25){}
 void add(const Board&b){unsigned f=Finger(b).key();bits[f>>3]|=1<<(f&7);}
 bool has(unsigned f)const{return (bits[f>>3]>>(f&7))&1;}
};
struct Row{
 Board cap{},m{};
 array<int,225> link{};
 int high=0,fold=0,rep=-1,frame=0,leaf=0;
 bool keep=false;
 void get(int i){auto p=book.page(all[i].id);for(int w=0;w<225;w++){m[w]=p.move[w];cap[w]=p.cap[w];link[w]=p.link[w];}high=all[i].upper;rep=i;}
};
vector<Row> rows;
void markReachable129(){
 for(auto&r:rows)r.keep=false;
 vector<int> queue{0};rows[0].keep=true;
 for(size_t k=0;k<queue.size();k++){
  auto i=queue[k];for(int l:rows[i].link)if(l){
   auto j=seen.at(l/8);require(j>=0&&all[j].ply==all[i].ply+2);
   if(!rows[j].keep){rows[j].keep=true;queue.push_back(j);}
  }
 }
}
void storeRows(const string&name){
 markReachable129();ofstream out(base129+name+".tmp",ios::binary);
 int pages=0,leaves=0,links=0;
 for(int i=0;i<all.size();i++)if(rows[i].keep){
  auto&v=all[i];auto&r=rows[i];pages++;out.write((char*)&v,sizeof(v));out.write((char*)&r,sizeof(r));
  int high=0;
  for(int w=0;w<225;w++){
   int m=r.m[w],l=r.link[w],cap=r.cap[w];
   if(v.b[w]){require(!cap&&!l);continue;}
   require(m<225&&m!=w&&!v.b[m]&&cap>=v.ply+2&&cap%2&&cap<=v.upper);
   high=max(high,cap);
   if(!l){leaves++;require(cap<=v.ply+14);continue;}
   links++;int k=seen.at(l/8);require(k>=0&&rows[k].keep&&rows[k].high==cap);
   for(int x=0;x<225;x++){int z=rot[l%8][x];require(all[k].b[x]==(z==m?1:z==w?8:v.b[z]));}
  }
  require(high==r.high);
 }
 out.close();require(out.good());printf("phase=%s pages=%d leaves=%d links=%d edges=%d root=%d\n",name.c_str(),pages,leaves,links,leaves+links,rows[0].high);
}
void readRows(const string&name){
 setbuf(stdout,nullptr);init129();tactics::init();cert::init();
 all.clear();rows.clear();seen.assign(3000000,-1);all.reserve(560000);rows.reserve(560000);
 ifstream file(base129+name+".tmp",ios::binary);require(file.good());
 while(file.peek()!=EOF){
  Position v;Row r;require(file.read((char*)&v,sizeof(v))&&file.read((char*)&r,sizeof(r)));int i=all.size();
  require(seen.at(v.id)<0);seen[v.id]=i;all.push_back(v);rows.push_back(r);rows.back().rep=i;
 }
 require(all.size()>1000&&all[0].id==0);
}
template<class F> void parallel129(int first,int end,F run,int threads=18){
 atomic<int> cur{first};vector<thread> crew;
 for(int k=0;k<threads;k++)crew.emplace_back([&,k](){
  auto q=make_unique<tactics::Engine>();
  for(;;){int i=cur++;if(i>=end)break;run(i,*q,k);}
 });
 for(auto&t:crew)t.join();
}
