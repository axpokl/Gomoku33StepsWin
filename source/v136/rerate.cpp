#include "tasks.hpp"
int main(){
 setbuf(stdout,nullptr);init129();tactics::init();cert::init();seed136();
 struct Job{int id;string reason,path;};
 vector<Job> queue;
 ifstream src(dest136+"pending.csv");string line;require(getline(src,line));
 while(getline(src,line)){
  auto c=split(line);int id=stoi(c[0]);auto [i,w,cap]=gaps135.at(id-1);
  auto&v=base.at(i);Board b=v.pos;b[w]=8;b[v.move[w]]=1;
  require(i==stoi(c[1])&&w==z(c[2])&&int(v.move[w])==z(c[3])&&cap==stoi(c[4]));
  require(canonical(b)==canonical(decode130(c[6]))&&v.ply+2==split(c[6],' ').size());
  if(c[5]=="recheck")queue.push_back({id,c[5],c[6]});
 }
 stable_sort(queue.begin(),queue.end(),[](auto&a,auto&b){
  return a.reason<b.reason;
 });
 require(queue.size()==118);Farm farm(8);
 ofstream file(dest136+"raw_recheck.csv");
 file<<"task,previous,ply,deadline,found,estimate,reply,depth,last_budget,path\n";
 int checked=0,success=0;
 parallel129(0,queue.size(),[&](int j,tactics::Engine&,int k){
  auto item=queue[j];auto [i,w,cap]=gaps135[item.id-1];auto&a=base[i];
  Board b=a.pos;b[w]=8;b[a.move[w]]=1;
  int d=a.ply+2,attempt=0;Choice v{};
  if(won(b,a.move[w]))v.total=d;
  else if(d==3){
   for(int n:{8000000,19500000}){
    attempt=n;v=mate(engines[k],b,d,cap,n,n==8000000?2:7);if(v.total)break;
   }
  }else for(int n:{185000,850000,2000000}){
   attempt=n;v=mate(engines[k],b,d,cap,n,n==185000?0:n==850000?3:7);
   if(v.total)break;
  }
  lock_guard<mutex> lock(gate);
  file<<item.id<<","<<item.reason<<","<<d<<","<<cap<<","<<v.total<<","<<v.estimate<<","<<(v.m<0?"":pt(v.m))<<","<<v.depth<<","<<attempt<<","<<item.path<<"\n";
  success+=v.total>0;
  if(++checked%100==0||checked==queue.size()||checked==8){
   file.flush();require(file);
   printf("probed=%d/%zu within=%d unconfirmed=%d\n",checked,queue.size(),success,checked-success);
  }
 },farm.n);
}
