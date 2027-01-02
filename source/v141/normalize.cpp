#include "../v136/tasks.hpp"
#include "large.hpp"
const string normdir141="map/v141/";
struct Tree{
 map<Board,map<int,Proposal>> pages;
 map<Board,int> done;
 vector<Proposal> clean;
 bool ok=true;
 int rebuild(Proposal e){
 if(!e.inner){clean.push_back(e);return e.cap;}
 auto b=e.b;b[e.w]=8;b[e.m]=1;
 auto it=pages.find(b);
 if(it==pages.end()){clean.push_back(e);return e.cap;}
 if(!done.count(b)){
  Ref ref(b);int high=0;
  for(int w=0;w<225;w++)if(!b[w]){
   auto child=it->second.find(w);
   int c=child==it->second.end()?ref.cap(w):rebuild(child->second);
   require(c);high=max(high,c);
  }
  done[b]=high;
 }
 if(done[b]>e.cap)ok=false;
 e.cap=done[b];clean.push_back(e);return e.cap;
 }
};
int main(){
 start130();string l;map<int,string> jobs;map<int,int> round;
 ifstream j(normdir141+"round19jobs.csv");require(getline(j,l));string header=l;
 while(getline(j,l))jobs[stoi(split(l)[0])]=l;
 ifstream a(normdir141+"verified/audit.csv");require(getline(a,l));
 while(getline(a,l)){auto c=split(l);if(stoi(c[1])>=21&&c[13]=="1")round[stoi(c[0])]=stoi(c[1]);}
 ofstream out(normdir141+"round23.tmp",ios::binary),log(normdir141+"round23.csv"),tasks(normdir141+"round23jobs.csv");
 log<<"task,source,before,after,old_cap,new_cap,ok\n";tasks<<header<<"\n";
 for(int r:{21,22}){
  ifstream f(normdir141+"round"+to_string(r)+".tmp",ios::binary);int id;vector<Proposal> v;
  while(get141(f,id,v))if(round.count(id)&&round.at(id)==r){
   Tree tree;
   for(int i=0;i+1<v.size();i++){
    auto&e=v[i];auto&row=tree.pages[e.b];auto it=row.find(e.w);
    if(it==row.end()||tie(e.cap,e.inner,e.m)<tie(it->second.cap,it->second.inner,it->second.m))row[e.w]=e;
   }
   int high=tree.rebuild(v.back());
   log<<id<<","<<r<<","<<v.size()<<","<<tree.clean.size()<<","<<v.back().cap<<","<<high<<","<<tree.ok<<"\n";
   if(tree.ok){tasks<<jobs.at(id)<<"\n";save141(out,id,tree.clean);}
  }
 }
}
