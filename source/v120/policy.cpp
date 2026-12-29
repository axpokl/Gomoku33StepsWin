// Reversible policy codec. Deadlines and tactical proofs are separate from this encoding.
// The decoder uses no evaluator output unless the encoder matched that exact move.
#define main archived_checker
#ifdef FOLDED
#include "../v121/verify.cpp"
#define DIR "map/v121/"
#define PROOF "map/v121/final/proof%02d.dat"
#define BITS "map/v121/unique.bits"
#else
#include "../v117/verify.cpp"
#define DIR "map/v120/"
#define PROOF "map/v117/final/proof%02d.dat"
#define BITS "map/v118/unique.bits"
#endif
long long uniqueCount=0,leavesCount=0;
#undef main
#include <string>
#include <thread>
#include <numeric>
#include <chrono>
using namespace std;
using Bytes=vector<U>;
using L=long long;

constexpr int Modes=2,Auto=N;
const char*names[Modes]={"groups","group_eval"};
constexpr char head[]="parent,ply,limit,black,white,default,exceptions,links\n";
// One scoring function. A difference array handles the current white move.
// Transform ties by lexicographic order of both coloured sets, then by point.
struct Eval{
 int base[N],delta[N][N],frames[8],nf;
 static int weight(int x){
  switch(x){case 4:return 1000000;case 32:return 20000;case 3:return 500;
   case 24:return 110;case 2:return 8;case 16:return 3;default:return 0;}
 }
 using Bits=array<Q,4>;
 Bits whites[8];
 static void add(Bits&a,int z){a[z/64]|=1ULL<<(63-z%64);}
 void setup(const U*b){
  Bits highest{};nf=0;
  for(int t=0;t<8;t++){
   Bits v{};whites[t]={};
   for(int z=0;z<N;z++)if(b[z])add(b[z]==1?v:whites[t],symmetry[t][z]);
   if(v>highest){highest=v;nf=0;}if(v==highest)frames[nf++]=t;
  }
  memset(base,0,sizeof base);memset(delta,0,sizeof delta);
  for(auto l:runs){
   int sum=0,free[5],n=0;
   for(int j=0;j<5;j++){int z=l.first+j*l.step;sum+=b[z];if(!b[z])free[n++]=z;}
   int a=weight(sum),d=weight(sum+8)-a;
   if(!a&&!d)continue;
   for(int j=0;j<n;j++){base[free[j]]+=a;for(int k=0;k<n;k++)delta[free[k]][free[j]]+=d;}
  }
 }
 int pick(const U*b,int w)const{
  int t=frames[0];if(nf>1){
   Bits mx{};for(int j=0;j<nf;j++){int f=frames[j];auto v=whites[f];add(v,symmetry[f][w]);if(v>mx){mx=v;t=f;}}
  }
  int best=-1,m=-1;
  for(int z=0;z<N;z++)if(!b[z]&&z!=w){
   int a=base[z]+delta[w][z];
   if(a>best||(a==best&&symmetry[t][z]<symmetry[t][m])){best=a;m=z;}
  }
  check(m>=0);return m;
 }
};
struct Counts{
 L groups[N+1]{},edges[N+1]{},leaves[N+1]{},rep[N+1]{},atmax[N+1]{},distance[N+1]{},same[N+1]{},hit[N+1]{};
 L matches[Modes]{},leafmatches[Modes]{},single[Modes]{},stored[Modes]{},usaved[Modes]{};
 L solved=0,actual=0,nonflat=0,rareHarder=0,rareSofter=0,equal=0,scored=0;
};
Counts stats[20];atomic<int> ticket{0};
struct Payload{Bytes part[Modes];};
vector<Payload> saved;vector<int> starts;Bytes bitmap;
bool selected(int n){return (bitmap[n>>3]>>(n&7))&1;}
void tasksFirst(){
 FILE*f=fopen(BITS,"rb");check(f);int c=0;
 for(auto&p:policy){starts.push_back(c);for(int w=0;w<N;w++)c+=p.cap[w]&&!p.child[w];}
 leavesCount=c;check(c>0);bitmap.resize((c+7)/8);
 check(fread(bitmap.data(),1,bitmap.size(),f)==bitmap.size()&&fgetc(f)==EOF);fclose(f);
 L n=0;for(U b:bitmap)n+=__builtin_popcount(b);uniqueCount=n;check(n>0&&n<=c);
 printf("stage1 leaves=%d unique=%lld\n",c,n);
}
struct Group{
 int symbol,n;U ws[N];
};
struct Cell{int w,m,pick,rank;bool leaf,rep;};
// Each mode makes a disjoint partition. The largest symbol class is implicit.
// The original default coordinate is kept separately for byte-exact CSV output.
Bytes pack(Cell*c,int n,const int*freq,int mode,int def,Counts&s){
 bool exact[N];fill_n(exact,N,true);for(int j=0;j<n;j++)if(c[j].pick!=c[j].m)exact[c[j].m]=false;
 int index[N+1];fill_n(index,N+1,-1);Group g[N+1];int ng=0;
 for(int j=0;j<n;j++){
  auto&a=c[j];int m=a.m;
  bool use=mode==1&&exact[m];
  if(use&&a.pick==m){m=Auto;s.matches[mode]++;s.leafmatches[mode]+=a.leaf;s.usaved[mode]+=a.rep;}
  if(index[m]<0){index[m]=ng;g[ng].symbol=m;g[ng++].n=0;}
  auto&bucket=g[index[m]];bucket.ws[bucket.n++]=a.w;
 }
 int top=0;for(int i=1;i<ng;i++)if(g[i].n>g[top].n||(g[i].n==g[top].n&&g[i].symbol==def))top=i;
 s.stored[mode]+=ng-(index[Auto]>=0);
 Bytes b;b.reserve(32);b.push_back(g[top].symbol);b.push_back(0);
 for(int j=0;j<ng;j++)if(j!=top&&g[j].n>1){
  auto&a=g[j];b[1]++;b.push_back(a.symbol);
  if(a.n<29){b.push_back(a.n);b.insert(b.end(),a.ws,a.ws+a.n);}
  else{b.push_back(255);int at=b.size();b.resize(at+29);for(int k=0;k<a.n;k++)b[at+a.ws[k]/8]|=1<<(a.ws[k]%8);}
 }
 for(int j=0;j<ng;j++)if(j!=top&&g[j].n==1){
  auto&a=g[j];b.push_back(a.ws[0]);b.push_back(a.symbol);s.single[mode]+=a.symbol!=Auto;
 }
 return b;
}
void process(int thread){
 Eval ev;auto&s=stats[thread];
 for(;;){
  int i=ticket++;if(i>=(int)policy.size())break;
  auto&p=policy[i];ev.setup(p.pos);int freq[N]={},rank[N]={},cost[N]={},n=0,task=starts[i],lo=100,hi=0;
  vector<int> order;Cell c[N];
  for(int w=0;w<N;w++)if(p.cap[w]){
   int m=p.move[w],code=p.child[w],v=code?policy[idx[code/8]].proved:p.bound[w];
   check(v<=p.cap[w]&&v>=p.ply+2);lo=min(lo,v);hi=max(hi,v);
   if(!freq[m]++)order.push_back(m);
   cost[m]+=v-p.ply;bool unique=!code&&selected(task++);
   c[n++]={w,m,ev.pick(p.pos,w),0,!code,unique};
  }
  sort(order.begin(),order.end(),[&](int a,int b){if(freq[a]!=freq[b])return freq[a]>freq[b];
   if((a==p.def)!=(b==p.def))return a==p.def;
   return a<b;});
  check(order[0]==p.def&&hi==p.proved);s.groups[order.size()]++;
  for(size_t j=0;j<order.size();j++)rank[order[j]]=j+1;
  if(lo<hi)s.nonflat++;
  for(int j=0;j<n;j++){
   auto&a=c[j];int w=a.w,k=a.rank=rank[a.m],code=p.child[w],v=code?policy[idx[code/8]].proved:p.bound[w];
   s.edges[k]++;s.leaves[k]+=a.leaf;s.rep[k]+=a.rep;s.atmax[k]+=v==hi;
   s.distance[k]+=v-p.ply;s.same[k]+=lo==hi;s.hit[k]+=a.pick==a.m;
  }
  // Within each board compare the dominant move's mean certified length with all less frequent moves.
  int nc=0,sc=0;for(int m:order)if(freq[m]<freq[p.def]){nc+=freq[m];sc+=cost[m];}
  if(nc){int delta=sc*freq[p.def]-nc*cost[p.def];s.rareHarder+=delta>0;s.rareSofter+=delta<0;s.equal+=!delta;}
  for(int mode=0;mode<Modes;mode++)saved[i].part[mode]=pack(c,n,freq,mode,p.def,s);
 }
}
void writeByte(FILE*f,int x){check(x>=0&&x<256&&putc(x,f)!=EOF);}
void put(FILE*f,int x,int n){for(int j=0;j<n;j++){writeByte(f,x&255);x>>=8;}check(!x);}
int get(FILE*f,int n){int x=0;for(int j=0;j<n;j++){int k=getc(f);check(k!=EOF);x|=k<<(8*j);}return x;}
void writefile(const char*path,int stage){
 FILE*f=fopen(path,"wb");check(f);put(f,0x41474d,3);writeByte(f,stage);put(f,policy.size(),3);
 L body=0;
 for(size_t i=0;i<policy.size();i++){
  auto&p=policy[i];auto&b=saved[i].part[stage-1];body+=b.size();
  put(f,p.id,3);writeByte(f,p.ply);writeByte(f,p.lim);writeByte(f,p.def);
  int c=0;for(int w=0;w<N;w++)c+=!!p.child[w];writeByte(f,c);
  for(int w=0;w<N;w++)if(p.child[w]){writeByte(f,w);put(f,idx[p.child[w]/8]*8+p.child[w]%8,3);}
  put(f,b.size(),2);check(fwrite(b.data(),1,b.size(),f)==b.size());
 }
 printf("stage=%d payload=%lld policy=%ld\n",stage,body,ftell(f));check(!fclose(f));
}

