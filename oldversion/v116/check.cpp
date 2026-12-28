// Independent policy and tactical certificate checker. Does not include solver code.
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string_view>
#include <vector>
using namespace std;
using U=unsigned char;using S=string_view;using Q=unsigned long long;
constexpr int N=225,workers=20;
thread_local int row=-1,defense=-1;
#define check(e) do{if(!(e)){fprintf(stderr,"INVALID line=%d row=%d white=%d %s\n",__LINE__,row,defense,#e);exit(2);}}while(0)
struct Record{
 int id,ply,lim,def,child[N]{};
 U pos[N]{},cap[N],move[N],bound[N]{};
 bool reachable=false;int proved=0;
};
vector<Record> policy;
vector<int> idx(3000000,-1);
int symmetry[8][N],dirs[4]={1,15,16,14};
struct Span{int first,step;};Span runs[572];int spans=0;
bool inside(int x,int y){return unsigned(x)<15&&unsigned(y)<15;}
void init(){
 for(int z=0;z<N;z++){
  int a=z%15,b=z/15;
  for(int t=0;t<8;t++){int x=(t&1)?b:a,y=(t&1)?a:b;symmetry[t][z]=(t&2?14-x:x)+15*(t&4?14-y:y);}
  for(int d:dirs){int dx=d==15?0:d==14?-1:1,dy=d!=1;
   if(inside(a+4*dx,b+4*dy))runs[spans++]={z,d};}
 }check(spans==572);
}
int number(S&v){
 int u;check(!v.empty()&&v.front()>='0'&&v.front()<='9');auto z=from_chars(v.data(),v.data()+v.size(),u);
 check(z.ec==errc{}&&u>=0);v.remove_prefix(z.ptr-v.data());return u;
}
int integer(S s){int x=number(s);check(s.empty());return x;}
int point(S&v){check(v.size()>1);int x=v.front()-'a';v.remove_prefix(1);int y=number(v)-1;check(inside(x,y));return y*15+x;}
void eat(S&v,char c){check(!v.empty()&&v.front()==c);v.remove_prefix(1);}
void load(){
 ifstream f("map/v115/play_00.csv"),c("map/v115/cap115.bin",ios::binary);string line;
 check(getline(f,line)&&line=="parent,ply,limit,black,white,default,exceptions,links");policy.reserve(540000);
 while(getline(f,line)){
  row=policy.size();check(row<540000);S v=line,col[8];
  for(int j=0;j<7;j++){auto end=v.find(',');check(end!=S::npos);col[j]=v.substr(0,end);v.remove_prefix(end+1);}col[7]=v;
  policy.emplace_back();auto&p=policy.back();p.id=integer(col[0]);p.ply=integer(col[1]);p.lim=integer(col[2]);
  check(p.id<(int)idx.size()&&idx[p.id]<0&&p.ply%2&&p.ply<=31&&p.lim%2&&p.lim<=33&&p.lim>=p.ply+2);idx[p.id]=row;
  for(int j=3;j<=4;j++){int n=0;while(!col[j].empty()){int m=point(col[j]);check(!p.pos[m]);p.pos[m]=j==3?1:8;n++;}check(n==p.ply/2+(j==3));}
  check(p.pos[112]==1&&((p.id==0)==(p.ply==1)));
  p.def=point(col[5]);check(col[5].empty()&&!p.pos[p.def]);memset(p.move,p.def,N);
  for(int j=6;j<=7;j++){S s=col[j];while(!s.empty()){
   int w=point(s);check(!p.pos[w]);eat(s,':');
   if(j==6){int m=point(s);check(p.move[w]==p.def&&m!=p.def);p.move[w]=m;}
   else{int id=number(s);eat(s,':');int t=number(s);check(id>0&&id<(int)idx.size()&&t<8&&!p.child[w]);p.child[w]=id*8+t;}
   if(!s.empty()){eat(s,' ');check(!s.empty());}
  }}
  check(c.read((char*)p.cap,N));
 }check(f.eof()&&!f.bad()&&c.peek()==EOF&&!c.bad()&&idx[0]>=0&&policy.size()==539479);
}
Q seed[9][N];
Q mix(Q v){v^=v>>30;v*=0xbf58476d1ce4e5b9ULL;v^=v>>27;v*=0x94d049bb133111ebULL;return v^(v>>31);}
void graph(){
 // Hashing selects a bucket only. Equality is checked on the complete board.
 for(int c:{1,8})for(int m=0;m<N;m++)seed[c][m]=mix(c*4096+m);
 constexpr unsigned mask=(1u<<27)-1;
 vector<unsigned> table(mask+1);vector<unsigned short>tag(mask+1);
 int unique=0,edges=0,links=0,defaults=0,rootpoints=0;policy[idx[0]].reachable=true;
 for(int d=1;d<=31;d+=2)for(int i=0;i<(int)policy.size();i++){
  Record&p=policy[i];if(p.ply!=d)continue;row=i;check(p.reachable);
  Q h[8]={};int count[N]={},hi=0;
  for(int z=0;z<N;z++)if(p.pos[z])for(int t=0;t<8;t++)h[t]^=seed[p.pos[z]][symmetry[t][z]];
  for(auto L:runs){int s=0;for(int j=0;j<5;j++)s+=p.pos[L.first+j*L.step];check(s!=5&&s!=40&&s!=32);}
  for(int w=0;w<N;w++){
   defense=w;int cap=p.cap[w];check(bool(cap)==!p.pos[w]);if(!cap)continue;
   int m=p.move[w];check(m!=w&&!p.pos[m]&&cap%2&&cap>=d+2&&cap<=p.lim);hi=max(hi,cap);
   count[m]++;edges++;defaults+=m==p.def;rootpoints+=d==1;
   if(int code=p.child[w]){
    links++;int k=idx[code/8];check(k>=0);auto&q=policy[k];check(q.ply==d+2&&q.lim==cap);q.reachable=true;
    for(int z=0;z<N;z++){int a=symmetry[code%8][z];check(q.pos[z]==(a==m?1:a==w?8:p.pos[a]));}
   }else check(cap<=d+14);
   Q key=~0ULL;for(int t=0;t<8;t++)key=min(key,h[t]^seed[8][symmetry[t][w]]);
   for(unsigned k=mix(key)&mask;;k=(k+1)&mask){
    if(!table[k]){table[k]=i*N+w+1;tag[k]=key>>48;unique++;check(unique<130000000);break;}
    if(tag[k]!=(key>>48))continue;
    unsigned ref=table[k]-1;auto&q=policy[ref/N];int v=ref%N;if(q.ply!=d)continue;
    bool same=false,agree=false;
    for(int t=0;t<8;t++){
     bool equal=true;
     for(int z=0;z<N;z++){int a=symmetry[t][z];if((a==w?8:p.pos[a])!=(z==v?8:q.pos[z])){equal=false;break;}}
     if(equal){same=true;if(symmetry[t][q.move[v]]==m){agree=true;break;}}
    }
    if(same){check(agree);break;}
   }
  }
  check(count[p.def]==*max_element(count,count+N)&&hi==p.lim);
 }
 printf("parents=%zu first_white=%d defenses=%d defaults=%d links=%d leaves=%d distinct_white=%d conflicts=0\n",policy.size(),rootpoints,edges,defaults,links,edges-links,unique);
 check(rootpoints==224&&edges-links==113889603);
}

