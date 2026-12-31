#include "plan.hpp"
struct Wl{int cap,id;};
unordered_map<Key,Wl,Hash> wl;
void readWl(){
 ifstream f(folder130+"wl.csv.tmp");string s;require(getline(f,s));int n=0;
 while(getline(f,s)){
  auto a=split(s);n++;int d=stoi(a[7]),score=stoi(a[4]),v=stoi(a[10]);
  if(d>33||v<d||v>33||!(v%2))continue;
  bool ok=d%2?(a[3]=="w"&&score<-10000&&(a[6]=="upper"||a[6]=="exact")):
      (a[3]=="l"&&score>10000&&(a[6]=="lower"||a[6]=="exact"));
  if(!ok)continue;
  require(v==d+30000-abs(score));auto k=split(a[2],'-');Board b{};
  for(int j:{3,4})for(char*p=k[j].data();*p;){int x=tactics::coord(p);require(!b[x]);b[x]=j==3?1:8;}
  if(!b[112])continue;auto&e=wl[canonical(b)];if(!e.cap||v<e.cap)e={v,stoi(a[0])};
 }
 printf("wl_rows=%d usable=%zu\n",n,wl.size());require(n==1219272);
}
Wl target(const Board&b){
 auto it=wl.find(canonical(b));return it==wl.end()?Wl{}:it->second;
}
vector<pair<int,int>> wlMoves(Board b,int cap){
 vector<pair<int,int>> out;
 for(int m=0;m<225;m++)if(!b[m]){
  b[m]=1;auto v=target(b);b[m]=0;
  if(v.cap&&v.cap<=cap)out.emplace_back(v.cap,m);
 }
 sort(out.begin(),out.end());return out;
}
