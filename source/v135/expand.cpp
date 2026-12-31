#include "plan.hpp"
vector<Old> base;
struct Gap135 { int i,w,lim; };
vector<Gap135> gaps135;
mutex gate;

const string dest135="map/v135/";

void expand(int j,tactics::Engine&q,vector<Proposal>&proof,int&gap,int&reuse){
 auto [id,w,cap]=gaps135[j];
 auto&a=base.at(id);
 int d=a.ply+2,m=a.move[w];
 Board b=a.pos;b[w]=8;b[m]=1;
 require(cap<=a.cap[w]&&cap>=d&&cap<=a.lim&&!won(b,w));
 auto h=direct130(q,b,d,cap);
 if(h.total){proof.push_back({a.pos,w,m,h.total,d,false});return;}
 Ref known(b);
 if(known.i>=0&&all[known.i].upper<=cap){
  proof.push_back({a.pos,w,m,all[known.i].upper,d,true});reuse=1;return;
 }
 if(d+2>cap||won(b,m)){gap=-1;return;}
 Work130 page;
 page.b=b;page.d=d;page.lim=cap;
 fill(q,b,1);
 bool lost=q.set[32].n||q.set[40].n;
 fill(q,b,-1);
 if(lost){gap=-2;return;}
 level130(page,q,false);
 reuse=page.reuse;
 gap=page.missing.size();
 if(gap)return;
 int high=d;
 for(auto&e:page.edges)high=max(high,e.cap);
 for(int z=0;z<225;z++)if(!b[z]&&known.cap(z)<=cap)high=max(high,known.cap(z));
 require(high<=cap&&page.edges.size()+reuse==225-d);
 proof=move(page.edges);
 proof.push_back({a.pos,w,m,high,d,true});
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
 ofstream out(dest135+"round1.tmp",ios::binary),csv(dest135+"round1.csv");
 csv<<"task,parent,white,black,ply,deadline,remaining_gaps,reuse,entries,total\n";
 int n=0,ok=0,expanded=0,reused=0;
 parallel129(0,gaps135.size(),[&](int j,tactics::Engine&q,int){
  vector<Proposal> proof;int gap=0,reuse=0;
  expand(j,q,proof,gap,reuse);
  auto [i,w,cap]=gaps135[j];
  lock_guard<mutex> lock(gate);
  if(!proof.empty()){
   save130(out,j+1,proof);ok++;
   if(proof.size()>1)expanded++;else if(proof.back().inner)reused++;
  }
  csv<<j+1<<","<<i<<","<<pt(w)<<","<<pt(base[i].move[w])<<","<<base[i].ply+2<<","<<cap<<","<<gap<<","<<reuse<<","<<proof.size()<<","<<(proof.empty()?0:proof.back().cap)<<"\n";
  if(++n%500==0||n==gaps135.size()){
   csv.flush();out.flush();require(csv&&out);
   printf("checked=%d closed=%d expanded=%d reused=%d open=%d\n",n,ok,expanded,reused,n-ok);
  }
 },12);
}
