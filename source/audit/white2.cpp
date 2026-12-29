// White 2 keeps its historical deadline. Deeper decisions may use two
// more plies at most and must still meet the deadline inherited from above.
#define RESTORE_LIBRARY
#include "restore.cpp"
struct Trial{int k,w,m,limit,best=-1,cap=0,nodes=0,us=0;};
vector<int> limitAt;
vector<Board> target;
vector<vector<Trial>> byNode;
atomic<int> cursorAll{0},successes{0},tried{0};
bool searchAll=false;
void findShorter(int h){
 SetThreadAffinityMask(GetCurrentThread(),1ULL<<h);
 auto ptr=make_unique<tactics::Engine>();auto&q=*ptr;
 while(true){
  int k=cursorAll++;if(k>=int(g.size()))return;
  if(k%20000==0)printf("parent=%d tried=%d cuts=%d\n",k,int(tried),int(successes));
  auto&u=g[k];if(!k||limitAt[k]<u.d+2)continue;
  auto page=book.page(u.id);
  for(int w=0;w<225;w++){
   if(page.cap[w]<=target[k][w]||target[k][w]<u.d+2)continue;
   Trial a{k,w,page.move[w],target[k][w]};tried++;
   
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
  if(a.best>=0){byNode[k].push_back(a);successes++;}
  q.update(a.w,-8);for(int j=0;j<225;j++)if(u.pos[j])q.update(j,-u.pos[j]);
  }
 }
}
int main(int argc,char**argv){
 setbuf(stdout,nullptr);
 tactics::init();proof::init();base=read("v87.csv");
 map<Board,pair<int,int>> boards;vector<int> which(base.size(),-1);
 for(int i=0;i<int(base.size());i++)for(int t=0;t<8;t++){
  Board b{};for(int z=0;z<225;z++)b[transform(t,z)]=base[i].pos[z];boards.emplace(b,make_pair(i,t));
 }
 inspect(boards,which);
 limitAt.resize(g.size(),33);target.resize(g.size());byNode.resize(g.size());
 long long over=0,links=0,possible=0,deep=0;
 for(int k=0;k<int(g.size());k++){
  auto&u=g[k];auto p=book.page(u.id);int inv[225];for(int j=0;j<225;j++)inv[transform(u.t,j)]=j;
  for(int w=0;w<225;w++)if(p.cap[w]){
   int lim=limitAt[k];
   if(u.old>=0){int historic=base[u.old].cap[inv[w]];require(historic);lim=min(lim,historic+(k?2:0));deep+=k&&p.cap[w]>historic+2;}
   target[k][w]=lim;
   if(p.cap[w]>lim){over++;links+=!!p.link[w];possible+=lim>=u.d+2;}
   if(int l=p.link[w]){int child=ix.at(l/8);require(child>k);limitAt[child]=min(limitAt[child],lim);}
  }
 }
 printf("over=%lld links=%lld possible=%lld deep_over_2=%lld\n",over,links,possible,deep);
 if(argc==1)return 0;
 vector<thread> threads;for(int h=0;h<20;h++)threads.emplace_back(findShorter,h);
 for(auto&t:threads)t.join();
 ofstream f("map/v122/candidates.csv"),out("map/v122/white2.csv"),todo("map/v122/blockers.csv");
 f<<"game_id,ply,white,old_black,candidate,limit,proved_total,nodes,us\n";
 todo<<"id,ply,limit,unresolved_defenses,first_white,black,old_total\n";
 out<<"white2,old_black3,game_black3,deadline,game_total,child,white4_needing_work,accepted_total\n";
 vector<int>need(g.size()),proved(g.size());
 long long cuts=0,changed=0,unresolved=0,parents=0,improved=0;int root=0;
 for(int k=int(g.size())-1;k>=0;k--){
  auto&u=g[k];auto p=book.page(u.id);int first=-1;Trial*alt[225]{};
  for(auto&a:byNode[k])alt[a.w]=&a;
  for(int w=0;w<225;w++)if(p.cap[w]){
   int l=p.link[w],j=l?ix.at(l/8):-1;
   int v=l?proved[j]:p.cap[w];
   if((!v||v>target[k][w])&&alt[w]){
    auto&a=*alt[w];cuts++;changed+=a.m!=a.best;v=a.cap;
    f<<u.id<<","<<u.d<<","<<pt(w)<<","<<pt(a.m)<<","<<pt(a.best)<<","<<a.limit<<","<<v<<","<<a.nodes<<","<<a.us<<"\n";
   }
   if(!v||v>target[k][w]){v=0;need[k]++;if(first<0)first=w;unresolved+=!l;}
   if(v){require(v<=p.cap[w]&&v<=limitAt[k]&&v%2&&v>=u.d+2);proved[k]=max(proved[k],v);improved+=v<p.cap[w];}
   if(k==0){require(l);root+=v>0;
    out<<pt(w)<<","<<pt(base[0].move[w])<<","<<pt(p.move[w])<<","<<int(target[0][w])<<","<<int(p.cap[w])<<","<<l/8<<","<<need[j]<<","<<v<<"\n";
   }
  }
  if(first>=0){
   proved[k]=0;parents++;
   todo<<u.id<<","<<u.d<<","<<limitAt[k]<<","<<need[k]<<","<<pt(first)<<","<<pt(p.move[first])<<","<<int(p.cap[first])<<"\n";
  }
 }
 require(f&&out&&todo);
 printf("cuts_used=%lld changed_black=%lld uncut_leaves=%lld parents_pending=%lld improved=%lld white2_ok=%d root_ok=%d\n",cuts,changed,unresolved,parents,improved,root,!!proved[0]);
}
