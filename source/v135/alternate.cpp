#include "plan.hpp"
vector<Old> base;
struct Gap135 { int i,w,lim; };
vector<Gap135> gaps135;
mutex gate;

const string dest135="map/v135/";

// Only replace a black reply after all attempts to extend its original move.
void expand(int j,tactics::Engine&q,vector<Proposal>&proof,int&gap,int&reuse){
 auto [id,w,cap]=gaps135[j];auto&a=base.at(id);
 int d=a.ply+2;
 Ref page(a.pos);
 int m=page.move(w);
 Board b=a.pos;b[w]=8;
 require(!won(b,w)&&cap==a.cap[w]&&cap<=a.lim);
 auto tryMove=[&](int x){
  if(x<0||b.at(x)||x==a.move[w]||!proof.empty())return;
  Board after=b;after[x]=1;
  auto h=direct130(q,after,d,cap);
  if(h.total){proof.push_back({a.pos,w,x,h.total,d,false});return;}
  Ref r(after);
  if(r.i>=0&&all[r.i].upper<=cap){
   proof.push_back({a.pos,w,x,all[r.i].upper,d,true});reuse++;
  }
 };
 tryMove(m);
 if(proof.empty()){
  fill(q,b,1);
  q.nodes=0;q.budget=24000;q.cut=false;q.out.clear();q.saved.clear();
  q.order=0;q.three=true;++q.epoch;
  if(q.attack(min(13,cap-d+1),nullptr)>0&&!q.out.empty())m=q.out[0];
  fill(q,b,-1);
  tryMove(m);
 }
 if(proof.empty())gap=1;
}
int main(){
 start130();
 base=read("v90_variant_wl_v88_reselected_v90_base.csv");
 ifstream in(dest135+"missing.csv");string line;require(getline(in,line));
 while(getline(in,line)){
  auto c=split(line);int i=stoi(c[0]),w=z(c[2]),lim=stoi(c[4]);
  require(base.at(i).move[w]==z(c[3])&&lim==base[i].cap[w]&&!base[i].link[w]);
  gaps135.push_back({i,w,lim});
 }
 vector<int> todo;
 vector<bool> found(gaps135.size());
 for(string file:{"round1","round2"}){
  ifstream prev(dest135+file+".csv");require(getline(prev,line));
  while(getline(prev,line)){
   auto c=split(line);if(stoi(c[9]))found.at(stoi(c[0])-1)=true;
  }
 }
 for(int j=0;j<found.size();j++)if(!found[j])todo.push_back(j);
 ofstream out(dest135+"round3.tmp",ios::binary),csv(dest135+"round3.csv");
 csv<<"task,parent,white,black,ply,deadline,remaining_gaps,reuse,entries,total\n";
 int n=0,ok=0,expanded=0,reused=0;
 parallel129(0,todo.size(),[&](int index,tactics::Engine&q,int){
  int j=todo.at(index);
  vector<Proposal> proof;int gap=0,reuse=0;
  expand(j,q,proof,gap,reuse);
  auto [i,w,cap]=gaps135[j];
  lock_guard<mutex> lock(gate);
  if(!proof.empty()){
   save130(out,j+1,proof);ok++;
   if(proof.size()>1)expanded++;else if(proof.back().inner)reused++;
  }
  csv<<j+1<<","<<i<<","<<pt(w)<<","<<pt(proof.empty()?base[i].move[w]:proof.back().m)<<","<<base[i].ply+2<<","<<cap<<","<<gap<<","<<reuse<<","<<proof.size()<<","<<(proof.empty()?0:proof.back().cap)<<"\n";
  if(++n%500==0||n==todo.size()){
   csv.flush();out.flush();require(csv&&out);
   printf("checked=%d closed=%d expanded=%d reused=%d open=%d\n",n,ok,expanded,reused,n-ok);
  }
 },6);
}
