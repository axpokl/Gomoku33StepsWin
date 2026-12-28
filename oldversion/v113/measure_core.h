#define __USE_MINGW_ANSI_STDIO 1
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <process.h>
#include "../v65/graph.h"
#include "../v65/plan.h"
/* Free-style 15x15. Only forcing black moves. Exact-board transpositions. */
#include <windows.h>
#include <process.h>
#undef NONE
#define NONE 255
#define LINES 572
typedef struct {U cell[5],empty[32][3];} Line;
static Line line5[LINES];
/* Every open three is part of a six-cell segment .xxxx.
   with three black stones and one hole in the middle four.
   Enumerate it once from the first five cells and the next cell. */
static U after5[LINES];
static U maskbit[N][20];
static int nl,around[N][20],degree[N];
static void init_lines(void){
 int dx[]={1,0,1,1},dy[]={0,1,1,-1};
 for(int i=0;i<N;i++)for(int d=0;d<4;d++){
  int x=i%15+4*dx[d],y=i/15+4*dy[d];
  if(x<0||x>=15||y<0||y>=15)continue;
  CHECK(nl<LINES);
  for(int j=0;j<5;j++){
   int m=i+j*(dx[d]+15*dy[d]);line5[nl].cell[j]=m;CHECK(degree[m]<20);maskbit[m][degree[m]]=1<<j;around[m][degree[m]++]=nl;
  }
  for(int mask=1;mask<32;mask++)for(int j=0,c=0;j<5&&c<3;j++)if(mask>>j&1)
   line5[nl].empty[mask][c++]=line5[nl].cell[j];
  x+=dx[d];y+=dy[d];
  after5[nl]=(x<0||x>=15||y<0||y>=15)?NONE:y*15+x;
  nl++;
 }CHECK(nl==LINES);
}
typedef struct {Q bits[4];} Set;
static void mark(Set *s,int m){s->bits[m/64]|=(Q)1<<(m%64);}
static void combine(Set *s,Set b){for(int i=0;i<4;i++)s->bits[i]|=b.bits[i];}
static int pop(Set *s){
 for(int i=0;i<4;i++)if(s->bits[i]){
  int j=__builtin_ctzll(s->bits[i]);s->bits[i]&=s->bits[i]-1;return i*64+j;
 }return -1;
}
#include "../v68/replay.h"
static long long ticks(void){LARGE_INTEGER t;QueryPerformanceCounter(&t);return t.QuadPart;}
static long long hz;
#define TT_COUNT 32768
typedef struct {
 Board pos;Set support;int proof;
 unsigned stamp;
 U mode,depth,win,protected_win;
} Entry;
typedef struct{
 Trace tr;Board pos;Q key;unsigned stamp;
 Entry tt[TT_COUNT];

 U mask[LINES],board[N],value[LINES];int at[LINES],len[31],live[31][LINES];
 long long deadline;int left,cut,used,vct,quick,visits[2],white_desc;
} Search;
/* Window code = black + 6*white. Dense active lists, O(1) add/remove. */
static void change(Search *q,int m,int delta){
 int color=delta==6||delta==-6;
 q->pos.a[color][m/64]^=(Q)1<<(m%64);q->key^=seed[color][m];
 q->board[m]=(delta>0?delta:0);
 for(int j=0;j<degree[m];j++){
  int i=around[m][j],a=q->value[i],b=a+delta;
  q->mask[i]^=maskbit[m][j];
  int last=q->live[a][--q->len[a]];
  q->live[a][q->at[i]]=last;q->at[last]=q->at[i];
  q->value[i]=b;q->at[i]=q->len[b];q->live[b][q->len[b]++]=i;
 }
}
static void setup(Search *q,const Board *b){
 memset(&q->pos,0,sizeof q->pos);q->key=0;q->stamp++;q->tr.n=q->tr.last=0;
 memset(q->mask,31,sizeof q->mask);
 memset(q->board,0,N);memset(q->value,0,LINES);memset(q->len,0,sizeof q->len);q->len[0]=nl;
 for(int i=0;i<nl;i++)q->at[i]=q->live[0][i]=i;
 for(int k=0;k<2;k++)for(int m=0;m<N;m++)if(has(b,k,m))change(q,m,k?6:1);
}
/* -1 none, -2 two different winning points. */
static inline U *gap(Search *q,int c,int j){
 int i=q->live[c][j];return line5[i].empty[q->mask[i]];
}
static int finish(Search *q,int code){
 if(!q->len[code])return -1;
 int m=gap(q,code,0)[0];
 for(int j=1;j<q->len[code];j++)if(gap(q,code,j)[0]!=m)return -2;
 return m;
}
static void holes(Search *q,int code,Set *s){
 int k=5-code%6-code/6;
 for(int j=0;j<q->len[code];j++){
  U *a=gap(q,code,j);
  for(int i=0;i<k;i++)mark(s,a[i]);
 }
}
static int black(Search*,int,Set*);
static int white(Search*,int,Set*,int);
static int any(Set s){return (s.bits[0]|s.bits[1]|s.bits[2]|s.bits[3])!=0;}

