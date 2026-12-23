#include "timed.h"
#include "../v84/cores.h"

#include "engine.h"

#undef IN
#define IN "map/v90/variant/"
#undef OUT
#define OUT "map/v91/"
#define COUNT 315466
typedef struct {Board board; int layer,id,ply,cap,valid;} Parent;
typedef struct {Board board; int layer,id,w,m,ply,cap,frame,refs;} Target;
typedef struct {int move,total,kind,work,tree,us,stop;} Answer;
static Parent parents[3][130000];
static Target targets[COUNT];
static Answer answers[COUNT];
static U rootVerified[COUNT],alreadyExpanded[COUNT];
static volatile LONG cursor,completed,solved,expanded,unresolved;
static int count,first,last,mode;
static DWORD_PTR masks[64];static int cpuN,fastN;
static HANDLE jobGroup;
static Engine activeEngines[56];
static int workerCount;
static int tree_size(Trace *tr,int head){int n=0;for(int k=head;k;k=tr->v[k].next)n+=1+tree_size(tr,tr->v[k].child);return n;}
static int elapsed_us(long long start){return (int)((ticks()-start)*1000000/hz);}
static int stones(Board b){int n=0;for(int j=0;j<2;j++)for(int k=0;k<4;k++)n+=__builtin_popcountll(b.a[j][k]);return n;}
static void load_targets(void){
 char line[1024],*v[24];FILE *f=openfile(IN "positions.csv","r");CHECK(fgets(line,sizeof line,f));
 int pn=0;while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==8);int a=atoi(v[0]),i=atoi(v[1]);CHECK(a>=0&&a<3&&i>=0&&i<130000);
  Parent *p=&parents[a][i];CHECK(!p->valid);p->valid=1;p->layer=a;p->id=i;p->ply=atoi(v[2]);p->cap=atoi(v[3]);
  for(int c=0;c<2;c++){const char *s=v[5+c];while(*s){int m=token76(&s);CHECK(free_at(&p->board,m));put(&p->board,c,m);CHECK(!five(&p->board,c,m));}}
  CHECK(stones(p->board)==p->ply);pn++;
 }done(f);CHECK(pn==143079);
 FILE *old=openfile(OUT "old_targets.csv","r");
 f=openfile(IN "fresh_pending.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==14);if(atoi(v[8])!=4)continue;
  int a=atoi(v[0]),i=atoi(v[1]),w=point(v[2]),m=point(v[3]),cap=atoi(v[4]),ply=0,frame=0,refs=atoi(v[9]);
  CHECK(a>=0&&a<3&&i>=0&&w<N&&m<N&&count<COUNT&&atoi(v[6])<=cap);
  Board b={0};
  if(a==2){
   CHECK(i<130000);Parent *p=&parents[a][i];CHECK(p->valid&&cap<=p->cap&&cap>=p->ply+4);
   b=p->board;CHECK(free_at(&b,w));put(&b,1,w);CHECK(!five(&b,1,w)&&free_at(&b,m));put(&b,0,m);CHECK(!five(&b,0,m));ply=p->ply+2;
   Board can;frame=canonical84(b,&can);b=can;
  }else{
   char orig[256],*r[24];CHECK(fgets(orig,sizeof orig,old));orig[strcspn(orig,"\r\n")]=0;
   CHECK(fields76(orig,r)==5&&atoi(r[0])==a&&atoi(r[1])==i);ply=atoi(r[2]);
   for(int c=0;c<2;c++){const char *s=r[3+c];while(*s){int x=token76(&s);CHECK(free_at(&b,x));put(&b,c,x);CHECK(!five(&b,c,x));}}
  }
  CHECK(stones(b)==ply&&ply<cap&&ply%2);
  Target *t=targets+count++;t->board=b;t->frame=frame;t->layer=a;t->id=i;t->w=w;t->m=m;t->ply=ply;t->cap=cap;t->refs=refs;
 }done(f);CHECK(!fgets(line,sizeof line,old));done(old);CHECK(count==COUNT);printf("loaded %d parents, %d Rapfi-only targets\n",pn,count);
}
/* The old search supplies a fast pass witness. If it fails, try all real
   replies, prioritizing counter threats and points disrupting black threats.
   Successful explicit proofs use the original independent geometric replay. */
