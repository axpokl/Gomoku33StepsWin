/* Conservative bounded black threat search. White pruning is allowed only for
   a forced block of an immediate five. Lack of a tactic is never a loss. */
#include <windows.h>
#include <process.h>
#undef NONE
#define NONE 255
#define LINES 572
typedef struct {U cell[5];} Line;
static Line line5[LINES];
static int nl,around[N][20],degree[N];
static void init_lines(void){
 int dx[]={1,0,1,1},dy[]={0,1,1,-1};
 for(int i=0;i<N;i++)for(int d=0;d<4;d++){
  int x=i%15+4*dx[d],y=i/15+4*dy[d];
  if(x<0||x>=15||y<0||y>=15)continue;
  CHECK(nl<LINES);
  for(int j=0;j<5;j++){
   int m=i+j*(dx[d]+15*dy[d]);line5[nl].cell[j]=m;CHECK(degree[m]<20);around[m][degree[m]++]=nl;
  }nl++;
 }CHECK(nl==LINES);
}
typedef struct{
 U board[N],value[LINES];int at[LINES],len[31],live[31][LINES];
 int left,cut,used,vct;
} Search;
/* Window code = black + 6*white. Dense active lists, O(1) add/remove. */
static void change(Search *q,int m,int delta){
 q->board[m]=(delta>0?delta:0);
 for(int j=0;j<degree[m];j++){
  int i=around[m][j],a=q->value[i],b=a+delta;
  int last=q->live[a][--q->len[a]];
  q->live[a][q->at[i]]=last;q->at[last]=q->at[i];
  q->value[i]=b;q->at[i]=q->len[b];q->live[b][q->len[b]++]=i;
 }
}
static void setup(Search *q,const Board *b){
 memset(q->board,0,N);memset(q->value,0,LINES);memset(q->len,0,sizeof q->len);q->len[0]=nl;
 for(int i=0;i<nl;i++)q->at[i]=q->live[0][i]=i;
 for(int k=0;k<2;k++)for(int m=0;m<N;m++)if(has(b,k,m))change(q,m,k?6:1);
}
/* -1 none, -2 two different winning points. */
static int finish(Search *q,int code){
 int a=-1;
 for(int i=0;i<q->len[code];i++){
  Line *l=line5+q->live[code][i];
  for(int j=0;j<5;j++)if(!q->board[l->cell[j]]){
   int p=l->cell[j];if(a>=0&&p!=a)return -2;a=p;break;
  }
 }return a;
}
/* Two distinct remaining holes after m mean White cannot block both.
   Count each pair of holes once even when several length-five windows overlap. */
static int fork_point(Search *q,int block){
 if(q->len[3]<2)return -1;
 U other[N];memset(other,NONE,sizeof other);
 for(int j=0;j<q->len[3];j++){
  Line *l=line5+q->live[3][j];int a=-1,b=-1;
  for(int k=0;k<5;k++)if(!q->board[l->cell[k]]){
   if(a<0)a=l->cell[k];else b=l->cell[k];
  }
  if((block<0||a==block)&&other[a]!=NONE&&other[a]!=b)return a;
  if((block<0||b==block)&&other[b]!=NONE&&other[b]!=a)return b;
  other[a]=b;other[b]=a;
 }return -1;
}

/* support: one extra white stone outside this set leaves a proof valid.
   The initial virtual pass is ONLY used to find a sufficient defense set.
   Every move in that set is then actually played and solved. */
