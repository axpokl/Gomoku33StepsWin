// Try to cut v121's 33-ply paths in Hua to 31. This is a candidate report,
// NOT a published change of strategy. The v87 audit remains a separate gate.
#define RESTORE_LIBRARY
#include "restore.cpp"
struct Trial{int k,w,m,limit,best=-1,cap=0,nodes=0,us=0;};
vector<Trial> tests;
atomic<int> cursorHua{0};
void findShorter(int h){
 SetThreadAffinityMask(GetCurrentThread(),1ULL<<h);
 auto ptr=make_unique<tactics::Engine>();auto&q=*ptr;
 while(true){
  int i=cursorHua++;if(i>=int(tests.size()))return;
  auto&a=tests[i];auto&u=g[a.k];
  for(int j=0;j<225;j++)if(u.pos[j])q.update(j,u.pos[j]);
  q.update(a.w,8);
  require(!q.set[40].n);
  auto attempt=[&](int m){
   q.update(m,1);int d=u.d+2,rem=min(12,a.limit-d);
   if(q.set[5].n){a.best=m;a.cap=d;}
   else if(rem>=2&&!q.set[32].n&&(q.set[4].n||q.set[3].n)){
    auto start=Clock::now();int len=q.solve(rem,5000);
    auto dt=Clock::now()-start;
    if(len>=2&&dt<=chrono::milliseconds(10)){
     proof::Reader reader{};reader.end=q.out.data()+q.out.size();reader.three=q.three;
     auto b=q.out.data();Byte board[225];memcpy(board,q.board,225);
     require(len<=rem&&q.nodes<=5000&&reader.skip(b,len)==reader.end&&reader.replay(board,b,len,true)<=len);
     a.best=m;a.cap=d+len;a.nodes=q.nodes;a.us=chrono::duration_cast<chrono::microseconds>(dt).count();
    }
   }
   q.update(m,-1);
  };
  if(a.limit>=u.d+2){
   attempt(a.m);
   // Rank attacking candidates that can form a new three or four.
   bool candidate[225]{};
   for(int n:{2,3,4})for(int l=0;l<q.set[n].n;l++){
    auto b=q.gaps(q.set[n].ids[l]);
    for(int j=0;j<5-n;j++)candidate[b[j]]=true;
   }
   for(int m=0;m<225&&a.best<0;m++)if(m!=a.m&&candidate[m]&&!q.board[m])attempt(m);
  }
  q.update(a.w,-8);for(int j=0;j<225;j++)if(u.pos[j])q.update(j,-u.pos[j]);
 }
}
int main(){
 tactics::init();proof::init();base=read("v87.csv");
 map<Board,pair<int,int>> boards;vector<int> which(base.size(),-1);
 for(int i=0;i<int(base.size());i++)for(int t=0;t<8;t++){
  Board b{};for(int z=0;z<225;z++)b[transform(t,z)]=base[i].pos[z];boards.emplace(b,make_pair(i,t));
 }
 inspect(boards,which);int root=ix.at(1977);
 vector<int> reach(g.size()),missing(g.size());reach.at(root)=1;
 map<pair<int,int>,int> cuts;
 for(int k=0;k<int(g.size());k++)if(reach[k]){
  auto&u=g[k];auto p=book.page(u.id);
  for(int w=0;w<225;w++)if(p.cap[w]==33){
   if(int l=p.link[w])reach[ix.at(l/8)]=1;
   int limit=31;
   if(u.old>=0){int j=0;while(transform(u.t,j)!=w)j++;limit=min(limit,int(base[u.old].cap[j]));}
   tests.push_back({k,w,p.move[w],limit});
  }
 }
 vector<thread> threads;for(int h=0;h<20;h++)threads.emplace_back(findShorter,h);
 for(auto&t:threads)t.join();
 ofstream f("map/v122/hua_candidates.csv"),out("map/v122/hua_white4.csv");
 f<<"game_id,ply,white,old_black,candidate,limit,proved_total,nodes,us\n";
 int changed=0,total=0,late=0,leaf=0,still=0;
 for(auto&a:tests)if(a.best>=0){
  cuts[{a.k,a.w}]=a.best;changed+=a.m!=a.best;
  f<<g[a.k].id<<","<<g[a.k].d<<","<<pt(a.w)<<","<<pt(a.m)<<","<<pt(a.best)<<","<<a.limit<<","<<a.cap<<","<<a.nodes<<","<<a.us<<"\n";
 }
 out<<"white4,black5,unresolved_33_paths_after_trial\n";
 for(int k=int(g.size())-1;k>=0;k--)if(reach[k]){
  auto&u=g[k];auto p=book.page(u.id);
  for(int w=0;w<225;w++)if(p.cap[w]==33){
   int l=p.link[w];total++;leaf+=!l;
   int n=cuts.count({k,w})?0:l?missing[ix.at(l/8)]:1;
   late+=!l&&n;missing[k]+=n;
   if(k==root){still+=n>0;out<<pt(w)<<","<<pt(p.move[w])<<","<<n<<"\n";}
  }
 }
 require(f&&out);
 printf("edges=%d late_leaves=%d cuts=%zu changed_black=%d late_leaves_without_direct_cut=%d white4_still_33=%d unresolved_paths=%d\n",total,leaf,cuts.size(),changed,late,still,missing[root]);
}
