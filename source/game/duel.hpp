#pragma once
#include <mutex>

// Two-player analysis is independent of the published strategy and its 33-ply cap.
// A zero total means unknown. A positive total is an absolute ply (black is odd).
namespace duel {
constexpr UINT LOCAL=WM_APP+4, MATE=WM_APP+5, DONE=WM_APP+6;
struct Cell {
 int total=0,kind=0,reply=-1,nodes=0;
 double ms=0;
 bool engine=false;
 bool black()const{return total%2!=0;}
 int distance(int ply)const{
  // Count the candidate itself if it is the winning side's move.
  // For a white defense show Black's remaining distance after that defense.
  return total?total-ply-((ply%2)&&black()):0;
 }
};
struct Analysis {
 array<Cell,225> cell{};
 int tested=0,queued=0,done=0;
 bool running=false;
};
Analysis view,ready;
mutex handoff;
int timeChoice=4;
bool active(){return human==2&&!game().in&&!game().winner;}
int& budgetIndex(){return human==2?timeChoice:aiTime;}
void reset(){view={};}
int wins(){
 int n=0;for(auto&c:view.cell)n+=c.black();return n;
}
int preferred(bool white){
 int best=-1;
 for(int z=0;z<225;z++){
  auto&c=view.cell[z];if(!c.total||c.black()==white)continue;
  if(best<0||c.total<view.cell[best].total)best=z;
 }
 return best;
}
bool visible(int z){
 return active()&&overlay&&!game().board[z]&&(game().ply()%2||view.cell[z].black());
}
wstring label(const Cell&c,int ply,int mode){
 if(!c.total)return L"?";
 int value=mode==0?ply+1:mode==1?c.total:c.distance(ply);
 return (c.black()?L"":L"白")+to_wstring(value);
}
void seed(const State&s,Analysis&out){
 int color=s.ply()%2?8:1;
 for(int z=0;z<225;z++)if(!s.board[z]&&s.won(z,color))
  out.cell[z]={s.ply()+1,1};
}
void setup(tactics::Engine&q,const State&s,bool invert){
 for(int z=0;z<225;z++)if(int v=s.board[z])q.update(z,invert?9-v:v);
}
// The attacking side just played the trial stone. Require a continuation
// against every defense, even for a move that does not create an immediate threat.
Cell afterAttack(tactics::Engine&q,int played){
 if(q.set[5].n)return {played,1};
 if(q.set[32].n||q.set[40].n)return {};
 int used=0;auto start=Clock::now();
 for(int n=2;n<=min(12,225-played)&&used<5000;n+=2){
  int d=q.solve(n,5000-used);used+=q.nodes;
  double ms=chrono::duration<double,milli>(Clock::now()-start).count();
  if(ms>10||q.cut)break;
  if(d>=2&&d<=n&&!q.out.empty())return {played+d,q.three?3:2,-1,used,ms};
 }
 return {};
}
// White just played a defense. Black is on move, so the distance is odd.
Cell afterDefense(tactics::Engine&q,int played){
 if(q.set[40].n)return {played,1};
 if(q.set[4].n)return {played+1,1,*q.gaps(q.set[4].ids[0])};
 auto start=Clock::now();q.cut=false;q.nodes=0;q.budget=5000;
 for(int n=3;n<=min(13,225-played);n+=2){
  for(int mode=0;mode<2;mode++){
   q.three=mode!=0;q.out.clear();q.saved.clear();++q.epoch;
   int d=q.attack(n,nullptr);
   double ms=chrono::duration<double,milli>(Clock::now()-start).count();
   if(q.cut||ms>10)return {};
   if(d>=3&&d<=n&&!q.out.empty())return {played+d,q.three?3:2,q.out[0],q.nodes,ms};
  }
 }
 return {};
}
// Record a local result for the stone that was actually played. Keep it out
// of State::cap, which is reserved for the published book and its proof.
void annotate(State&s){
 if(s.in||!s.ply())return;
 auto&last=s.moves.back();
 if(s.winner){if(s.winner>0){last.kind=1;last.cap=s.ply();}return;}
 auto&q=*solver;
 setup(q,s,false);
 auto c=(s.ply()%2)?afterAttack(q,s.ply()):afterDefense(q,s.ply());
 for(int z=0;z<225;z++)if(s.board[z])q.update(z,-s.board[z]);
 if(c.black()){last.kind=c.kind;last.cap=c.total;}
}
bool localSearch(const State&s,Analysis&out,unsigned id){
 const bool white=s.ply()%2;
 auto b=make_unique<tactics::Engine>();setup(*b,s,false);
 unique_ptr<tactics::Engine> w;
 if(white){w=make_unique<tactics::Engine>();setup(*w,s,true);}
 for(int z=0;z<225;z++)if(!s.board[z]){
  if(id!=panel::generation)return false;
  auto&c=out.cell[z];out.tested++;if(c.total)continue;
  if(white){
   b->update(z,8);c=afterDefense(*b,s.ply()+1);b->update(z,-8);
   if(!c.total){
    w->update(z,1);c=afterAttack(*w,s.ply()+1);w->update(z,-1);
   }
  }else{
   b->update(z,1);c=afterAttack(*b,s.ply()+1);b->update(z,-1);
  }
 }
 return true;
}
struct Batch {
 vector<panel::Request> jobs;
 array<vector<pair<int,int>>,225> equal;
};
Batch requests(const State&s,const Analysis&out){
 Batch group;auto frames=panel::framesOf(s);
 bool seen[225]{};
 for(int z=0;z<225;z++)if(!s.board[z]&&!seen[z]){
  int limit=0;
  for(int t:frames){
   int p=transform(t,z);if(seen[p])continue;seen[p]=true;
   auto&c=out.cell[p];
   if(c.total&&c.distance(s.ply())<=3)continue;
   group.equal[z].push_back({t,p});limit=max(limit,c.total?c.total:226);
  }
  if(limit)group.jobs.push_back({z,limit});
 }
 // Use the shared time budget on tactically relevant points first.
 int score[225]{};
 for(auto j:group.jobs){
  int m=j.square;
  for(int k=0;k<tactics::deg[m];k++){
   int n=0;for(int p:tactics::lines[tactics::hit[m][k].id].point)n+=s.board[p]!=0;
   score[m]+=n*n;
  }
 }
 stable_sort(group.jobs.begin(),group.jobs.end(),[&](auto a,auto b){return score[a.square]>score[b.square];});
 return group;
}
void receive(int z,int reply,int total){
 if(!active()||unsigned(z)>=225||unsigned(reply)>=225||z==reply||game().board[z]||game().board[reply])return;
 if(total<=game().ply()+1||total>225||(!(game().ply()%2)&&!(total%2)))return;
 auto&c=view.cell[z];
 if(c.total&&(c.total<=total||c.total%2!=total%2))return;
 c={total,0,reply,0,0,true};
}
void analyze(const State&s,Clock::time_point start){
 seed(s,view);
 unsigned id=panel::generation;
 if(silent){localSearch(s,view,id);return;}
 HWND target=window;bool useAI=ai;int ms=millis[timeChoice];
 view.running=true;
 panel::pending=thread([s,id,target,start,useAI,ms,out=view]()mutable{
  if(!localSearch(s,out,id))return;
  Batch group;
  if(useAI)group=requests(s,out);
  out.queued=int(group.jobs.size());
  {lock_guard<mutex> lock(handoff);ready=out;}
  if(id!=panel::generation)return;
  PostMessageW(target,LOCAL,id,0);
  auto end=start+chrono::milliseconds(ms);
  panel::Stats stats;
  if(!group.jobs.empty()&&Clock::now()<end){
   stats=panel::run(s,group.jobs,end,id,[&](int z,int m,int total){
    for(auto [t,p]:group.equal[z])if(id==panel::generation)
     PostMessageW(target,MATE,id,p|(transform(t,m)<<8)|(total<<16));
   },true);
  }
  if(id==panel::generation)PostMessageW(target,DONE,id,stats.done);
 });
}
void collect(){
 lock_guard<mutex> lock(handoff);view=ready;
}
}
