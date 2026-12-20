#define __USE_MINGW_ANSI_STDIO 1
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <process.h>
#include "../v65/graph.h"
#include "../v65/plan.h"
#include "../v68/threat.h"
#define PLUS SAME "_plus2"
#define MAXP 8000
#define MAXE 400000
typedef struct {Board b;int id,raw,ply,first,num,pass,bound,limit,rm,rt;char status[16];} Parent;
typedef struct {int id,w,b,d,type,calls;} Job;
static Parent P[MAXP];
static Plan plan;
static Job J[MAXE];
static int nj,np;
static volatile LONG cur=-1,finished,successful;
static int point(const char *s){
 for(int i=0;i<N;i++)if(!strcmp(s,coord[i]))return i;
 return NONE;
}
static void load_inputs(void){
 init();init_lines();vct_limit=32000;restore(FAST);plan=read_plan(2);CHECK(plan.count<MAXP);
 FILE *f=openfile(SAME "_vct68_fast.csv","r"),*r=openfile(SAME "_rapfi.csv","r");
 char line[512];CHECK(fgets(line,sizeof line,f)&&fgets(line,sizeof line,r));
 for(int i=0;i<plan.count;i++){
  Place s=plan.p[i];Node *u=&db[s.source];Parent *p=&P[i];
  p->id=i;p->raw=u->raw;p->ply=u->ply;p->b=turn(&u->b,inv[s.view]);
  if(s.count)continue;
  int id,raw,ply,ok;
  CHECK(fgets(line,sizeof line,f)&&sscanf(line,"%d,%d,%d,B,%d,%15[^,],%*d,%d,%d",&id,&raw,&ply,&p->pass,p->status,&p->bound,&ok)==7);
  CHECK(i==id&&raw==p->raw&&ply==p->ply&&ok==(p->pass&&p->bound<=33));
  CHECK(fgets(line,sizeof line,r)&&sscanf(line,"%d,%d,%d,%*[^,],%*d,%d,",&id,&raw,&ply,&p->limit)==4);
  CHECK(i==id&&raw==p->raw&&ply==p->ply);
  p->rm=NONE;
  if(p->limit){
   char mv[12];CHECK(sscanf(line,"%*d,%*d,%*d,%*[^,],%*d,%*d,-M%*d,%11[^,],B,%*d,%d",&mv[0],&p->rt)==2);
   p->rm=point(mv);CHECK(p->rm<N&&free_at(&p->b,p->rm));
  }
  if(ok)continue;
  p->first=nj;np++;CHECK(p->ply+2<=33);
  for(int w=0;w<N;w++){
   if(has(&p->b,0,w)){CHECK(!five(&p->b,0,w));continue;}
   if(has(&p->b,1,w)){CHECK(!five(&p->b,1,w));continue;}
   CHECK(!five(&p->b,1,w)&&nj<MAXE);
   J[nj++]=(Job){i,w,NONE,0,0,0};p->num++;
  }
  CHECK(p->num==N-p->ply);
 }
 CHECK(feof(f)||fgetc(f)==EOF);CHECK(fgetc(r)==EOF);done(f);done(r);
 printf("Targets %d parents, %d legal white replies\n",np,nj);
}
static Board after_white(Job j){Board b=P[j.id].b;put(&b,1,j.w);return b;}
static int move1(Search *q,Result r){
 if(!won(r))return NONE;
 CHECK(q->tr.active&&q->tr.last&&r.depth);return q->tr.v[q->tr.last].move;
}
static void fastjob(Search *q,Job *j){
 Board b=after_white(*j);int ply=P[j->id].ply+1;
 Result r=evaluate_leaf(q,&b,ply,vcf_limit,vct_limit);
 j->b=move1(q,r);j->type=r.status;j->d=r.depth;j->calls=r.work;
 if(j->b<N){
  CHECK(free_at(&b,j->b));put(&b,0,j->b);q->tr.last=q->tr.v[q->tr.last].child;
  CHECK(replay_win(&q->tr,&b,1,r.status==THREAT,r.depth-1));
  if(ply+r.depth<=33)InterlockedIncrement(&successful);
 }
}
static unsigned __stdcall work(void *arg){
 (void)arg;Search *q=calloc(1,sizeof *q);CHECK(q);q->tr.active=q->quick=1;
 for(;;){
  int k=InterlockedIncrement(&cur);if(k>=nj)break;
  fastjob(q,&J[k]);
  LONG count=InterlockedIncrement(&finished);
  if(count%25000==0||count==nj)printf("fast %ld / %d, <=33 %ld\n",count,nj,successful);
 }
 free(q->tr.v);free(q);return 0;
}
static void pool(int nt,unsigned (__stdcall *fn)(void*)){
 HANDLE th[20];CHECK(nt>=1&&nt<=20);cur=-1;finished=0;
 for(int j=0;j<nt;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,fn,(void*)(intptr_t)j,0,NULL);CHECK(th[j]);}
 CHECK(WaitForMultipleObjects(nt,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 for(int j=0;j<nt;j++)CloseHandle(th[j]);
}
static void fast_phase(int audit){
 pool(threads=14,work);
 FILE *f=openfile(PLUS "_fast.tmp",audit?"rb":"wb");
 for(int i=0;i<nj;i++){
  Job a;
  if(audit)CHECK(fread(&a,sizeof a,1,f)==1&&!memcmp(&a,J+i,sizeof a));
  else CHECK(fwrite(J+i,sizeof a,1,f)==1);
 }
 done(f);
}
static void read_fast(void){
 FILE *f=openfile(PLUS "_fast.tmp","rb");
 for(int i=0;i<nj;i++){
  Job a;CHECK(fread(&a,sizeof a,1,f)==1&&a.id==J[i].id&&a.w==J[i].w);
  J[i]=a;
 }
 CHECK(fgetc(f)==EOF);done(f);
}
#include <io.h>
#include <fcntl.h>
typedef struct {int ply,mate,move,depth,limit,ms; char ev[24];} Analysis;
typedef struct {Analysis a[2];int choice,total,type,depth,child,cls;} Extra;
static Extra E[MAXE];
static Analysis Original[MAXP];
static int fastok(int k){return J[k].d&&J[k].d+P[J[k].id].ply+1<=33;}
static int bound_of(Analysis a){return a.mate>0?a.ply+a.mate:0;}
static int in33(Analysis a){return bound_of(a)&&bound_of(a)<=33;}
static int choose(int k){
 Job j=J[k];Analysis a=E[k].a[0];
 if(fastok(k)||!a.limit)return j.b;
 if(j.d&&(!a.mate||a.mate>j.d))return j.b;
 return a.move;
}
static int childok(int k){return won((Result){E[k].type,0,0})&&P[J[k].id].ply+2+E[k].depth<=33;}
static unsigned __stdcall test_child(void *arg){
 (void)arg;Search *q=calloc(1,sizeof *q);CHECK(q);q->tr.active=q->quick=1;
 for(;;){
  int k=InterlockedIncrement(&cur);if(k>=nj)break;
  Job j=J[k];Extra *x=E+k;int m=choose(k);
  if(m==NONE)continue;
  Board b=after_white(j);put(&b,0,m);
  Result r=evaluate_leaf(q,&b,P[j.id].ply+2,vcf_limit,vct_limit);
  x->choice=m;x->type=r.status;x->depth=r.depth;
  if(childok(k))InterlockedIncrement(&successful);
 }
 free(q->tr.v);free(q);return 0;
}
static void children(void){
 successful=0;pool(14,test_child);printf("Child VCT <=33: %ld / %d\n",successful,nj);
}
static int stage,budget,order[MAXE],cnt;
static CRITICAL_SECTION lock;
static FILE *logfile;
static HANDLE group;
static int hard;
typedef struct {FILE *in,*out;HANDLE process;int budget;volatile LONG waiting;HANDLE pipe;} Engine;
static Engine engines[21];

static void launch(Engine *e){
 SECURITY_ATTRIBUTES sa={sizeof sa,NULL,TRUE};HANDLE ri,wi,ro,wo;
 CHECK(CreatePipe(&ri,&wi,&sa,0)&&SetHandleInformation(wi,HANDLE_FLAG_INHERIT,0));
 CHECK(CreatePipe(&ro,&wo,&sa,0)&&SetHandleInformation(ro,HANDLE_FLAG_INHERIT,0));
 STARTUPINFOA si={0};si.cb=sizeof si;si.dwFlags=STARTF_USESTDHANDLES;
 si.hStdInput=ri;si.hStdOutput=wo;si.hStdError=wo;
 PROCESS_INFORMATION pi;char cmd[]="pbrain-rapfi-windows-avx2.exe";
 CHECK(CreateProcessA("AI\\Rapfi\\pbrain-rapfi-windows-avx2.exe",cmd,NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,"AI\\Rapfi",&si,&pi));
 CHECK(AssignProcessToJobObject(group,pi.hProcess));
 CloseHandle(ri);CloseHandle(wo);CloseHandle(pi.hThread);e->process=pi.hProcess;
 e->pipe=wi;
 e->in=_fdopen(_open_osfhandle((intptr_t)wi,_O_WRONLY|_O_BINARY),"wb");
 e->out=_fdopen(_open_osfhandle((intptr_t)ro,_O_RDONLY|_O_BINARY),"rb");CHECK(e->in&&e->out);
 fprintf(e->in,"START 15\nINFO rule 0\nINFO timeout_turn %d\nINFO thread_num %d\n",hard?600000:120000,hard?2:1);fflush(e->in);
 char line[8192];do{CHECK(fgets(line,sizeof line,e->out)&&strncmp(line,"ERROR",5));}while(strncmp(line,"OK",2));
}

static int parse_score(Analysis *p){
 const char *ev=p->ev;
 if((ev[0]!='+'&&ev[0]!='-')||ev[1]!='M')return 0;
 char *end;long d=strtol(ev+2,&end,10);
 CHECK(!*end&&d>0&&d+p->ply<=225&&((d%2==1)==(ev[0]=='+')));
 return (p->ply%2)==(ev[0]=='-')?d:-d;
}
static Board position(int k,int *ply){
 if(stage==2){*ply=P[k].ply;return P[k].b;}
 Board b=after_white(J[k]);*ply=P[J[k].id].ply+1;
 if(stage==1){put(&b,0,choose(k));(*ply)++;}
 return b;
}
static Analysis solve_engine(Engine *e,int k){
 Analysis a={0};Board b=position(k,&a.ply);
 DWORD start=GetTickCount();
 char line[8192],ev[20]="";int dep=0,m=-1;
 /* Rapfi may still set thinking=true just after printing its move.
    Require an explicit response to ABOUT before sending another position. */
 fputs("STOP\nABOUT\n",e->in);CHECK(!fflush(e->in));
 InterlockedExchange(&e->waiting,1);
 do{CHECK(fgets(line,sizeof line,e->out));}while(!strstr(line,"name="));
 InterlockedExchange(&e->waiting,0);
 if(e->budget!=budget){
  fprintf(e->in,"INFO max_node %d\nINFO time_left 50000000\n",budget);e->budget=budget;
 }
 fputs("BOARD\n",e->in);
 int next[2]={0,0};
 for(int i=0;i<a.ply;i++){
  int color=i&1,u=next[color];
  while(u<N&&!has(&b,color,u))u++;
  CHECK(u<N);next[color]=u+1;
  fprintf(e->in,"%d,%d,%d\n",u%15,u/15,color==(a.ply&1)?1:2);
 }
 CHECK(fputs("DONE\n",e->in)>=0&&!fflush(e->in));
 while(1){
  if(!fgets(line,sizeof line,e->out)||!strncmp(line,"ERROR",5)||!strncmp(line,"UNKNOWN",7)){
   printf("protocol error on %d: %s\n",k,feof(e->out)?"EOF":line);exit(7);
  }
  int x,y;
  if(sscanf(line,"%d,%d",&x,&y)==2){
   CHECK(x>=0&&x<15&&y>=0&&y<15);m=x+15*y;CHECK(free_at(&b,m));break;
  }
  char *t=strstr(line," ev ");
  if(t&&sscanf(line,"MESSAGE depth %d",&dep)==1)CHECK(sscanf(t," ev %19s",ev)==1);
 }
 if(!ev[0])strcpy(ev,"NA");

 a.limit=budget;a.depth=dep;a.move=m;a.ms=GetTickCount()-start;strcpy(a.ev,ev);a.mate=parse_score(&a);
 CHECK(strcmp(a.ev,"+M1")||five(&b,a.ply&1,m));return a;
}
static Analysis *target(int k){return stage==2?Original+k:E[k].a+stage;}
static int tried[3][MAXE];
static void keep_best(int k,Analysis a){
 int before=stage==0?choose(k):NONE;
 Analysis *old=target(k);
 CHECK(!a.mate||!old->mate||(a.mate>0)==(old->mate>0));
 if(!old->limit||(!old->mate&&a.limit>=old->limit)||(a.mate&&(!old->mate||abs(a.mate)<abs(old->mate))))*old=a;
 if(stage==0&&choose(k)!=before){E[k].a[1]=(Analysis){0};tried[1][k]=0;}
}

static void resume(void){
 FILE *f=fopen(PLUS "_engine.csv","r");if(!f)return;char s[512];CHECK(fgets(s,sizeof s,f));
 while(fgets(s,sizeof s,f)){
  int k,id,w,b;Analysis a={0};
  CHECK(sscanf(s,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%23[^,],%d",&stage,&k,&id,&w,&b,&a.ply,&a.limit,&a.depth,&a.ms,a.ev,&a.move)==11);
  CHECK(stage>=0&&stage<=2&&k>=0&&k<(stage==2?plan.count:nj));
  CHECK(id==(stage==2?k:J[k].id)&&w==(stage==2?NONE:J[k].w));
  if(stage==1&&b!=choose(k))continue;
  int ply;Board pos=position(k,&ply);
  CHECK(a.ply==ply&&a.move>=0&&a.move<N&&free_at(&pos,a.move));
  a.mate=parse_score(&a);keep_best(k,a);if(a.limit>tried[stage][k])tried[stage][k]=a.limit;
 }done(f);
}
static unsigned __stdcall worker(void *arg){
 Engine *e=engines+(intptr_t)arg;
 for(;;){
  int i=InterlockedIncrement(&cur);if(i>=cnt)break;
  int k=order[i];Analysis a=solve_engine(e,k);
  keep_best(k,a);tried[stage][k]=budget;
  EnterCriticalSection(&lock);
  fprintf(logfile,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,%d\n",stage,k,stage==2?k:J[k].id,stage==2?NONE:J[k].w,stage==1?choose(k):NONE,a.ply,a.limit,a.depth,a.ms,a.ev,a.move);
  finished++;
  if(finished%50==0)fflush(logfile);
  if(finished%1000==0||finished==cnt)printf("engine %ld/%d\n",finished,cnt);
  LeaveCriticalSection(&lock);
 }
 return 0;
}
static void engine_batch(int nt,int mode,int nodes){
 stage=mode;budget=nodes;cnt=0;
 for(int k=0;k<(mode==2?plan.count:nj);k++){
  if(mode==2){if(!P[k].num||(P[k].rt&&P[k].rt<=33&&budget>20000))continue;}
  else if(fastok(k))continue;
  if(mode==1&&(choose(k)==NONE||childok(k)||in33(E[k].a[0])))continue;
  if(mode==0&&E[k].a[1].limit&&budget<=1800000)continue;
  if(budget>1800000&&mode!=2&&target(k)->mate&&P[J[k].id].rt>33)continue;
  if(tried[mode][k]>=budget||in33(*target(k)))continue;
  order[cnt++]=k;
 }
 printf("Rapfi mode=%d budget=%d count=%d\n",stage,budget,cnt);
 if(!cnt)return;
 cur=-1;finished=0;
 HANDLE th[21];
 for(int j=0;j<nt;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,worker,(void*)(intptr_t)j,0,NULL);CHECK(th[j]);}
 while(1){
  DWORD code=WaitForMultipleObjects(nt,th,TRUE,100);
  if(code==WAIT_OBJECT_0)break;
  CHECK(code==WAIT_TIMEOUT);
  for(int i=0;i<nt;i++){
   Engine *e=engines+i;
   if(InterlockedCompareExchange(&e->waiting,2,1)==2){
    DWORD written;
    CHECK(WriteFile(e->pipe,"ABOUT\n",6,&written,NULL)&&written==6);
   }
  }
 }
 for(int i=0;i<nt;i++)CloseHandle(th[i]);
 CHECK(!fflush(logfile));int left=0,over=0;
 for(int i=0;i<cnt;i++){Analysis a=*target(order[i]);if(!in33(a))left++;if(bound_of(a)>33)over++;}
 printf("Not within 33: %d, of which over: %d\n",left,over);
}
static void engine_run(int argc,char **argv){
 int nt=atoi(argv[2]);CHECK(nt>0&&nt<=18&&argc>=5&&argc%2==1);
 InitializeCriticalSection(&lock);
 group=CreateJobObjectA(NULL,NULL);CHECK(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 for(int i=0;i<nt;i++)launch(engines+i);
 logfile=openfile(PLUS "_engine.csv","a");CHECK(!fseek(logfile,0,SEEK_END));
 if(!ftell(logfile))fputs("stage,key,parent,white0,black0,ply,budget,depth,ms,ev,move0\n",logfile);
 for(int i=3;i<argc;i+=2){int mode=atoi(argv[i]),lim=atoi(argv[i+1]);CHECK(mode>=0&&mode<=2&&lim>=100);if(mode==1&&i==3)children();CHECK(mode!=1||atoi(argv[3])==1);engine_batch(nt,mode,lim);}
 done(logfile);
 for(int i=0;i<nt;i++){fputs("END\n",engines[i].in);fclose(engines[i].in);}
 for(int i=0;i<nt;i++){WaitForSingleObject(engines[i].process,3000);CloseHandle(engines[i].process);fclose(engines[i].out);}
 CloseHandle(group);
}
#include "book.h"
int main(int argc,char **argv){
 setbuf(stdout,NULL);DWORD t=GetTickCount();load_inputs();
 if(argc==1||!strcmp(argv[1],"audit")){
  pool(14,work);resume();children();classify();write_book(1);
  puts("PASS: original and new edges, complete new white coverage, strict replay and binary book matched.");
 }else if(!strcmp(argv[1],"fast"))fast_phase(argc>2);
 else if(!strcmp(argv[1],"book")){
  pool(14,work);resume();children();classify();write_book(0);write_book(1);reports();
 }else if(!strcmp(argv[1],"engine")&&argc>=5){
  read_fast();resume();engine_run(argc,argv);
 }else{puts("Usage: extend [audit|fast|book|engine THREADS MODE NODES ...]");return 2;}
 printf("Time %.2fs\n",(GetTickCount()-t)/1000.0);return 0;
}
