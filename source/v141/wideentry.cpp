#include "../v136/tasks.hpp"
#include "large.hpp"
int main(int argc,char**argv){
 setbuf(stdout,nullptr);init129();tactics::init();cert::init();seed136();
 string name=argv[1],line;
 map<int,int> known;
 ifstream jobs("map/v141/"+name+"jobs.csv");require(getline(jobs,line));
 while(getline(jobs,line)){auto c=split(line);known[stoi(c[0])]=stoi(c[5]);}
 struct Job {int id;Proposal top;};vector<Job> todo;int id;vector<Proposal> tree;
 ifstream data("map/v141/"+name+".tmp",ios::binary);require(data);
 while(get141(data,id,tree))todo.push_back({id,tree.back()});
 ofstream out("map/v141/"+name+"entryadmission.csv"),log("map/v141/"+name+"_entry.csv");
 out<<"source,entries,rejected,admitted\n";
 log<<"task,cap,found,reused,depth,budget\n";
 if(todo.empty())return 0;
 Farm farm(8);int done=0,pass=0;
 parallel129(0,todo.size(),[&](int j,tactics::Engine&,int k){
  auto job=todo[j];auto&e=job.top;auto b=e.b;b[e.w]=8;b[e.m]=1;
  int found=known.at(job.id),reused=found>0&&found<=e.cap,depth=0,budget=0;
  if(!reused){
   found=0;
   if(won(b,e.m))found=e.d;
   else for(int n:{240000,2000000,8000000}){
    auto h=mate(engines[k],b,e.d,e.cap,n,n==240000?0:n==2000000?4:7);
    depth=h.depth;budget=n;if(h.total){found=h.total;break;}
   }
  }
  bool valid=found>0&&found<=e.cap;
  lock_guard<mutex> lock(gate);
  out<<job.id<<",1,"<<!valid<<","<<valid<<"\n";
  log<<job.id<<","<<e.cap<<","<<found<<","<<reused<<","<<depth<<","<<budget<<"\n";
  pass+=valid;if(++done%100==0||done==todo.size()){
   out.flush();log.flush();printf("entries=%d/%zu within=%d\n",done,todo.size(),pass);
  }
 },farm.n);
}
