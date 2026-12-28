// Reversible policy codec. Caps and the original tactical proofs remain in proof.zip.
// The decoder uses no evaluator output unless the encoder matched that exact move.
#define main archived_checker
#include "../v117/verify.cpp"
#undef main
#include <string>
#include <thread>
#include <numeric>
#include <chrono>
using namespace std;
using Bytes=vector<U>;
using L=long long;
constexpr int Models=5, K=10;
constexpr char head[]="parent,ply,limit,black,white,default,exceptions,links\n";
struct Count{
 L ranked[K][Models]{},groupedLeaves=0,literalLeaves=0,all[K]{},leaf[K]{},pred[Models]{},exc[Models]{},leafexc[Models]{},chosen[Models+1]{};
 L rows=0,leaves=0,exceptions=0,leafexceptions=0,autoMoves=0,autoLeaves=0;
};
struct Payload{Bytes block[3];};
vector<Payload> saved;
Count stats[20];atomic<int> seq{0};
struct Feature{int a4=0,d4=0,a3=0,d3=0,a2=0,d2=0,open=0,opp=0;};
struct WindowSet{Feature point[N];};
// Each five-cell window contributes only to its empty squares.
void features(const U*b,WindowSet&out){
 for(Span r:runs){
  int a=r.first,d=r.step;
  int t=b[a]+b[a+d]+b[a+2*d]+b[a+3*d]+b[a+4*d];
  if(t!=4&&t!=32&&t!=3&&t!=24&&t!=2&&t!=16)continue;
  bool open=(t==2||t==16)&&!b[a]&&inside(a%15+5*(d==14?-1:d==15?0:1),a/15+5*(d!=1))&&!b[a+5*d];
  for(int j=0;j<5;j++){
   int m=a+d*j;if(b[m])continue;auto&f=out.point[m];
   switch(t){case 4:f.a4++;break;case 32:f.d4++;break;case 3:f.a3++;break;case 24:f.d3++;break;
    case 2:f.a2++;f.open+=j&&open;break;case 16:f.d2++;f.opp+=j&&open;break;}
  }
 }
}
void predict(const U*b,int w,U*out){
 U temp[N];memcpy(temp,b,N);check(!temp[w]);temp[w]=8;
 WindowSet data{};features(temp,data);
 int best[Models];fill_n(best,Models,-1);fill_n(out,Models,255);
 for(int m=0;m<N;m++)if(!temp[m]){
  auto&f=data.point[m];
  int a=f.a3,d=f.d3,x=f.a2,y=f.d2,l=f.open,r=f.opp;
  int win=f.a4?100000000:f.d4?50000000:0;
  int scores[Models]={
   1000000*f.a4+20000*f.d4+500*a+110*d+8*x+3*y,
   win+500*a+110*d+8*x+3*y+270*l+40*r,
   win+800*a+12*d+5*x+y+450*l+9*r,
   win+800*(a>=2)+180*a+520*d+5*x+7*y+150*l+160*r,
   win+5000*(a>=2)+700*(l>=2)+120*a+15*d+3*x+y+230*l+12*r
  };
  for(int j=0;j<Models;j++)if(scores[j]>best[j]){best[j]=scores[j];out[j]=m;}
 }
}
using Pred=array<array<U,Models>,N>;
Bytes encode(const Record&p,const vector<int>&ord,int ng,int rule,const Pred&guess,Count*counter=nullptr){
 bool grouped[N]={};Bytes b;
 b.push_back((rule+1)*16+ng);
 for(int z=1;z<=ng;z++){
  int m=ord[z];grouped[m]=true;b.push_back(m);
  Bytes loc;for(int w=0;w<N;w++)if(p.cap[w]&&p.move[w]==m)loc.push_back(w);
  if(loc.size()<29){b.push_back(loc.size());b.insert(b.end(),loc.begin(),loc.end());}
  else{b.push_back(255);size_t at=b.size();b.resize(at+29);for(int w:loc)b[at+w/8]|=1<<(w%8);}
 }
 int at=b.size();b.push_back(0);
 for(int w=0;w<N;w++)if(p.cap[w]&&p.move[w]!=p.def&&!grouped[p.move[w]])b.push_back(w);
 int n=b.size()-at-1;b[at]=n;int flags=b.size();
 if(rule>=0)b.resize(flags+(n+7)/8);
 for(int j=0;j<n;j++){
  int w=b[at+1+j];
  if(rule>=0&&guess[w][rule]==p.move[w]){
   b[flags+j/8]|=1<<(j%8);if(counter){counter->autoMoves++;counter->autoLeaves+=!p.child[w];}
  }else b.push_back(p.move[w]);
 }
 return b;
}
void build(int worker){
 auto&s=stats[worker];
 for(;;){
  int i=seq++;if(i>=int(policy.size()))break;
  auto&p=policy[i];auto&z=saved[i];s.rows++;
  int freq[N]={},lf[N]={};vector<int> ord;Pred guess{};
  for(int w=0;w<N;w++)if(p.cap[w]){
   int m=p.move[w];if(!freq[m]++)ord.push_back(m);
   if(!p.child[w]){lf[m]++;s.leaves++;}
   if(m!=p.def){
    s.exceptions++;s.leafexceptions+=!p.child[w];
    predict(p.pos,w,guess[w].data());
    for(int j=0;j<Models;j++)if(guess[w][j]==m){s.exc[j]++;s.leafexc[j]+=!p.child[w];}
   }
  }
  sort(ord.begin(),ord.end(),[&](int a,int b){
   if(freq[a]!=freq[b])return freq[a]>freq[b];
   if((a==p.def)!=(b==p.def))return a==p.def;
   return a<b;
  });
  check(!ord.empty()&&ord[0]==p.def);
  for(int t=0;t<K&&t<int(ord.size());t++){s.all[t]+=freq[ord[t]];s.leaf[t]+=lf[ord[t]];}
  int rank[N]={};for(int t=0;t<int(ord.size());t++)rank[ord[t]]=t;
  for(int w=0;w<N;w++)if(p.cap[w]&&!p.child[w]&&p.move[w]!=p.def){
   int m=p.move[w];for(int j=0;j<Models;j++)if(guess[w][j]==m)for(int t=0;t<min(K,rank[m]);t++)s.ranked[t][j]++;
  }
  z.block[0]=encode(p,ord,0,-1,guess);z.block[1]=z.block[0];
  int ng=0;
  for(int j=1;j<K&&j<int(ord.size())&&freq[ord[j]]>=3;j++){
   auto b=encode(p,ord,j,-1,guess);
   if(b.size()<z.block[1].size()){z.block[1]=move(b);ng=j;}
  }
  z.block[2]=z.block[1];int best=-1,g=ng;
  for(int j=0;j<=ng;j++)for(int model=0;model<Models;model++){
   auto b=encode(p,ord,j,model,guess);
   if(b.size()<z.block[2].size()){z.block[2]=move(b);best=model;g=j;}
  }
  for(int w=0;w<N;w++)if(p.cap[w]&&!p.child[w]&&p.move[w]!=p.def){
   if(rank[p.move[w]]<=g)s.groupedLeaves++;else if(best<0||guess[w][best]!=p.move[w])s.literalLeaves++;
  }
  s.chosen[best+1]++;if(best>=0)check(z.block[2]==encode(p,ord,g,best,guess,&s));
 }
}
void writeByte(FILE*f,int x){check(x>=0&&x<256&&putc(x,f)!=EOF);}
void put(FILE*f,int x,int n){for(int j=0;j<n;j++){writeByte(f,x&255);x>>=8;}check(!x);}
int get(FILE*f,int n){int x=0;for(int j=0;j<n;j++){int k=getc(f);check(k!=EOF);x|=k<<(8*j);}return x;}
void writefile(const char*path,int stage){
 FILE*f=fopen(path,"wb");check(f);put(f,0x38474d,3);writeByte(f,stage);put(f,policy.size(),3);
 L body=0;
 for(size_t i=0;i<policy.size();i++){
  auto&p=policy[i];auto&b=saved[i].block[stage-1];body+=b.size();
  put(f,p.id,3);writeByte(f,p.ply);writeByte(f,p.lim);writeByte(f,p.def);
  int c=0;for(int w=0;w<N;w++)c+=!!p.child[w];writeByte(f,c);
  for(int w=0;w<N;w++)if(p.child[w]){writeByte(f,w);put(f,idx[p.child[w]/8]*8+p.child[w]%8,3);}
  put(f,b.size(),2);check(fwrite(b.data(),1,b.size(),f)==b.size());
 }
 printf("stage=%d payload=%lld policy=%ld\n",stage,body,ftell(f));check(!fclose(f));
}
void report(){
 auto sum=[](auto fn){L v=0;for(auto&s:stats)v+=fn(s);return v;};
 L leaves=sum([](Count&s){return s.leaves;}),all=0;
 for(auto&p:policy)all+=N-p.ply;
 printf("rows=%zu leaves=%lld exceptions=%lld leaf_exceptions=%lld\n",policy.size(),leaves,sum([](Count&s){return s.exceptions;}),sum([](Count&s){return s.leafexceptions;}));
 FILE*f=fopen("map/v118/defaults.csv","wb");check(f);
 fprintf(f,"defaults,all_uncovered,leaf_uncovered,leaf_covered,leaf_coverage_pct,rule0_left,rule1_left,rule2_left,rule3_left,rule4_left\n");L left=leaves;
 for(int j=0;j<K;j++){
  left-=sum([&](Count&s){return s.leaf[j];});all-=sum([&](Count&s){return s.all[j];});
  fprintf(f,"%d,%lld,%lld,%lld,%.6f",j+1,all,left,leaves-left,100.*(leaves-left)/leaves);
  for(int r=0;r<Models;r++)fprintf(f,",%lld",left-sum([&](Count&s){return s.ranked[j][r];}));
  fputc('\n',f);
 }check(!fclose(f));
 for(int j=0;j<Models;j++)printf("rule=%d hits=%lld leaf_hits=%lld selected_rows=%lld\n",j,sum([&](Count&s){return s.exc[j];}),sum([&](Count&s){return s.leafexc[j];}),sum([&](Count&s){return s.chosen[j+1];}));
 printf("grouped_leaves=%lld explicit_leaves=%lld\n",sum([](Count&s){return s.groupedLeaves;}),sum([](Count&s){return s.literalLeaves;}));
 printf("verbatim_rows=%lld restored_by_rule=%lld restored_leaves=%lld\n",sum([](Count&s){return s.chosen[0];}),sum([](Count&s){return s.autoMoves;}),sum([](Count&s){return s.autoLeaves;}));
}
struct In{
 const Bytes&b;size_t n=0;
 int read(){check(n<b.size());return b[n++];}
};
void unpack(Record&p,const Bytes&b){
 In in{b};int code=in.read(),ng=code&15,rule=code/16-1;check(ng<K&&rule<Models);
 memset(p.move,p.def,N);
 auto assign=[&](int w,int m){check(m>=0&&m<N&&w>=0&&w<N&&!p.pos[w]&&!p.pos[m]&&m!=w&&m!=p.def&&p.move[w]==p.def);p.move[w]=m;};
 for(int i=0;i<ng;i++){
  int m=in.read(),size=in.read();
  if(size==255){for(int j=0;j<29;j++){int mask=in.read();for(int t=0;t<8;t++)if(mask>>t&1)assign(j*8+t,m);}}
  else for(int j=0;j<size;j++)assign(in.read(),m);
 }
 int n=in.read();check(n<=N);int points[N],flags[29]{};
 for(int j=0;j<n;j++)points[j]=in.read();
 if(rule>=0)for(int j=0;j<(n+7)/8;j++)flags[j]=in.read();
 for(int j=0;j<n;j++){
  int w=points[j];check(w<N);
  if(flags[j/8]>>(j%8)&1){U pred[Models];check(rule>=0);predict(p.pos,w,pred);assign(w,pred[rule]);}
  else assign(w,in.read());
 }
 check(in.n==b.size());
}
void coord(FILE*f,int m){fprintf(f,"%c%d",'a'+m%15,1+m/15);}
void restore(const char*path,const char*out){
 FILE*f=fopen(path,"rb");check(f&&get(f,3)==0x38474d);
 int stage=get(f,1),n=get(f,3);check(stage>=1&&stage<=3&&n==540539);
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
 if(argc==4&&!strcmp(argv[1],"decode")){check(strcmp(argv[2],argv[3])&&strcmp(argv[3],"map/v117/play_00.csv"));restore(argv[2],argv[3]);return 0;}
 check(argc==2&&!strcmp(argv[1],"encode"));load();check(policy.size()==540539);saved.resize(policy.size());
 vector<thread> pool;for(int j=0;j<20;j++)pool.emplace_back(build,j);for(auto&t:pool)t.join();report();
 for(int stage=1;stage<=3;stage++){
 string name="map/v118/stage"+to_string(stage)+".bin";writefile(name.c_str(),stage);
 }
 return 0;
}