typedef struct {Q bits[4];} Set;
static void mark(Set *s,int m){s->bits[m/64]|=(Q)1<<(m%64);}
static void combine(Set *s,Set b){for(int i=0;i<4;i++)s->bits[i]|=b.bits[i];}
static int pop(Set *s){
 for(int i=0;i<4;i++)if(s->bits[i]){
  int j=__builtin_ctzll(s->bits[i]);s->bits[i]&=s->bits[i]-1;return i*64+j;
 }return -1;
}
static void holes(Search *q,int code,Set *s){
 for(int j=0;j<q->len[code];j++){
  Line *l=line5+q->live[code][j];
  for(int i=0;i<5;i++){int m=l->cell[i];if(!q->board[m])mark(s,m);}
 }
}
static int black(Search *,int,Set *);
static int all_replies(Search *q,int left,Set critical,Set *support,int worst){
 int m;while((m=pop(&critical))>=0){
  CHECK(!q->board[m]);change(q,m,6);Set sub={{0}};
  int d=black(q,left-1,support?&sub:NULL);change(q,m,-6);
  if(d<0)return -1;
  if(support)combine(support,sub);
  if(d+1>worst)worst=d+1;
 }return worst;
}
static int white(Search *q,int left,Set *support,int root_turn){
 if(q->len[5])return 0;
 if(left<2||q->len[24]||q->len[30])return -1;
 int f=finish(q,4);
 if(support)holes(q,18,support);
 if(f==-2){if(support)holes(q,4,support);return 2;}
 if(f>=0){
  if(support)mark(support,f);
  change(q,f,6);int d=black(q,left-1,support);change(q,f,-6);
  return d<0?-1:d+1;
 }
 if(!q->vct||left<4)return -1;
 int fork=fork_point(q,-1);Set replies={{0}};
 if(fork>=0){
  /* Any other white move fails to stop this particular double four.
     Include every possible immediate counter-four. For a pass certificate
     also protect windows with two white stones against two additions. */
  change(q,fork,1);CHECK(finish(q,4)==-2);holes(q,4,&replies);change(q,fork,-1);
  mark(&replies,fork);holes(q,18,&replies);
  if(support){combine(support,replies);holes(q,12,support);}
  return all_replies(q,left,replies,support,4);
 }
 if(!root_turn)return -1;
 CHECK(!support);
 int d=black(q,left-1,&replies);
 if(d<0)return -1;
 return all_replies(q,left,replies,NULL,d+1);
}
static int black(Search *q,int left,Set *support){
 if(left<1||q->len[30])return -1;
 if(q->used>=q->left){q->cut=1;return -1;}q->used++;
 if(q->len[4]){
  if(support)holes(q,4,support);
  return 1;
 }
 if(left<3)return -1;
 int block=finish(q,24);if(block==-2)return -1;
 int fork=fork_point(q,block);
 if(fork>=0){
  if(support){
   mark(support,fork);change(q,fork,1);holes(q,4,support);holes(q,18,support);change(q,fork,-1);
  }
  return 3;
 }
 if(left<5)return -1;
 U count[N]={0},seenM[N]={0},moves[N];int nmove=0;
 for(int j=0;j<q->len[2];j++){
  Line *l=line5+q->live[2][j];
  for(int k=0;k<5;k++)count[l->cell[k]]++;
 }
 for(int c=3;c>=(q->vct?2:3);c--){
  int start=nmove;
  for(int j=0;j<q->len[c];j++){
   Line *l=line5+q->live[c][j];
   for(int k=0;k<5;k++){
    int m=l->cell[k];if(q->board[m]||seenM[m]||(block>=0&&m!=block))continue;
    seenM[m]=1;moves[nmove++]=m;
   }
  }
  for(int j=start+1;j<nmove;j++){
   int x=moves[j],k=j;while(k>start&&(count[moves[k-1]]<count[x]||(count[moves[k-1]]==count[x]&&moves[k-1]>x))){moves[k]=moves[k-1];k--;}moves[k]=x;
  }
  for(int j=start;j<nmove;j++){
   int m=moves[j];change(q,m,1);Set sub={{0}};
   int d=white(q,left-1,support?&sub:NULL,0);change(q,m,-1);
   if(d>=0){if(support){mark(support,m);combine(support,sub);}return d+1;}
   if(q->cut)return -1;
  }
 }return -1;
}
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
  int depth=round?33:33-ply;
  if(depth<=0)continue;
  for(int t=0;t<2;t++){
   q->left=t?lt:lc;if(!q->left)continue;
   q->cut=q->used=0;q->vct=t;
   int d=w?white(q,depth,NULL,1):black(q,depth,NULL);
   x.work+=q->used;
   if(d>=0){
    CHECK(d<=depth&&((ply+d)&1));
    x.status=t?THREAT:FORCE;x.depth=d;return x;
   }
   if(q->cut)x.status=CAPPED;
  }
 }
 return x;
}

