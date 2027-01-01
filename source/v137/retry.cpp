#include "plan.hpp"
struct Test130{int src,idx,cap,found=0,ply,depth=0,reply=-1,budget=0;bool five;};
struct Batch130{int src;vector<Proposal> moves;vector<int> ids;};
Board position(const Proposal&a){
 auto b=a.b;require(!b[a.w]&&!b[a.m]&&a.w!=a.m);b[a.w]=8;require(!won(b,a.w));b[a.m]=1;return b;
}
int main(int argc,char**argv){
 setbuf(stdout,nullptr);init129();tactics::init();cert::init();
 string prefix=argc>1?argv[1]:"";vector<Batch130> batches;
 vector<Test130> tasks;unordered_map<Key,int,Hash> keys;keys.reserve(1300000);
 vector<string> files=prefix.empty()?vector<string>{"simple","deep"}:vector<string>{prefix};
 for(auto file:files){
  ifstream f(folder130+file+".tmp",ios::binary);require(f);
  Batch130 b{};
  while(get130(f,b.src,b.moves)){
   for(int i=0;i<b.moves.size();i++){
    auto&a=b.moves[i];auto p=position(a);auto entry=keys.emplace(canonical(p),tasks.size());
    if(entry.second)tasks.push_back({int(batches.size()),i,a.cap,0,a.d,0,-1,0,won(p,a.m)});
    auto&v=tasks.at(entry.first->second);require(v.ply==a.d);
    v.cap=min(v.cap,a.cap);b.ids.push_back(entry.first->second);
   }
   batches.push_back(move(b));b={};
  }
 }
 printf("batches=%zu unique=%zu\n",batches.size(),tasks.size());
 auto start=Clock::now();int first=0,good=0,direct=0;
 string cache=folder130+prefix+"fixed.csv";ifstream previous(cache);string line;
 if(previous&&getline(previous,line))while(getline(previous,line)){
  auto c=split(line);auto&t=tasks.at(first);
  require(stoi(c[0])==first&&t.cap==stoi(c[2])&&t.ply==stoi(c[1]));
  t.found=stoi(c[3]);t.reply=stoi(c[4]);t.depth=stoi(c[5]);t.budget=stoi(c[6]);
  good+=t.found>0;direct+=t.five;first++;
 }
 require(first==tasks.size());
 ofstream retry(folder130+prefix+"deeper.csv");
 retry<<"id,ply,cap,total,white,depth,budget\n";
 vector<int> hardCases;
 for(int j=0;j<tasks.size();j++)if(!tasks[j].found)hardCases.push_back(j);
 if(!hardCases.empty()){
  Farm workers(4);
  parallel129(0,hardCases.size(),[&](int i,tactics::Engine&,int k){
   auto&t=tasks[hardCases[i]];
   auto b=position(batches[t.src].moves[t.idx]);
   for(int n:{1600000,3500000}){
    auto hit=mate(engines[k],b,t.ply,t.cap,n,n==1600000?2:6);
    if(hit.total){
     t.found=hit.total;t.reply=hit.m;t.depth=hit.depth;t.budget=n;
     break;
    }
   }
  },workers.n);
 }
 for(int id:hardCases){
  auto&t=tasks[id];
  if(t.found)good++;
  retry<<id<<","<<t.ply<<","<<t.cap<<","<<t.found<<","<<t.reply<<","<<t.depth<<","<<t.budget<<"\n";
 }
 require(retry);
 ofstream accepted(folder130+prefix+"verified.tmp",ios::binary),stats(folder130+prefix+"admission.csv");stats<<"source,entries,rejected,admitted\n";int ready=0,moves=0;
 for(auto&b:batches){
  int fail=0;for(int j:b.ids){auto&t=tasks[j];fail+=!t.found||t.found>t.cap;}
  if(!fail){save130(accepted,b.src,b.moves);ready++;moves+=b.moves.size();}
  stats<<b.src<<","<<b.moves.size()<<","<<fail<<","<<!fail<<"\n";
 }
 printf("complete=%d moves=%d unique_passed=%d five=%d excluded=%d\n",ready,moves,good,direct,int(batches.size())-ready);
}





