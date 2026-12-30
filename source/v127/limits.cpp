// The old deadline is attached to the real white 2, not the template.
// Reuse exact mate results including the two 23-ply cases, and try all
// four diagonal responses under the local limit on remaining positions.
#include "../v123/trial.hpp"
const string resultsDir="map/v127/local_";
void recover(){
 auto root=read("v87.csv").at(0);string line;
 ifstream in("map/v127/rapfi.csv");require(getline(in,line));
 map<Key,pair<int,int>> ready;
 while(getline(in,line)){
  auto f=split(line);int w=z(f[2]),m=z(f[3]),total=stoi(f[8]);
  require(m!=w&&m!=112&&w!=112&&stoi(f[4])==3&&stoi(f[5])==21);
  if(!total)continue;
  require(total>3&&total%2&&total<=23&&f[7]=="-M"+to_string(total-3));
  Board b=root.pos;b[w]=8;b[m]=1;require(!b[z(f[9])]);
  require(ready.emplace(canonical(b),make_pair(total,stoi(f[0]))).second);
 }
 ofstream tab(resultsDir+"mapping.csv");
 tab<<"white2,black3,limit,first_task,first_total,local_task\n";
 int done=0;
 for(int w=0;w<225;w++)if(w!=112){
  bool ok=false;map<int,pair<int,int>> available;
  for(int m:{96,98,126,128})if(w!=m){
   Board b=root.pos;b[w]=8;b[m]=1;
   auto hit=ready.find(canonical(b));if(hit!=ready.end()&&hit->second.first<=root.cap[w]){
    available[m]=hit->second;ok=true;
   }
  }
  done+=ok;
  for(int m:{96,98,126,128})if(w!=m){
   tab<<pt(w)<<","<<pt(m)<<","<<int(root.cap[w])<<",";
   if(ok){
    if(available.count(m))tab<<available[m].second<<","<<available[m].first<<",";
    else tab<<",,";
   }else{
    Board b=root.pos;addTask(b,0,w,m,3,root.cap[w],root.cap[w]);b[w]=8;b[m]=1;
    tab<<",,"<<known.at(canonical(b));
   }
   tab<<"\n";
  }
 }
 printf("already_met=%d real_tests=%d new_tasks=%zu\n",done,incoming,worklist.size());
}
#define ROUTES_CHECK
#include "../v123/rapfi.cpp"
