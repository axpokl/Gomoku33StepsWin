// Apply the original constraints before expanding. Preserve the old edge ceilings
// even for defensive points missing from wl. Shared children take the minimum.
#include "plan.hpp"
const string dir135="map/v135/";
int main(){
 setbuf(stdout,nullptr);
 tactics::init();cert::init();
 auto pages=read("v90_variant_wl_v88_reselected_v90_base.csv");
 vector<Board> original;
 for(auto&a:pages)original.push_back(a.cap);
 string line;
 ifstream src(dir135+"source_limits.csv");
 require(getline(src,line));int tightened=0;
 while(getline(src,line)){
  auto c=split(line);int i=stoi(c[0]),w=z(c[1]),lim=stoi(c[6]);
  auto&a=pages.at(i);require(lim<a.cap[w]&&a.cap[w]==stoi(c[2])&&lim%2);
  a.cap[w]=lim;tightened++;
 }
 vector<string> path(pages.size());
 vector<array<int,225>> orientation135(pages.size());
 path[0]="h8";iota(orientation135[0].begin(),orientation135[0].end(),0);
 for(int d=1;d<=31;d+=2)for(int i=0;i<pages.size();i++){
  auto&a=pages[i];if(a.ply!=d)continue;
  require(!path[i].empty());
  for(int w=0;w<225;w++)if(a.cap[w]){
   a.cap[w]=min(int(a.cap[w]),a.lim);
   if(!a.link[w])continue;
   int link=a.link[w],child=link/8;
   auto&b=pages.at(child);
   require(b.ply==d+2);
   b.lim=min(b.lim,int(a.cap[w]));
   if(path[child].empty()){
    auto&xy=orientation135[i];
    path[child]=path[i]+" "+pt(xy[w])+" "+pt(xy[a.move[w]]);
    for(int x=0;x<225;x++){
     int y=transform(link%8,x);
     require(b.pos[y]==(w==x?8:x==a.move[w]?1:a.pos[x]));
     orientation135[child][y]=xy[x];
    }
   }
  }
 }
 ifstream f(dir135+"verified.dat",ios::binary);
 vector<Board> prior(pages.size());
 for(auto&b:prior){
  require(f.read((char*)b.data(),225));
  f.seekg(450,ios::cur);
 }
 ifstream in(dir135+"missing.csv");require(getline(in,line));
 vector<array<int,225>> tasks(pages.size());
 int task=0;
 while(getline(in,line)){
  auto c=split(line);tasks.at(stoi(c[0]))[z(c[2])]=++task;
 }
 ofstream out(dir135+"inherited.csv");
 out<<"parent,white,black,old,target,was_proved,strict,task,child,path\n";
 int changed=0,links=0,passes=0,holes=0,unknown=0;
 auto engine=make_unique<tactics::Engine>();
 for(int i=0;i<pages.size();i++){
  auto&a=pages[i];auto&xy=orientation135[i];
  for(int w=0;w<225;w++)if(a.cap[w]<original[i][w]){
   int m=a.move[w],d=a.ply+2,cap=a.cap[w],old=prior[i][w],upper=0;
   changed++;
   if(a.link[w])links++;
   else if(old&&old<=cap){upper=old;passes++;}
   else{
    Board b=a.pos;b[w]=8;b[m]=1;require(!won(b,w));
    auto h=direct130(*engine,b,d,cap);
    upper=h.total;
    if(upper)passes++;
    else if(old)holes++;
    else unknown++;
   }
   out<<i<<","<<pt(w)<<","<<pt(m)<<","<<int(original[i][w])<<","<<cap<<","<<old<<","<<upper<<","<<tasks[i][w]<<","<<a.link[w]/8<<","<<path[i]<<" "<<pt(xy[w])<<" "<<pt(xy[m])<<"\n";
  }
 }
 ofstream paths(dir135+"routes.csv");paths<<"id,local_white,local_black,ply,deadline,path\n";
 for(int i=0;i<pages.size();i++){
  auto&a=pages[i];auto&xy=orientation135[i];
  for(int w=0;w<225;w++)if(tasks[i][w]){
   paths<<tasks[i][w]<<","<<pt(w)<<","<<pt(a.move[w])<<","<<a.ply+2<<","<<int(a.cap[w])<<","<<path[i]<<" "<<pt(xy[w])<<" "<<pt(xy[a.move[w]])<<"\n";
  }
 }
 require(paths&&out);
 printf("direct=%d tightened=%d links=%d leaves_within=%d new_gaps=%d prior_gaps=%d tasks=%d\n",tightened,changed,links,passes,holes,unknown,task);
}
