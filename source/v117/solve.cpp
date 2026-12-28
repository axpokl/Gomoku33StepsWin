// Standalone freestyle solver. Reads only the policy CSV and the per-edge deadlines.
// Every success emits a proof, never a stored score. The separate auditor handles replay.
#define NOMINMAX
#include <windows.h>
#include <array>
#include <vector>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <atomic>
#include <chrono>
#include <memory>
using namespace std;
using B=unsigned char;
using Clock=chrono::steady_clock;
#define OK(x) do{if(!(x)){fprintf(stderr,"line %d %s\n",__LINE__,#x);abort();}}while(0)
constexpr int N=225,W=20;
struct Mask {
 unsigned long long a[4]{};
 void add(int i){a[i>>6]|=1ULL<<(i&63);}
 void join(const Mask& y){for(int j=0;j<4;j++)a[j]|=y.a[j];}
 void intersect(const Mask& y){for(int j=0;j<4;j++)a[j]&=y.a[j];}
 int take(){for(int j=0;j<4;j++)if(a[j]){int k=__builtin_ctzll(a[j]);a[j]&=a[j]-1;return 64*j+k;}return -1;}
};
struct Line{B point[5],beyond,hole[32][3];} lines[572];
struct Touch{int id,bit;};
Touch hit[N][20];int deg[N];
void init(){
 int s=0;
 for(int dy=0;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
  if(!dy&&dx!=1)continue;
  for(int y=0;y+4*dy<15;y++)for(int x=0;x<15;x++){
   if(x+4*dx<0||x+4*dx>=15)continue;
   auto& l=lines[s];int p=x+15*y,step=dx+15*dy;
   for(int j=0;j<5;j++){int m=p+step*j;l.point[j]=m;hit[m][deg[m]++]={s,1<<j};}
   l.beyond=(x+5*dx<0||x+5*dx>=15||y+5*dy>=15)?255:p+5*step;
   for(int k=0;k<32;k++)for(int j=0,t=0;j<5&&t<3;j++)if(k>>j&1)l.hole[k][t++]=l.point[j];
   s++;
  }
 }OK(s==572);
}
struct State{B score=0,blank=31;unsigned short at=0;};
struct Bag{int n=0;int ids[572];};
struct Memo {
 Mask pos[2],needed;bool covered;unsigned epoch;int depth,offset,size;bool success;
};
struct Engine{
 int order=0;
 int rank(int m)const{
  if(!order)return m;
  if(order>=8){unsigned a=(m+1)*0x9e3779b9U+order*0x6373fcdbU;a^=a>>16;a*=0x85ebca6bU;return (a^(a>>13))&0x7fffffff;}
  int x=m%15,y=m/15;if(order&1)swap(x,y);
  return (order&2?14-x:x)+15*(order&4?14-y:y);
 }
 Mask stones[2];unsigned epoch=0;Memo cache[65536]{};vector<B> saved;
 unsigned long long key=0;
 State win[572];Bag set[41];B board[256]{};int nodes=0,budget=5000;bool three=false,cut=false;
 vector<B> out;
 Engine(){board[255]=100;out.reserve(1024);}
 static bool hot(int s){return s==2||s==3||s==4||s==5||s==16||s==24||s==32||s==40;}
 void update(int p,int delta){
  board[p]+=delta;
  int side=abs(delta)==8;stones[side].a[p/64]^=1ULL<<(p%64);
  unsigned long long z=0x9e3779b97f4a7c15ULL*(1+p+N*side);
  z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL;z=(z^(z>>27))*0x94d049bb133111ebULL;
  key^=z^(z>>31);
  for(int j=0;j<deg[p];j++){
   auto [k,bit]=hit[p][j];auto& l=win[k];
   if(hot(l.score)){auto& a=set[l.score];int r=a.ids[--a.n];a.ids[l.at]=r;win[r].at=l.at;}
   l.score+=delta;l.blank^=bit;
   if(hot(l.score)){auto& a=set[l.score];l.at=a.n;a.ids[a.n++]=k;}
  }
 }
 B* gaps(int k){return lines[k].hole[win[k].blank];}
 int fivepoint(int s){
  auto& a=set[s];if(!a.n)return -1;
  int m=*gaps(a.ids[0]);for(int i=1;i<a.n;i++)if(*gaps(a.ids[i])!=m)return -2;return m;
 }
 void addholes(Mask& dst,int s){
  for(int j=0;j<set[s].n;j++){B* h=gaps(set[s].ids[j]);for(int z=0;z<5-(s<8?s:s/8);z++)dst.add(h[z]);}
 }
 // Black three windows are undirected edges between their two empty points.
 // A move incident to two different endpoints forces a win after one more reply.
 int forkpoints(int block,Mask* cover,Mask* dep){
  if(set[3].n<2)return -1;
  B first[N],second[N];memset(first,255,N);int found=-1;
  for(int i=0;i<set[3].n;i++){
   B* g=gaps(set[3].ids[i]);
   for(int t=0;t<2;t++){
    int m=g[t],b=g[t^1];if(block>=0&&block!=m)continue;
    if(first[m]==255){first[m]=b;second[m]=255;continue;}
    if(first[m]==b||second[m]==b)continue;
    if(!cover)return m;
    Mask z;z.add(m);
    if(second[m]==255){second[m]=b;z.add(first[m]);z.add(b);}
    if(dep){dep->add(m);dep->add(b);dep->add(first[m]);dep->add(second[m]);}
    if(found<0)*cover=z;else cover->intersect(z);found=m;
    if(!(cover->a[0]|cover->a[1]|cover->a[2]|cover->a[3]))return found;
   }
  }return found;
 }
 bool visit(){if(nodes>=budget){cut=true;return false;}nodes++;return true;}
 // The output vector is a transactional prefix encoding. The caller owns rollback.
 // A matching slot is usable only after exact equality of both stone sets.
 int attack(int left,Mask* dep){
  if(!visit())return -1;
  if(left<5||set[4].n)return explore(left,dep);
  auto&slot=cache[(key^(key>>25)^(key>>46))&65535];
  if(slot.epoch==epoch&&!memcmp(stones,slot.pos,sizeof stones)){
   if(!slot.success&&slot.depth>=left)return -1;
   if(slot.success&&slot.depth<=left&&(!dep||slot.covered)){
    if(dep)dep->join(slot.needed);
    out.insert(out.end(),saved.begin()+slot.offset,saved.begin()+slot.offset+slot.size);return slot.depth;
   }
  }
  size_t at=out.size();Mask local;
  int d=explore(left,dep?&local:nullptr);if(d>=0&&dep)dep->join(local);
  if(!cut){
   slot.epoch=epoch;memcpy(slot.pos,stones,sizeof stones);slot.success=d>=0;slot.depth=d<0?left:d;
   if(d>=0){slot.covered=dep!=nullptr;if(dep)slot.needed=local;slot.offset=saved.size();slot.size=out.size()-at;saved.insert(saved.end(),out.begin()+at,out.end());}
  }return d;
 }
 int explore(int left,Mask* dep){
  
  if(set[4].n){int m=*gaps(set[4].ids[0]);out.push_back(m);out.push_back(0);if(dep)dep->add(m);return 1;}
  if(left<3)return -1;
  int must=fivepoint(32);if(must==-2)return -1;
  int fork=forkpoints(must,nullptr,nullptr);
  if(fork>=0){
   if(dep){dep->add(fork);update(fork,1);addholes(*dep,4);addholes(*dep,24);update(fork,-1);}
   out.push_back(fork);out.push_back(0);return 3;
  }
  if(left<5)return -1;
  int points[N]={},list[N],n=0;
  for(int i=0;i<set[3].n;i++){
   B*g=gaps(set[3].ids[i]);for(int j=0;j<2;j++){int m=g[j];if(!points[m])list[n++]=m;points[m]=900;}
  }
  if(three)for(int i=0;i<set[2].n;i++){
   int k=set[2].ids[i];if(!(win[k].blank&1)||board[lines[k].beyond])continue;
   for(int j=1;j<=2;j++){int m=gaps(k)[j];if(!points[m])list[n++]=m;points[m]+=(order>=64?(order>=128?1100:500):350);}
  }
  if(must>=0){if(!points[must])return -1;list[0]=must;n=1;}
  for(int i=0;i<n&&!cut;i++){
   int best=i;for(int j=i+1;j<n;j++)if(points[list[j]]>points[list[best]]||(points[list[j]]==points[list[best]]&&rank(list[j])<rank(list[best])))best=j;
   swap(list[i],list[best]);int m=list[i];auto start=out.size();out.push_back(m);Mask local;
   if(dep){local.add(m);if(points[m]%(order>=64?(order>=128?1100:500):350)==0&&three)for(int z=0;z<deg[m];z++){
    int k=hit[m][z].id;if(win[k].score==2&&(win[k].blank&1)&&lines[k].point[0]!=m&&!board[lines[k].beyond]){
     local.add(lines[k].beyond);for(int j=0;j<3;j++)local.add(gaps(k)[j]);break;}
   }}
   update(m,1);int v=defend(left-1,false,dep?&local:nullptr);update(m,-1);
   if(v>=0){if(dep)dep->join(local);return 1+v;}out.resize(start);
  }return -1;
 }
 int defend(int left,bool root,Mask* dep,bool exhaustive=false){
  if(!root&&!visit())return -1;
  if(left<2||set[32].n||set[40].n)return -1;
  size_t start=out.size();out.push_back(0);if(dep)addholes(*dep,24);
  int forced=fivepoint(4),worst=2;
  if(forced==-2){if(dep)addholes(*dep,4);return 2;}
  Mask required;
  if(forced>=0){required.add(forced);if(dep)dep->add(forced);}
  else{
   if(!three||left<4)return -1;
   worst=4;
   if(forkpoints(-1,&required,dep)>=0){
    addholes(required,24);if(dep){dep->join(required);addholes(*dep,16);}
   }else if(!root)return -1;
   else if(exhaustive){for(int m=0;m<N;m++)if(!board[m])required.add(m);}
   else{
    out.push_back(255);int v=attack(left-1,&required);if(v<0)return -1;
    out[start]=1;worst=max(worst,1+v);
   }
  }
  Mask counters;addholes(counters,24);
  int startW=order>=32 && (order&16)?(order*47)%225:0;
  for(int phase=0;phase<2;phase++){
   Mask todo=required;for(int j=0;j<4;j++)todo.a[j]&=phase?~counters.a[j]:counters.a[j];
   for(int ix=0;ix<N;ix++){
    int w;if(startW){w=(ix+startW)%N;if(!(todo.a[w/64]>>(w%64)&1))continue;}
    else{w=todo.take();if(w<0)break;}
    OK(board[w]==0);out.push_back(w);update(w,8);int v=attack(left-1,dep);update(w,-8);
    if(v<0)return -1;
    out[start]++;worst=max(worst,v+1);
   }
  }return worst;
 }
 int solve(int limit,int maxNodes){
  nodes=0;budget=maxNodes;cut=false;
  for(int mode=order>=192?1:0;mode<=2&&!cut;mode++){
   if(mode!=2){++epoch;saved.clear();}out.clear();three=mode!=0;int v=defend(limit,true,nullptr,mode==2);
   if(v>=0){OK(v<=limit);return v;}
  }out.clear();return -1;
 }
};