void report(){
 auto sum=[](auto fn){L v=0;for(auto&s:stats)v+=fn(s);return v;};
 printf("nonflat=%lld rare_longer=%lld rare_shorter=%lld equal=%lld\n",sum([](auto&s){return s.nonflat;}),sum([](auto&s){return s.rareHarder;}),sum([](auto&s){return s.rareSofter;}),sum([](auto&s){return s.equal;}));
 FILE*f=fopen(DIR "coverage.csv","wb");check(f);
 fprintf(f,"rank,parents_with_exactly_k,white_cases,leaves,unique_tasks,white_left,leaves_left,unique_left,mean_remaining,at_max,flat_cases,predict_hit\n");
 L a=0,b=leavesCount,c=uniqueCount;for(auto&p:policy)a+=N-p.ply;
 for(int j=1;j<=N;j++){
  L count=sum([&](auto&s){return s.edges[j];});if(!count)break;
  L l=sum([&](auto&s){return s.leaves[j];}),r=sum([&](auto&s){return s.rep[j];});
  a-=count;b-=l;c-=r;
  fprintf(f,"%d,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%.6f,%lld,%lld,%lld\n",j,sum([&](auto&s){return s.groups[j];}),count,l,r,a,b,c,sum([&](auto&s){return s.distance[j];})/double(count),sum([&](auto&s){return s.atmax[j];}),sum([&](auto&s){return s.same[j];}),sum([&](auto&s){return s.hit[j];}));
 }
 check(!a&&!b&&!c&&!fclose(f));
 f=fopen(DIR "order.csv","wb");check(f);
 fprintf(f,"method,predicted,predicted_leaves,predicted_unique,black_groups,singletons\n");
 for(int j=0;j<Modes;j++){
  fprintf(f,"%s,%lld,%lld,%lld,%lld,%lld\n",names[j],sum([&](auto&s){return s.matches[j];}),sum([&](auto&s){return s.leafmatches[j];}),sum([&](auto&s){return s.usaved[j];}),sum([&](auto&s){return s.stored[j];}),sum([&](auto&s){return s.single[j];}));
 }
 check(!fclose(f));
}
struct In{
 const Bytes&b;size_t n=0;
 int read(){check(n<b.size());return b[n++];}
};
void unpack(Record&p,const Bytes&b){
 In in{b};int common=in.read(),ng=in.read();check(common<=Auto);
 memset(p.move,common,N);
 auto assign=[&](int w,int m){check(m>=0&&m<=Auto&&w>=0&&w<N&&!p.pos[w]&&m!=common&&p.move[w]==common);p.move[w]=m;};
 for(int i=0;i<ng;i++){
  int m=in.read(),size=in.read();
  if(size==255){for(int j=0;j<29;j++){int mask=in.read();for(int t=0;t<8;t++)if(mask>>t&1)assign(j*8+t,m);}}
  else for(int j=0;j<size;j++)assign(in.read(),m);
 }
 while(in.n<b.size()){int w=in.read(),m=in.read();assign(w,m);}
 bool ready=false;Eval ev;
 for(int w=0;w<N;w++)if(!p.pos[w]&&p.move[w]==Auto){
  if(!ready){ev.setup(p.pos);ready=true;}p.move[w]=ev.pick(p.pos,w);
 }
}
void coord(FILE*f,int m){fprintf(f,"%c%d",'a'+m%15,1+m/15);}
void restore(const char*path,const char*out){
 FILE*f=fopen(path,"rb");check(f&&get(f,3)==0x41474d);
 int stage=get(f,1),n=get(f,3);check(stage>=1&&stage<=Modes&&n>0&&n<690000);
 policy.clear();policy.resize(n);vector<Bytes> blocks(n);int root=-1;
 for(int i=0;i<n;i++){
  auto&p=policy[i];p.id=get(f,3);p.ply=get(f,1);p.lim=get(f,1);p.def=get(f,1);
  check(p.def<N&&p.ply>=1&&p.ply<=31&&p.ply%2&&p.lim<=33);
  if(!p.id){check(root<0&&p.ply==1);root=i;p.pos[112]=1;p.reachable=true;}
  int links=get(f,1);while(links--){int w=get(f,1),k=get(f,3);check(w<N&&!p.child[w]&&k/8<n&&k>0);p.child[w]=k;}
  int len=get(f,2);check(len>=2&&len<=2048);blocks[i].resize(len);check(fread(blocks[i].data(),1,len,f)==size_t(len));
 }check(root==0&&getc(f)==EOF&&!ferror(f));fclose(f);
 for(int d=1;d<=31;d+=2)for(int i=0;i<n;i++)if(policy[i].ply==d){
  auto&p=policy[i];check(p.reachable&&!p.pos[p.def]);unpack(p,blocks[i]);
  for(int w=0;w<N;w++)if(!p.pos[w]){
   int m=p.move[w];check(m!=w&&!p.pos[m]);
   if(int code=p.child[w]){
    auto&q=policy[code/8];check(q.ply==d+2);
    for(int z=0;z<N;z++){int a=symmetry[code%8][z],v=(a==m?1:a==w?8:p.pos[a]);if(q.reachable)check(q.pos[z]==v);q.pos[z]=v;}
    q.reachable=true;
   }
  }
 }
 FILE*g=fopen(out,"wb");check(g);fputs(head,g);
 for(auto&p:policy){
  fprintf(g,"%d,%d,%d,",p.id,p.ply,p.lim);
  for(int c:{1,8}){for(int j=0;j<N;j++)if(p.pos[j]==c)coord(g,j);fputc(',',g);}
  coord(g,p.def);fputc(',',g);bool space=false;
  for(int j=0;j<N;j++)if(!p.pos[j]&&p.move[j]!=p.def){if(space)fputc(' ',g);coord(g,j);fputc(':',g);coord(g,p.move[j]);space=true;}
  fputc(',',g);space=false;for(int j=0;j<N;j++)if(int code=p.child[j]){if(space)fputc(' ',g);coord(g,j);fprintf(g,":%d:%d",policy[code/8].id,code%8);space=true;}
  fputc('\n',g);
 }
 check(!ferror(g)&&!fclose(g));
}

int main(int argc,char**argv){
 init();setbuf(stdout,nullptr);
 if(argc==4&&!strcmp(argv[1],"decode")){
  check(strcmp(argv[2],argv[3])&&strcmp(argv[3],"map/v117/play_00.csv"));restore(argv[2],argv[3]);return 0;
 }
 check(argc==2&&!strcmp(argv[1],"encode"));load();check(!policy.empty());
 tasksFirst();graph();verify(PROOF);
 saved.resize(policy.size());vector<thread> pool;
 for(int j=0;j<20;j++)pool.emplace_back(process,j);
 for(auto&t:pool)t.join();report();
 for(int mode=0;mode<Modes;mode++){
  string name=string(DIR "")+names[mode]+".bin";writefile(name.c_str(),mode+1);
 }
 return 0;
}
