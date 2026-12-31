#include "plan.hpp"
int main(int argc,char**argv){
 int target=argc>1?stoi(argv[1]):0;bool splitOnly=target==0;set<int> high;
 ifstream csv(folder130+"deep.csv");string line;require(getline(csv,line));while(getline(csv,line)){
  auto a=split(line);if(stoi(a[3])<=stoi(a[4])-8||stoi(a[2])<=stoi(a[4])-8)high.insert(stoi(a[0]));
 }
 // A round can be published with a contiguous prefix of finished tasks.
 // The small trees are checked separately so that long jobs do not block them.
 vector<int> caps,results;
 if(!splitOnly){
  ifstream old(folder130+"fixed.csv");require(getline(old,line));
  while(caps.size()<target&&getline(old,line)){
   auto c=split(line);require(stoi(c[0])==caps.size());caps.push_back(stoi(c[2]));results.push_back(stoi(c[3]));
  }
  require(caps.size()==target);
 }
 unordered_map<Key,int,Hash> known;known.reserve(1300000);
 ofstream out(folder130+(splitOnly?"lite.tmp":"verified.tmp"),ios::binary),tab(folder130+(splitOnly?"priority.csv":"selected.csv"));
 tab<<"source,moves,unique_through,priority,small,admitted\n";
 int n=0,total=0,through=0;
 for(string name:{"simple","deep"}){
  ifstream f(folder130+name+".tmp",ios::binary);int src;vector<Proposal> seq;
  while(get130(f,src,seq)){
   bool ok=true;
   for(auto&a:seq){
    Board b=a.b;b[a.w]=8;b[a.m]=1;
    int k=known.emplace(canonical(b),known.size()).first->second;
    if(k>=target||results[k]==0||results[k]>caps[k]||caps[k]>a.cap)ok=false;
   }
   if(high.count(src))through=known.size();
   bool small=seq.size()<=220&&known.size()>184000;
   bool accept=splitOnly?small:ok&&!small;
   if(accept){save130(out,src,seq);n++;total+=seq.size();}
   tab<<src<<","<<seq.size()<<","<<known.size()<<","<<high.count(src)<<","<<small<<","<<accept<<endl;
  }
 }
 printf("high_through=%d ready=%d total=%d\n",through,n,total);
}