struct Summary{long long direct=0,forced=0,open=0,missing=0,visited=0,implicit=0,defaults=0;int depth=0;};
struct Reader{
 const U*end;Summary s;bool three;
 int take(const U*&p){check(p<end);return *p++;}
 const U*skip(const U*p,int left){
  int n=take(p);check(!n||left>=2);
  while(n--){check(end-p>=2);p=skip(p+2,left-2);}return p;
 }
 bool attack(U*b,int m,bool& won){
  // Count contiguous black stones on both sides, then try each possible
  // gap that would produce an open straight four containing this move.
  bool valid=false;won=false;
  for(int d:dirs){
   int x=m%15,y=m/15,dx=d==14?-1:d==15?0:1,dy=d!=1;
   int left=0,right=0;
   while(inside(x-(left+1)*dx,y-(left+1)*dy)&&b[m-(left+1)*d]==1)left++;
   while(inside(x+(right+1)*dx,y+(right+1)*dy)&&b[m+(right+1)*d]==1)right++;
   if(left+right>=4)won=true;
   for(int k=0;k<5;k++)if(inside(x-k*dx,y-k*dy)&&inside(x+(4-k)*dx,y+(4-k)*dy)){
    int a=m-k*d;int sum=b[a]+b[a+d]+b[a+2*d]+b[a+3*d]+b[a+4*d];
    if(sum==4)valid=true;
    if(three&&k&&sum==3&&!b[a]&&inside(x+(5-k)*dx,y+(5-k)*dy)&&!b[a+5*d])valid=true;
   }
  }return won||valid;
 }
 int replay(U*b,const U*p,int left,bool root){
  check(left>=2);s.visited++;
  int f=-1;bool two=false;int threes[572],n=0;bool counter[N]={};
  for(int i=0;i<572;i++){
   int a=runs[i].first,d=runs[i].step,total=b[a]+b[a+d]+b[a+2*d]+b[a+3*d]+b[a+4*d];
   check(total!=32&&total!=40&&total!=5);
   if(total==4){while(b[a])a+=d;if(f>=0&&a!=f)two=true;f=a;}
   if(total==3)threes[n++]=i;
   if(total==24)for(int j=0;j<5;j++)if(!b[a+j*d])counter[a+j*d]=true;
  }
  int cnt=take(p);if(two){check(cnt==0);return 2;}
  const U* branch[256]={};
  for(int i=0;i<cnt;i++){
   int w=take(p);check((w<N&&!b[w])||(w==255&&root));check(!branch[w]);
   branch[w]=p;int m=take(p);check(m<N);p=skip(p,left-2);
  }
  if(f>=0)check(cnt==1&&branch[f]);
  // A missing reply needs a black fork. A white stone can remove one
  // centre or one of its endpoints. Count distinct neighbours up to 3.
  int adj[N][3],deg[N]={},forks[N],nf=0;
  if(f<0){
   check(three&&left>=4);
   for(int j=0;j<n;j++){
    auto l=runs[threes[j]];int u=-1,v=-1;
    for(int k=0;k<5;k++){int z=l.first+k*l.step;if(!b[z]){u=v;v=z;}}
    check(u>=0);
    for(int k=0;k<2;k++,swap(u,v)){
     int &t=deg[u];if(t==3||find(adj[u],adj[u]+t,v)!=adj[u]+t)continue;
     adj[u][t++]=v;if(t==2)forks[nf++]=u;
    }
   }check(root||nf);
  }
  int worst=2;
  for(int w=f<0?0:f;w<(f<0?N:f+1);w++)if(!b[w]){
   auto a=branch[w];if(!a&&branch[255]){a=branch[255];s.defaults++;}
   if(!a){
    check(!counter[w]);bool safe=false;
    for(int j=0;j<nf;j++){int m=forks[j];if(m!=w&&(deg[m]==3||(adj[m][0]!=w&&adj[m][1]!=w))){safe=true;break;}}
    check(safe);s.implicit++;worst=max(worst,4);continue;
   }
   int m=*a++;check(m!=w&&!b[m]);b[w]=8;b[m]=1;bool won;
   check(attack(b,m,won));if(won)check(!take(a));else worst=max(worst,2+replay(b,a,left-2,false));
   b[w]=b[m]=0;
  }
  check(worst<=left);return worst;
 }
 void record(int i,const vector<U>&data){
  row=i;auto&p=policy[i];U b[N];memcpy(b,p.pos,N);auto src=data.data();end=src+data.size()-1;
  for(int w=0;w<N;w++)if(p.cap[w]&&!p.child[w]){
   defense=w;int m=p.move[w],code=take(src),lim=code%64,remaining=lim-p.ply-2;
   check(code>0&&code<192&&lim<=p.cap[w]&&remaining>=0&&remaining<=12&&remaining%2==0);
   b[w]=8;b[m]=1;bool won;three=code>=128;attack(b,m,won);
   if(won){check(code==p.ply+2);s.direct++;p.bound[w]=code;}
   else{
    check(code>=64);auto tail=skip(src,remaining);
    int v=replay(b,src,remaining,true);src=tail;p.bound[w]=p.ply+2+v;
    s.depth=max(s.depth,v);if(three)s.open++;else s.forced++;
   }
   b[w]=b[m]=0;
  }check(src==end);
 }
};
LONG seen[540000];atomic<int> task{0};Summary sums[workers];const char*pattern;
DWORD WINAPI worker(LPVOID x){
 int h=int(intptr_t(x));SetThreadAffinityMask(GetCurrentThread(),1ULL<<h);
 Reader reader{};vector<U> bytes;
 for(;;){int j=task++;if(j>=20)break;
  char file[128];sprintf(file,pattern,j);ifstream f(file,ios::binary);check(f);
  while(f.peek()!=EOF){
   int id,len;check(f.read((char*)&id,4)&&f.read((char*)&len,4));check(id>=0&&id<(int)policy.size()&&len>=0&&len<100000000);
   check(!InterlockedExchange(seen+id,1));bytes.resize(len+1);check(f.read((char*)bytes.data(),len));reader.record(id,bytes);
  }check(!f.bad());
 }sums[h]=reader.s;return 0;
}
void verify(const char*path){
 printf("checking %s\n",path);pattern=path;task=0;memset(seen,0,sizeof seen);
 HANDLE pool[workers];for(int i=0;i<workers;i++){pool[i]=CreateThread(nullptr,0,worker,(void*)intptr_t(i),0,nullptr);check(pool[i]);}
 check(WaitForMultipleObjects(workers,pool,TRUE,INFINITE)==WAIT_OBJECT_0);for(auto h:pool)CloseHandle(h);
 Summary t{};
 for(auto&s:sums){t.direct+=s.direct;t.forced+=s.forced;t.open+=s.open;t.visited+=s.visited;t.defaults+=s.defaults;t.implicit+=s.implicit;t.depth=max(t.depth,s.depth);}
 int full=0;
 for(int d=31;d>=1;d-=2)for(int i=0;i<(int)policy.size();i++)if(policy[i].ply==d){
  row=i;auto&p=policy[i];check(seen[i]);int mx=0;
  for(int w=0;w<N;w++)if(p.cap[w]){
   int code=p.child[w],v=code?policy[idx[code/8]].proved:p.bound[w];
   check(v>=d+2&&v<=p.cap[w]);mx=max(mx,v);
  }p.proved=mx;full++;
 }
 check(full==539479&&t.direct+t.forced+t.open==113889603&&policy[idx[0]].proved<=33);
 printf("verified=%d terminal=%lld vcf=%lld vct=%lld tactical_positions=%lld default_cases=%lld implicit_forks=%lld max_remaining=%d H8=%d root_ok=1\n",full,t.direct,t.forced,t.open,t.visited,t.defaults,t.implicit,t.depth,policy[idx[0]].proved);
}
int main(int argc,char**argv){
 setbuf(stdout,nullptr);init();load();graph();
 if(argc==1||!strcmp(argv[1],"old"))verify("map/v115/proof115_%02d.dat");
 if(argc==1||!strcmp(argv[1],"plain"))verify("map/v116/proof%02d.dat");
 if(argc==1||!strcmp(argv[1],"memo"))verify("map/v116/memo/proof%02d.dat");
 if(argc==1||!strcmp(argv[1],"fast"))verify("map/v116/fast/proof%02d.dat");
 if(argc>1)check(!strcmp(argv[1],"fast")||!strcmp(argv[1],"old")||!strcmp(argv[1],"plain")||!strcmp(argv[1],"memo"));
}

