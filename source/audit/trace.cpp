// Rebuild actual boards from game.book. Compare openings and every v87 edge.
#include "../game/engine.hpp"
#include <iostream>
int debugId,debugW;
#define require(c) do{if(!(c)){fprintf(stderr,"failed %d id=%d w=%d %s\n",__LINE__,debugId,debugW,#c);exit(2);}}while(0)
#include <map>
#include <queue>
#include <set>
using Board=array<Byte,225>;
struct Old{
 int ply=0,lim=0;Board pos{},cap{},move{};int link[225]{};
};
const string dir="map/audit/";
vector<string> split(string line,char sep=','){
 vector<string> r;size_t j=0;for(size_t k;(k=line.find(sep,j))!=string::npos;j=k+1)r.push_back(line.substr(j,k-j));r.push_back(line.substr(j));return r;
}
int z(string x){int p=tolower(x[0])-'a'+15*(stoi(x.substr(1))-1);require(p>=0&&p<225);return p;}
string pt(int p){return string(1,'a'+p%15)+to_string(p/15+1);}
vector<Old> read(string path){
 ifstream f(dir+path);string s;require(bool(getline(f,s)));vector<Old>out;out.reserve(6554);
 while(getline(f,s)){
  debugId=out.size();auto c=split(s);require(c.size()==13&&stoi(c[0])==int(out.size()));auto&a=out.emplace_back();a.ply=stoi(c[2]);a.lim=stoi(c[5]);
  for(int j:{3,4})for(char*u=c[j].data();*u;){int m=tactics::coord(u);require(!a.pos[m]);a.pos[m]=j==3?1:8;}
  auto add=[&](int w,int m,int d){debugW=w;require(w!=m&&!a.pos[w]&&!a.pos[m]&&!a.cap[w]&&d>=a.ply+2&&d<=a.lim&&d%2);a.move[w]=m;a.cap[w]=d;};
  int d=0;
  for(auto&u:split(c[10],' '))if(!u.empty()&&u!="|"){if(auto k=u.find('=');k!=string::npos){d=stoi(u);u.erase(0,k+1);}add(z(u),z(c[9]),d);}
  for(auto&u:split(c[11],' '))if(!u.empty()){auto v=split(u,':');add(z(v.at(0)),z(v.at(1)),stoi(v.at(2)));}
  for(auto&u:split(c[12],' '))if(!u.empty()){auto v=split(u,':');a.link[z(v.at(0))]=8*stoi(v.at(1))+stoi(v.at(2));}
  for(int w=0;w<225;w++)require(bool(a.pos[w])!=bool(a.cap[w]));
 }
 require(out.size()==6554);return out;
}
struct Node{Board pos{};int id=0,d=0,hi=0,old=-1,t=0;};
vector<Node>g;vector<int>ix(3000000,-1);
struct Stats{
 int rows=0,seen=0,up=0,down=0,equal=0,moved=0,sameup=0,pup=0,leafup=0;
 void edge(int b,int x,int c,int y){seen++;up+=y>x;down+=y<x;equal+=x==y;moved+=b!=c;sameup+=b==c&&y>x;}
 void print(string s){cout<<s;if(rows)cout<<" parents="<<rows<<" over="<<pup;cout<<" edges="<<seen<<" up="<<up<<" down="<<down<<" equal="<<equal<<" other_black="<<moved<<" same_black_up="<<sameup<<"\n";}
};
void inspect(const map<Board,pair<int,int>>&boards,vector<int>&which){
 book.open();g.reserve(515530);g.emplace_back();g[0].pos[112]=1;g[0].d=1;ix[0]=0;
 int all=0,nlinks=0;
 for(int k=0;k<int(g.size());k++){
  debugId=k;require(g.capacity()>=515530&&g.size()<=515530);auto&u=g[k];auto p=book.page(u.id);auto it=boards.find(u.pos);
  if(it!=boards.end()){u.old=it->second.first;u.t=it->second.second;which[u.old]=k;}
  for(int w=0;w<225;w++){
   require(bool(p.cap[w])!=bool(u.pos[w]));if(!p.cap[w])continue;int m=p.move[w];require(m!=w&&!u.pos[m]);u.hi=max(u.hi,int(p.cap[w]));all++;
   if(int l=p.link[w]){
    nlinks++;int id=l/8;auto&j=ix.at(id);
    if(j<0){require(g.size()<515530);j=g.size();auto&c=g.emplace_back();c.id=id;c.d=u.d+2;for(int h=0;h<225;h++){int v=transform(l%8,h);c.pos[h]=v==w?8:v==m?1:u.pos[v];}}
    else{require(g[j].d==u.d+2);for(int h=0;h<225;h++){int v=transform(l%8,h);require(g[j].pos[h]==(v==w?8:v==m?1:u.pos[v]));}}
   }
  }
 }
 require(g.size()==515530&&all==109348676&&nlinks==542885);
 for(auto&u:g){auto p=book.page(u.id);for(int w=0;w<225;w++)if(p.link[w])require(p.cap[w]==g[ix.at(p.link[w]/8)].hi);}
 cout<<"game="<<g.size()<<" edges="<<all<<" links="<<nlinks<<" no_inversions=1\n";
}
#ifndef AUDIT_LIBRARY
int main(int argc,char**argv){
 auto old=read("v87.csv"),v90=read("v90_variant_wl_v88_reselected_v90_base.csv");
 auto delta=vector<Board>(6554);string line;
 ifstream v94(dir+"v94_ancestors.csv");require(bool(getline(v94,line)));
 while(getline(v94,line)){auto a=split(line);if(a[0]=="0")delta.at(stoi(a[1]))[z(a[2])]=stoi(a[8]);}
 map<Board,pair<int,int>> boards;
 vector<int>which(old.size(),-1);
 Stats stage,common,orig,added;
 vector<Board>raw(old.size());
 int links=0,oldbad=0,conflict=0;
 for(int i=0;i<int(old.size());i++){
  debugId=i;auto&a=old[i];auto&b=v90[i];require(a.pos==b.pos);
  for(int t=0;t<8;t++){Board bb{};for(int k=0;k<225;k++)bb[transform(t,k)]=a.pos[k];auto it=boards.emplace(bb,make_pair(i,t));if(!it.second&&it.first->second.first!=i)conflict++;}
  for(int w=0;w<225;w++)if(a.cap[w]){
   stage.edge(a.move[w],a.cap[w],b.move[w],b.cap[w]);
   if(int code=a.link[w]){
    auto&c=old.at(code/8);links++;require(c.ply==a.ply+2);oldbad+=c.lim>a.cap[w];
    for(int k=0;k<225;k++){int u=transform(code%8,k);require(c.pos[u]==(k==w?8:k==a.move[w]?1:a.pos[k]));}
   }
  }
  stage.pup+=b.lim>a.lim;stage.rows++;
 }
 stage.print("v87_to_v90");cout<<"old_links="<<links<<" looser_than_edge="<<oldbad<<" aliases="<<conflict<<endl;
 ifstream moves("map/v86/wl_v74_fix2_h8_33_mono_fast_few_sym_same_rapfi_moves.csv");require(bool(getline(moves,line)));
 int v86=0,v86bad=0;while(getline(moves,line)){auto x=split(line);int i=stoi(x[0]),w=z(x[4]);auto&p=old.at(i);
  require(p.link[w]/8==stoi(x[10])&&p.move[w]==z(x[7]));raw[i][w]=stoi(x[9]);v86bad+=p.cap[w]>raw[i][w];v86++;
 }require(v86==7173);
 cout<<"v86_to_v87 original="<<v86<<" over="<<v86bad<<endl;
 inspect(boards,which);
 ofstream opening(dir+"openings.csv"),rows(dir+"parents.csv"),edges(dir+"retained.csv");
 string h="old_parent,game_parent,white,old_black,game_black,existed_v86,v86,v87,v90,v94_raised_to,game,excess\n";
 opening<<h;edges<<h;
 rows<<"v87,game,ply,old_limit,game_limit,above_limit,above_each_white_limit,black_changes,transform\n";
 for(int i=0;i<int(old.size());i++){
  int k=which[i];auto&a=old[i];if(k<0){rows<<i<<",,"<<a.ply<<","<<a.lim<<",,,,,\n";continue;}
  auto&u=g[k];auto p=book.page(u.id);int prior=common.up,changes=common.moved,above=0;
  for(int w=0;w<225;w++)if(a.cap[w]){
   int q=transform(u.t,w),m=-1;for(int j=0;j<225;j++)if(transform(u.t,j)==p.move[q]){m=j;break;}
   int v=p.cap[q],lim=a.cap[w];require(v&&m>=0);
   common.edge(a.move[w],lim,m,v);(raw[i][w]?orig:added).edge(a.move[w],lim,m,v);
   above+=v>a.lim;
   if(raw[i][w]||i==0||i==1977||i==1080){
    ostringstream line;line<<i<<","<<u.id<<","<<pt(w)<<","<<pt(a.move[w])<<","<<pt(m)<<","<<!!raw[i][w]<<","<<int(raw[i][w])<<","<<lim<<","<<int(v90[i].cap[w])<<","<<int(delta[i][w])<<","<<v<<","<<max(0,v-lim)<<"\n";
    if(raw[i][w])edges<<line.str();if(!i||i==1977||i==1080)opening<<line.str();
   }
  }
  rows<<i<<","<<u.id<<","<<a.ply<<","<<a.lim<<","<<u.hi<<","<<above<<","<<common.up-prior<<","<<common.moved-changes<<","<<u.t<<"\n";
  common.rows++;common.pup+=u.hi>a.lim;
 }
 common.print("game_vs_v87");orig.print("retained");added.print("added");
 return argc>1&&string(argv[1])=="--strict"&&(common.up||common.rows!=int(old.size()))?3:0;
}
#endif

