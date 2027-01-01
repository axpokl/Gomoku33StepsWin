#include "../v136/tasks.hpp"
const string out137="map/v137/";
int main(int argc,char**argv){
 start130();seed136();
 string name="round"+string(argv[1]);
 string s;
 map<int,string> paths;
 ifstream in(out137+name+"jobs.csv");require(getline(in,s));
 while(getline(in,s)){auto c=split(s);paths.emplace(stoi(c[0]),c[2]);}
 map<int,vector<Proposal>> trees;
 ifstream data(out137+name+".tmp",ios::binary);int task;vector<Proposal> tree;
 while(get130(data,task,tree))trees[task]=tree;
 ofstream out(out137+name+"_white.csv"),stats(out137+name+"_coverage.csv");
 out<<"task,white,black,total,source\n";
 stats<<"task,legal,reuse,short,branch,missing,points\n";
 vector<int> ids;for(auto&p:paths)ids.push_back(p.first);
 int total=0,holes=0;
 parallel129(0,ids.size(),[&](int j,tactics::Engine&q,int){
  int id=ids[j];auto [i,w,lim]=gaps135[id-1];auto&a=base[i];
  Board b=a.pos;b[w]=8;b[a.move[w]]=1;
  auto path=paths.at(id);auto pts=split(path,' ');auto real=decode130(path);
  int d=pts.size(),t=0;
  for(;t<8;t++){
   int x=0;while(x<225&&b[x]==real[transform(t,x)])x++;
   if(x==225&&transform(t,w)==z(pts[d-2])&&transform(t,a.move[w])==z(pts[d-1]))break;
  }
  require(t<8&&d==a.ply+2);
  Ref ref(b);map<int,Proposal> lines;
  if(trees.count(id)){
   auto&v=trees.at(id);
   for(int k=0;k+1<v.size();k++)if(v[k].b==b)lines.emplace(v[k].w,v[k]);
  }else if(d+2<=lim){
   Work130 page;page.b=b;page.d=d;page.lim=lim;
   fill(q,b,1);bool lost=q.set[32].n||q.set[40].n||q.set[5].n;fill(q,b,-1);
   if(!lost){level130(page,q,true);for(auto&e:page.edges)lines.emplace(e.w,e);}
  }
  int refs=0,direct=0,branch=0,missing=0;string gaps;
  ostringstream rows;
  for(int x=0;x<225;x++)if(!b[x]){
   int m=-1,cap=0;string kind="gap";
   if(lines.count(x)){
    auto&e=lines.at(x);m=e.m;cap=e.cap;
    if(e.inner){kind="branch";branch++;}else{kind="short";direct++;}
   }else if(ref.cap(x)&&ref.cap(x)<=lim){
    cap=ref.cap(x);m=ref.move(x);kind="v134";refs++;
   }
   string white=pt(transform(t,x));
   if(!cap){missing++;gaps+=(gaps.empty()?"":" ")+white;}
   else require(m>=0&&m<225&&x!=m&&!b[m]&&cap<=lim);
   rows<<id<<","<<white<<","<<(cap?pt(transform(t,m)):"")<<","<<cap<<","<<kind<<"\n";
  }
  require(refs+direct+branch+missing==225-d&&(!trees.count(id)||!missing));
  lock_guard<mutex> lock(gate);
  out<<rows.str();stats<<id<<","<<225-d<<","<<refs<<","<<direct<<","<<branch<<","<<missing<<","<<gaps<<"\n";
  total+=225-d;holes+=missing;
 },5);
 require(out&&stats);printf("tasks=%zu legal=%d gaps=%d\n",ids.size(),total,holes);
}