/* In a three-stone window the two holes form an edge. A vertex with
   two DISTINCT neighbours is a double-four continuation. A response must
   destroy every such fork, or make an immediate counter-threat. */
static int stop_forks(Search *q,Set *replies,Set *support){
 if(q->len[3]<2)return 0;
 U first[N],second[N];memset(first,NONE,N);
 int found=0;
 for(int j=0;j<q->len[3];j++){
  U *a=gap(q,3,j);
  for(int k=0;k<2;k++){
   int u=a[k],v=a[1-k];
   if(first[u]==NONE){first[u]=v;second[u]=NONE;continue;}
   if(first[u]==v||second[u]==v)continue;
   Set z={{0}};mark(&z,u);
   if(second[u]==NONE){mark(&z,v);mark(&z,first[u]);second[u]=v;}
   if(support){mark(support,v);mark(support,u);mark(support,first[u]);mark(support,second[u]);}
   if(!found)*replies=z;
   else for(int i=0;i<4;i++)replies->bits[i]&=z.bits[i];
   found=1;
   if(!any(*replies))return 1;
  }
 }
 return found;
}
/* A forced block preserves a potential double four only if it occupies
   a fork vertex. Test that first, even in the absence of other attacks. */
static int fork_now(Search *q,int block,U *mate){
 memset(mate,NONE,N);
 for(int j=0;j<q->len[3];j++){
  U *a=gap(q,3,j);
  for(int k=0;k<2;k++){
   int m=a[k],r=a[k^1];
   if(mate[m]!=NONE&&mate[m]!=r&&(block<0||m==block))return m;
   mate[m]=r;
  }
 }
 return -1;
}
static int replies(Search *q,int left,Set points,Set *support,int worst,int head){
 /* Counter-fours are often decisive. Refute them before quiet blocks. */
 Set counters={{0}};holes(q,18,&counters);
 for(int phase=0;phase<2;phase++){
  Set part=points;
  for(int i=0;i<4;i++)part.bits[i]&=phase?~counters.bits[i]:counters.bits[i];
  int m;
  while((m=pop(&part))>=0){
   CHECK(!q->board[m]);
   change(q,m,6);Set sub={{0}};int d=black(q,left-1,support?&sub:NULL);change(q,m,-6);
   if(d<0)return -1;
   head=link_step(&q->tr,m,q->tr.last,head);
   if(support)combine(support,sub);
   if(d+1>worst)worst=d+1;
  }
 }
 q->tr.last=head;return worst;
}
static int white(Search *q,int left,Set *support,int root_turn){if(!root_turn)q->white_desc++;
 if(q->len[5])return 0;
 if(left<2||q->len[24]||q->len[30])return -1;
 if(support)holes(q,18,support);
 int f=finish(q,4);
 if(f==-2){q->tr.last=0;if(support)holes(q,4,support);return 2;}
 if(f>=0){
  if(support)mark(support,f);
  change(q,f,6);int d=black(q,left-1,support);change(q,f,-6);
  if(d>=0)q->tr.last=link_step(&q->tr,f,q->tr.last,0);
  return d<0?-1:d+1;
 }
 if(!q->vct||left<4)return -1;
 Set r={{0}};
 if(stop_forks(q,&r,support)){
  holes(q,18,&r);
  /* With one extra white stone, a two-white window can turn into a
     counter-four after another white move. Include those points too. */
  if(support){combine(support,r);holes(q,12,support);}
  return replies(q,left,r,support,4,0);
 }
 if(!root_turn)return -1;
 /* A virtual pass constructs a witness only. Playing an extra white
    stone outside its support cannot hit a black move, remove a winning
    endpoint or create an unexamined white counter. Test every hit. */
 CHECK(!support);
 int d=black(q,left-1,&r);
 if(d<0)return -1;
 return replies(q,left,r,NULL,d+1,link_step(&q->tr,NONE,q->tr.last,0));
}
/* A black block also has to be an attack. No neutral moves.
   For a virtual-pass witness remember BOTH ends of its open three. */
