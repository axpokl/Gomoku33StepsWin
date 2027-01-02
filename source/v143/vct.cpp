#include "../v136/tasks.hpp"
#include "vct.hpp"
#include "verify.hpp"
using Q143=vct143::Engine;
void reset143(Q143&q,int o){q.order=o;q.nodes=0;q.budget=5000;q.cut=false;q.out.clear();q.saved.clear();q.three=true;++q.epoch;}
struct Result143{int total=0,kind=0,nodes=0,order=0;vector<Byte> proof;};
Result143 test143(const Board&b,int ply,int cap,Q143&q){
 for(int x=0;x<225;x++)if(b[x])q.update(x,b[x]);
 Result143 r;
 if(!q.set[40].n&&q.set[5].n)r={ply,1};
 if(!r.total&&!q.set[32].n&&!q.set[40].n){
 for(int d=2;d<=min(12,cap-ply)&&!r.total;d+=2){
  for(int order:{192,128,0,1,2,3,4,5,6,7,48,64,80,144}){
   reset143(q,order);auto start=Clock::now();int v=q.solve(d,5000);
   if(v<2||Clock::now()-start>chrono::milliseconds(10))continue;
   check143::Reader reader{};reader.end=q.out.data()+q.out.size();reader.three=q.three;
   Byte stones[225];memcpy(stones,b.data(),225);auto ptr=q.out.data();
   require(q.nodes<=5000&&v<=d&&reader.skip(ptr,v)==reader.end&&reader.replay(stones,ptr,v,true)<=v);
   r={ply+v,q.three?3:2,q.nodes,order,q.out};break;
  }
 }
 }
 for(int x=0;x<225;x++)if(b[x])q.update(x,-b[x]);return r;
}
int main(int argc,char**argv){
 init129();tactics::init();cert::init();vct143::init();check143::init();seed136();string s;
 string name=argc>1?argv[1]:"jobs";vector<vector<string>> jobs;ifstream f("map/v143/"+name+".csv");require(getline(f,s));while(getline(f,s))jobs.push_back(split(s));
 ofstream out("map/v143/"+name+"_vct.csv");
 out<<"task,move,ply,total,kind,nodes,order,proof\n";
 parallel129(0,jobs.size(),[&](int j,tactics::Engine&,int slot){
 thread_local auto engine=make_unique<Q143>();auto&q=*engine;
 auto c=jobs[j];auto seq=split(c[11],' ');int id=stoi(c[0]),d=seq.size(),lim=stoi(c[3]),strict=stoi(c[5]);Board b=decode130(c[11]);
 int original=z(seq.back());b[original]=0;
 vector<int> candidates={original};
 if(id==24659)for(auto m:{"j9","g6","l10"})candidates.push_back(z(m));
 if(c.size()>12&&!c[12].empty()&&z(c[12])!=original)candidates.push_back(z(c[12]));
 if(c[9]=="1"||c[8]=="1"){
 for(int x=0;x<225;x++)if(b[x])q.update(x,b[x]);
 for(int l=1;l<=min(13,lim-d+1);l+=2){
  for(int order:{192,128,0,1,2,3}){
   reset143(q,order);if(q.attack(l,nullptr)>0&&!q.out.empty()&&find(candidates.begin(),candidates.end(),q.out[0])==candidates.end())candidates.push_back(q.out[0]);
  }
 }
 for(int x=0;x<225;x++)if(b[x])q.update(x,-b[x]);
 }
 for(int m:candidates){
  require(!b[m]);b[m]=1;auto r=test143(b,d,lim,q);b[m]=0;
  string code;for(int v:r.proof){code+="0123456789abcdef"[v/16];code+="0123456789abcdef"[v%16];}
  lock_guard<mutex> lock(gate);
  out<<id<<","<<pt(m)<<","<<d<<","<<r.total<<","<<r.kind<<","<<r.nodes<<","<<r.order<<","<<code<<endl;
 }
 },6);
}
