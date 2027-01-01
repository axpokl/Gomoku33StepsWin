#include "../v136/tasks.hpp"
int main(){
 setbuf(stdout,nullptr);init129();tactics::init();cert::init();seed136();
 map<int,vector<string>> proofs;string s;
 ifstream proof("map/v137/proof_bounds.csv");require(getline(proof,s));
 while(getline(proof,s)){auto c=split(s);proofs[stoi(c[0])]=c;}
 vector<vector<string>> jobs;ifstream in("map/v138/searchjobs.csv");require(getline(in,s));
 while(getline(in,s)){auto c=split(s);if(proofs.at(stoi(c[0]))[5]=="0")jobs.push_back(c);}
 Farm farm(5);ofstream out("map/v138/deep.csv");
 out<<"task,strict,original,strict_found,original_found,estimate,depth,budget,path\n";
 int done=0,won=0;
 parallel129(0,jobs.size(),[&](int j,tactics::Engine&,int k){
  auto&c=jobs[j];int cap=stoi(c[1]),old=stoi(c[2]);
  auto b=decode130(c[3]);int ply=split(c[3],' ').size(),used=0;Choice v{};
  for(int n:{24000000,60000000}){used=n;v=mate(engines[k],b,ply,cap,n,n==24000000?2:6);if(v.total)break;}
  int strict=v.total,original=0;
  if(strict)original=strict;
  else if(old==cap)original=0;
  else {auto h=mate(engines[k],b,ply,old,4000000,3);original=h.total;}
  lock_guard<mutex> lock(gate);
  out<<c[0]<<","<<cap<<","<<old<<","<<strict<<","<<original<<","<<v.estimate<<","<<v.depth<<","<<used<<","<<c[3]<<"\n";out.flush();
  won+=strict>0;
  printf("checked=%d/%zu within=%d unknown=%d\n",++done,jobs.size(),won,done-won);
 },farm.n);
}