static int explicit_vct(Search *q,const Board *b,int ply,int cap){
 setup(q,b);q->vct=1;q->used=q->cut=0;q->left=100000000;
 if(q->len[30]||q->len[24]||cap-ply<2)return 0;
 int scores[N]={0},moves[N],cnt=0;Set s={{0}};
 holes(q,18,&s);int m;while((m=pop(&s))>=0)scores[m]+=100000;
 for(int c=2;c<=4;c++)for(int i=0;i<q->len[c];i++){U *a=gap(q,c,i);for(int j=0;j<5-c;j++)scores[a[j]]+=c==4?10000:c==3?100:10;}
 for(int j=0;j<N;j++)if(free_at(b,j))moves[cnt++]=j;
 int head=0,worst=0;
 for(int i=0;i<cnt;i++){
  int j=i;for(int k=i+1;k<cnt;k++)if(scores[moves[k]]>scores[moves[j]])j=k;
  m=moves[j];moves[j]=moves[i];moves[i]=m;
  change(q,m,6);int d=black(q,cap-ply-1,NULL);change(q,m,-6);
  if(d<0)return 0;
  head=link_step(&q->tr,m,q->tr.last,head);if(worst<d+1)worst=d+1;
  if(ticks()>=q->deadline)return 0;
 }
 q->tr.last=head;CHECK(worst&&worst<=cap-ply&&replay_win(&q->tr,b,1,1,worst));return ply+worst;
}
static Answer solve91(Search *q,Board b,int ply,int cap,int explicit){
 long long start=ticks();q->quick=explicit?2:0;q->deadline=start+hz/10-hz/1000;
 Answer a={0};a.move=NONE;setup(q,&b);CHECK(!q->len[30]);
 if(q->len[5]){a.total=ply;a.kind=1;a.tree=1;}
 else{
  a.total=prove(q,&b,ply,cap,100000000,NULL);a.work=q->used;
  if(a.total)a.kind=q->vct?3:2;
  if(!a.total&&explicit&&elapsed_us(start)<75000){a.total=explicit_vct(q,&b,ply,cap);a.work+=q->used;if(a.total)a.kind=3;}
  if(a.total)a.tree=1+tree_size(&q->tr,q->tr.last);
 }
 a.us=elapsed_us(start);if(a.us>100000){a.total=a.kind=a.tree=0;a.stop=1;}else if(!a.total&&q->cut)a.stop=1;
 if(a.total)CHECK(a.total<=cap&&a.total%2&&a.total>=ply);return a;
}
static void cert(FILE *proof,int id,int w,Answer a,Trace *tr,Board b,int ply){
 if(a.kind<2||a.kind>3)return;CHECK(replay_win(tr,&b,1,a.kind-2,a.total-ply));
 CHECK(fwrite(&id,4,1,proof)==1);put83(proof,w);put83(proof,a.kind);put83(proof,a.total);encode83(proof,tr,tr->last);
}
static void load_root_results(void){
 char file[128],line[512],*v[24];U *seen=calloc(COUNT,1);CHECK(seen);int rows=0,wins=0;
 for(int worker=0;worker<20;worker++){
  snprintf(file,sizeof file,OUT "root_0_%02d.csv",worker);FILE *f=openfile(file,"r");
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==12);int id=atoi(v[0]);CHECK(id>=0&&id<COUNT&&!seen[id]++);Target *t=targets+id;
   CHECK(atoi(v[1])==t->layer&&atoi(v[2])==t->id&&point(v[3])==t->w&&point(v[4])==t->m&&atoi(v[5])==t->frame&&atoi(v[6])==t->cap);
   answers[id].kind=atoi(v[7]);answers[id].total=atoi(v[8]);answers[id].us=atoi(v[9]);answers[id].tree=atoi(v[11]);rows++;
  }done(f);
  snprintf(file,sizeof file,OUT "root_0_%02d.proof",worker);f=openfile(file,"rb");Trace tr={0};tr.active=1;int id;
  while(fread(&id,4,1,f)==1){
   CHECK(id>=0&&id<COUNT&&seen[id]&&!rootVerified[id]);Target *t=targets+id;int w=get83(f),kind=get83(f),d=get83(f);
   CHECK(w==NONE&&(kind==2||kind==3)&&d<=t->cap&&d==answers[id].total&&kind==answers[id].kind&&answers[id].us<=100000);
   tr.n=0;tr.last=decode83(f,&tr,d-t->ply,1);CHECK(1+tree_size(&tr,tr.last)==answers[id].tree&&replay_win(&tr,&t->board,1,kind-2,d-t->ply));rootVerified[id]=1;wins++;
  }CHECK(feof(f));done(f);free(tr.v);
 }
 CHECK(rows==COUNT);for(int j=0;j<COUNT;j++)CHECK(rootVerified[j]==!!answers[j].total);free(seen);printf("root certificates independently replayed=%d\n",wins);
}
static volatile LONG checkedIds[COUNT],nextFile;
static int fileCount;
typedef struct {long long local,rap,missing,def,rows,full;} Validation;
static Validation totals[20];
static void start_cpu(void);
static unsigned __stdcall validate_files(void *arg){
 long long local=0,rap=0,missing=0,def=0,rows=0,full=0;
 char name[128],line[65536],*v[24];
 for(;;){
  int k=InterlockedIncrement(&nextFile);
  if(k>=fileCount)break;
  snprintf(name,sizeof name,OUT "expand_%d_%02d.csv",first,k);FILE *f=openfile(name,"r");
  snprintf(name,sizeof name,OUT "expand_%d_%02d.proof",first,k);FILE *pf=openfile(name,"rb");
  snprintf(name,sizeof name,OUT "rapfi_%d_%02d.csv",first,k);FILE *lf=openfile(name,"r");Trace tr={0};tr.active=1;
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==14);int id=atoi(v[0]);CHECK(id>=first&&id<last&&InterlockedExchange(&checkedIds[id],1)==0&&!rootVerified[id]);Target *t=targets+id;
   CHECK(atoi(v[1])==t->layer&&atoi(v[2])==t->id&&point(v[3])==t->w&&point(v[4])==t->m&&atoi(v[5])==t->frame&&atoi(v[6])==t->ply&&atoi(v[7])==t->cap);
   int defaultMove=atoi(v[8]),good=0,hybrid=0,miss=0,max=0;U white[N]={0};char *s=v[13];
   while(*s&&*s!='\r'&&*s!='\n'){
    int w,m,d,kind,us,work,tree,n=0;CHECK(sscanf(s,"%d:%d:%d:%d:%d:%d:%d%n",&w,&m,&d,&kind,&us,&work,&tree,&n)==7&&n>0);s+=n;if(*s==' ')s++;
    CHECK(w>=0&&w<N&&free_at(&t->board,w)&&!white[w]++);Board b=t->board;put(&b,1,w);
    if(!kind){CHECK(!d);miss++;continue;}
    CHECK(!five(&b,1,w)&&m>=0&&m<N&&free_at(&b,m)&&d>=t->ply+2&&d<=t->cap&&(d&1));put(&b,0,m);
    CHECK(!!five(&b,0,m)==(d==t->ply+2));if(m==defaultMove)def++;if(d>max)max=d;
    if(kind==4){
     int ok=0;char rec[1024],*r[24];while(fgets(rec,sizeof rec,lf)){
      CHECK(fields76(rec,r)==11);int job=atoi(r[0]);CHECK(job<=id*N+w);
      if(job!=id*N+w||atoi(r[1])!=m||atoi(r[6])!=d)continue;
      CHECK(atoi(r[2])==t->ply+2&&atoi(r[3])==t->cap&&r[5][0]=='-'&&r[5][1]=='M'&&atoi(r[5]+2)==d-t->ply-2&&atoi(r[7])==atoi(r[8]));ok=1;break;
     }CHECK(ok);hybrid++;
    }else{
     CHECK(kind>=1&&kind<=3&&us<=100000);good++;
     if(kind>=2){int certId;CHECK(fread(&certId,4,1,pf)==1&&certId==id&&get83(pf)==w&&get83(pf)==kind&&get83(pf)==d);tr.n=0;tr.last=decode83(pf,&tr,d-t->ply-2,1);CHECK(tree==1+tree_size(&tr,tr.last)&&replay_win(&tr,&b,1,kind-2,d-t->ply-2));}
    }
   }
   for(int w=0;w<N;w++)CHECK(white[w]==free_at(&t->board,w));CHECK(good==atoi(v[9])&&hybrid==atoi(v[10])&&miss==atoi(v[11])&&max==atoi(v[12]));
   local+=good;rap+=hybrid;missing+=miss;rows++;if(!miss)full++;
  }
  CHECK(fgetc(pf)==EOF);done(pf);done(f);done(lf);free(tr.v);
 }
 totals[(int)(intptr_t)arg]=(Validation){local,rap,missing,def,rows,full};
 return 0;
}
static void check_expansion(int workers){
 fileCount=workers;nextFile=-1;
 int n=smaller(cpuN,20);
 HANDLE handles[20];
 for(int i=0;i<n;i++){
  handles[i]=(HANDLE)_beginthreadex(NULL,0,validate_files,(void*)(intptr_t)i,CREATE_SUSPENDED,NULL);
  CHECK(handles[i]&&SetThreadAffinityMask(handles[i],masks[i]));
  CHECK(ResumeThread(handles[i])!=(DWORD)-1);
 }
 CHECK(WaitForMultipleObjects(n,handles,TRUE,INFINITE)==WAIT_OBJECT_0);
 Validation all={0};
 for(int i=0;i<n;i++){
  CloseHandle(handles[i]);
  all.local+=totals[i].local;all.rap+=totals[i].rap;
  all.missing+=totals[i].missing;all.def+=totals[i].def;
  all.rows+=totals[i].rows;all.full+=totals[i].full;
 }
 for(int i=first;i<last;i++)CHECK(checkedIds[i]+rootVerified[i]==1);
 printf("parallel replay threads=%d rows=%lld full=%lld local=%lld Rapfi=%lld missing=%lld default=%lld\n",n,all.rows,all.full,all.local,all.rap,all.missing,all.def);
}
static void start_cpu(void){
 DWORD_PTR allowed,system;CHECK(GetProcessAffinityMask(GetCurrentProcess(),&allowed,&system));DWORD_PTR fast=preferred84(GetCurrentProcess());
 if(!fast)fast=allowed;
 for(int pass=0;pass<2;pass++)for(int i=0;i<8*sizeof(DWORD_PTR);i++)if((pass?allowed&~fast:fast)&((DWORD_PTR)1<<i))masks[cpuN++]=(DWORD_PTR)1<<i;
 fastN=__builtin_popcountll(fast);printf("P=%d logical, E=%d logical mask=%llx\n",fastN,cpuN-fastN,(unsigned long long)fast);
}
static DWORD_PTR worker_mask(int worker){
 int efficiency=workerCount>fastN?workerCount-fastN:0;
 if(efficiency>cpuN-fastN)efficiency=cpuN-fastN;
 int performance=workerCount-efficiency;
 return worker<performance?masks[worker%fastN]:masks[fastN+worker-performance];
}
static int use_engine(Engine *e,Search *q,Board b,int ply,int cap,int id,int *reply,FILE *log,Answer *a){
 const int budgets[]={750,4700,25500,132000,660000,3200000};
 for(int r=0;r<(int)(sizeof budgets/sizeof *budgets);r++){
  int budget=budgets[r],m=NONE;fprintf(e->in,"INFO max_node %d\nINFO time_left 50000000\n",budget);CHECK(!fflush(e->in));
  ask84(e,id,b,ply,NONE,cap,budget,&m,log);CHECK(m<N&&free_at(&b,m));Board c=b;put(&c,0,m);
  *a=solve91(q,c,ply+1,cap,1);a->move=m;if(a->total){*reply=m;return 1;}
  int d=ask84(e,id,b,ply,m,cap,budget,NULL,log);
  if(d){a->total=d;a->kind=4;*reply=m;return 1;}
 }
 return 0;
}
static Answer choose(Search *q,Engine *e,Board b,int ply,int cap,int id,int preferred,const int *freq,FILE *log){
 Answer a={0};a.move=NONE;
 U tried[N]={0};
 if(preferred<N&&free_at(&b,preferred)){
  Board c=b;put(&c,0,preferred);tried[preferred]=1;a=solve91(q,c,ply+1,cap,0);a.move=preferred;if(a.total)return a;
 }
 /* Frequently successful black replies are useful hints on other real white
    boards. Every candidate is searched on the actual board independently. */
 for(int j=0;j<3;j++){
  int best=NONE;for(int m=0;m<N;m++)if(!tried[m]&&freq[m]&&free_at(&b,m)&&(best==NONE||freq[m]>freq[best]))best=m;
  if(best==NONE)break;tried[best]=1;Board c=b;put(&c,0,best);a=solve91(q,c,ply+1,cap,0);a.move=best;if(a.total)return a;
 }
 long long start=ticks();q->quick=2;q->deadline=start+hz/10-hz/1000;int m=NONE,d=prove(q,&b,ply,cap,100000000,&m);
 if(d&&m<N){Board c=b;put(&c,0,m);a=(Answer){m,d,q->vct?3:2,q->used,1+tree_size(&q->tr,q->tr.last),elapsed_us(start),0};
  if(five(&c,0,m)){a.kind=1;a.tree=1;}if(a.us<=100000)return a;}
 int reply=NONE;use_engine(e,q,b,ply,cap,id,&reply,log,&a);return a;
}
static void expand_target(int id,Search *q,Engine *e,FILE *csv,FILE *proof,FILE *log){
 Target *t=targets+id;int freq[N]={0},preferred=NONE,missing=0,local=0,rapfi=0,max=0;
 /* Each record uses the canonical parent coordinates. All real white
    moves are covered exactly once; a failing defense prevents promotion. */
 Answer children[N]={{0}};q->deadline=ticks()+hz/20;int hint=NONE;
 if(prove(q,&t->board,t->ply+1,t->cap,100000,&hint))preferred=hint;
 for(int w=0;w<N;w++)if(free_at(&t->board,w)){
  Board b=t->board;put(&b,1,w);Answer a={0};a.move=NONE;
  if(!five(&b,1,w))a=choose(q,e,b,t->ply+1,t->cap,id*N+w,preferred,freq,log);
  if(a.total){CHECK(a.move<N&&free_at(&b,a.move));Board c=b;put(&c,0,a.move);CHECK(a.total<=t->cap&&a.total>=t->ply+2);cert(proof,id,w,a,&q->tr,c,t->ply+2);
   if(a.kind==4)rapfi++;else local++;if(a.total>max)max=a.total;
   freq[a.move]++;if(preferred==NONE||freq[a.move]>freq[preferred])preferred=a.move;
  }else missing++;
  children[w]=a;
 }
 fprintf(csv,"%d,%d,%d,%s,%s,%d,%d,%d,%d,%d,%d,%d,%d,",id,t->layer,t->id,coord[t->w],coord[t->m],t->frame,t->ply,t->cap,preferred,local,rapfi,missing,max);
 for(int w=0;w<N;w++)if(free_at(&t->board,w)){Answer a=children[w];fprintf(csv,"%d:%d:%d:%d:%d:%d:%d ",w,a.move,a.total,a.kind,a.us,a.work,a.tree);}fputc('\n',csv);CHECK(!fflush(csv)&&!fflush(proof)&&!fflush(log));
 if(!missing)InterlockedIncrement(&expanded);else InterlockedIncrement(&unresolved);
}
static unsigned __stdcall worker(void *arg){
 int worker=(int)(intptr_t)arg;Search *q=workspace();Engine *e=activeEngines+worker;char name[128];
 snprintf(name,sizeof name,OUT "%s_%d_%02d.csv",mode==2?"expand":mode==1?"root":"baseline",first,worker);FILE *csv=openfile(name,"wb");
 snprintf(name,sizeof name,OUT "%s_%d_%02d.proof",mode==2?"expand":mode==1?"root":"baseline",first,worker);FILE *proof=openfile(name,"wb");
 FILE *log=NULL;if(mode==2){snprintf(name,sizeof name,OUT "rapfi_%d_%02d.csv",first,worker);log=openfile(name,"wb");launch(e);CHECK(SetProcessAffinityMask(e->process,worker_mask(worker)));}
 for(;;){int id=InterlockedIncrement(&cursor);if(id>=last)break;Target *t=targets+id;

  if(mode==2){if(rootVerified[id])InterlockedIncrement(&solved);else expand_target(id,q,e,csv,proof,log);}
  else {Answer a=solve91(q,t->board,t->ply,t->cap,mode==1);answers[id]=a;cert(proof,id,NONE,a,&q->tr,t->board,t->ply);
   fprintf(csv,"%d,%d,%d,%s,%s,%d,%d,%d,%d,%d,%d,%d\n",id,t->layer,t->id,coord[t->w],coord[t->m],t->frame,t->cap,a.kind,a.total,a.us,a.work,a.tree);if(a.total)InterlockedIncrement(&solved);
  }
  LONG n=InterlockedIncrement(&completed);if(!(n%100))printf("done=%ld/%d root=%ld expanded=%ld missing=%ld queries=%ld\n",n,last-first,solved,expanded,unresolved,queries90);
 }
 if(log){fputs("END\n",e->in);fflush(e->in);fclose(e->in);fclose(e->out);CloseHandle(e->process);done(log);}done(csv);done(proof);release(q);return 0;
}
int main(int argc,char **argv){
 CHECK(argc==5);mode=atoi(argv[1]);first=atoi(argv[2]);last=atoi(argv[3]);int workers=atoi(argv[4]);CHECK(mode>=0&&mode<=3&&first>=0&&last<=COUNT&&last>first&&workers>0&&workers<=56);
 setbuf(stdout,NULL);timeBeginPeriod(1);LARGE_INTEGER f;CHECK(QueryPerformanceFrequency(&f));hz=f.QuadPart;init();init_lines();load_targets();start_cpu();
 if(mode==3){load_root_results();check_expansion(workers);return 0;}
 if(mode==2){load_root_results();group=jobGroup=CreateJobObjectA(NULL,NULL);CHECK(group);JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));}
 cursor=first-1;vcf_limit=14000;HANDLE th[56];long long start=ticks();if(mode!=2&&workers>cpuN)workers=cpuN;workerCount=workers;
 printf("workers=%d on %d performance and %d efficiency logical CPUs\n",workers,fastN,cpuN-fastN);
 for(int i=0;i<workers;i++){th[i]=(HANDLE)_beginthreadex(NULL,0,worker,(void*)(intptr_t)i,CREATE_SUSPENDED,NULL);CHECK(th[i]);CHECK(SetThreadAffinityMask(th[i],worker_mask(i)));CHECK(ResumeThread(th[i])!=(DWORD)-1);}
 for(;;){DWORD code=WaitForMultipleObjects(workers,th,TRUE,mode==2?2:INFINITE);if(code==WAIT_OBJECT_0)break;CHECK(code==WAIT_TIMEOUT);if(mode==2)for(int j=0;j<workers;j++){Engine *e=activeEngines+j;if(InterlockedCompareExchange(&e->waiting,2,1)==2){DWORD n;CHECK(WriteFile(e->pipe,"ABOUT\n",6,&n,NULL));}}}for(int i=0;i<workers;i++)CloseHandle(th[i]);if(group)CloseHandle(group);
 printf("finished=%ld root=%ld expanded=%ld missing=%ld queries=%ld wall=%.3f\n",completed,solved,expanded,unresolved,queries90,(ticks()-start)/(double)hz);CHECK(completed==last-first);return 0;
}

