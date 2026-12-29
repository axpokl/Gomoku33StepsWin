// Try one more pair at unresolved points. Preserve every real defense in
// the successful lines. Limit the work per task, never treat a cutoff as proof.
#define CORNER_LIBRARY
#include "corner.cpp"
struct Line{vector<int> seq;int total,order;};
vector<vector<Line>> proofs;
thread_local int budget;
thread_local Clock::time_point deadline;
bool extend(tactics::Engine&q,int d,int depth,int orig,vector<int>&path,vector<Line>&res){
 int must=q.set[32].n?*q.gaps(q.set[32].ids[0]):-1;
 vector<pair<int,int>> moves;
 for(int j=0;j<225;j++)if(!q.board[j]&&(must<0||must==j)){
  int score=j==orig?1000000:0;
  for(int l=0;l<tactics::deg[j];l++){
   int v=q.win[tactics::hit[j][l].id].score;
   score+=v==4?50000:v==3?3000:v==24?1500:v==2?500:v==16?200:v==1?4:0;
  }
  if(score>=200)moves.emplace_back(-score,j);
 }
 sort(moves.begin(),moves.end());
 int mark=res.size();
 for(auto [prio,b]:moves){
  if(--budget<=0||Clock::now()>deadline)return false;
  q.update(b,1);path.push_back(b);
  bool ok=!q.set[32].n&&!q.set[5].n;
  if(ok){
   vector<pair<int,int>> ws;
   for(int z=0;z<225;z++)if(!q.board[z]){
    int score=0;
    for(int j=0;j<tactics::deg[z];j++){
     int v=q.win[tactics::hit[z][j].id].score;
     score+=v==4?10000:v==24?2000:v==3?600:v==16?200:v==2?100:v==8?10:0;
    }
    ws.emplace_back(-score,z);
   }
   require(int(ws.size())==225-d);sort(ws.begin(),ws.end());
   for(auto [prio,z]:ws){
    q.update(z,8);path.push_back(z);Answer ans;
    if(finish(q,z,min(12,25-d-2),ans)){
     path.push_back(ans.m);res.push_back({path,d+2+ans.d,ans.order});path.pop_back();
    }else if(depth>1&&d+4<=25&&!q.set[40].n)ok=extend(q,d+2,depth-1,-1,path,res);
    else ok=false;
    q.update(z,-8);path.pop_back();if(!ok)break;
   }
  }
  path.pop_back();q.update(b,-1);
  if(ok)return true;
  res.resize(mark);
 }
 return false;
}
void deepWorker(int h){
 SetThreadAffinityMask(GetCurrentThread(),1ULL<<h);auto ptr=make_unique<tactics::Engine>();auto&q=*ptr;
 for(;;){
  int i=nextTask++;if(i>=int(tasks.size()))return;
  auto [k,w,m,lim]=tasks[i];auto&u=g[k];budget=20000;deadline=Clock::now()+chrono::seconds(35);
  for(int j=0;j<225;j++)if(u.pos[j])q.update(j,u.pos[j]);
  q.update(w,8);vector<int> path{w};
  extend(q,u.d+2,2,m,path,proofs[i]);
  q.update(w,-8);for(int j=0;j<225;j++)if(u.pos[j])q.update(j,-u.pos[j]);
 }
}
int main(){
 tactics::init();proof::init();vector<int> tmp;inspect({},tmp);
 ifstream in("map/v122/corner.csv");string s;require(getline(in,s));
 while(getline(in,s)){
  auto a=split(s);int id=stoi(a[0]);if(a[5]==a[6]||id==130001||id==263620||id==1616800||id==1704549||id==1800510||id==1803580||id==1814556||id==1854454||id==1811700||id==1851883)continue;
  tasks.push_back({ix.at(id),z(a[2]),z(a[3]),25});
 }
 proofs.resize(tasks.size());vector<thread> threads;for(int i=0;i<20;i++)threads.emplace_back(deepWorker,i);for(auto&t:threads)t.join();
 ofstream f("map/v122/corner_deep.csv");f<<"id,path,total,order\n";
 for(int i=0;i<int(tasks.size());i++){
  auto&u=g[tasks[i].k];printf("id=%d w=%s leaves=%zu\n",u.id,pt(tasks[i].w).c_str(),proofs[i].size());
  for(auto&line:proofs[i]){f<<u.id<<",";for(int x:line.seq)f<<pt(x);f<<","<<line.total<<","<<line.order<<"\n";}
 }
}