static int real_three(Search *q,int m,Set *support){
 for(int k=0;k<degree[m];k++){
  int i=around[m][k],r=after5[i];
  if(q->value[i]!=2||r==NONE||q->board[r]||!(q->mask[i]&1)||line5[i].cell[0]==m)continue;
  if(support){
   U *a=line5[i].empty[q->mask[i]];
   mark(support,a[0]);mark(support,a[1]);mark(support,a[2]);mark(support,r);
  }
  return 1;
 }
 return 0;
}
enum {THREE_SCORE=350};
static int attacks(Search *q,int left,Set *support,int block,U *mate){
 if(block>=0){
  if(mate[block]==NONE&&(!q->vct||left<5||!real_three(q,block,support)))return -1;
  change(q,block,1);
  int d=white(q,left-1,support,0);change(q,block,-1);
  if(d<0)return -1;
  q->tr.last=link_step(&q->tr,block,q->tr.last,0);
  if(support)mark(support,block);
  return 1+d;
 }
 int score[N]={0};U moves[N];int n=0;
 for(int j=0;j<q->len[3];j++){
  U *a=gap(q,3,j);
  for(int i=0;i<2;i++)if(!score[a[i]]){moves[n++]=a[i];score[a[i]]=900;}
 }
 if(q->vct){
  for(int j=0;j<q->len[2];j++){
   int i=q->live[2][j],r=after5[i];
   if(!(q->mask[i]&1)||r==NONE||q->board[r])continue;
   U *a=line5[i].empty[q->mask[i]];
   for(int k=1;k<3;k++){
    int m=a[k];if(!score[m])moves[n++]=m;
    score[m]+=THREE_SCORE;
   }
  }
 }
 for(int i=0;i<n;i++){
  int best=i;
  for(int j=i+1;j<n;j++){
   int a=moves[j],b=moves[best];
   if(score[a]>score[b]||(score[a]==score[b]&&a<b))best=j;
  }
  U m=moves[best];moves[best]=moves[i];moves[i]=m;
 }
 /* DFPN-inspired scheduling: devote a small work quota to each candidate
    before increasing the threshold. A quota cutoff stays unknown and must
    never be cached as a refutation. The independent replay is unchanged. */
 int outer=q->left,quota=q->quick==2?64:outer;
 U pending[N];memset(pending,1,n);
 for(;;){
  int remaining=0;
  for(int i=0;i<n;i++)if(pending[i]){
   int m=moves[i];q->left=outer-q->used>quota?q->used+quota:outer;
   change(q,m,1);Set sub={{0}};
   int d=white(q,left-1,support?&sub:NULL,0);change(q,m,-1);
   q->left=outer;
   if(d>=0){q->tr.last=link_step(&q->tr,m,q->tr.last,0);if(support){mark(support,m);if(mate[m]==NONE)CHECK(real_three(q,m,support));combine(support,sub);}return d+1;}
   if(q->cut){
    if(q->used>=outer||(q->deadline&&ticks()>=q->deadline))return -1;
    q->cut=0;remaining++;
   }else pending[i]=0;
  }
  if(!remaining)return -1;
  quota=quota>outer/2?outer:quota*2;
 }
}
static int black(Search *q,int left,Set *support){
 if(left<1||q->len[30])return -1;
 if(q->used>=q->left||(q->deadline&&!(q->used&63)&&ticks()>=q->deadline)){q->cut=1;return -1;}
 q->used++;q->visits[q->vct]++;
 if(q->len[4]){q->tr.last=link_step(&q->tr,gap(q,4,0)[0],0,0);if(support)mark(support,gap(q,4,0)[0]);return 1;}
 if(left<3)return -1;
 int block=finish(q,24);if(block==-2)return -1;
 Entry *e=q->tt+(q->key&(TT_COUNT-1));
 if(e->stamp==q->stamp&&e->mode==q->vct&&same(&e->pos,&q->pos)){
  if(!e->win&&e->depth>=left)return -1;
  if(e->win&&e->depth<=left&&(!support||e->protected_win)){
   q->tr.last=e->proof;
   if(support)combine(support,e->support);
   return e->depth;
  }
 }
 U mate[N];int m=fork_now(q,block,mate);
 if(m>=0){
  if(support){
   mark(support,m);change(q,m,1);holes(q,4,support);holes(q,18,support);change(q,m,-1);
  }q->tr.last=link_step(&q->tr,m,0,0);return 3;
 }
 if(left<5)return -1;
 Set sub={{0}};int d=attacks(q,left,support?&sub:NULL,block,mate);
 if(!q->cut){
  e->proof=q->tr.last;e->pos=q->pos;e->stamp=q->stamp;e->mode=q->vct;e->win=d>=0;e->depth=d>=0?d:left;
  e->protected_win=support!=NULL;
  if(d>=0&&support){e->support=sub;combine(support,sub);}
 }
 return d;
}
static const int inc=6,percent=90,id_cap=29;
enum {UNSET, FIVE, FORCE, THREAT, REFUTED, UNKNOWN, CAPPED};
static const char *reason[]={"UNSET","FIVE","VCF","VCT","REFUTED","UNKNOWN","LIMIT"};
typedef struct {U status,depth;unsigned int work;} Result;
static int vcf_limit=256,vct_limit=1024,threads=10;
static int won(Result x){return x.status>=FIVE&&x.status<=THREAT;}
static Result evaluate_leaf(Search *q,const Board *b,int ply,int lc,int lt){
 setup(q,b);
 Result x={UNKNOWN,0,0};int w=ply&1;
 if(q->len[5]&&!q->len[30]){x.status=FIVE;return x;}
 if(q->len[30]||(w&&q->len[24])||(!w&&!q->len[4]&&finish(q,24)==-2)){
  x.status=REFUTED;return x;
 }
 /* Try to stay within 33 total plies first. Longer wins are kept separate. */
 for(int round=0;round<2;round++){
  if(round&&q->quick&&x.status==CAPPED)break;
  int depth=round?33:33-ply;
  if(depth<=0)continue;
  for(int t=0;t<2;t++){
   q->left=t?lt:lc;if(!q->left)continue;
   q->cut=q->used=0;q->vct=t;
   int d=-1,budget=q->left;
   /* Quick mode keeps the entire budget for iterative deepening.
      Deep mode reserves 10% for a full-horizon attempt. */
   if(t&&depth>=13){
    for(int shallow=7-w;shallow<depth&&shallow<=id_cap;shallow+=inc){
     q->left=q->quick?budget:(int)((long long)budget*percent/100);if(q->left<10)break;
     d=w?white(q,shallow,NULL,1):black(q,shallow,NULL);
     if(d>=0||q->cut)break;
    }
   }
   if(d<0){
    q->left=budget;q->cut=0;
    d=w?white(q,depth,NULL,1):black(q,depth,NULL);
   }
   x.work+=q->used;
   if(d>=0){
    CHECK(d<=depth&&((ply+d)&1));
    if(q->tr.active&&!replay_win(&q->tr,b,w,t,d)){
     fprintf(stderr,"Invalid trace, ply=%d depth=%d\n",ply,d);exit(3);
    }
    x.status=t?THREAT:FORCE;x.depth=d;return x;
   }
   if(q->cut)x.status=CAPPED;
  }
 }
 return x;
}

