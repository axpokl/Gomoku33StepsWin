#include "../v136/tasks.hpp"
int main(){
 setbuf(stdout,nullptr);init129();tactics::init();cert::init();seed136();
 struct Job{int id;string reason,path;};vector<Job> queue;
 ifstream in("map/v137/round9jobs.csv");string line;require(getline(in,line));
 while(getline(in,line)){
  auto c=split(line);int id=stoi(c[0]);auto [i,w,lim]=gaps135.at(id-1);
  auto&a=base[i];Board b=a.pos;b[w]=8;b[a.move[w]]=1;
  require(stoi(c[1])==lim&&canonical(b)==canonical(decode130(c[2])));
  queue.push_back({id,c[7],c[2]});
 }
 require(queue.size()==268);
 Farm farm(5);
 ofstream file("map/v137/deep.csv");
 file<<"task,previous,ply,deadline,found,estimate,reply,depth,last_budget,path\n";
 int checked=0,success=0;
 parallel129(0,queue.size(),[&](int j,tactics::Engine&,int k){
  auto item=queue[j];auto [i,w,cap]=gaps135[item.id-1];auto&a=base[i];
  Board b=a.pos;b[w]=8;b[a.move[w]]=1;
  int d=a.ply+2,attempt=0;Choice v{};
  if(won(b,a.move[w]))v.total=d;
  else if(item.reason=="engine_failed"){
   for(int n:{24000000,35000000}){
    attempt=n;v=mate(engines[k],b,d,cap,n,n==24000000?0:5);if(v.total)break;
   }
  }else for(int n:{3500000,8500000}){
   attempt=n;v=mate(engines[k],b,d,cap,n,n==3500000?0:4);
   if(v.total)break;
  }
  lock_guard<mutex> lock(gate);
  file<<item.id<<","<<item.reason<<","<<d<<","<<cap<<","<<v.total<<","<<v.estimate<<","<<(v.m<0?"":pt(v.m))<<","<<v.depth<<","<<attempt<<","<<item.path<<"\n";
  success+=v.total>0;
  if(++checked%25==0||checked==queue.size()||checked==8){
   file.flush();require(file);
   printf("probed=%d/%zu within=%d unconfirmed=%d\n",checked,queue.size(),success,checked-success);
  }
 },farm.n);
}

