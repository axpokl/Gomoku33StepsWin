// Full pass over the exact graph installed by the game. No Rapfi.
#include "current.hpp"
#include "shortcuts.hpp"
#include "../v84/cores.h"
mutex log129;
ofstream issues129("map/v132/timing.csv");
struct Stats128 {
 int count[4]{},retry=0,overNodes=0,overTime=0,maxus=0,maxNodes=0,length=0,allus=0,allnodes=0,firstSlow=0;
};
vector<Board> totals;
vector<Stats128> status128;
void solvePage(tactics::Engine&q,int i){
 auto&v=all[i];auto page=book.page(v.id);auto&s=status128[i];int d=v.ply+2;
 fill(q,v.b,1);
 require(!q.set[5].n&&!q.set[40].n&&!q.set[32].n);
 cert::row=v.id;
 for(int w=0;w<225;w++)if(page.cap[w]){
  int m=page.move[w],l=page.link[w],cap=page.cap[w];cert::defense=w;
  q.update(w,8);require(!q.set[40].n);q.update(m,1);
  if(l){require(!q.set[5].n&&!q.set[32].n);}
  else if(q.set[5].n){totals[i][w]=d;++s.count[1];}
  else{
   require(!q.set[32].n&&cap>=d+2);
   int attempts=0,nodes=0;long long ns=0;
   for(int order:{shortcuts132::order(v.id,w)}){
    q.order=order;auto start=Clock::now();
    int len=q.solve(min(12,cap-d),5000);
    auto dur=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-start).count();
    ns+=dur;nodes+=q.nodes;attempts++;
    if(len<2||dur>10000000||q.nodes>5000){
     lock_guard<mutex> guard(log129);
     issues129<<v.id<<","<<pt(w)<<","<<pt(m)<<","<<d<<","<<cap<<","<<order<<","<<(dur+999)/1000<<","<<q.nodes<<","<<len<<","<<(len<2?"failed":dur>10000000?"time":"nodes")<<endl;
    }
    if(len<2)continue;
    require(d+len<=cap&&len<=12&&q.nodes<=5000&&len%2==0&&!q.out.empty());
    cert::Reader reader{};reader.three=q.three;
    auto p=q.out.data();reader.end=p+q.out.size();
    Byte b[225];memcpy(b,q.board,225);
    require(reader.skip(p,len)==reader.end);
    int bound=reader.replay(b,p,len,true);
    require(bound>=2&&bound<=len&&bound%2==0);
    totals[i][w]=d+len;++s.count[q.three?3:2];
    s.maxus=max(s.maxus,int((dur+999)/1000));s.maxNodes=max(s.maxNodes,q.nodes);s.length=max(s.length,len);
    break;
   }
   if(!totals[i][w])s.count[0]++;
   s.retry+=attempts>1;s.overNodes+=nodes>5000;s.overTime+=ns>10000000;
   s.allnodes=max(s.allnodes,nodes);s.allus=max(s.allus,int((ns+999)/1000));
  }
  q.update(m,-1);q.update(w,-8);
 }
 fill(q,v.b,-1);
}
// Estimate parallel service inside the current Windows job before timing a
// leaf. A process can see more logical CPUs than it can run at once.
static long long cpu100ns130(){
 FILETIME c,e,k,u;require(GetProcessTimes(GetCurrentProcess(),&c,&e,&k,&u));
 auto ticks=[](FILETIME t){return (static_cast<long long>(t.dwHighDateTime)<<32)+t.dwLowDateTime;};
 return ticks(k)+ticks(u);
}
static int available130(int maxWorkers,DWORD_PTR mask){
 if(auto s=getenv("GOMOKU_REPLAY_WORKERS"))return clamp(atoi(s),1,maxWorkers);
 vector<thread> crew;atomic<bool> done{false};
 auto cpu=cpu100ns130();auto start=Clock::now();
 for(int k=0;k<maxWorkers;k++)crew.emplace_back([&]{
  if(mask)SetThreadAffinityMask(GetCurrentThread(),mask);
  while(!done.load(memory_order_relaxed))YieldProcessor();
 });
 Sleep(600);done=true;
 for(auto&th:crew)th.join();
 double seconds=chrono::duration<double>(Clock::now()-start).count();
 double concurrent=(cpu100ns130()-cpu)/(1e7*seconds);
 printf("parallel_capacity=%.2f max_workers=%d\n",concurrent,maxWorkers);
 return concurrent>=maxWorkers*.91?maxWorkers:clamp(int(concurrent),1,maxWorkers);
}
int main(){
 loadCurrent();shortcuts132::load();issues129<<"page,white,black,ply,cap,order,us,nodes,actual,problem\n";totals.resize(all.size());status128.resize(all.size());
 atomic<int> pos{0},done{0};auto start=Clock::now();vector<thread> ts;
 DWORD_PTR fast=preferred84(GetCurrentProcess());vector<DWORD_PTR> cores;
 for(unsigned j=0;j<sizeof(DWORD_PTR)*8;j++)if(fast&(DWORD_PTR(1)<<j))cores.push_back(DWORD_PTR(1)<<j);
 int workers=available130(cores.empty()?18:int(cores.size()),fast);printf("workers=%d performance_mask=%llx\n",workers,(unsigned long long)fast);
 for(int k=0;k<workers;k++)ts.emplace_back([&,k]{
  if(!cores.empty())SetThreadAffinityMask(GetCurrentThread(),workers==cores.size()?cores[k]:fast);
  SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_ABOVE_NORMAL);
  auto q=make_unique<tactics::Engine>();
  for(;;){int i=pos++;if(i>=all.size())break;solvePage(*q,i);if(++done%50000==0)printf("pages=%d sec=%.1f\n",int(done),chrono::duration<double>(Clock::now()-start).count());}
 });
 for(auto&t:ts)t.join();
 long long n[17][16]{};int root=0;vector<int> bounds(all.size());
 ofstream bad("map/v132/pending.csv");bad<<"page,white,black,cap\n";
 for(int i=int(all.size())-1;i>=0;--i){
  auto&v=all[i];auto p=book.page(v.id);auto&s=status128[i];
  int links=0,tighter=0,missing=0;
  for(int w=0;w<225;w++)if(p.cap[w]){
   if(int l=p.link[w]){int j=seen.at(l/8);require(j>i);totals[i][w]=bounds[j];links++;}
   else if(!totals[i][w])bad<<v.id<<","<<pt(w)<<","<<pt(p.move[w])<<","<<int(p.cap[w])<<"\n";
   auto d=totals[i][w];if(!d)missing++;else{
    require(d<=p.cap[w]&&d>=v.ply+2&&d%2);
    tighter+=d<p.cap[w];bounds[i]=max(bounds[i],int(d));
   }
  }
  if(missing)bounds[i]=0;
  long long vals[]={1,225-v.ply,links,s.count[1],s.count[2],s.count[3],s.count[0],s.retry,s.overNodes,s.overTime,tighter,s.length,s.maxNodes,s.maxus,s.allnodes,s.allus};
  for(int row:{0,(v.ply+1)/2})for(int j=0;j<16;j++){
   if(j<11)n[row][j]+=vals[j];else n[row][j]=max(n[row][j],vals[j]);
  }
 }
 ofstream f("map/v132/replay.csv");
 f<<"white_ply,parents,edges,links,five,vcf,vct,failed,retried,all_attempts_over5000,all_attempts_over10ms,shorter_edges,max_length,max_nodes,max_us,all_attempts_max_nodes,all_attempts_max_us\n";
 const int endRow=(all.back().ply+1)/2+1;
 for(int k=1;k<=endRow;k++){int j=k%endRow;f<<(j?to_string(j*2):"all");for(auto a:n[j])f<<","<<a;f<<endl;}
 printf("elapsed=%.2f root=%d missing=%lld leaves=%lld five=%lld vcf=%lld vct=%lld\n",chrono::duration<double>(Clock::now()-start).count(),bounds[0],n[0][6],n[0][1]-n[0][2],n[0][3],n[0][4],n[0][5]);
 printf("time_violations=%lld node_violations=%lld max_us=%lld max_nodes=%lld retries=%lld\n",n[0][9],n[0][8],n[0][13],n[0][12],n[0][7]);
 require(!n[0][6]&&bounds[0]>0&&bounds[0]<=33&&n[0][3]+n[0][4]+n[0][5]==n[0][1]-n[0][2]);
 ofstream out("map/v132/solved.tmp",ios::binary);out.write((char*)totals.data(),225*totals.size());out.close();require(out.good());return n[0][9]||n[0][8]||n[0][7]?4:0;
}
