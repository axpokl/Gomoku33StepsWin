#include "current.hpp"
using Record=vector<string>;
map<int,Record> old129,now129;
void records(const string&file,map<int,Record>&dest){
 ifstream f(file);string line;require(getline(f,line));
 while(getline(f,line)){auto c=split(line);require(c.size()==15&&dest.emplace(stoi(c[0]),c).second);}
}
int main(){
 const string dir="map/v133/";loadCurrent();
 records("map/v132/matched_positions.csv",old129);records(dir+"matched_positions.csv",now129);
 vector<string> paths(all.size());paths[0]="h8";vector<int> orient(all.size());
 int compound[8][8]{};
 for(int j=0;j<8;j++)for(int k=0;k<8;k++)for(int t=0;t<8;t++)if(transform(t,1)==transform(j,transform(k,1)))compound[j][k]=t;
 for(int i=0;i<all.size();i++){
  require(paths[i].size());auto p=book.page(all[i].id);
  for(int w=0;w<225;w++)if(p.link[w]){
   int j=seen.at(p.link[w]/8);if(paths[j].size())continue;
   paths[j]=paths[i]+" "+pt(transform(orient[i],w))+" "+pt(transform(orient[i],p.move[w]));
   orient[j]=compound[orient[i]][p.link[w]%8];
  }
 }
 map<int,array<int,6>,greater<int>> sums;
 int gain=0,same=0,loss=0,dropped=0,added=0;
 ofstream comparison(dir+"common.csv");comparison<<"source,original,old,new,old_gap,new_gap\n";
 for(auto&[src,a]:old129){
  int prior=stoi(a[5]),gap=stoi(a[6]);auto&k=sums[gap];k[0]++;
  if(!now129.count(src)){k[1]++;dropped++;continue;}
  auto&b=now129[src];require(a[14]==b[14]&&a[3]==b[3]);int cap=stoi(b[5]);
  if(cap==prior){same++;k[2]++;continue;}
  if(cap<prior){gain++;k[cap<=stoi(b[3])?3:4]++;}else{loss++;k[5]++;}
  comparison<<src<<","<<a[3]<<","<<prior<<","<<cap<<","<<gap<<","<<b[6]<<"\n";
 }
 ofstream summary(dir+"progress.csv");summary<<"old_gap,prior,no_longer_explicit,unchanged,shorter_met,shorter_still_slow,longer\n";
 for(auto&[d,s]:sums){summary<<d;for(int x:s)summary<<","<<x;summary<<endl;}
 vector<pair<int,int>> todo;
 for(auto&[src,c]:now129){
  if(!old129.count(src))added++;
  if(stoi(c[6])>0)todo.emplace_back(-stoi(c[6]),src);
 }
 sort(todo.begin(),todo.end());
 ofstream out(dir+"slower_paths.csv");out<<"source,kind,ply,original,book,excess,page,path,reply\n";
 for(auto [d,src]:todo){
  auto&c=now129.at(src);int i=seen.at(stoi(c[10]));string path=paths.at(i),reply;
  if(c[1]!="parent"){
   int w=z(c[11]);auto p=book.page(all[i].id);
   path+=" "+pt(transform(orient[i],w));reply=pt(transform(orient[i],p.move[w]));
   if(c[1]=="leaf"){path+=" "+reply;reply="";}
  }
  Board actual{},raw{};int j=0;
  for(auto x:split(path,' ')){require(!actual[z(x)]);actual[z(x)]=j++%2?8:1;}
  auto parts=split(c[14],'-');for(int k:{3,4})for(char*p=parts[k].data();*p;)raw[tactics::coord(p)]=k==3?1:8;
  require(canonical(actual)==canonical(raw));
  out<<src<<","<<c[1]<<","<<c[2]<<","<<c[3]<<","<<c[5]<<","<<-d<<","<<c[10]<<","<<path<<","<<reply<<"\n";
 }
 printf("faster=%d same=%d slower=%d removed=%d added=%d pending=%zu\n",gain,same,loss,dropped,added,todo.size());
 require(!loss&&out&&comparison&&summary);
}
