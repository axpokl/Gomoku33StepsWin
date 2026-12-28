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
 memset(q,0,sizeof *q);q->len[0]=nl;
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
static int attack(Search *,int,int *);
static int defend(Search *q,int left,int last){
 if(q->len[5])return 0;
 if(left<2||q->len[24])return -1;
 int forced=finish(q,4);
 if(forced==-2)return 2;
 if(forced>=0){
  change(q,forced,6);int d=attack(q,left-1,NULL);change(q,forced,-6);return d<0?-1:d+1;
 }
 if(!q->vct||left<4)return -1;
 /* Restrict attack candidates only. Every white point must pass, including
    counter-threats and remote moves. Check likely blocks before the rest. */
 U tried[N]={0};int worst=0;
 int order[N],n=0;
 for(int i=0;i<degree[last];i++){
  int l=around[last][i];if(q->value[l]!=3)continue;
  for(int j=0;j<5;j++){int m=line5[l].cell[j];if(!q->board[m]&&!tried[m]){order[n++]=m;tried[m]=1;}}
 }
 if(!n)return -1;
 /* A quiet move without any open three is omitted at this restricted depth. */
 if(finish(q,4)==-1&&fork_point(q,-1)<0)return -1;
 for(int m=0;m<N;m++)if(!q->board[m]&&!tried[m])order[n++]=m;
 for(int j=0;j<n;j++){
  int m=order[j];change(q,m,6);int d=attack(q,left-1,NULL);change(q,m,-6);
  if(d<0)return -1;
  if(d>worst)worst=d;
 }return worst+1;
}
static int attack(Search *q,int left,int *chosen){
 if(left<1||q->len[30])return -1;
 if(q->used>=q->left){q->cut=1;return -1;}q->used++;
 if(q->len[4]){
  Line *l=line5+q->live[4][0];for(int j=0;j<5;j++)if(!q->board[l->cell[j]]){
   if(chosen)*chosen=l->cell[j];
   return 1;
  }CHECK(0);
 }
 if(left<3)return -1;
 int block=finish(q,24);if(block==-2)return -1;
 int fork=fork_point(q,block);
 if(fork>=0){if(chosen)*chosen=fork;return 3;}
 if(left==3)return -1;
 int moves[N],n=0;U seen_here[N]={0},score[N]={0};
 for(int j=0;j<q->len[2];j++){
  Line *l=line5+q->live[2][j];
  for(int k=0;k<5;k++)score[l->cell[k]]++;
 }
 for(int c=3;c>=(q->vct&&left>=5?2:3);c--){
  int start=n;
  for(int j=0;j<q->len[c];j++){
   Line *l=line5+q->live[c][j];
   for(int k=0;k<5;k++){
    int m=l->cell[k];if(q->board[m]||seen_here[m]||(block>=0&&m!=block))continue;
    seen_here[m]=1;moves[n++]=m;
   }
  }
  /* Stable ordering makes each bounded result reproducible. */
  for(int j=start+1;j<n;j++){
   int x=moves[j],k=j;while(k>start&&(score[moves[k-1]]<score[x]||(score[moves[k-1]]==score[x]&&moves[k-1]>x))){moves[k]=moves[k-1];k--;}moves[k]=x;
  }
  for(int j=start;j<n;j++){
   int m=moves[j];change(q,m,1);int d=defend(q,left-1,m);change(q,m,-1);
   if(d>=0){if(chosen)*chosen=m;return d+1;}
   if(q->cut)return -1;
  }
 }return -1;
}
enum {UNKNOWN,WIN,FAIL,LIMIT};
typedef struct{U result,b,depth,mode;} Task;
typedef struct{Task move[N];int count[4],status,depth;Q work;} Result;
static Result *result;
static volatile LONG next_index=-1;
static int focus;
static int vcf=256,vct=4096,threads=10;
static Task solve(Search *q,int w,int left,Q *work){
 Task x={UNKNOWN,NONE,0,0};change(q,w,6);
 if(q->len[30]||left<1)x.result=FAIL;
 else for(int mode=0;mode<2;mode++){
  int lim=mode?vct:vcf;if(!lim)continue;
  q->used=q->cut=0;q->left=lim;q->vct=mode;
  int b=-1,d=attack(q,left,&b);*work+=q->used;
  if(d>=0){CHECK(d<=left&&b>=0&&b<N&&!q->board[b]);x=(Task){WIN,b,d,mode};break;}
  if(q->cut)x.result=LIMIT;
 }
 change(q,w,-6);return x;
}
static unsigned __stdcall worker(void *arg){
 (void)arg;Search *q=calloc(1,sizeof *q);CHECK(q);
 for(;;){
  int i=InterlockedIncrement(&next_index);if(i>=pack.ns)break;
  State *s=pack.s+i;Result *r=result+i;
  if(s->win)continue;
  setup(q,&s->board);
  for(int w=0;w<N;w++)if(free_at(&s->board,w)&&!at(&pack,s,w)){
   if(focus&&free_at(&s->tags,w))continue;
   Task x=solve(q,w,32-s->ply,&r->work);r->move[w]=x;r->count[x.result]++;
   if(x.depth+1>r->depth)r->depth=x.depth+1;
  }
 }free(q);return 0;
}
static const char *status_name[]={"UNKNOWN","PROVEN","REFUTED","LIMIT"};
static void report(int root){
 FILE *f=openfile(PACK "_search.csv","wb"),*k=openfile(PACK "_search_moves.csv","wb");
 fprintf(f,"id,ply,subtree,proven_max_total,frontier_proven,unknown,limit,refuted,attack_nodes\n");
 fprintf(k,"id,white,black,method,plies_after_white\n");
 int count[4]={0},leaf=0,won=0,unfold[4]={0},by[2]={0},allwon=0;Q work=0;
 for(int i=0;i<pack.ns;i++){
  State *s=pack.s+i;Result *r=result+i;work+=r->work;
  for(int j=0;j<4;j++)count[j]+=r->count[j];
  r->status=r->count[FAIL]?FAIL:(r->count[UNKNOWN]||r->count[LIMIT]?UNKNOWN:WIN);
  for(int j=0;j<s->n;j++){
   Edge x=pack.e[s->first+j];CHECK(x.child<i);
   Result *child=result+x.child;
   if(child->status==FAIL)r->status=FAIL;
   else if(child->status!=WIN&&r->status!=FAIL)r->status=UNKNOWN;
   if(2+child->depth>r->depth)r->depth=2+child->depth;
  }
  if(wleaf_node(s)){leaf++;won+=r->status==WIN;}
  if(r->status==WIN)CHECK(s->ply+r->depth<=33);
  fprintf(f,"%d,%d,%s,%d,%d,%d,%d,%d,%llu\n",i,s->ply,status_name[r->status],r->status==WIN?s->ply+r->depth:0,r->count[WIN],r->count[0],r->count[LIMIT],r->count[FAIL],(unsigned long long)r->work);
  for(int w=0;w<N;w++)if(!s->win&&free_at(&s->board,w)&&!at(&pack,s,w)){
   Task x=r->move[w];if(x.result==WIN)by[x.mode]++;
   fprintf(k,"%d,%s,%s,%s,%d\n",i,coord[w],co(x.b),x.result==WIN?(x.mode?"VCT":"VCF"):status_name[x.result],x.depth);
  }
 }done(f);done(k);
 FILE *map=openfile(PACK "_map.csv","rb");char buf[160];CHECK(fgets(buf,sizeof buf,map));
 FILE *a=openfile(BASE "_search.csv","wb");fprintf(a,"id,packed_id,subtree,proven_max_total,book_leaf\n");
 int ltotal=0,lwin=0,internal=0,iwon=0,recorded=0,rwon=0;
 FILE *gaps=openfile(BASE "_gaps_search.csv","wb");
 fprintf(gaps,"parent,white,kind,method,black,plies_after_white\n");
 for(int j=0;j<base.ns;j++){
  int id,p,t;CHECK(fgets(buf,sizeof buf,map)&&sscanf(buf,"%d,%d,%d",&id,&p,&t)==3&&id==j&&p>=0&&p<pack.ns&&t>=0&&t<8);
  Board d=turn(&base.s[j].board,t);CHECK(same(&d,&pack.s[p].board));
  Result *r=result+p;for(int h=0;h<4;h++)unfold[h]+=r->count[h];
  State *s=base.s+j;
  for(int w=0;w<N&&!s->win;w++)if(free_at(&s->board,w)&&!at(&base,s,w)){
   Task x=r->move[rot[t][w]];
   int l=has(&s->tags,0,w),outside=has(&s->tags,1,w);
   if(l){ltotal++;lwin+=x.result==WIN;}
   if(outside){recorded++;rwon+=x.result==WIN;}
   if(!wleaf_node(s)&&!l){internal++;iwon+=x.result==WIN;}
   if(l||outside)fprintf(gaps,"%d,%s,%s,%s,%s,%d\n",j,co(w),l?"L_LEAF":"OUTSIDE",x.result==WIN?(x.mode?"VCT":"VCF"):status_name[x.result],x.b==NONE?"":co(rot[inv[t]][x.b]),x.depth);
  }
  allwon+=wleaf_node(base.s+j)&&r->status==WIN;
  fprintf(a,"%d,%d,%s,%d,%d\n",j,p,status_name[r->status],r->status==WIN?base.s[j].ply+r->depth:0,wleaf_node(base.s+j));
 }done(map);done(a);done(gaps);
 CHECK(unfold[WIN]+unfold[FAIL]+unfold[UNKNOWN]+unfold[LIMIT]==tasks);
 FILE *out=openfile(PACK "_search.txt","wb");
 fprintf(out,"root=%s\nroot_id=%d\nvcf_limit=%d\nvct_limit=%d\nattack_nodes=%llu\npacked_leaves=%d\npacked_leaves_proven=%d\npacked_vcf=%d\npacked_vct=%d\npacked_unknown=%d\npacked_limit=%d\npacked_refuted=%d\nbase_leaves=%d\nbase_leaves_proven=%d\nbase_tasks=%d\nbase_proven=%d\nbase_unknown=%d\nbase_limit=%d\nbase_refuted=%d\n",status_name[result[root].status],root,vcf,vct,(unsigned long long)work,leaf,won,by[0],by[1],count[UNKNOWN],count[LIMIT],count[FAIL],leaves,allwon,tasks,unfold[WIN],unfold[UNKNOWN],unfold[LIMIT],unfold[FAIL]);
 fprintf(out,"base_L_leaves=%d\nbase_L_leaves_proven=%d\nrecorded_outside=%d\nrecorded_outside_proven=%d\ninternal_gaps=%d\ninternal_gaps_proven=%d\n",ltotal,lwin,recorded,rwon,internal,iwon);done(out);
 printf("root=%s base_leaves_proven=%d/%d tasks_proven=%d/%d\n",status_name[result[root].status],allwon,leaves,unfold[WIN],tasks);
}
static void selftest(void){
 Search q;Q work=0;Board b={0};
 for(int i=0;i<3;i++)put(&b,0,111+i);
 setup(&q,&b);Task x=solve(&q,0,3,&work);CHECK(x.result==WIN&&x.depth==3);
 CHECK(solve(&q,0,1,&work).result!=WIN);
 for(int i=1;i<=4;i++)put(&b,1,i);
 setup(&q,&b);CHECK(solve(&q,0,5,&work).result==FAIL);
 Board c={0};put(&c,0,0);put(&c,0,1);put(&c,0,2);put(&c,0,3);
 setup(&q,&c);x=solve(&q,6,1,&work);CHECK(x.result==WIN&&x.b==4);
 CHECK(!q.len[30]&&!q.len[5]);
 Board cross={0};put(&cross,0,111);put(&cross,0,113);put(&cross,0,97);put(&cross,0,127);
 vcf=64;vct=5000;setup(&q,&cross);x=solve(&q,0,5,&work);
 CHECK(x.result==WIN&&x.mode==1&&x.b==112&&x.depth==5);
 puts("threat tests passed");
}
static int report_gaps(void){
 FILE *f=openfile(BASE "_gaps_deep.csv","wb"),*mp=openfile(PACK "_map.csv","rb");
 char buf[128];CHECK(fgets(buf,sizeof buf,mp));
 fprintf(f,"parent,white,kind,method,black,plies_after_white\n");
 int n[2]={0},won[2]={0};
 for(int i=0;i<base.ns;i++){
  int id,p,t;CHECK(fgets(buf,sizeof buf,mp)&&sscanf(buf,"%d,%d,%d",&id,&p,&t)==3&&id==i&&p>=0&&p<pack.ns&&t>=0&&t<8);
  State *s=base.s+i;Board d=turn(&s->board,t);CHECK(same(&d,&pack.s[p].board));
  for(int w=0;w<N;w++)if(!free_at(&s->tags,w)){
   int a=has(&s->tags,1,w);Task x=result[p].move[rot[t][w]];
   n[a]++;won[a]+=x.result==WIN;
   fprintf(f,"%d,%s,%s,%s,%s,%d\n",i,co(w),a?"OUTSIDE":"L_LEAF",x.result==WIN?(x.mode?"VCT":"VCF"):status_name[x.result],x.b==NONE?"":co(rot[inv[t]][x.b]),x.depth);
  }
 }
 done(mp);done(f);
 FILE *out=openfile(BASE "_gaps_deep.txt","wb");
 fprintf(out,"vcf_limit=%d\nvct_limit=%d\nL_leaf=%d\nL_proven=%d\noutside=%d\noutside_proven=%d\n",vcf,vct,n[0],won[0],n[1],won[1]);done(out);
 printf("L proven %d/%d; outside %d/%d\n",won[0],n[0],won[1],n[1]);
 return (won[0]==n[0]&&won[1]==n[1])?0:3;
}
static int search_main(int argc,char **argv){
 init_lines();
 if(argc==2&&!strcmp(argv[1],"test")){selftest();return 0;}
 if(argc>=4&&!strcmp(argv[1],"probe")){
  int id=atoi(argv[2]);int a=read_graph(&base,BASE);CHECK(a==0&&id>=0&&id<base.ns);
  State *s=base.s+id;Search q;setup(&q,&s->board);CHECK(!s->win);
  if(argc>=5)vcf=atoi(argv[4]);
  if(argc>=6)vct=atoi(argv[5]);
  CHECK(vcf>=0&&vct>=0&&(vcf||vct));
  int n=0,unsolved=0;Q work=0;
  for(int w=0;w<N;w++)if(free_at(&s->board,w)&&(!strcmp(argv[3],"all")||!strcmp(argv[3],coord[w]))){
   n++;Edge *e=at(&base,s,w);
   if(e){printf("%s -> %s book child=%d (requires subtree proof)\n",coord[w],coord[e->b],e->child);continue;}
   Task x=solve(&q,w,32-s->ply,&work);
   printf("%s -> %s %s depth=%d\n",coord[w],co(x.b),x.result==WIN?(x.mode?"VCT":"VCF"):status_name[x.result],x.depth);
   if(x.result!=WIN)unsolved++;
  }CHECK(n);printf("nodes=%llu unresolved_frontier=%d\n",(unsigned long long)work,unsolved);return unsolved?3:0;
 }
 focus=argc>=2&&!strcmp(argv[1],"gaps");
 if(!focus&&(argc<2||strcmp(argv[1],"search"))){puts("vct gaps [vcf_nodes vct_nodes threads] | audit | test | probe base_id white_or_all [vcf_nodes vct_nodes] | search [vcf_nodes vct_nodes threads]");return 2;}
 if(argc>2)vcf=atoi(argv[2]);
 if(argc>3)vct=atoi(argv[3]);
 if(argc>4)threads=atoi(argv[4]);
 CHECK(vcf>=0&&vct>=0&&(vcf||vct)&&threads>=1&&threads<=32);
 int root=verify(0);result=calloc(pack.ns,sizeof *result);CHECK(result);
 HANDLE th[32];
 for(int j=0;j<threads;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,worker,NULL,0,NULL);CHECK(th[j]);}
 CHECK(WaitForMultipleObjects(threads,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 for(int j=0;j<threads;j++)CloseHandle(th[j]);
 if(focus)return report_gaps();
 report(root);return result[root].status==WIN?0:3;
}

