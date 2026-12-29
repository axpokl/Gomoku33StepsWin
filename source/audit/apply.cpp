// Replay the actual changes separately. Do not introduce a second reply at any
// shared white decision. Recompute maxima bottom up, including unchanged edges.
#define RESTORE_LIBRARY
#include "restore.cpp"
#include <unordered_map>
#include <random>
using U=uint64_t;
U salt[9][225];int cell[8][225];
struct Position {
 U h[8]{};
 Position(const Board&b){
  for(int i=0;i<225;i++)if(b[i])for(int t=0;t<8;t++)h[t]^=salt[b[i]][cell[t][i]];
 }
 U white(int w)const{
  U key=~U(0);for(int t=0;t<8;t++)key=min(key,h[t]^salt[8][cell[t][w]]);
  return key;
 }
};

struct Change{int w,m,d;};
vector<vector<Change>> patch;
unordered_map<U,int> seen;
atomic<int> at{0},skipShared{0},skipProof{0};
void verifyChanges(int h){
 SetThreadAffinityMask(GetCurrentThread(),1ULL<<h);
 auto ptr=make_unique<tactics::Engine>();auto&q=*ptr;
 for(;;){
  int k=at++;if(k>=int(g.size()))break;
  if(patch[k].empty())continue;
  auto&u=g[k];Position pos(u.pos);auto p=book.page(u.id);
  for(int j=0;j<225;j++)if(u.pos[j])q.update(j,u.pos[j]);
  for(auto&a:patch[k]){
   int w=a.w,m=a.m;
   
   require(p.cap[w]>a.d&&a.d>=u.d+2&&a.d%2&&a.d-u.d-2<=12&&!u.pos[w]&&!u.pos[m]&&m!=w);
   q.update(w,8);q.update(m,1);
   require(!q.set[40].n);
   if(q.set[5].n){require(a.d==u.d+2);}
   else {
    auto st=Clock::now();int d=q.solve(a.d-u.d-2,5000);
    if(d<2||Clock::now()-st>chrono::milliseconds(10)){a.d=0;skipProof++;}
    else {
     proof::Reader r{};r.end=q.out.data()+q.out.size();r.three=q.three;
     auto b=q.out.data();Byte board[225];memcpy(board,q.board,225);
     require(q.nodes<=5000&&d+u.d+2<=a.d&&r.skip(b,d)==r.end&&r.replay(board,b,d,true)<=d);
    }
   }
   q.update(m,-1);q.update(w,-8);
  }
  for(int j=0;j<225;j++)if(u.pos[j])q.update(j,-u.pos[j]);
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
 
 mt19937_64 rng(122);for(auto&a:salt)for(auto&x:a)x=rng();
 for(int t=0;t<8;t++)for(int j=0;j<225;j++)cell[t][j]=transform(t,j);
 
 patch.resize(g.size());seen.reserve(800000);
 ifstream f("map/v122/candidates.csv");string line;require(getline(f,line));
 int rows=0;
 while(getline(f,line)){
  auto c=split(line);require(c.size()==9);int k=ix.at(stoi(c[0])),w=z(c[2]),b=z(c[4]),d=stoi(c[6]);
  auto&u=g.at(k);Position pos(u.pos);require(stoi(c[1])==u.d&&d<=stoi(c[5])&&book.page(u.id).move[w]==z(c[3]));
  patch[k].push_back({w,b,d});seen.emplace(pos.white(w),0);rows++;
 }
 for(auto&u:g){
  Position pos(u.pos);
  for(int j=0;j<225;j++)if(!u.pos[j]){auto it=seen.find(pos.white(j));if(it!=seen.end())it->second++;}
 }
 vector<thread> threads;for(int h=0;h<20;h++)threads.emplace_back(verifyChanges,h);
 for(auto&t:threads)t.join();
 // Accept a shared change only when every occurrence independently replays
 // the same move in the canonical white position. Otherwise retain v121.
 unordered_map<U,pair<int,int>> groups;
 for(int k=0;k<int(g.size());k++)if(!patch[k].empty()){
  Position pos(g[k].pos);
  for(auto&a:patch[k])if(a.d){
   U key=pos.white(a.w);if(seen.at(key)==1)continue;
   auto&group=groups[key];group.first++;
   for(int t=0;t<8;t++)if((pos.h[t]^salt[8][cell[t][a.w]])==key){
    int b=cell[t][a.m]+1;
    if(!group.second)group.second=b;
    if(group.second!=b)group.second=-1;
   }
  }
 }
 for(int k=0;k<int(g.size());k++)if(!patch[k].empty()){
  Position pos(g[k].pos);
  for(auto&a:patch[k])if(a.d){
   U key=pos.white(a.w);if(seen.at(key)==1)continue;
   auto&group=groups.at(key);
   if(group.first!=seen.at(key)||group.second<=0){a.d=0;skipShared++;}
  }
 }
 printf("candidates=%d shared=%d failed_replay=%d\n",rows,int(skipShared),int(skipProof));
 vector<Board> values(g.size());vector<int> hi(g.size()),reach(g.size()),bound(g.size(),33),before(g.size(),33);
 vector<Board> use(g.size());reach[0]=1;
 for(int k=int(g.size())-1;k>=0;k--){
  auto&u=g[k];auto p=book.page(u.id);
  for(int w=0;w<225;w++)if(p.cap[w])values[k][w]=p.link[w]?hi.at(ix.at(p.link[w]/8)):p.cap[w];
  for(auto&a:patch[k])if(a.d){values[k][a.w]=a.d;use[k][a.w]=a.m+1;}
  for(int w=0;w<225;w++)if(p.cap[w]){
   int d=values[k][w];require(d>=u.d+2&&d<=p.cap[w]&&d%2);hi[k]=max(hi[k],d);
  }
 }
 ofstream bad("map/v122/white4.csv"),root("map/v122/limits.csv"),audit("map/v122/over2.csv"),changes("map/v122/delta.dat",ios::binary);
 bad<<"white2,white4,black5,white2_limit,game_total,trial_total,child\n";
 root<<"white2,source,target,game_total,trial_total,excess,white4_over_before,white4_over_after,game_child,old_black,game_black\n";
 audit<<"old_id,game_id,ply,local_white,old,game,trial,excess\n";
 int ok=0,over=0,better=0,parents=0,changed=0,w4=0,w4old=0,down=0,high=0,prior=0;
 for(int k=0;k<int(g.size());k++){
  auto&u=g[k];auto p=book.page(u.id);
  if(reach[k])parents++;
  int inv[225];for(int j=0;j<225;j++)inv[transform(u.t,j)]=j;
  for(int w=0;w<225;w++)if(p.cap[w]){
   int l=p.link[w],j=l?ix[l/8]:-1,d=values[k][w],lim=bound[k],pre=before[k];
   if(u.old>=0){
    int hist=base[u.old].cap[inv[w]];require(hist);
    pre=min(pre,hist+(k?2:0));lim=min(lim,hist+(k?2:0));
    if(k&&reach[k]&&d>hist+2){over++;audit<<u.old<<","<<u.id<<","<<u.d<<","<<pt(w)<<","<<hist<<","<<int(p.cap[w])<<","<<d<<","<<d-hist<<"\n";}
   }
   prior+=p.cap[w]>pre;
   if(l)before[j]=min(before[j],pre);
   if(!reach[k])continue;
   high+=d>lim;down+=d<p.cap[w];
   if(use[k][w]){require(d<=lim);
    changed++;changes.write((char*)&u.id,4);changes.put(w);changes.put(use[k][w]-1);changes.put(d);
   }else if(l){reach[j]=1;bound[j]=min(bound[j],lim);}
   if(k==0){
    require(l&&d==hi[j]);
    auto child=book.page(g[j].id);int a=0,b=0;
    for(int z=0;z<225;z++){a+=child.cap[z]>lim;b+=values[j][z]>lim;
     if(values[j][z]>lim)bad<<pt(w)<<","<<pt(transform(l%8,z))<<","<<pt(transform(l%8,child.move[z]))<<","<<lim<<","<<int(child.cap[z])<<","<<int(values[j][z])<<","<<child.link[z]/8<<"\n";}
    require((d<=lim)==(b==0));
    ok+=d<=lim;better+=d<p.cap[w];w4+=b;w4old+=a;
    root<<pt(w)<<","<<(base[0].link[w]?"wl":"v87")<<","<<lim<<","<<int(p.cap[w])<<","<<d<<","<<max(0,d-lim)<<","<<a<<","<<b<<","<<g[j].id<<","<<pt(base[0].move[w])<<","<<pt(p.move[w])<<"\n";
   }
  }
 }
 changes.close();require(root&&audit&&changes);
 printf("patch_edges=%d reachable_parents=%d tightened=%d over_before=%d over_now=%d deep_over2=%d white4_before=%d white4_now=%d white2_improved=%d white2_ok=%d/224 root=%d\n",changed,parents,down,prior,high,over,w4old,w4,better,ok,hi[0]);
 return argc>1&&string(argv[1])=="--strict"&&(ok!=224||over)?3:0;
}
