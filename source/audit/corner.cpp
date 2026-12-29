// Try a fresh direct finish at each ancestor of the remaining late lines.
// Admissible orders must give an independently replayable proof.
#define RESTORE_LIBRARY
#include "restore.cpp"
struct Task{int k,w,m,lim;};vector<Task> tasks;
atomic<int> nextTask{0};
vector<string> findings;
struct Answer {int w,m,d,order;};
struct Result {int m=-1,defenses=0,bad=-1;vector<Answer> replies;};
vector<Result> best;
bool finish(tactics::Engine&q,int w,int rem,Answer&a){
 if(q.set[40].n)return false;
 if(q.set[4].n){a={w,*q.gaps(q.set[4].ids[0]),0,0};return true;}
 if(rem<2)return false;
 int must=q.set[32].n?*q.gaps(q.set[32].ids[0]):-1;
 for(int pass:{4,3,2})for(int m=0;m<225;m++){
  if(q.board[m]||(must>=0&&m!=must))continue;
  int strength=0;
  for(int k=0;k<tactics::deg[m];k++){int v=q.win[tactics::hit[m][k].id].score;if(v<=4)strength=max(strength,v);}
  if(strength!=pass)continue;
  q.update(m,1);
  if(!q.set[32].n)for(int order:{0,64,192}){
   q.order=order;auto st=Clock::now();int d=q.solve(rem,5000);
   if(d<0){if(!q.cut)break;continue;}
   if(Clock::now()-st>chrono::milliseconds(10))continue;
   proof::Reader r{};r.end=q.out.data()+q.out.size();r.three=q.three;
   auto p=q.out.data();Byte bd[225];memcpy(bd,q.board,225);
   require(d>=2&&d<=rem&&q.nodes<=5000&&r.skip(p,d)==r.end&&r.replay(bd,p,d,true)<=d);
   a={w,m,d,order};q.update(m,-1);return true;
  }
  q.update(m,-1);
 }
 return false;
}
void worker(int h){
 SetThreadAffinityMask(GetCurrentThread(),1ULL<<h);
 auto ptr=make_unique<tactics::Engine>();auto&q=*ptr;
 for(;;){
  int i=nextTask++;if(i>=int(tasks.size()))return;
  auto [k,w,m,lim]=tasks[i];auto&u=g[k];int rem=min(12,lim-u.d-4);
  for(int j=0;j<225;j++)if(u.pos[j])q.update(j,u.pos[j]);
  q.update(w,8);require(!q.set[40].n);
  for(int a=-1;a<225;a++){
   int b=a<0?m:a;if(q.board[b]||a==m)continue;
   q.update(b,1);
   Result tmp;tmp.m=b;
   if(!q.set[32].n&&!q.set[5].n){
    vector<pair<int,int>> moves;
    for(int z=0;z<225;z++)if(!q.board[z]){
     int score=0;for(int x=0;x<tactics::deg[z];x++){
      int v=q.win[tactics::hit[z][x].id].score;
      score+=v==4?10000:v==24?2000:v==3?600:v==16?200:v==2?100:v==8?10:0;
     }
     moves.emplace_back(-score,z);
    }
    sort(moves.begin(),moves.end());
    for(auto [s,z]:moves){
     q.update(z,8);Answer ans;bool ok=finish(q,z,rem,ans);q.update(z,-8);
     if(!ok){tmp.bad=z;break;}
     tmp.replies.push_back(ans);
    }
    tmp.defenses=moves.size();require(tmp.defenses==225-u.d-2);
    if(best[i].m<0||best[i].replies.size()<tmp.replies.size())best[i]=move(tmp);
   }
   q.update(b,-1);
   if(best[i].m>=0&&best[i].bad<0)break;
  }
  q.update(w,-8);for(int z=0;z<225;z++)if(u.pos[z])q.update(z,-u.pos[z]);
 }
}
#ifndef CORNER_LIBRARY
int main(){
 tactics::init();proof::init();
 auto base=read("v87.csv");vector<int> tmp;inspect({},tmp);
 vector<Board> cap(g.size()),overrideMove(g.size());
 vector<int>hi(g.size()),reach(g.size());reach[0]=1;
 ifstream f("map/v122/delta.dat",ios::binary);require(f.good());
 int count=0,changed=0;
 while(f.peek()!=EOF){
  int id;require(f.read((char*)&id,4));int w=f.get(),m=f.get(),d=f.get(),k=ix.at(id);
  require(k>0&&w>=0&&w<225&&m>=0&&m<225&&w!=m&&!g[k].pos[w]&&!g[k].pos[m]);
  require(!overrideMove[k][w]&&d>=g[k].d+2&&d<=g[k].d+14&&d%2);
  overrideMove[k][w]=m+1;cap[k][w]=d;count++;
 }
 for(int k=int(g.size())-1;k>=0;k--){
  auto p=book.page(g[k].id);
  for(int w=0;w<225;w++)if(p.cap[w]){
   if(!overrideMove[k][w])cap[k][w]=p.link[w]?hi.at(ix.at(p.link[w]/8)):p.cap[w];
   int d=cap[k][w];require(d>=g[k].d+2&&d<=p.cap[w]&&d%2);
   hi[k]=max(hi[k],d);
  }
 }

 vector<int> goal(g.size(),33);auto p=book.page(0);
 for(int w:{0}){int k=ix[p.link[w]/8];goal[k]=base[0].cap[w];reach[k]=1;}
 for(int k=1;k<int(g.size());k++)if(reach[k]){
  auto p=book.page(g[k].id);
  for(int w=0;w<225;w++)if(cap[k][w]>goal[k]){
   tasks.push_back({k,w,overrideMove[k][w]?overrideMove[k][w]-1:p.move[w],goal[k]});
   if(!overrideMove[k][w]&&p.link[w]){
    int j=ix[p.link[w]/8];reach[j]=1;goal[j]=min(goal[j],goal[k]);
   }
  }
 }
 best.resize(tasks.size());vector<thread> threads;
 for(int i=0;i<20;i++)threads.emplace_back(worker,i);
 for(auto&t:threads)t.join();
 ofstream out("map/v122/corner.csv");out<<"id,ply,white,black,alternative,passed_before_stop,defenses,first_failure\n";
 ofstream steps("map/v122/corner_new.csv");steps<<"id,white,black,next_white,next_black,total,order\n";
 int ok=0;for(int i=0;i<int(tasks.size());i++){
  auto [k,w,m,lim]=tasks[i];auto&u=g[k];auto&a=best[i];require(a.m>=0);
  out<<u.id<<","<<u.d<<","<<pt(w)<<","<<pt(m)<<","<<pt(a.m)<<","<<a.replies.size()<<","<<a.defenses<<","<<(a.bad<0?"":pt(a.bad))<<"\n";
  if(a.bad<0){
   require(a.defenses==int(a.replies.size()));ok++;
   for(auto&r:a.replies)steps<<u.id<<","<<pt(w)<<","<<pt(a.m)<<","<<pt(r.w)<<","<<pt(r.m)<<","<<u.d+4+r.d<<","<<r.order<<"\n";
  }
 }
 printf("corner attempts=%zu complete=%d\n",tasks.size(),ok);
}
#endif
