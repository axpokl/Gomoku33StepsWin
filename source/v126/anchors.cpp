// Fixed moves. Check both actual starting anchors before drawing conclusions on PASS.
#include "../v123/trial.hpp"
#ifdef H4_ONLY
const string resultsDir="map/v126/h4_";
#else
const string resultsDir="map/v126/fifth_";
#endif
void recover(){
 auto old=read("v87.csv");auto&r=old[0];
#ifdef H4_ONLY
 int w=z("h4");addTask(r.pos,0,w,r.move[w],3,21,21);
#else
 ofstream csv(resultsDir+"real.csv");csv<<"white2,black3,white4,black5,old_goal,task\n";
 for(int w:{z("h4"),z("e5")}){
  int link=r.link[w];require(link>0&&link%8==0&&r.cap[w]==21);
  auto&a=old.at(link/8);
  for(int v=0;v<225;v++)if(!a.pos[v]){
   int m=a.move[v];addTask(a.pos,link/8,v,m,5,21,21);
   Board b=a.pos;b[v]=8;b[m]=1;
   csv<<pt(w)<<","<<pt(r.move[w])<<","<<pt(v)<<","<<pt(m)<<","<<int(a.cap[v])<<","<<known.at(canonical(b))<<"\n";
  }
 }
 require(incoming==444&&csv);
#endif
}
#define ROUTES_CHECK
#include "../v123/rapfi.cpp"
