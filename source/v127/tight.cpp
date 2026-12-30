// Recheck only those original fifth moves where the 21-ply search
// returned a longer win than the source defense's own deadline.
#include "../v123/trial.hpp"
const string resultsDir="map/v127/tight_";
void recover(){
 auto old=read("v87.csv");auto&r=old[0];
 string line;vector<int> totals;
 ifstream scores("map/v126/fifth_rapfi.csv");require(getline(scores,line));
 while(getline(scores,line)){
  auto f=split(line);require(f.size()==12&&stoi(f[0])==totals.size()&&f[11]=="1"&&f[7]=="-M"+to_string(stoi(f[8])-5));
  totals.push_back(stoi(f[8]));
 }
 ifstream tasks("map/v126/fifth_real.csv");require(getline(tasks,line));
 ofstream list(resultsDir+"mapping.csv");list<<"white2,black3,white4,black5,limit,previous_total,retry\n";int n=0;
 while(getline(tasks,line)){
  auto f=split(line);require(f.size()==6);int w=z(f[0]),m=z(f[1]),v=z(f[2]),a=z(f[3]),goal=stoi(f[4]),before=totals.at(stoi(f[5]));
  int id=r.link[w]/8;auto&p=old.at(id);
  require((w==z("h4")||w==z("e5"))&&r.move[w]==m&&p.move[v]==a&&p.cap[v]==goal&&before<=21);
  list<<pt(w)<<","<<pt(m)<<","<<pt(v)<<","<<pt(a)<<","<<goal<<","<<before<<",";n++;
  if(before>goal){
   addTask(p.pos,id,v,a,5,goal,21);
   auto b=p.pos;b[v]=8;b[a]=1;list<<known.at(canonical(b));
  }
  list<<"\n";
 }
 require(list&&n==444);
 printf("incoming=%d unique=%zu\n",incoming,worklist.size());
}
#define ROUTES_CHECK
#include "../v123/rapfi.cpp"
