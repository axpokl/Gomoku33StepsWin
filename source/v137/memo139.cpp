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
 previous.close(); int warmed=0;
 for(int round=1;round<=12;round++){
  if(round==9)continue;
  string folder=round<=5?"map/v135/":round<=7?"map/v136/":"map/v137/";
  string name="round"+to_string(round);
  vector<array<int,6>> priorResults;
  ifstream results(folder+name+"fixed.csv");string row;
  require(getline(results,row));
  while(getline(results,row)){
   auto c=split(row);require(stoi(c[0])==priorResults.size());
   priorResults.push_back({stoi(c[1]),stoi(c[2]),stoi(c[3]),stoi(c[4]),stoi(c[5]),stoi(c[6])});
  }
  ifstream deeper(folder+name+"deeper.csv");
  if(getline(deeper,row))while(getline(deeper,row)){
   auto c=split(row);int id=stoi(c[0]);require(id<priorResults.size());
   priorResults[id]={stoi(c[1]),stoi(c[2]),stoi(c[3]),stoi(c[4]),stoi(c[5]),stoi(c[6])};
  }
  unordered_set<Key,Hash> priorSeen;int idx=0;
  ifstream binary(folder+name+".tmp",ios::binary);require(binary);
  int source;vector<Proposal> moves;
  while(get130(binary,source,moves))for(auto&e:moves){
   Board b=e.b;b[e.w]=8;b[e.m]=1;
   auto key=canonical(b);if(!priorSeen.insert(key).second)continue;
   require(idx<priorResults.size());auto&a=priorResults[idx++];
   require(a[0]==e.d);
   auto it=keys.find(key);if(it==keys.end())continue;
   auto&t=tasks[it->second];
   if(!t.found&&a[2]>0&&a[2]<=t.cap){
    require(t.ply==a[0]);t.found=a[2];t.depth=a[4];t.budget=a[5];t.reply=-1;warmed++;
   }
  }
  require(idx==priorResults.size());
  printf("reuse_round=%d known=%d\n",round,warmed);
 }

ofstream out(cache,ios::app);if(!first)out<<"id,ply,cap,total,white,depth,budget\n";
 if(first<tasks.size()&&argc<3){
 Farm farm(18);
 for(int a=first;a<tasks.size();a+=500){
  int end=min(a+500,(int)tasks.size());
  parallel129(a,end,[&](int j,tactics::Engine&,int k){
   auto&t=tasks[j];if(t.found)return;auto&p=batches[t.src].moves[t.idx];auto b=position(p);
   if(t.five){t.found=t.ply;return;}
   for(int budget:{1500,15000,140000,850000}){
    auto v=mate(engines[k],b,t.ply,t.cap,budget,budget<15000?0:budget==15000?3:budget==140000?1:7);
    if(v.total){t.found=v.total;t.depth=v.depth;t.budget=budget;t.reply=v.m;break;}
   }
  },farm.n);
  for(int j=a;j<end;j++){
   auto&t=tasks[j];good+=t.found>0;direct+=t.five;
   out<<j<<","<<t.ply<<","<<t.cap<<","<<t.found<<","<<t.reply<<","<<t.depth<<","<<t.budget<<"\n";
  }
  out.flush();printf("checked=%d passed=%d pending=%d sec=%.1f\n",end,good,end-good,chrono::duration<double>(Clock::now()-start).count());
 }
 }
 ofstream accepted(folder130+prefix+"verified.tmp",ios::binary),stats(folder130+prefix+"admission.csv");stats<<"source,entries,rejected,admitted\n";int ready=0,moves=0;
 for(auto&b:batches){
  int fail=0;for(int j:b.ids){auto&t=tasks[j];fail+=!t.found||t.found>t.cap;}
  if(!fail){save130(accepted,b.src,b.moves);ready++;moves+=b.moves.size();}
  stats<<b.src<<","<<b.moves.size()<<","<<fail<<","<<!fail<<"\n";
 }
 printf("complete=%d moves=%d unique_passed=%d five=%d excluded=%d\n",ready,moves,good,direct,int(batches.size())-ready);
}