struct Job{int id,ply;vector<pair<int,int>> stone;B move[N],cap[N],link[N]{},order[N]{};};
vector<Job> jobs;atomic<int> current{0},progress{0};
struct Tot{long long expanded=0,newslow=0,newhigh=0,newmax=0,newpeak=0,n[3]{},work=0,slow=0,high=0,fail=0,peak=0,longest=0,maxwork=0;} stats[W];
int coord(char*&u){int x=*u++-'a';OK(x>=0&&x<15);char*e;int y=strtol(u,&e,10);OK(e!=u&&y>=1&&y<=15);u=e;return 15*(y-1)+x;}
void load(){
 FILE*f=fopen("map/v117/play_00.csv","r"),*c=fopen("map/v117/cap117.bin","rb");OK(f&&c);char line[32768];OK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  line[strcspn(line,"\r\n")]=0;char*part[8]={line};
  for(int i=1;i<=7;i++){char*q=strchr(part[i-1],',');OK(q);*q=0;part[i]=q+1;}
  Job p;p.id=atoi(part[0]);p.ply=atoi(part[1]);
  for(int i=3;i<=4;i++){char*u=part[i];while(*u)p.stone.emplace_back(coord(u),i==3?1:8);}
  char*u=part[5];memset(p.move,coord(u),N);
  for(int i=6;i<=7;i++){u=part[i];while(*u){
   int w=coord(u);OK(*u++==':');if(i==6)p.move[w]=coord(u);else{p.link[w]=1;while(*u&&*u!=' ')u++;}
   if(*u)OK(*u++==' ');
  }}
  OK(fread(p.cap,1,N,c)==N);jobs.push_back(move(p));
 }OK(feof(f)&&fgetc(c)==EOF&&jobs.size()>539479&&jobs.size()<690000);fclose(f);fclose(c);
}
void worker(int h){
 SetThreadAffinityMask(GetCurrentThread(),1ULL<<h);auto ptr=make_unique<Engine>();auto&q=*ptr;
 char filename[128];sprintf(filename,"map/v117/final/proof%02d.dat",h);FILE*f=fopen(filename,"wb");OK(f);
 sprintf(filename,"map/v117/final/limit%02d.tmp",h);FILE*g=fopen(filename,"wb");OK(g);
 vector<B> blob;auto&t=stats[h];
 for(;;){int i=current++;if(i>=(int)jobs.size())break;auto&p=jobs[i];blob.clear();
  for(auto [m,c]:p.stone)q.update(m,c);
  for(int w=0;w<N;w++)if(p.cap[w]&&!p.link[w]){
   int m=p.move[w],ply=p.ply+2,limit=p.cap[w]-ply;
   OK(!q.board[w]&&!q.board[m]&&m!=w&&limit>=0&&limit<=12);
   q.update(w,8);q.update(m,1);int kind=0,len=0,used=0;long long us=0;
   if(!q.set[5].n){
    q.order=p.order[w];auto s=Clock::now();len=q.solve(limit,5000);used=q.nodes;
    if(len<0&&q.cut){len=q.solve(limit,2000000);used+=q.nodes;}
    us=chrono::duration_cast<chrono::microseconds>(Clock::now()-s).count();
    kind=q.three?2:1;
   }else OK(limit==0);
   if(p.id>=2400000){t.expanded++;t.newslow+=us>10000;t.newhigh+=used>5000;t.newmax=max(t.newmax,(long long)used);t.newpeak=max(t.newpeak,us);}
   t.work+=used;t.peak=max(t.peak,us);t.maxwork=max(t.maxwork,(long long)used);t.high+=used>5000;t.slow+=us>10000;
   if(len<0||us>10000||used>5000)fprintf(g,"%d,%c%d,%c%d,%d,%d,%lld,%d\n",p.id,97+w%15,1+w/15,97+m%15,1+m/15,len,limit,us,used);
   if(len<0){t.fail++;blob.push_back(0);}else{
    t.n[kind]++;t.longest=max(t.longest,(long long)len);blob.push_back(kind*64+ply+len);
    if(kind)blob.insert(blob.end(),q.out.begin(),q.out.end());
   }
   q.update(m,-1);q.update(w,-8);
  }
  for(auto [m,c]:p.stone)q.update(m,-c);
  int size=blob.size();OK(fwrite(&i,4,1,f)&&fwrite(&size,4,1,f)&&fwrite(blob.data(),1,size,f)==(size_t)size);
  int r=++progress;if(!(r%25000))printf("rows=%d\n",r);
 }OK(!fclose(f)&&!fclose(g));
}
DWORD WINAPI run(LPVOID arg){worker(int(intptr_t(arg)));return 0;}
int main(){
 setbuf(stdout,nullptr);init();load();

 auto start=Clock::now();
 HANDLE pool[W];for(int i=0;i<W;i++){pool[i]=CreateThread(nullptr,0,run,(void*)intptr_t(i),0,nullptr);OK(pool[i]);}
 OK(WaitForMultipleObjects(W,pool,TRUE,INFINITE)==WAIT_OBJECT_0);
 Tot t;for(auto&s:stats){t.expanded+=s.expanded;t.newslow+=s.newslow;t.newhigh+=s.newhigh;t.newmax=max(t.newmax,s.newmax);t.newpeak=max(t.newpeak,s.newpeak);for(int i=0;i<3;i++)t.n[i]+=s.n[i];t.slow+=s.slow;t.high+=s.high;t.fail+=s.fail;t.work+=s.work;t.peak=max(t.peak,s.peak);t.maxwork=max(t.maxwork,s.maxwork);t.longest=max(t.longest,s.longest);}
 printf("five=%lld vcf=%lld vct=%lld unresolved=%lld length=%lld over10=%lld peak_us=%lld over5000=%lld maxwork=%lld work=%lld wall=%.3f\n",t.n[0],t.n[1],t.n[2],t.fail,t.longest,t.slow,t.peak,t.high,t.maxwork,t.work,chrono::duration<double>(Clock::now()-start).count());
 printf("children=%lld over10=%lld over5000=%lld peak_us=%lld maxwork=%lld\n",t.expanded,t.newslow,t.newhigh,t.newpeak,t.newmax);
 return t.fail?3:0;
}


