#include "base.hpp"
#include "tree.hpp"
struct Root129{Board b;int m,id,cap;};
unordered_map<Key,Root129,Hash> tr129;
Filter matches129;
int main(int argc,char**argv){
 readRows("next");readBranches();
 ifstream in(base129+"sub_rapfi.csv"),mp(base129+"sub_mapping.csv"),path(base129+"priorities.csv");
 string line;require(getline(in,line)&&getline(mp,line)&&getline(path,line));map<int,string> paths;
 vector<int> passed;set<int> failed;
 while(getline(path,line)){auto c=split(line);paths[stoi(c[0])]=c[6];}
 while(getline(in,line)){auto c=split(line);require(stoi(c[0])==passed.size());passed.push_back(stoi(c[11]));}
 map<int,int> tested;while(getline(mp,line)){
  auto c=split(line);int k=stoi(c[0]);tested[k]++;if(!passed.at(stoi(c[3])))failed.insert(k);
 }
 ofstream promoted(base129+"adopted.csv");promoted<<"trial,source,path,black,pages,checked,cap\n";
 int first=all.size(),a=2700000;
 set<int> taken;
 for(int arg=1;arg<argc;arg++){
  int k=stoi(argv[arg]);auto&g=subs.at(k);auto&t=g.front();
  if(failed.count(k)||taken.count(t.src))continue;
  int n=1;for(auto&v:g)n+=225-v.d;require(tested[k]==n);
  taken.insert(t.src);int w=z(split(paths.at(t.src),' ').back());Board b=t.b;b[w]=b[t.m]=0;
  b[w]=8;matches129.add(b);require(tr129.emplace(canonical(b),Root129{b,t.m,a,t.h}).second);
  for(auto&v:g){
   int id=a+v.page;require(seen.at(id)<0);seen[id]=all.size();
   all.push_back({v.b,id,v.d,v.h});auto&r=rows.emplace_back();r.high=v.h;r.cap=v.cap;r.m=v.reply;
   for(int x=0;x<225;x++)if(v.child[x])r.link[x]=(a+v.child[x])*8;
  }
  promoted<<k<<","<<t.src<<","<<paths.at(t.src)<<","<<pt(t.m)<<","<<g.size()<<","<<n<<","<<t.h<<"\n";
  a+=g.size();
 }
 int count=0;
 for(int i=0;i<first;i++){
  Finger h(all[i].b);auto&r=rows[i];
  for(int w=0;w<225;w++)if(r.cap[w]&&matches129.has(h.key(w))){
   auto b=all[i].b;b[w]=8;auto it=tr129.find(canonical(b));if(it==tr129.end())continue;
   auto&t=it->second;int frame=orientation(t.b,b);int m=rot[frame][t.m];require(!b[m]&&t.cap<r.cap[w]);
   r.m[w]=m;r.link[w]=8*t.id+frame;r.cap[w]=t.cap;count++;
  }
 }
 require(count>=taken.size());markReachable129();
 unordered_map<Key,int,Hash> choose;
 for(int i=first;i<all.size();i++){
  auto a=choose.emplace(canonical(all[i].b),i);
  if(!a.second&&rows[a.first->second].high>rows[i].high)a.first->second=i;
 }
 for(int i=first;i<all.size();i++)for(auto&l:rows[i].link)if(l){
  int j=seen.at(l/8),k=choose.at(canonical(all[j].b));
  if(j!=k)l=all[k].id*8+compose[l%8][orientation(all[k].b,all[j].b)];
 }
 markReachable129();
 // The pre-fold graph also supplies the certified continuations for
 // entries which are too expensive in the actual orientation of play.
 openCompact(book);applyPublished(book);
 unordered_map<Key,int,Hash> restored;
 vector<int> queue;
 for(auto [id,w]:vector<pair<int,int>>{{261972,115},{981,173}})queue.push_back(id*225+w);
 for(int k=0;k<queue.size();k++){
  int i=seen.at(queue[k]/225),w=queue[k]%225;auto&v=all.at(i);auto&r=rows[i];
  auto p=book.page(v.id);int l=p.link[w],m=p.move[w],id=l/8;
  require(l&&r.m[w]==m&&p.cap[w]<=r.cap[w]);
  r.link[w]=l;r.cap[w]=p.cap[w];
  if(seen.at(id)>=0)continue;
  Board b=v.b;b[w]=8;b[m]=1;Position branch;branch.id=id;branch.ply=v.ply+2;branch.upper=p.cap[w];
  for(int j=0;j<225;j++)branch.b[j]=b[rot[l%8][j]];
  int ix=all.size();seen[id]=ix;all.push_back(branch);rows.emplace_back().get(ix);
  for(int x=0;x<225;x++)if(rows[ix].link[x])queue.push_back(id*225+x);
  require(queue.size()<10000);
 }
 printf("restored_edges=%zu\n",queue.size());
 // Resolve transpositions between new branches, expanded pages and
 // the entire retained book by exact equality of both stone sets.
 struct Response{Board b;int m,l,d;};
 unordered_map<Key,Response,Hash> responses;
 Filter before129,after129;
 for(int i=first;i<all.size();i++)if(rows[i].keep||all[i].id<2700000){
  auto&v=all[i];auto&r=rows[i];restored[canonical(v.b)]=i;after129.add(v.b);
  for(int w=0;w<225;w++)if(r.cap[w]){
   Board b=v.b;b[w]=8;before129.add(b);responses.emplace(canonical(b),Response{b,r.m[w],r.link[w],r.cap[w]});
  }
 }
 struct Pair129{int i,w;};vector<Pair129> pending;
 for(int i=0;i<all.size();i++){
  auto&v=all[i];auto&r=rows[i];if(i<first&&!r.keep)continue;
  Finger f(v.b);
  for(int w=0;w<225;w++)if(r.cap[w]){
   if(before129.has(f.key(w))){
    Board b=v.b;b[w]=8;auto it=responses.find(canonical(b));if(it!=responses.end()){
     auto&res=it->second;if(r.cap[w]<res.d||(r.cap[w]==res.d&&i<first))res={b,r.m[w],r.link[w],r.cap[w]};
     pending.push_back({i,w});continue;
    }
   }
   if(!r.link[w]&&after129.has(f.key(w,r.m[w])))pending.push_back({i,w});
  }
 }
 int unified=0;
 for(auto a:pending){
  auto&v=all[a.i];auto&r=rows[a.i];int w=a.w;
  Board b=v.b;b[w]=8;auto it=responses.find(canonical(b));
  if(it!=responses.end()){
   auto&s=it->second;int t=orientation(s.b,b),m=rot[t][s.m];
   if(m!=r.m[w]||s.d<r.cap[w]){
    require(s.d<=r.cap[w]);unified++;
    r.m[w]=m;r.cap[w]=s.d;r.link[w]=s.l?s.l/8*8+compose[t][s.l%8]:0;
   }
  }
  b[r.m[w]]=1;auto p=restored.find(canonical(b));
  if(!r.link[w]&&p!=restored.end()){
   int j=p->second;printf("resolved overlap=%d leaf=%d cap=%d parent=%d\n",all[j].id,v.id,r.cap[w],rows[j].high);
   require(rows[j].high<=r.cap[w]);r.link[w]=8*all[j].id+orientation(all[j].b,b);r.cap[w]=rows[j].high;
  }
 }
 printf("unified=%d\n",unified);markReachable129();
 vector<Position> sorted;vector<Row> newrows;
 vector<int> order;
 for(int i=0;i<all.size();i++)if(rows[i].keep)order.push_back(i);
 stable_sort(order.begin(),order.end(),[](int x,int y){return all[x].ply<all[y].ply;});
 sorted.reserve(order.size());newrows.reserve(order.size());fill(seen.begin(),seen.end(),-1);
 unordered_map<Key,int,Hash> pages;int dup=0;
 for(int i:order){
  auto&v=all[i];auto r=pages.emplace(canonical(v.b),v.id);
  if(!r.second){printf("duplicate id=%d earlier=%d\n",v.id,r.first->second);dup++;}
  seen[v.id]=sorted.size();sorted.push_back(v);newrows.push_back(rows[i]);
 }
 require(!dup);all.swap(sorted);rows.swap(newrows);
 for(int i=int(all.size())-1;i>=0;i--){
  auto&r=rows[i];int h=0;
  for(int w=0;w<225;w++)if(r.cap[w]){
   if(r.link[w]){
    int cap=rows.at(seen.at(r.link[w]/8)).high;require(cap<=r.cap[w]);r.cap[w]=cap;
   }
   h=max(h,int(r.cap[w]));
  }
  require(h<=r.high);all[i].upper=r.high=h;
 }
 printf("branches=%zu changed=%d\n",taken.size(),count);
 storeRows("final");
}
