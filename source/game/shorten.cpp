// Tighten only after replaying the actual defense certificate; retain v121 as fallback.
#define main verify_main
#include "../v121/verify.cpp"
#undef main
#include <thread>
#include <chrono>
#include <memory>
#undef NOMINMAX
namespace engine{
#define main search_main
#include "../v117/solve.cpp"
#undef main
}
atomic<int>cursor{0};
struct Total{long long tight=0,work=0;int peak=0;} totals[20];
void runShort(int h){
 SetThreadAffinityMask(GetCurrentThread(),1ULL<<h);
 auto ptr=make_unique<engine::Engine>();auto&q=*ptr;auto&t=totals[h];
 for(;;){
  int i=cursor++;if(i>=int(policy.size()))return;
  if(i%50000==0)printf("rows=%d\n",i);
  auto&p=policy[i];row=i;
  for(int z=0;z<N;z++)if(p.pos[z])q.update(z,p.pos[z]);
  for(int w=0;w<N;w++)if(p.cap[w]&&!p.child[w]){
   int m=p.move[w],d=p.ply+2,v=p.bound[w]-d;defense=w;
   check(v>=0&&v<=12);
   if(v<=2)continue;
   q.update(w,8);q.update(m,1);
   for(int l=q.set[4].n?2:4;l<v;l+=2){
    auto start=chrono::steady_clock::now();int r=q.solve(l,5000);
    auto elapsed=chrono::steady_clock::now()-start;t.work+=q.nodes;
    if(r<0)continue;
    if(elapsed>chrono::milliseconds(10))continue;
    Reader a{};a.end=q.out.data()+q.out.size();a.three=q.three;
    auto b=q.out.data();check(a.skip(b,r)==a.end);
    U board[N];memcpy(board,p.pos,N);board[w]=8;board[m]=1;
    check(a.replay(board,b,r,true)<=r&&r<=l);
    t.tight++;t.peak=max(t.peak,q.nodes);p.bound[w]=d+r;break;
   }
   q.update(m,-1);q.update(w,-8);
  }
  for(int z=0;z<N;z++)if(p.pos[z])q.update(z,-p.pos[z]);
 }
}
void report(const char*stage){
 long long cnt=0,links=0;
 for(int d=31;d>0;d-=2)for(auto&p:policy)if(p.ply==d){
  int hi=0;for(int w=0;w<N;w++)if(p.cap[w]){
   int v=p.child[w]?policy[idx[p.child[w]/8]].proved:p.bound[w];check(v<=p.cap[w]&&v>=d+2);
   if(p.child[w])p.bound[w]=v;
   if(v<p.cap[w]){cnt++;links+=p.child[w]!=0;}
   hi=max(v,hi);
  }p.proved=hi;
 }
 printf("%s changed=%lld links=%lld H8=%d Hua=%d Pu=%d\n",stage,cnt,links,policy[idx[0]].proved,policy[idx[1977]].proved,policy[idx[1080]].proved);
 for(int id:{1977,1080}){
  vector<int>reach(policy.size());reach[idx[id]]=1;
  for(int d=3;d<=31;d+=2){
   int links=0,leaves=0,n=0;
   for(int i=0;i<int(policy.size());i++)if(reach[i]&&policy[i].ply==d){n++;auto&p=policy[i];
    for(int w=0;w<N;w++)if(p.bound[w]>31){if(p.child[w]){reach[idx[p.child[w]/8]]=1;links++;}else leaves++;}
   }
   if(n)printf("id=%d ply=%d parents=%d links=%d late_leaves=%d\n",id,d,n,links,leaves);
  }
 }
}
int main(){
 setbuf(stdout,nullptr);init();load();engine::init();graph();verify("map/v121/final/proof%02d.dat");report("baseline");
 vector<thread> t;for(int j=0;j<20;j++)t.emplace_back(runShort,j);for(auto&x:t)x.join();
 long long gains=0,work=0;int peak=0;for(auto&x:totals){gains+=x.tight;work+=x.work;peak=max(peak,x.peak);}
 printf("improved_leaves=%lld work=%lld peak=%d\n",gains,work,peak);report("short");
 FILE*f=fopen("short.bin","wb");check(f);
 for(auto&p:policy)check(fwrite(p.bound,1,N,f)==N);check(!fclose(f));
 auto&p=policy[idx[0]];for(int w=0;w<225;w++)if(p.cap[w])printf("%c%d,%d,%d,%d\n",65+w%15,w/15+1,p.cap[w],p.bound[w],p.child[w]/8);
}
