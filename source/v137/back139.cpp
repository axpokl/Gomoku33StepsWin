#include "../v136/tasks.hpp"
int main(){
 setbuf(stdout,nullptr);init129();tactics::init();cert::init();
 vector<string> paths={"h8 g7 i7 i8 g9 f10 j8 k9 j6 k5 k7 j9","h8 g7 i7 i8 g9 f10 j8 k9 j6 k5 k7 j7"};
 Farm farm(2);ofstream out("map/v139/backtrack.csv");
 out<<"ply,target,black,total,depth,budget,white_path\n";
 parallel129(0,paths.size(),[&](int j,tactics::Engine&,int k){
  auto b=decode130(paths[j]);Choice v{};int used=0;
  for(int n:{30000000,180000000}){
   used=n;v=mate(engines[k],b,12,21,n,n==30000000?1:4);if(v.total)break;
  }
  lock_guard<mutex> lock(gate);
  out<<12<<",21,"<<(v.m<0?"":pt(v.m))<<","<<v.total<<","<<v.depth<<","<<used<<","<<paths[j]<<"\n";out.flush();
  printf("white=%s total=%d candidate=%s\n",paths[j].c_str(),v.total,v.m<0?"":pt(v.m).c_str());
 },farm.n);
}
