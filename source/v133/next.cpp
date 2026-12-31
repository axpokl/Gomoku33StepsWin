#include "next.hpp"
struct Job{int i,w,lim,origin;};
int main(int argc,char**argv){
 start130();readWl();
 bool hard=argc>1;string name=hard?"deep":"targeted";
 vector<int> inherited(all.size(),33),parent(all.size(),-1),last(all.size(),-1);
 vector<Board> original(all.size()),fast(all.size());
 ifstream input(folder130+"fastverified.tmp",ios::binary);int src;vector<Proposal> moves;
 while(get130(input,src,moves))for(auto&a:moves){
  Ref ref(a.b);if(ref.i>=0)fast[ref.i][rot[ref.t][a.w]]=a.cap;
 }
 ifstream limits("map/v132/matched_entries.csv");string line;require(getline(limits,line));
 while(getline(limits,line)){
  auto a=split(line);int i=seen.at(stoi(a[3])),cap=stoi(a[6]);if(cap>33)continue;
  if(a[1]=="parent")inherited[i]=min(inherited[i],cap);
  else{int w=z(a[4]);auto&n=original[i][w];if(!n||cap<n)n=cap;}
 }
 ofstream levels(folder130+(hard?"deep_limits.csv":"limits.csv"));levels<<"white_ply,parents,real,wl,added,over_wl,over_added,over_parent,direct_candidates\n";
 ofstream log(folder130+name+".csv"),proof(folder130+name+".tmp",ios::binary);
 log<<"id,page,white,d,old,goal,original,ok,entries,spent\n";
 vector<Job> tasks;vector<Board> need(all.size());
 long long n[34][8]{};
 for(int i=0;i<all.size();i++){
  auto&v=all[i];auto&r=rows[i];int d=v.ply+1;auto&a=n[d];a[0]++;
  int best=*min_element(r.cap.begin(),r.cap.end(),[](int x,int y){return (x?x:99)<(y?y:99);});
  for(int w=0;w<225;w++)if(r.cap[w]){
   int o=original[i][w],goal=min(inherited[i],o?o:33),old=r.cap[w],l=r.link[w];
   a[1]++;a[o?2:3]++;if(goal<old)a[o?4:5]++;a[6]+=old>inherited[i];a[7]+=bool(fast[i][w]);
   if(l){
    int j=seen.at(l/8);inherited[j]=min(inherited[j],goal);
    if(parent[j]<0){parent[j]=i;last[j]=w;}
   }
   if(!i)continue;
   int lim=min(goal,best);
   if(old<=lim||fast[i][w]&&fast[i][w]<=lim||d+1>lim)continue;
   if(d<=10||o&&old>o||old-lim>=8){
    need[i][w]=lim;
    if(d==4||d<=10&&old>goal||o&&old>o)tasks.push_back({i,w,lim,o});
   }
  }
 }
 for(int d=2;d<=32;d+=2){levels<<d;for(auto x:n[d])levels<<","<<x;levels<<endl;}
 ofstream report(folder130+(hard?"deep_worklist.csv":"worklist.csv"));report<<"page,ply,white,move,old,goal,wl,inherited\n";
 for(int i=0;i<all.size();i++)for(int w=0;w<225;w++)if(need[i][w])
  report<<all[i].id<<","<<all[i].ply+1<<","<<pt(w)<<","<<pt(rows[i].m[w])<<","<<int(rows[i].cap[w])<<","<<int(need[i][w])<<","<<int(original[i][w])<<","<<inherited[i]<<"\n";
 report.close();
 set<pair<int,int>> prior;
 if(hard){
  ifstream f(folder130+"targeted.csv");require(getline(f,line));
  while(getline(f,line)){auto c=split(line);if(c[7]=="1")prior.emplace(stoi(c[1]),z(c[2]));}
 }
 vector<Job> selected;
 for(auto g:tasks){
  auto&v=all[g.i];auto&r=rows[g.i];int old=r.cap[g.w];
  if(prior.count({v.id,g.w}))continue;
  if(hard){
   if(v.ply!=3||old<=inherited[g.i])continue;
   g.lim=old-2;
  }else if(v.ply<5||v.ply>=11||old-g.lim<4&&old<33)continue;
  selected.push_back(g);
 }
 printf("pages=%zu eligible=%zu selected=%zu\n",all.size(),tasks.size(),selected.size());
 if(selected.empty())return 0;
 Farm farm(7);mutex lock;
 extended=criticalSearch=true;
 int solved=0,done=0;
 parallel129(0,selected.size(),[&](int j,tactics::Engine&q,int k){
  auto g=selected[j];auto&v=all[g.i];Route r;spent=0;directFirst=!hard;
  stopAt=Clock::now()+chrono::milliseconds(hard?740:360);
  bool ok=patchEdge(r,g.i,g.w,g.lim,q,engines[k]);
  lock_guard<mutex> h(lock);int id=30000000+(hard?40000000:0)+j*500,entries=0;
  if(ok){solved++;int key=id;for(auto&v:r.chosen){save130(proof,key++,v);entries+=v.size();}}
  log<<id<<","<<v.id<<","<<pt(g.w)<<","<<v.ply+1<<","<<int(rows[g.i].cap[g.w])<<","<<g.lim<<","<<g.origin<<","<<ok<<","<<entries<<","<<spent<<endl;
  if(++done%100==0||done==selected.size())printf("done=%d ok=%d\n",done,solved);
 },farm.n);
}
