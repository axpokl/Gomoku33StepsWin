#include "../v89/graph.h"
#include "../v84/cores.h"
#undef CHECK
#define CHECK(c) do{if(!(c)){fprintf(stderr,"v90 check failed at %d: %s\n",__LINE__,#c);exit(2);}}while(0)
#define D90 "map/v90/"
#define TASK_HASH (1<<25)
/* Keep the worker pool on the detected performance and efficiency logical CPUs. */
static DWORD_PTR cpuMasks90[64];
static int cpuCount90,performanceCount90;
static void initCPU90(void){
 DWORD_PTR allowed=0,system=0,fast=preferred84(GetCurrentProcess());
 CHECK(GetProcessAffinityMask(GetCurrentProcess(),&allowed,&system));
 DWORD_PTR sets[2]={fast?fast:allowed,fast?allowed&~fast:0};
 cpuCount90=performanceCount90=0;
 for(int g=0;g<2;g++){
  for(int t=0;t<8*sizeof(DWORD_PTR);t++)if(sets[g]&((DWORD_PTR)1<<t))cpuMasks90[cpuCount90++]=(DWORD_PTR)1<<t;
  if(!g)performanceCount90=cpuCount90;
 }
 CHECK(cpuCount90>0);printf("CPU detected: performance mask=0x%llx P logical=%d all=%d\n",(unsigned long long)sets[0],performanceCount90,cpuCount90);
}
static void pool90(int nt,unsigned (__stdcall *fn)(void*)){
 initCPU90();if(nt>cpuCount90)nt=cpuCount90;CHECK(nt>0&&nt<=20);
 HANDLE th[20];cur=-1;finished=0;
 for(int j=0;j<nt;j++){
  th[j]=(HANDLE)_beginthreadex(NULL,0,fn,(void*)(intptr_t)j,CREATE_SUSPENDED,NULL);CHECK(th[j]);
  CHECK(SetThreadAffinityMask(th[j],cpuMasks90[j])!=0);CHECK(ResumeThread(th[j])!=(DWORD)-1);
 }
 printf("CPU pinned: %d on performance logical CPUs + %d on efficiency logical CPUs\n",smaller(nt,performanceCount90),nt>performanceCount90?nt-performanceCount90:0);
 CHECK(WaitForMultipleObjects(nt,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 for(int j=0;j<nt;j++)CloseHandle(th[j]);
}
static int efficiencyWorkers90(int threads){
 int e=cpuCount90-performanceCount90;
 return threads<=performanceCount90?0:smaller(e,threads-performanceCount90);
}
static DWORD_PTR workerMask90(int worker,int threads){
 int e=efficiencyWorkers90(threads),p=threads-e;
 return worker<p?cpuMasks90[worker%performanceCount90]:cpuMasks90[performanceCount90+worker-p];
}
static void pinEngine90(HANDLE process,int worker,int threads){
 CHECK(cpuCount90>0);DWORD_PTR mask=workerMask90(worker,threads),actual=0,system=0;
 CHECK(SetProcessAffinityMask(process,mask)&&GetProcessAffinityMask(process,&actual,&system)&&actual==mask);
}

#define TARGET_MAX 120000
#define TASK_SHARD 1000000
typedef struct {
 Board b;
 int source,representative,task[N];
 U cap,ply,def,sourceKind,tight,pathFrame;
 unsigned sourceUs;
 char path[192];
} Parent90;
typedef struct __attribute__((packed)) {
 Q hash;
 int parent;
 int next;
 U w,t,cap,lock,hint,oldTotal,protectedMove,oldSelected;
} Task90;
typedef struct __attribute__((packed)) {
 unsigned us,work,tree;
 int budget;
 U move,total,kind,how,stop,whiteLoss;
} Result90;
static Parent90 *pp90;
static Task90 *tt90;
static Result90 *rr90;
static int *slots90,*selected90;
static int np90,nt90,max90;
static long long white90,locked90,lockConflict90;
static volatile LONG complete90,queries90,failed90;
static void getPrevious(void){
 char file[128],line[512],*r[24];
 for(int first=1,shard=1;first<=njobs89;first+=SHARD,shard++){
  sprintf(file,DIR89 "leaves_%02d.csv",shard);
  FILE *f=openfile(file,"r");CHECK(fgets(line,sizeof line,f));
  int end=smaller(first+SHARD-1,njobs89);
  for(int j=first;j<=end;j++){
   int k=jobs89[j];GraphNode *n=nodes89+k;
   CHECK(fgets(line,sizeof line,f)&&split89(line,r)==17&&atoi(r[0])==k&&atoi(r[7])==n->required);
   n->kind=atoi(r[11]);n->total=atoi(r[12]);n->tree=atoi(r[13]);n->us=(unsigned)strtoul(r[14],NULL,10);n->work=atoi(r[15]);n->stopped=atoi(r[16]);
   CHECK(!n->kind||n->total&&n->total<=n->required&&n->us<=1000000);
  }
  CHECK(!fgets(line,sizeof line,f));done(f);
 }
}
static void select90(void){
 pp90=calloc(TARGET_MAX,sizeof(Parent90));selected90=calloc(n89+1,4);CHECK(pp90&&selected90);
 int slow=0,unknown=0,internal=0,terminalSlow=0;
 for(int j=1;j<=njobs89;j++){
  int k=jobs89[j];GraphNode *n=nodes89+k;
  if(n->kind&&n->us<=100000)continue;
  if(n->terminal){terminalSlow++;continue;}
  if(n->kind)slow++;else unknown++;
  CHECK(!n->terminal&&n->required>=n->ply+2&&np90+1<TARGET_MAX);
  Parent90 *p=pp90+(++np90);p->b=n->board;p->source=k;p->cap=n->required;p->ply=n->ply;p->def=NONE;
  p->representative=n->sample;
  GraphParent *rep=parents89+n->sample;int rt=inv[rep->pathView];
  CHECK(snprintf(p->path,sizeof p->path,"%s %s %s",rep->path,coord[rot[rt][n->w]],coord[rot[rt][n->b]])<(int)sizeof p->path);
  p->pathFrame=compose[n->view][rep->pathView];
  p->sourceKind=n->kind;p->sourceUs=n->us;p->tight=!!n->parent;
  selected90[k]=np90;white90+=N-p->ply;internal+=!!n->parent;
 }
 max90=(int)white90+1;CHECK(white90<30000000);
 printf("targets=%d missing=%d slow=%d tight=%d terminal_slow=%d white=%lld\n",np90,unknown,slow,internal,terminalSlow,white90);
}
static Q hash64(Board b){
 Q h=31;for(int c=0;c<2;c++)for(int j=0;j<4;j++)h=(h^b.a[c][j])*1099511628211ULL;
 return h^(h>>32);
}
static Board taskBoard(int k){
 Task90 *r=tt90+k;Board b=pp90[r->parent].b;put(&b,1,r->w);return turn(&b,r->t);
}
static int find90(const Board *b,int create,int p,int w,int t){
 Q f=hash64(*b);unsigned h=(unsigned)f&(TASK_HASH-1);
 for(int k=slots90[h];k;k=tt90[k].next){
  if(tt90[k].hash!=f)continue;Board z=taskBoard(k);if(same(&z,b))return k;
 }
 if(!create)return 0;
 CHECK(++nt90<max90);
 Task90 *r=tt90+nt90;r->hash=f;r->parent=p;r->w=w;r->t=t;r->next=slots90[h];r->cap=pp90[p].cap;r->lock=r->hint=NONE;slots90[h]=nt90;
 return nt90;
}
static Board appendWhite(const Board views[8],int w,int *out){
 Board best={0};int tbest=0;
 for(int t=0;t<8;t++){
  Board b=views[t];int v=rot[t][w];b.a[1][v>>6]|=(Q)1<<(v&63);
  if(!t||memcmp(&b,&best,sizeof b)<0){best=b;tbest=t;}
 }
 *out=tbest;return best;
}
static void enumerate90(void){
 tt90=calloc(max90,sizeof(Task90));slots90=calloc(TASK_HASH,4);CHECK(tt90&&slots90);
 for(int p=1;p<=np90;p++){
  Parent90 *a=pp90+p;Board views[8];for(int t=0;t<8;t++)views[t]=turn(&a->b,t);
  for(int w=0;w<N;w++)if(free_at(&a->b,w)){
   CHECK(!five(&a->b,1,w));int t,k;Board b=appendWhite(views,w,&t);k=find90(&b,1,p,w,t);
   Task90 *r=tt90+k;if(a->cap<r->cap)r->cap=a->cap;a->task[w]=(k<<3)|t;
  }
  if(!(p%10000))printf("enumerated %d unique=%d\n",p,nt90);
 }
 printf("tasks=%d\n",nt90);
}
static int equalMove(Board b,Board canonicalBoard,int from,int target){
 for(int t=0;t<8;t++){
  if(rot[t][from]!=target)continue;
  Board z=turn(&b,t);if(same(&z,&canonicalBoard))return t;
 }
 return -1;
}
static void lockOld(void){
 for(int i=0;i<p89;i++){
  GraphParent *p=parents89+i;Board views[8];for(int t=0;t<8;t++)views[t]=turn(&p->board,t);
  for(int w=0;w<N;w++)if(p->limit[w]){
   int t;Board b=appendWhite(views,w,&t);int k=find90(&b,0,0,0,0);if(!k)continue;
   Task90 *r=tt90+k;int m=rot[t][p->move[w]],d=p->limit[w];
   if(r->lock!=NONE&&r->lock!=m){
    Board z=p->board;put(&z,1,w);if(equalMove(z,b,p->move[w],r->lock)<0){lockConflict90++;continue;}m=r->lock;
   }
   if(r->lock==NONE)locked90++;
   if(nodes89[p->edges[w]].parent)r->protectedMove=1;
   if(selected90[p->edges[w]])r->oldSelected=1;
   r->lock=r->hint=m;
   /* Reuse the known earlier game result only when the node itself has
      the required total. A fresh local check is attempted below. */
   if(d<=r->cap&&(!r->oldTotal||r->oldTotal>d))r->oldTotal=d;
  }
 }
 printf("lock tasks=%lld inconsistent alternatives=%lld\n",locked90,lockConflict90);
}
static void build90(void){
 graph89();getPrevious();select90();enumerate90();lockOld();
 free(slots90);slots90=NULL;free(nodes89);nodes89=NULL;free(parents89);parents89=NULL;free(hash89);hash89=NULL;free(jobs89);jobs89=NULL;free(selected90);selected90=NULL;
 rr90=calloc(nt90+1,sizeof(Result90));CHECK(rr90);for(int k=1;k<=nt90;k++)if(tt90[k].oldTotal){rr90[k].move=tt90[k].lock;rr90[k].total=tt90[k].oldTotal;rr90[k].kind=4;rr90[k].how=1;}
}
static int tree90(Trace *t,int head){int n=0;for(int k=head;k;k=t->v[k].next)n+=1+tree90(t,t->v[k].child);return n;}
static long long micro90(long long start){return (ticks()-start)*1000000/hz;}
static void save90(const char *prefix){
 char path[128];int n=0;
 for(int first=1;first<=nt90;first+=TASK_SHARD){
  int size=smaller(TASK_SHARD,nt90-first+1);
  sprintf(path,D90 "%s_%02d.bin",prefix,++n);FILE *f=openfile(path,"wb");
  CHECK(fwrite(rr90+first,sizeof(Result90),size,f)==(size_t)size);done(f);
 }
}
static void load90(const char *prefix){
 char path[128];int n=0;
 for(int first=1;first<=nt90;first+=TASK_SHARD){
  int size=smaller(TASK_SHARD,nt90-first+1);
  sprintf(path,D90 "%s_%02d.bin",prefix,++n);FILE *f=openfile(path,"rb");
  CHECK(fread(rr90+first,sizeof(Result90),size,f)==(size_t)size&&fgetc(f)==EOF);done(f);
  for(int k=first;k<first+size;k++){
   Result90 *r=rr90+k;
   CHECK(!r->total||(r->move<N&&r->total<=tt90[k].cap&&(tt90[k].lock==NONE||r->move==tt90[k].lock)));
   if(r->kind<=3&&r->kind)CHECK(r->total&&r->us<=100000);
  }
 }
}
