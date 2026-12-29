#pragma once
#define KEEP_ENTRIES
#include "../v123/tactics.hpp"
#define main initialSearch
#include "search.cpp"
#undef main
vector<int> nextId;
int inv[8][225];
map<int,Ext> roots;
set<int> selected;
int stage(Ext &r,int id,int w,Board b,int d,int goal,bool emit){
 require(!b[w]&&!b[r.m]&&r.m!=w);
 int cap=r.cap;
 if(!r.next.empty()){
  require(!cap&&r.next.size()==225-d);auto c=b;c[w]=8;c[r.m]=1;
  require(!won(c,w)&&!won(c,r.m));
  for(auto&[z,s]:r.next)cap=max(cap,stage(s,id,z,c,d+2,goal,emit));
 }else require(d<=cap&&cap<=d+12);
 require(cap<=goal);
 if(emit){
  addTask(b,id,w,r.m,d,cap,goal,r.next.empty()?r.order:-1);
  nextId.push_back(r.next.empty()?0:id*8);
 }
 return cap;
}
void selectEdge(int i){
 auto&e=todo[i];require(e.total&&e.total<=e.goal);
 if(!e.inherited){selected.insert(i);return;}
 for(int w=0;w<225;w++)if(values[e.child][w]>goals[e.child])selectEdge(lookup.at({e.child,w}));
}
string pathToGap(int i,int rot,string path){
 auto&e=todo[i];require(!e.total);
 path+=" "+pt(transform(rot,e.w))+" "+pt(transform(rot,e.m));
 if(e.child<0)return path;
 int x=book.page(g[e.k].id).link[e.w]%8,r=0;
 for(;r<8;r++)if(transform(r,17)==transform(rot,transform(x,17)))break;
 require(r<8);
 for(int w=0;w<225;w++)if(values[e.child][w]>goals[e.child]){
  int j=lookup.at({e.child,w});if(!todo[j].total)return pathToGap(j,r,path);
 }
 require(false);return "";
}
void prepareOuter(){
 static bool ready=false;if(ready)return;ready=true;
 tactics::init();cert::init();prepare();
 for(int t=0;t<8;t++)for(int w=0;w<225;w++)inv[t][transform(t,w)]=w;
 worklist.clear();known.clear();edges123.clear();incoming=0;
 for(string file:{"search.csv","retry.csv"}){
  ifstream f(folder+file);string l;require(getline(f,l));
  while(getline(f,l)){
   auto c=split(l);char*p=c[1].data();int w=tactics::coord(p),m=tactics::coord(p);
   auto*a=&roots[lookup.at({ix.at(stoi(c[0])),w})];
   while(true){
    require(a->m==-1||a->m==m);a->m=m;
    if(!*p)break;
    w=tactics::coord(p);m=tactics::coord(p);a=&a->next[w];
   }
   require(!a->cap&&a->next.empty());a->cap=stoi(c[2]);a->order=stoi(c[3]);
  }
 }
 for(int i=int(todo.size())-1;i>=0;i--){
  auto&e=todo[i];auto&u=g[e.k];
  e.inherited=inherited(e);
  if(!e.inherited&&roots.count(i))e.total=stage(roots.at(i),u.id,e.w,u.pos,u.d+2,e.goal,false);
 }
 ofstream prog(folder+"openings.csv"),detail(folder+"white4.csv");
 prog<<"white2,black3,goal,old_missing,candidate_missing,candidate_total\n";
 detail<<"white2,black3,white4,goal,old,candidate,first_pending_path\n";
 auto root=book.page(0);int gains=0,left=0;
 for(int x=0;x<225;x++)if(x!=112){
  int j=ix.at(root.link[x]/8);if(!goals[j])continue;
  int rot=root.link[x]%8,old=0,bad=0,high=0;
  string prefix=pt(x)+","+pt(root.move[x])+",";
  for(int w=0;w<225;w++)if(values[j][w]){
   int v=values[j][w];
   if(v>goals[j]){
    old++;int i=lookup.at({j,w});int n=todo[i].total;
    string path;
    if(n){selectEdge(i);gains++;v=n;}
    else{left++;bad++;path=pathToGap(i,rot,"h8 "+pt(x)+" "+pt(root.move[x]));}
    detail<<prefix<<pt(transform(rot,w))<<","<<goals[j]<<","<<int(values[j][w])<<","<<n<<","<<path<<"\n";
   }
   high=max(high,v);
  }
  prog<<prefix<<goals[j]<<","<<old<<","<<bad<<","<<high<<"\n";
 }
 require(prog&&detail);
 ofstream keys(folder+"positions.csv");
 keys<<"task,black_stones,white_stones\n";
 for(int i:selected){
  auto&e=todo[i];auto&u=g[e.k];
  require(stage(roots.at(i),u.id,e.w,u.pos,u.d+2,e.goal,true)==e.total);
 }
 int k=0;
 for(auto&t:worklist){
  string b,w;for(int j=0;j<225;j++)if(t.pos[j])(t.pos[j]==8?w:b)+=pt(j);
  keys<<k++<<","<<b<<","<<w<<"\n";
 }
 require(keys);
 printf("gains=%d remaining=%d selected=%zu entries=%zu tasks=%zu\n",gains,left,selected.size(),edges123.size(),worklist.size());
}
