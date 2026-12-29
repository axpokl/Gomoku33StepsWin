// Estimate how many v87 gaps one real white/black pair can close.
// This stage makes no insertions. All selected continuations need a separate
// Rapfi pass before a candidate may be packed.
#include "tactics.hpp"
#define RECOVERY_LIB
#define main routes_main
#include "recover.cpp"
#undef main
struct Plan{int first=-1,checked=0,miss=-1,maximum=0,ordinary=-1,reuse=0;};
vector<Plan> plan;
atomic<int> takeTask{0};
int answer(tactics::Engine&q,int d,int lim,int prefer,int&total){
 if(q.set[40].n)return -1;
 if(q.set[4].n){total=d;return *q.gaps(q.set[4].ids[0]);}
 int forced=q.fivepoint(32);if(forced==-2||lim<d+2)return -1;
 auto test=[&](int m){
  if(m<0||q.board[m]||(forced>=0&&forced!=m))return false;
  q.update(m,1);auto h=testWin(q,d,lim);q.update(m,-1);
  if(!h.total)return false;total=h.total;return true;
 };
 if(test(prefer))return prefer;
 if(forced>=0)return test(forced)?forced:-1;
 q.nodes=0;q.cut=false;q.budget=5000;q.three=true;q.order=0;
 q.out.clear();q.saved.clear();++q.epoch;
 int v=q.attack(min(13,lim-d+1),nullptr);
 if(v>0&&!q.out.empty()){
  int move=q.out.front();if(test(move))return move;
 }
 // Also try a non-forcing first black move, followed by a strict VCT.
 int score[225]{};
 for(int n:{3,2})for(int i=0;i<q.set[n].n;i++){
  auto*a=q.gaps(q.set[n].ids[i]);for(int j=0;j<5-n;j++)score[a[j]]+=n==3?10:1;
 }
 for(int i=0;i<10;i++){
  int m=max_element(score,score+225)-score;if(!score[m])break;
  score[m]=0;if(m!=prefer&&test(m))return m;
 }
 return -1;
}
void evaluate(){
 auto p=make_unique<tactics::Engine>();auto&q=*p;
 for(;;){
  int i=takeTask++;if(i>=int(worklist.size()))return;
  auto&r=plan[i];if(r.first<0)continue;
  auto&t=worklist[i];fill(q,t.pos,1);
  vector<pair<int,int>> order;
  for(int z=0;z<225;z++)if(!t.pos[z]){
   int priority=z==r.first?1000000:0;
   for(int j=0;j<tactics::deg[z];j++){
    int v=q.win[tactics::hit[z][j].id].score;
    priority+=v==4?5000:v==24?500:v==3?100:v==16?40:v==2?12:0;
   }
   order.emplace_back(-priority,z);
  }
  sort(order.begin(),order.end());require(order[0].second==r.first);
  int count[225]{},best=-1,top=0;
  for(auto[priority,w]:order){
   q.update(w,8);int total=0,m=answer(q,t.d+2,t.limit,best,total);q.update(w,-8);r.checked++;
   if(m<0){r.miss=w;break;}
   require(m!=w&&!t.pos[m]&&total<=t.limit&&total>=t.d+2);
   r.maximum=max(r.maximum,total);if(++count[m]>top){top=count[m];best=m;}
  }
  if(r.miss<0){require(r.checked==225-t.d);r.ordinary=best;r.reuse=top;}
  fill(q,t.pos,-1);
 }
}
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();recover();result.resize(worklist.size());require(!readResults());
 plan.resize(worklist.size());ifstream in(dest+"routes_vct.csv");string line;require(getline(in,line));int i=0,need=0;
 while(getline(in,line)){
  auto c=split(line);require(stoi(c[0])==i);
  if(!stoi(c[7])){plan.at(i).first=result[i].move;need++;}i++;
 }
 require(i==int(plan.size()));
 vector<thread> ts;for(int j=0;j<16;j++)ts.emplace_back(evaluate);for(auto&th:ts)th.join();
 ofstream out(dest+"routes_expansion.csv");int full=0,checked=0,children=0;
 out<<"task,id,white,black,limit,defenses_tested,first_unproved,all_vct,worst_total,default,covered\n";
 for(int j=0;j<i;j++){
  auto&r=plan[j];if(r.first<0)continue;auto&t=worklist[j];
  checked+=r.checked;if(r.miss<0){full++;children+=r.checked;}
  out<<j<<","<<t.id<<","<<pt(t.w)<<","<<pt(t.m)<<","<<t.limit<<","<<r.checked<<","<<(r.miss<0?"":pt(r.miss))<<","<<(r.miss<0)<<","<<(r.miss<0?r.maximum:0)<<","<<(r.ordinary<0?"":pt(r.ordinary))<<","<<r.reuse<<"\n";
 }
 require(out);printf("need=%d tested=%d one_pair_candidates=%d children=%d still_open=%d committed=0\n",need,checked,full,children,need-full);
}

