#pragma once
#include "farm.hpp"
#include "../v134/current.hpp"
#include <unordered_set>
unordered_map<Key,int,Hash> lookup130;
struct Ref{
 int i=-1,t=0;
 Ref(const Board&b){
  auto it=lookup130.find(canonical(b));if(it!=lookup130.end()){i=it->second;t=orientation(b,all[i].b);}
 }
 int cap(int w)const{return i<0?0:rows[i].cap[rot[t][w]];}
 int move(int w)const{return i<0?-1:rot[inv129[t]][rows[i].m[rot[t][w]]];}
};
void start130(){
 init129();loadCurrent();lookup130.reserve(all.size());rows.resize(all.size());
 for(int i=0;i<all.size();i++){require(lookup130.emplace(canonical(all[i].b),i).second);rows[i].get(i);}
}
struct Goal130{int src,d,target,prior,m,lim;string path;};
vector<Goal130> goals130(){
 vector<Goal130> tasks;ifstream f(folder130+"survey.csv");string line;require(getline(f,line));
 unordered_set<Key,Hash> queued;
 auto push=[&](Goal130 g){if(queued.insert(canonical(decode130(g.path))).second)tasks.push_back(g);};
 while(getline(f,line)){
  auto c=split(line);if(!stoi(c[7])||stoi(c[1])==2)continue;
  push({stoi(c[0]),stoi(c[1]),stoi(c[2]),stoi(c[3]),z(c[6]),max(stoi(c[2]),stoi(c[7])),c[4]});
 }
 ifstream prev("map/v127/anchor_white4.csv");require(getline(prev,line));int n=0;
 while(getline(prev,line)){
  line.erase(remove(line.begin(),line.end(),'"'),line.end());auto c=split(line);
  string path="h8 "+c[0]+" "+c[1];Board b=decode130(path);Ref r(b);require(r.i>=0);
  int w=z(c[2]),m=z(c[3]),goal=stoi(c[4]),old=r.cap(w);n++;
  if(old>goal)push({-n,4,goal,old,m,goal,path+" "+c[2]});
 }
 require(n==444);
 stable_sort(tasks.begin(),tasks.end(),[](auto&a,auto&b){return a.prior-a.target>b.prior-b.target;});
 return tasks;
}
struct Proposal{
 Board b;int w,m,cap,d;
 bool inner;
};
struct Work130{
 Board b{};int d=0,lim=0,n=0,reuse=0,terminal=0;
 vector<int> missing;
 vector<Proposal> edges;
};
Hit direct130(tactics::Engine&q,const Board&b,int d,int lim){
 fill(q,b,1);auto h=testWin(q,d,lim);fill(q,b,-1);return h;
}
void level130(Work130&u,tactics::Engine&q,bool hard){
 Ref ref(u.b);int d=u.d+2,lim=u.lim;
 fill(q,u.b,1);
 require(!q.set[5].n&&!q.set[40].n&&!q.set[32].n);
 int best=-1,freq[225]{};
 for(int w=0;w<225;w++)if(!u.b[w]){
  int old=ref.cap(w);
  if(old&&old<=lim){u.reuse++;continue;}
  q.update(w,8);require(!q.set[40].n);
  bool win=false;bool tried[225]{};
  auto check=[&](int m){
   if(win||m<0||q.board[m]||tried[m])return;
   tried[m]=true;q.update(m,1);auto h=testWin(q,d,lim);q.update(m,-1);
   if(h.total){
    win=true;u.edges.push_back({u.b,w,m,h.total,d,false});
    if(++freq[m]>(best<0?0:freq[best]))best=m;
   }
  };
  check(best);check(ref.move(w));
  if(!win){
   q.nodes=0;q.budget=hard?18000:3000;q.cut=false;q.out.clear();q.saved.clear();q.order=0;q.three=true;++q.epoch;
   if(q.attack(min(13,lim-d+1),nullptr)>0&&!q.out.empty()){int m=q.out[0];check(m);}
  }
  if(!win){
   int score[225]{};
   for(int s:{4,3,2,1})for(int k=0;k<q.set[s].n;k++){
    auto a=q.gaps(q.set[s].ids[k]);
    for(int j=0;j<5-s;j++)score[a[j]]+=s==4?100000:s==3?1000:s==2?25:1;
   }
   for(int a=0;a<(hard?38:6)&&!win;a++){
    int m=max_element(score,score+225)-score;if(!score[m])break;score[m]=0;check(m);
   }
  }
  q.update(w,-8);
  if(!win)u.missing.push_back(w);
 }
 fill(q,u.b,-1);
 require(u.missing.size()+u.reuse+u.edges.size()==225-u.d);
}
Work130 begin130(Goal130 g,tactics::Engine&q,bool hard){
 Work130 u;u.b=decode130(g.path);u.d=g.d+1;u.lim=g.lim;
 require(!u.b[g.m]);u.b[g.m]=1;
 auto h=direct130(q,u.b,u.d,u.lim);
 if(h.total){u.terminal=h.total;return u;}
 if(u.d+2>u.lim){u.missing={-1};return u;}
 level130(u,q,hard);return u;
}
Proposal first130(const Goal130&g,const Work130&u){
 int w=z(split(g.path,' ').back());auto b=decode130(g.path);b[w]=0;
 return {b,w,g.m,u.terminal?u.terminal:g.lim,g.d+1,!u.terminal};
}
void save130(ofstream&out,int src,vector<Proposal>&lines){
 int n=lines.size();require(n>0);out.write((char*)&src,4);out.write((char*)&n,4);
 out.write((char*)lines.data(),n*sizeof(Proposal));require(out);
}
bool get130(ifstream&f,int&src,vector<Proposal>&lines){
 if(f.peek()==EOF)return false;
 int n;require(f.read((char*)&src,4)&&f.read((char*)&n,4)&&n>0&&n<300000);
 lines.resize(n);require(f.read((char*)lines.data(),n*sizeof(Proposal)));return true;
}