#define MAXO 8000
#define MAXA 1000000
typedef struct{Board b;int ply,hint,cap,raw,first,num;int prior,reported;U before,root[3],method;int visited[3];} Origin;
typedef struct{int parent;U w,m,d,kind;} Step73;
enum{NO=0,WIN=1,PROOF=2,IMMEDIATE=3,IMPOSSIBLE=4,STOP=5};
static Plan plan;
static Origin orig[MAXO];
static Step73 a1[MAXA];
static int len,level;
static volatile LONG cur,finished,successful;
static U hints[MAXO][N];
static int point(const char *s){
 for(int i=0;i<N;i++)if(!strcmp(s,coord[i]))return i;
 return NONE;
}
static int smaller(int a,int b){return a<b?a:b;}
static void pool(int nt,unsigned (__stdcall *fn)(void*)){
 HANDLE th[20];CHECK(nt>=1&&nt<=20);cur=-1;finished=0;
 for(int j=0;j<nt;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,fn,(void*)(intptr_t)j,0,NULL);CHECK(th[j]);}
 CHECK(WaitForMultipleObjects(nt,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 for(int j=0;j<nt;j++)CloseHandle(th[j]);
}

/* Total plies include the stones already placed. Use only the actual
   remaining horizon. Every success triggers independent geometric replay. */
static int prove(Search *q,const Board *b,int ply,int cap,int limit,int *m){
 int w=ply&1,depth=cap-ply;
 if(depth<0)return 0;
 setup(q,b);
 if(q->len[30])return 0;
 if(q->len[5])return ply;
 if(!depth)return 0;
 for(int t=0;t<2;t++){
  q->vct=t;q->cut=q->used=0;q->left=t?limit:vcf_limit;
  int d=-1;
  if(t&&depth>=13)for(int left=7-w;left<depth&&left<=29;left+=6){
   d=w?white(q,left,NULL,1):black(q,left,NULL);
   if(q->cut||d>=0)break;
  }
  if(d<0&&!q->cut)d=w?white(q,depth,NULL,1):black(q,depth,NULL);
  if(d>=0){
   CHECK(d<=depth&&((ply+d)&1)&&replay_win(&q->tr,b,w,t,d));
   if(m){
    CHECK(!w&&q->tr.last);*m=q->tr.v[q->tr.last].move;CHECK(free_at(b,*m));
    Board c=*b;put(&c,0,*m);q->tr.last=q->tr.v[q->tr.last].child;
    CHECK(replay_win(&q->tr,&c,1,t,d-1));
   }
   return ply+d;
  }
 }
 return 0;
}
static Search *workspace(void){Search *q=calloc(1,sizeof *q);CHECK(q);q->tr.active=1;return q;}
static void release(Search *q){free(q->tr.v);free(q);}
typedef struct {int m,score;} Option;
static int choices(const Board *b,Option *list,int max){
 int points[N]={0},mandatory=-1;int cnt=0;
 for(int j=0;j<LINES;j++){
  int a=0,c=0,e=0;U hole[5];
  for(int k=0;k<5;k++){
   int m=line5[j].cell[k];
   if(has(b,0,m))a++;else if(has(b,1,m))c++;else hole[e++]=m;
  }
  if(!e|| (a&&c))continue;
  if(a==4){list[0]=(Option){hole[0],1000000};return 1;}
  if(c==4)mandatory=hole[0];
  if(a>=1||c>=2)for(int k=0;k<e;k++)
   points[hole[k]]+=a==3?1100:a==2?100:c==3?60:c==2?3:1;
 }
 if(mandatory>=0){list[0]=(Option){mandatory,900000};return 1;}
 for(int m=0;m<N;m++)if(points[m]>=10){
  int k=cnt;if(cnt==max&&points[m]<=list[k-1].score)continue;
  if(cnt<max)cnt++;else k--;
  while(k&&points[m]>list[k-1].score){list[k]=list[k-1];k--;}
  list[k]=(Option){m,points[m]};
 }
 return cnt;
}

static int use_move(Search *q,Board b,int ply,int cap,int m,int budget){
 if(m>=N||!free_at(&b,m))return 0;
 put(&b,0,m);return prove(q,&b,ply+1,cap,budget,NULL);
}
static int number76(const char *s,int high){
 char *e;long v=strtol(s,&e,10);CHECK(*s&&!*e&&v>=0&&v<=high);return (int)v;
}
static int token76(const char **s){
 const char *p=*s;int x=tolower((unsigned char)*p++)-'a';CHECK(x>=0&&x<15&&isdigit((unsigned char)*p));
 int y=*p++-'0';if(isdigit((unsigned char)*p))y=y*10+*p++-'0';
 CHECK(y>0&&y<=15);*s=p;return x+15*(y-1);
}
static int fields76(char *s,char **r){
 int count=0;while(s&&count<24){r[count++]=s;char *p=strchr(s,',');if(!p)break;*p=0;s=p+1;}
 return count;
}
#define COUNT83 6554
#define INPUT83 "map/v86/wl_v74_fix2_h8_33_mono_fast_few_sym_same_rapfi.csv"
#define OUT83 "map/v87/"
typedef struct { Board b;int ply,cap,best,spent; char stones[180]; } Row83;
static Row83 rows83[COUNT83];
static int ids[COUNT83],n83,mode83,long83,capmode,lo83,hi83;
static FILE *log83;
static CRITICAL_SECTION lock83;
static void load83(void){
 FILE *f=openfile(INPUT83,"r");char s[65536],*r[24];CHECK(fgets(s,sizeof s,f));
 for(int id=0;id<COUNT83;id++){
  CHECK(fgets(s,sizeof s,f)&&fields76(s,r)>=10&&atoi(r[0])==id);
  Row83 *u=rows83+id;u->ply=atoi(r[2]);u->cap=atoi(r[6]);
  CHECK(u->ply%2&&u->ply>0&&u->ply<u->cap&&u->cap<=33&&u->cap%2);
  CHECK(strlen(r[3])+strlen(r[4])<150);sprintf(u->stones,"%s/%s",r[3],r[4]);
  const char *p[2]={r[3],r[4]};
  for(int i=0;i<u->ply;i++){
   int c=i&1,m=token76(&p[c]);CHECK(free_at(&u->b,m));put(&u->b,c,m);CHECK(!five(&u->b,c,m));
  }
  CHECK(!*p[0]&&!*p[1]&&has(&u->b,0,112));
 }
 CHECK(!fgets(s,sizeof s,f));done(f);
}

#define DIR84 "map/v87/"
#define MAX84 1402800
typedef struct {Board b;int next,id,w,cap,ply,t,book,def;} Slot84;
static Slot84 slots84[MAX84];
static int count84,all84,used84[COUNT83][N],tr84[COUNT83][N],old84[COUNT83][N],link84[COUNT83][N];
static int child87[MAX84],prior87[MAX84],early87[COUNT83];
static int def84[COUNT83],null84[COUNT83],hint84[MAX84],kind84[MAX84];
static int canonical84(Board b,Board *dst){
 *dst=b;int best=0;
 for(int t=1;t<8;t++){Board z=turn(&b,t);if(memcmp(&z,dst,sizeof b)<0){best=t;*dst=z;}}
 return best;
}
static int hash84(Board b){
 Q h=31;for(int i=0;i<2;i++)for(int j=0;j<4;j++)h=(h^b.a[i][j])*1099511628211ULL;
 return (h^(h>>32))&(HSIZE-1);
}

#include "../v83/certificate.h"
#undef CHECK
#define CHECK(x) do{if(!(x)){printf("line %d %s\n",__LINE__,#x);exit(2);}}while(0)
#define D "map/v88/"
#define BOOK "map/v87/wl_v74_fix2_h8_33_mono_fast_few_sym_same_rapfi_fill.csv"
typedef struct{Board b;int next,parent,w,m,t,ply,cap,occ,id,won,kind,work,tree,timeout;long long us;} Leaf;
static Leaf *leaf;static int count,aliases,links88,defaults88;
static int ref88[COUNT83][N],leafid[COUNT83][N],to88[COUNT83][N];static U mv88[COUNT83][N],bound88[COUNT83][N],def88[COUNT83];
static int lookup(Board b,int p,int w,int m,int cap,int id,int *tr){
 Board v;int t=canonical84(b,&v),h=hash84(v),k=heads[h];*tr=t;
 while(k&&!same(&leaf[k].b,&v))k=leaf[k].next;
 if(!k){k=++count;CHECK(count<MAX84);leaf[k]=(Leaf){v,heads[h],p,w,m,t,id>=0?rows83[id].ply:rows83[p].ply+2,cap,0,id};heads[h]=k;}
 Leaf *z=leaf+k;
 if(id>=0)CHECK(z->id==id);
 else{z->occ++;CHECK(z->ply==rows83[p].ply+2);if(z->cap>cap)z->cap=cap;}
 return k;
}
static void record88(int i,int w,int m,int d,int isdef){
 Row83 *r=rows83+i;CHECK(w<N&&m<N&&m!=w&&!bound88[i][w]&&d%2&&d<=r->cap&&d>=r->ply+2);
 Board b=r->b;put(&b,1,w);CHECK(!five(&b,1,w));put(&b,0,m);CHECK(!!five(&b,0,m)==(d==r->ply+2));
 mv88[i][w]=m;bound88[i][w]=d;defaults88+=isdef;
 int k=lookup(b,i,w,m,d,-1,&to88[i][w]);leafid[i][w]=k;
}
static void read88(void){
 LARGE_INTEGER freq;QueryPerformanceFrequency(&freq);hz=freq.QuadPart;
 init();init_lines();load83();leaf=calloc(MAX84,sizeof(Leaf));CHECK(leaf);int tr;
 for(int i=0;i<COUNT83;i++)CHECK(lookup(rows83[i].b,-1,0,0,rows83[i].cap,i,&tr)==i+1);
 FILE *f=openfile(BOOK,"r");char line[32768],*v[24];CHECK(fgets(line,sizeof line,f));int total=0;
 for(int i=0;i<COUNT83;i++){
  CHECK(fgets(line,sizeof line,f)&&fields76(line,v)==13&&atoi(v[0])==i&&atoi(v[8])==0);
  Row83 *r=rows83+i;CHECK(atoi(v[2])==r->ply&&atoi(v[5])==r->cap&&atoi(v[6])==N-r->ply&&atoi(v[7])==N-r->ply);
  const char *s=v[9];int def=token76(&s);CHECK(!*s);def88[i]=def;int initial=defaults88;
  s=v[10];while(*s){
   char *end;int d=strtol(s,&end,10);CHECK(*end=='=');s=end+1;
   for(;;){int w=token76(&s);record88(i,w,def,d,1);if(*s!=' ')break;s++;if(*s=='|'){s+=2;break;}}
  }CHECK(defaults88>initial);
  s=v[11];while(*s){
   int w=token76(&s);CHECK(*s++==':');int m=token76(&s);CHECK(*s++==':'&&m!=def);
   char *end;int d=strtol(s,&end,10);record88(i,w,m,d,0);s=end+(*end==' ');
  }
  s=v[12];while(isalpha((unsigned char)*s)){
   int w=token76(&s);CHECK(*s++==':');char *end;int child=strtol(s,&end,10);CHECK(*end++==':'&&child>0&&child<COUNT83);
   int t=*end++-'0';CHECK(t>=0&&t<8&&!ref88[i][w]&&leafid[i][w]==child+1&&bound88[i][w]==rows83[child].cap);
   Board b=r->b;put(&b,1,w);put(&b,0,mv88[i][w]);b=turn(&b,t);CHECK(same(&b,&rows83[child].b));
   links88++;ref88[i][w]=child;s=end+(*end==' ');
  }
  for(int w=0;w<N;w++){CHECK(!!bound88[i][w]==!!free_at(&r->b,w));if(bound88[i][w]){total++;if(leafid[i][w]<=COUNT83&&!ref88[i][w])aliases++;}}
 }
 CHECK(!fgets(line,sizeof line,f));done(f);
 printf("all=%d links=%d implicit_links=%d defaults=%d unique_leaves=%d\n",total,links88,aliases,defaults88,count-COUNT83);
 CHECK(links88==7173&&total==1402772&&defaults88==1341566);
}


