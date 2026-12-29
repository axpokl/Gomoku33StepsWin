// Independent timed proof production and replay on every incoming edge.
// Hitting an AND node requires a complete response to each legal defense.
#define KEEP_ENTRIES
#ifdef OUTER_CHECK
#include "gains.cpp"
#ifdef SWAP_CHECK
const string targetDir=dest+"swap_";
#else
const string targetDir=dest+"outer_";
#endif
#else
#include "tactics.hpp"
const string targetDir=dest;
#endif
struct Result{Hit hit;vector<Byte> proof;int retries=0;};
vector<Result> results;
atomic<int> nextJob{0};
void solve123(){
 auto solver=make_unique<tactics::Engine>();auto&q=*solver;
 for(;;){
  int i=nextJob++;if(i>=int(edges123.size()))return;
  auto&t=edges123[i];auto&r=results[i];fill(q,t.pos,1);require(!q.set[40].n);
  if(t.terminal){require(q.set[5].n&&t.d<=t.limit&&t.d<=t.goal);r.hit={t.d,1};}
  else for(int attempt=0;attempt<3;attempt++){
   auto hit=testWin(q,t.d,min(t.limit,t.goal),max(t.order,0),true);
   if(!hit.total){r.retries++;break;}
   // Try the identical ordering and bound twice more before keeping a fold.
   if(t.order<0){
    bool good=true;
    for(int j=0;j<2;j++){
     auto h=testWin(q,t.d,hit.total,hit.order);
     if(!h.total||h.order!=hit.order||h.total!=hit.total){good=false;break;}
     hit.us=max(hit.us,h.us);hit.nodes=max(hit.nodes,h.nodes);
    }
    if(!good)continue;
   }
   r.hit=hit;r.proof=q.out;break;
  }
  fill(q,t.pos,-1);
 }
}
int main(){
 setbuf(stdout,nullptr);
#ifdef OUTER_CHECK
 prepareOuter();
#else
 tactics::init();cert::init();loadTrial();
#endif
 results.resize(edges123.size());
 vector<thread> workers;for(int i=0;i<10;i++)workers.emplace_back(solve123);for(auto&t:workers)t.join();
 ofstream out(targetDir+"incoming.proof",ios::binary),bad(targetDir+"vct_pending.csv"),fold(targetDir+"fold.csv");
 bad<<"edge,id,white,black,ply,deadline,white2_target,stones_black,stones_white\n";fold<<"id,white,black,old_limit,new_limit,accepted\n";
 int n[4]{},total=0,kept=0,folded=0,missing=0,us=0,nodes=0;long long work=0;
 for(int i=0;i<int(edges123.size());i++){
  auto&t=edges123[i];auto&r=results[i];auto h=r.hit;
  if(t.order<0){
   fold<<t.id<<","<<pt(t.w)<<","<<pt(t.m)<<","<<t.limit<<","<<h.total<<","<<!!h.total<<"\n";
   if(h.total)folded++;else kept++;
  }else if(!h.total){
   missing++;string b,w;for(int j=0;j<225;j++)if(t.pos[j])(t.pos[j]==1?b:w)+=pt(j);
   bad<<i<<","<<t.id<<","<<pt(t.w)<<","<<pt(t.m)<<","<<t.d<<","<<t.limit<<","<<t.goal<<","<<b<<","<<w<<"\n";
  }
  if(h.total){n[h.kind]++;total++;us=max(us,h.us);nodes=max(nodes,h.nodes);work+=h.nodes;}
  out.put(h.kind);out.put(h.total);out.put(h.order);int len=r.proof.size();out.write((char*)&len,4);if(len)out.write((char*)r.proof.data(),len);
 }
 out.close();require(out&&bad&&fold);
 ifstream f(targetDir+"incoming.proof",ios::binary);int replayed=0;
 for(auto&t:edges123){
  int type=f.get(),v=f.get(),o=f.get(),sz;require(f.read((char*)&sz,4)&&sz>=0&&sz<=10000000);
  if(!type){require(!sz&&!v);continue;}
  require(v>=t.d&&v<=min(t.goal,t.limit)&&v-t.d<=12);
  if(type==1)require(t.terminal&&v==t.d&&!sz);
  else{
   require(!t.terminal&&sz>0&&(type==2||type==3));
   vector<Byte> data(sz);require(f.read((char*)data.data(),sz));cert::Reader rd{};
   auto p=data.data();rd.end=p+sz;rd.three=type==3;auto b=t.pos;
   require(rd.skip(p,v-t.d)==rd.end&&rd.replay(b.data(),p,v-t.d,true)<=v-t.d);
  }
  replayed++;
 }
 require(f.peek()==EOF&&replayed==total);
 printf("entries=%zu five=%d vcf=%d vct=%d replayed=%d unverified=%d folds=%d kept_parents=%d max_us=%d max_nodes=%d nodes=%lld\n",edges123.size(),n[1],n[2],n[3],replayed,missing,folded,kept,us,nodes,work);
 return missing?3:0;
}


