// Test the actual stone on every legal white 2 with the two PASS black 3s.
// After D4 expansion these are the four neighbours on the diagonals.
#include "../v123/trial.hpp"
const string resultsDir="map/v126/";
void recover(){
 auto r=read("v87.csv").at(0);
 ofstream csv(resultsDir+"real.csv");
 csv<<"white2,source,previous_goal,black3,task\n";
 set<int> reply;
 for(int w:{z("h4"),z("e5")}){
  require(r.link[w]&&r.cap[w]==21);
  for(int t=0;t<8;t++)reply.insert(transform(t,r.move[w]));
 }
 require(reply.size()==4);
 for(int w=0;w<225;++w)if(w!=112)for(int b:reply)if(w!=b){
  Board p{};p[112]=1;addTask(p,0,w,b,3,21,21);p[w]=8;p[b]=1;
  csv<<pt(w)<<","<<(r.link[w]?"wl":"outer")<<","<<int(r.cap[w])<<","<<pt(b)<<","<<known.at(canonical(p))<<"\n";
 }
 require(incoming==892&&csv);
 printf("real=%d unique=%zu\n",incoming,worklist.size());
}
#define ROUTES_CHECK
#include "../v123/rapfi.cpp"
